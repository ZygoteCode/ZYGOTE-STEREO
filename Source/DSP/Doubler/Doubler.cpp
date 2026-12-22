#include "DSP/Doubler/Doubler.h"

namespace zygote::stereo
{
namespace
{
    constexpr double kMaxDelayMs = 160.0;  // 2 x 80 ms of voice delay, + modulation
    constexpr double kTimingDriftMs = 3.0;
    constexpr double kPitchDriftCents = 4.0;
    constexpr double kLevelDriftDb = 1.0;

    Interpolation interpolationFor (Quality q) noexcept
    {
        switch (q)
        {
            case Quality::Eco: return Interpolation::Hermite; // linear loses 5 dB at 15 kHz and adds AM under modulation
            case Quality::LowLatency:
            case Quality::Balanced: return Interpolation::Hermite;
            case Quality::High: return Interpolation::Lagrange5;
            case Quality::Ultra: return Interpolation::Lagrange7;
        }
        return Interpolation::Hermite;
    }
} // namespace

void Doubler::prepare (double sampleRate)
{
    fs = sampleRate;
    line.prepare ((int) std::ceil (kMaxDelayMs * 1.0e-3 * fs) + 64);
    mixGain.prepare (fs, 0.03);
    mixGain.reset (0.0);
    for (int v = 0; v < kMaxVoices; ++v)
    {
        voice[(std::size_t) v].prepare (fs);
        voiceGain[(std::size_t) v].prepare (fs, 0.03);
        voiceGain[(std::size_t) v].reset (0.0);
    }
    aFastUp = onePoleCoefficient (0.0005, fs);
    aFastDown = onePoleCoefficient (0.010, fs);
    aSlow = onePoleCoefficient (0.080, fs);
    aPeak = onePoleCoefficient (2.0, fs);
    aDuckRelease = onePoleCoefficient (0.040, fs);
    appliedHpf = -1.0;
    appliedTone = 1.0e9;
    appliedSeed = 0;
    reseed (params.doublerSeed);
    reset();
}

void Doubler::reseed (std::uint32_t seed) noexcept
{
    appliedSeed = seed;
    Rng rng (mixSeed (seed, 0xD0B1));
    for (int v = 0; v < kMaxVoices; ++v)
    {
        timingDrift[(std::size_t) v].prepare (fs, mixSeed (seed, (std::uint64_t) v, 1));
        pitchDrift[(std::size_t) v].prepare (fs, mixSeed (seed, (std::uint64_t) v, 2));
        levelDrift[(std::size_t) v].prepare (fs, mixSeed (seed, (std::uint64_t) v, 3));
        timingDrift[(std::size_t) v].setRate (0.15);
        pitchDrift[(std::size_t) v].setRate (0.35);
        levelDrift[(std::size_t) v].setRate (0.25);
        vibPhase[(std::size_t) v] = rng.uniform();
        vibRateFactor[(std::size_t) v] = 0.8 + 0.45 * rng.uniform();
    }
}

void Doubler::reset() noexcept
{
    line.reset();
    hpf.reset();
    toneLow.reset();
    toneHigh.reset();
    for (auto& v : voice)
        v.reset();
    envFast = envSlow = envPeak = attack = 0.0;
    controlCount = 0;
    duck = 1.0;
    reseed (appliedSeed);
}

void Doubler::setParameters (const StereoParameters& p) noexcept
{
    params = p;
    interp = interpolationFor (p.quality);
    numVoices = std::clamp (p.doublerVoices, 1, kMaxVoices);
    if (p.doublerSeed != appliedSeed)
        reseed (p.doublerSeed);
    const double hz = std::clamp (p.doublerHpfHz, 20.0, 1000.0);
    if (hz != appliedHpf)
    {
        appliedHpf = hz;
        hpf.setParameters (hz, kButterworthQ, fs);
    }
    const double tone = std::clamp (p.doublerTone, -1.0, 1.0);
    if (tone != appliedTone)
    {
        appliedTone = tone;
        toneLow.setLowShelf (900.0, -3.0 * tone, fs, 0.6);
        toneHigh.setHighShelf (2500.0, 6.0 * tone, fs, 0.6);
    }
    mixGain.setTarget (p.doublerOn ? clamp01 (p.doublerMix) : 0.0);
    const double spread = clamp01 (p.doublerSpread);
    for (int v = 0; v < kMaxVoices; ++v)
    {
        const auto i = (std::size_t) v;
        voiceGain[i].setTarget (v < numVoices ? dbToGain (std::clamp (p.voiceLevelDb[i], -60.0, 6.0)) : 0.0);
        equalPowerPan (std::clamp (p.voicePan[i], -1.0, 1.0) * spread, panL[i], panR[i]); // once per block
    }
    active = p.doublerOn || mixGain.value() > 0.0 || mixGain.isSmoothing();
}

void Doubler::process (double l, double r, double& outL, double& outR) noexcept
{
    const double mono = 0.5 * (l + r);
    double src = hpf.process (mono).hp;
    if (appliedTone != 0.0)
        src = toneHigh.process (toneLow.process (src));
    line.push (src);

    // Transient preservation and pause detection on the source.
    const double pw = src * src;
    envFast = flushTiny (pw + (pw > envFast ? aFastUp : aFastDown) * (envFast - pw));
    envSlow = flushTiny (pw + aSlow * (envSlow - pw));
    envPeak = std::max (envFast, flushTiny (envFast + aPeak * (envPeak - envFast)));
    if (++controlCount >= kControl)
    {
        // Attack activity at control rate (every 16 samples, 0.33 ms at 48 kHz): no log10 per sample.
        controlCount = 0;
        attack = smoothstep (powerToDb (envFast) - powerToDb (envSlow), 3.0, 10.0);
    }
    const double duckTarget = 1.0 - clamp01 (params.doublerAttack) * attack;
    duck = duckTarget < duck ? duckTarget : duckTarget + aDuckRelease * (duck - duckTarget);
    const bool quiet = envFast < 0.01 * envPeak || envPeak < 1.0e-10;

    const double mix = mixGain.next();
    const double drift = clamp01 (params.doublerDrift);
    const double delayScale = std::clamp (params.doublerDelayScale, 0.0, 2.0);
    const double detuneScale = std::clamp (params.doublerDetuneScale, 0.0, 2.0);
    const double modRate = std::clamp (params.doublerModRateHz, 0.01, 10.0);
    const double modCents = std::clamp (params.doublerModCents, 0.0, 50.0);
    double sumL = 0.0, sumR = 0.0;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        const auto i = (std::size_t) v;
        const double g = voiceGain[i].next();
        const double tDrift = timingDrift[i].next(), pDrift = pitchDrift[i].next(), lDrift = levelDrift[i].next();
        const double rate = modRate * vibRateFactor[i];
        vibPhase[i] += rate / fs;
        if (vibPhase[i] >= 1.0)
            vibPhase[i] -= 1.0;
        if (g <= 0.0 || mix <= 0.0)
            continue;

        // Vibrato amplitude for a peak deviation of modCents: A = (c / 1731) / (2 pi f) seconds.
        const double vibS = (modCents / 1731.2) / (kTwoPi * rate);
        const double driftS = drift * kTimingDriftMs * 1.0e-3;
        const double modSamples = ((vibS > 0.0 ? vibS * std::sin (kTwoPi * vibPhase[i]) : 0.0) + driftS * tDrift) * fs;
        const double modRange = (vibS + driftS) * fs;
        const double baseMs = std::clamp (params.voiceDelayMs[i], 0.0, 80.0) * delayScale;
        const double cents = std::clamp (params.voiceDetuneCents[i], -100.0, 100.0) * detuneScale + drift * kPitchDriftCents * pDrift;
        // The splice window W fits between the base delay and 1 ms: W/2 = base - modulation range - 1 ms.
        const double windowSamples = std::clamp (2.0 * (baseMs * 1.0e-3 * fs - modRange - 0.001 * fs), 0.004 * fs, 0.040 * fs);
        const double base = std::max (baseMs * 1.0e-3 * fs, 0.5 * windowSamples + modRange + 0.001 * fs);
        const double y = voice[i].process (line, base, modSamples, centsToRatioFast (cents), windowSamples, quiet, interp);

        const double level = g * smallDbToGain (drift * kLevelDriftDb * lDrift);
        sumL += y * level * panL[i];
        sumR += y * level * panR[i];
    }
    // Equal-power pan is -3 dB at the centre; sqrt 2 restores unity for a centred voice.
    const double k = mix * duck * kSqrt2;
    outL += k * sumL;
    outR += k * sumR;
}

} // namespace zygote::stereo
