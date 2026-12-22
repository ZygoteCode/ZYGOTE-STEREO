#include "DSP/StereoImager/Imager.h"

namespace zygote::stereo
{
namespace
{
    constexpr double kRampS = 0.020;
    constexpr double kDecorrelationGain = 0.7;
    constexpr double kSpectralLowHz = 300.0, kSpectralHighHz = 2500.0;

    int sectionsFor (Quality q) noexcept
    {
        switch (q)
        {
            case Quality::Eco: return 12;
            case Quality::LowLatency: return 20;
            case Quality::Balanced: return 20;
            case Quality::High: return 28;
            case Quality::Ultra: return 32;
        }
        return 20;
    }

    Interpolation interpolationFor (Quality q) noexcept
    {
        switch (q)
        {
            case Quality::Eco: return Interpolation::Hermite; // linear loses 5 dB at 15 kHz and adds AM under modulation
            case Quality::LowLatency: return Interpolation::Hermite;
            case Quality::Balanced: return Interpolation::Hermite;
            case Quality::High: return Interpolation::Lagrange5;
            case Quality::Ultra: return Interpolation::Lagrange7;
        }
        return Interpolation::Hermite;
    }
} // namespace

void Imager::prepare (double sampleRate, Quality quality)
{
    fs = sampleRate;
    xM.prepare (fs);
    xS.prepare (fs);
    for (auto* s : { &multibandFade, &modeFade, &width, &midGain, &sideGain, &balance, &rotation })
        s->prepare (fs, kRampS);
    haasMs.prepare (fs, 0.050);
    for (int b = 0; b < kMaxBands; ++b)
    {
        bandMidGain[(std::size_t) b].prepare (fs, kRampS);
        bandSideGain[(std::size_t) b].prepare (fs, kRampS);
        bandPan[(std::size_t) b].prepare (fs, kRampS);
        bandMidGain[(std::size_t) b].reset (1.0);
        bandSideGain[(std::size_t) b].reset (1.0);
        bandPan[(std::size_t) b].reset (0.0);
    }
    haasDelay.prepare ((int) std::ceil (0.035 * fs) + 16);
    spectralLow.setFrequency (kSpectralLowHz, fs);
    spectralHigh.setFrequency (kSpectralHighHz, fs);
    decorrelationLowHz = -1.0;
    aPower1ms = onePoleCoefficient (0.001, fs);
    aFastUp = onePoleCoefficient (0.001, fs);
    aFastDown = onePoleCoefficient (0.015, fs);
    aSlowUp = onePoleCoefficient (0.040, fs);
    aSlowDown = onePoleCoefficient (0.150, fs);
    aDynRelease = onePoleCoefficient (0.080, fs);
    aGuardRelease = onePoleCoefficient (0.060, fs);
    appliedQuality = quality;
    configureQuality (quality);
    width.reset (1.0);
    midGain.reset (1.0);
    sideGain.reset (1.0);
    balance.reset (0.0);
    rotation.reset (0.0);
    haasMs.reset (0.0);
    multibandFade.reset (0.0);
    modeFade.reset (1.0);
    reset();
    jumpToMode = true; // the next setParameters() selects its strategy at once (no fade from silence)
}

void Imager::configureQuality (Quality q)
{
    interp = interpolationFor (q);
    const int n = sectionsFor (q);
    decorrelatorA.prepare (fs, n, 200.0, 14000.0, 0.0);
    decorrelatorB.prepare (fs, n, 300.0, 16000.0, 0.5);
}

void Imager::reset() noexcept
{
    xM.reset();
    xS.reset();
    decorrelationHp.reset();
    spectralLow.reset();
    spectralHigh.reset();
    decorrelatorA.reset();
    decorrelatorB.reset();
    haasDelay.reset();
    envFast = envSlow = power1ms = attackHold = detectedAttack = detectedDecay = 0.0;
    detectorCount = 0;
    dynGain = lastDynGain = 1.0;
}

void Imager::setParameters (const StereoParameters& p) noexcept
{
    if (p.quality != appliedQuality)
    {
        appliedQuality = p.quality;
        configureQuality (p.quality); // section counts change: called from the audio thread, no allocation
    }
    const bool on = p.imagerOn;
    const double w = on ? std::clamp (p.width, 0.0, 2.0) : 1.0;
    width.setTarget (w);
    midGain.setTarget (on ? dbToGain (std::clamp (p.midGainDb, -24.0, 12.0)) : 1.0);
    sideGain.setTarget (on ? dbToGain (std::clamp (p.sideGainDb, -60.0, 12.0)) : 1.0);
    balance.setTarget (on ? std::clamp (p.balance, -1.0, 1.0) : 0.0);
    rotation.setTarget (on ? std::clamp (p.rotationDeg, -45.0, 45.0) * kPi / 180.0 : 0.0);
    transientCenter = on ? clamp01 (p.transientCenter) : 0.0;
    tailWidth = on ? std::clamp (p.tailWidth, -1.0, 1.0) : 0.0;
    decorrelationGuard = on ? clamp01 (p.decorrelationGuard) : 0.0;
    haasMaxMs = std::clamp (p.haasMaxMs, 1.0, 30.0);

    // Width strategy: the extra width of the old strategy fades out, then the new one fades in.
    const WidthMode wanted = on ? p.widthMode : WidthMode::Classic;
    if (jumpToMode)
    {
        mode = pendingMode = wanted;
        modeFade.reset (1.0);
        jumpToMode = false;
    }
    else if (wanted != pendingMode)
    {
        pendingMode = wanted;
        // Back to the strategy still sounding (a quick A > B > A): fade it in again instead of waiting at zero.
        modeFade.setTarget (wanted == mode ? 1.0 : 0.0);
    }
    haasMs.setTarget ((mode == WidthMode::Haas && pendingMode == WidthMode::Haas) ? std::max (0.0, w - 1.0) * haasMaxMs : 0.0);

    if (on && p.decorrelationLowHz != decorrelationLowHz)
    {
        decorrelationLowHz = std::clamp (p.decorrelationLowHz, 40.0, 2000.0);
        decorrelationHp.setParameters (decorrelationLowHz, kButterworthQ, fs);
    }

    // Multiband: only when some band setting differs from neutral (otherwise the all-pass phase of
    // the crossover would be the only effect).
    bands = on ? std::clamp (p.bands, 1, kMaxBands) : 1;
    bool anySolo = false;
    for (int b = 0; b < bands; ++b)
        anySolo = anySolo || p.bandSolo[(std::size_t) b];
    bool neutralBands = ! anySolo;
    for (int b = 0; b < kMaxBands; ++b)
    {
        double gm = 1.0, gs = 1.0, pan = 0.0;
        if (b < bands)
        {
            const bool audible = ! p.bandMute[(std::size_t) b] && (! anySolo || p.bandSolo[(std::size_t) b]);
            gm = audible ? dbToGain (std::clamp (p.bandMidDb[(std::size_t) b], -24.0, 12.0)) : 0.0;
            gs = audible ? std::clamp (p.bandWidth[(std::size_t) b], 0.0, 2.0) * dbToGain (std::clamp (p.bandSideDb[(std::size_t) b], -60.0, 12.0)) : 0.0;
            pan = std::clamp (p.bandPan[(std::size_t) b], -1.0, 1.0);
            neutralBands = neutralBands && gm == 1.0 && gs == 1.0 && pan == 0.0;
        }
        bandMidGain[(std::size_t) b].setTarget (gm);
        bandSideGain[(std::size_t) b].setTarget (gs);
        bandPan[(std::size_t) b].setTarget (pan);
    }
    multibandWanted = bands > 1 && ! neutralBands;
    if (multibandWanted)
    {
        std::array<double, kMaxBands - 1> f {};
        double last = 20.0;
        for (int j = 0; j < bands - 1; ++j)
        {
            last = std::clamp (p.crossoverHz[(std::size_t) j], last * 1.05, 0.45 * fs);
            f[(std::size_t) j] = last;
        }
        xM.setBands (bands, f.data());
        xS.setBands (bands, f.data());
    }
    multibandFade.setTarget (multibandWanted ? 1.0 : 0.0);
    if (! multibandWanted && multibandFade.value() == 0.0 && ! multibandFade.isSmoothing())
    {
        // The multiband path is silent: its gains snap to their targets and are not advanced per sample.
        for (int b = 0; b < kMaxBands; ++b)
        {
            bandMidGain[(std::size_t) b].reset (bandMidGain[(std::size_t) b].targetValue());
            bandSideGain[(std::size_t) b].reset (bandSideGain[(std::size_t) b].targetValue());
            bandPan[(std::size_t) b].reset (bandPan[(std::size_t) b].targetValue());
        }
    }

    const bool neutral = w == 1.0 && midGain.value() == 1.0 && sideGain.value() == 1.0 && balance.value() == 0.0
                         && rotation.value() == 0.0 && ! multibandWanted && transientCenter == 0.0 && tailWidth == 0.0
                         && haasMs.value() == 0.0;
    const bool settling = width.isSmoothing() || midGain.isSmoothing() || sideGain.isSmoothing() || balance.isSmoothing()
                          || rotation.isSmoothing() || multibandFade.isSmoothing() || multibandFade.value() > 0.0
                          || modeFade.isSmoothing() || haasMs.isSmoothing() || width.value() != 1.0
                          || midGain.value() != 1.0 || sideGain.value() != 1.0 || dynGain != 1.0;
    active = ! neutral || settling;
}

void Imager::process (double& l, double& r) noexcept
{
    double m = (l + r) * kSqrtHalf;
    double s = (l - r) * kSqrtHalf;

    // Multiband mid/side gains, crossfaded against the broadband path when switched.
    const double mbFade = multibandFade.next();
    if (mbFade > 0.0)
    {
        std::array<double, kMaxBands> gm {}, gs {}, gp {};
        for (int b = 0; b < kMaxBands; ++b)
        {
            gm[(std::size_t) b] = bandMidGain[(std::size_t) b].next();
            gs[(std::size_t) b] = bandSideGain[(std::size_t) b].next();
            gp[(std::size_t) b] = bandPan[(std::size_t) b].next();
        }
        std::array<double, kMaxBands> mb {}, sb {};
        xM.process (m, mb.data());
        xS.process (s, sb.data());
        double m2 = 0.0, s2 = 0.0;
        for (int b = 0; b < xM.bands(); ++b)
        {
            double mbv = gm[(std::size_t) b] * mb[(std::size_t) b];
            double sbv = gs[(std::size_t) b] * sb[(std::size_t) b];
            if (const double pan = gp[(std::size_t) b]; pan != 0.0)
            {
                // The band's own constant-power pan on its left/right pair: gains sqrt2 cos and
                // sqrt2 sin of (pan + 1) pi / 4, unity at centre, so a moved band keeps its stereo power.
                // The gains are recomputed only while the pan moves.
                auto& cache = panCache[(std::size_t) b];
                if (pan != cache.pan)
                {
                    const double theta = (pan + 1.0) * 0.25 * kPi;
                    cache = { pan, kSqrt2 * std::cos (theta), kSqrt2 * std::sin (theta) };
                }
                const double lb = (mbv + sbv) * kSqrtHalf * cache.gl;
                const double rb = (mbv - sbv) * kSqrtHalf * cache.gr;
                mbv = (lb + rb) * kSqrtHalf;
                sbv = (lb - rb) * kSqrtHalf;
            }
            m2 += mbv;
            s2 += sbv;
        }
        m += mbFade * (m2 - m);
        s += mbFade * (s2 - s);
    }

    // Width strategy.
    const double w = width.next();
    double fade = modeFade.next();
    if (fade <= 0.0 && mode != pendingMode)
    {
        mode = pendingMode;
        modeFade.setTarget (1.0);
    }
    // Narrowing (w <= 1) is the same in every mode; the extra width above 1 belongs to the strategy
    // and fades out and in when the strategy changes.
    const double extra = std::max (0.0, w - 1.0) * fade;
    const double hm = haasMs.next();

    // Mid transient detector (shared by the dynamic width and the decorrelation guard): power
    // smoothed over 1 ms, then a fast (1 / 15 ms) and a slow (40 / 150 ms) follower.
    const bool decorrelating = mode == WidthMode::Decorrelate || mode == WidthMode::Spectral;
    const bool guardOn = decorrelationGuard > 0.0 && extra > 0.0 && decorrelating;
    const bool dynamicOn = transientCenter > 0.0 || tailWidth != 0.0 || dynGain != 1.0;
    double attack = 0.0, decay = 0.0;
    if (guardOn || dynamicOn)
    {
        const double p0 = m * m;
        power1ms = flushTiny (p0 + aPower1ms * (power1ms - p0));
        const double p = power1ms;
        envFast = flushTiny (p + (p > envFast ? aFastUp : aFastDown) * (envFast - p));
        envSlow = flushTiny (p + (p > envSlow ? aSlowUp : aSlowDown) * (envSlow - p));
        if (++detectorCount >= kDetectorInterval)
        {
            // The dB comparison at control rate (every 8 samples): no log10 per sample.
            detectorCount = 0;
            const double diff = powerToDb (envFast) - powerToDb (envSlow);
            detectedAttack = smoothstep (diff, 3.0, 10.0);
            detectedDecay = smoothstep (-diff, 3.0, 9.0);
        }
        attack = detectedAttack;
        decay = detectedDecay;
    }
    attackHold = attack > attackHold ? attack : flushTiny (attack + aGuardRelease * (attackHold - attack));
    const double guardGain = guardOn ? 1.0 - decorrelationGuard * attackHold : 1.0;
    if (mode == WidthMode::Classic)
    {
        s *= std::min (w, 1.0) + extra;
    }
    else
    {
        s *= std::min (w, 1.0);
        if (mode == WidthMode::Decorrelate)
        {
            const double d = decorrelatorA.process (decorrelationHp.process (m).hp);
            s += extra * kDecorrelationGain * guardGain * d;
        }
        else if (mode == WidthMode::Spectral)
        {
            double low, rest, mid, high;
            spectralLow.split (m, low, rest);
            spectralHigh.split (rest, mid, high);
            const double d = 0.5 * decorrelatorA.process (mid) + decorrelatorB.process (high);
            s += extra * kDecorrelationGain * guardGain * d;
        }
    }

    // Attack-centred / tail-widened side.
    if (dynamicOn)
    {
        const double target = (1.0 - transientCenter * attack) * std::max (0.0, 1.0 + tailWidth * decay);
        dynGain = target < dynGain ? target : target + aDynRelease * (dynGain - target);
        if (std::abs (dynGain - 1.0) < 1.0e-9 && transientCenter == 0.0 && tailWidth == 0.0)
            dynGain = 1.0;
        s *= dynGain;
    }
    lastDynGain = dynGain;

    m *= midGain.next();
    s *= sideGain.next();

    l = (m + s) * kSqrtHalf;
    r = (m - s) * kSqrtHalf;

    // Haas: the right channel late by up to t_max. The line is written only while Haas is (becoming)
    // active: the delay ramps up from 0 over 50 ms, so it never reads further back than was written.
    const bool haasLive = mode == WidthMode::Haas || pendingMode == WidthMode::Haas || hm > 0.0;
    if (haasLive)
        haasDelay.push (r);
    if (mode == WidthMode::Haas || hm > 0.0)
    {
        const double delayed = haasDelay.read (hm * 1.0e-3 * fs, interp);
        r = (hm > 0.0) ? delayed : r;
    }

    const double phi = rotation.next();
    if (phi != 0.0)
    {
        if (phi != rotationCache.pan)
            rotationCache = { phi, std::cos (phi), std::sin (phi) };
        const double c = rotationCache.gl, sn = rotationCache.gr;
        const double l2 = l * c - r * sn, r2 = l * sn + r * c;
        l = l2;
        r = r2;
    }
    const double b = balance.next();
    if (b > 0.0)
        l *= 1.0 - b;
    else if (b < 0.0)
        r *= 1.0 + b;
}

} // namespace zygote::stereo
