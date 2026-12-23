#include "DSP/StereoImager/Imager.h"

namespace zygote::stereo
{
namespace
{
    constexpr double kRampS = 0.020;
    constexpr double kDecorrelationGain = 0.7;
    constexpr double kSpectralLowHz = 300.0, kSpectralHighHz = 2500.0;
    constexpr double kSpectralGain3 = 0.92; // the width of engine 0.2 at the same setting (measured on pink noise)
    constexpr double kLinearHalfSeconds = 2048.0 / 48000.0;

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
    tree.prepare (fs);
    bank.prepare (fs, kLinearHalfSeconds, kMaxBands - 1);
    bandDepth.prepare (fs, kRampS);
    bandDepth.reset (0.0);
    bandState = Bands::Off;
    linear = false;
    gainsMoving = true;
    diffuser.prepare (fs);
    spectralHp1.setParameters (kSpectralLowHz, kButterworthQ, fs);
    spectralHp2.setParameters (kSpectralLowHz, kButterworthQ, fs);
    spectralLowA = onePoleCoefficient (1.0 / (kTwoPi * kSpectralHighHz), fs);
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
    diffuser.configure (q != Quality::Eco && q != Quality::LowLatency);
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
    tree.reset();
    bank.reset();
    diffuser.reset();
    spectralHp1.reset();
    spectralHp2.reset();
    spectralLowState = 0.0;
}

//==================================================================================================
void Imager::setBands (const double* hz, bool glide, bool background) noexcept
{
    if (linear)
    {
        LinearCrossover::Spec spec;
        spec.splits = bands - 1;
        for (int j = 0; j < bands - 1; ++j)
            spec.hz[(std::size_t) j] = hz[j];
        bank.setSpec (spec, ! glide && ! background);
        tree.setSplits (0, nullptr, false);
        bandState = Bands::On;
        bandDepth.reset (1.0);
        gainsMoving = true;
        return;
    }
    if (multibandWanted)
    {
        tree.setSplits (bands - 1, hz, glide);
        if (! glide)
        {
            bandState = Bands::On;
            bandDepth.reset (1.0);
        }
        else if (bandState != Bands::On)
        {
            bandState = Bands::Entering; // process() raises the band gains once the crossovers are in place
        }
    }
    else if (! glide)
    {
        tree.setSplits (0, nullptr, false);
        bandState = Bands::Off;
        bandDepth.reset (0.0);
    }
    else if (bandState == Bands::On || bandState == Bands::Entering)
    {
        bandState = Bands::Leaving;
        bandDepth.setTarget (0.0);
    }
    gainsMoving = true;
}

void Imager::refreshBandGains() noexcept
{
    const double depth = bandDepth.next();
    gainsMoving = bandDepth.isSmoothing();
    anyCrossed = false;
    for (int b = 0; b < kMaxBands; ++b)
    {
        const auto i = (std::size_t) b;
        const double gm = 1.0 + depth * (bandMidGain[i].next() - 1.0), gs = 1.0 + depth * (bandSideGain[i].next() - 1.0), pan = depth * bandPan[i].next();
        gainsMoving = gainsMoving || bandMidGain[i].isSmoothing() || bandSideGain[i].isSmoothing() || bandPan[i].isSmoothing();
        // The band's own constant-power pan (sqrt2 cos, sqrt2 sin of (pan + 1) pi / 4 on its left and right) in mid / side.
        auto& cache = panCache[i];
        if (pan != cache.pan)
            cache = { pan, kSqrt2 * std::cos ((pan + 1.0) * 0.25 * kPi), kSqrt2 * std::sin ((pan + 1.0) * 0.25 * kPi) };
        const double even = pan == 0.0 ? 1.0 : 0.5 * (cache.gl + cache.gr), odd = pan == 0.0 ? 0.0 : 0.5 * (cache.gl - cache.gr);
        bandGain[i] = { Pair (even * gm, even * gs), Pair (odd * gs, odd * gm) };
        anyCrossed = anyCrossed || pan != 0.0;
    }
}

Pair Imager::applyBand (int b, Pair x) const noexcept
{
    const auto& g = bandGain[(std::size_t) b];
    const Pair y = g.own * x;
    return anyCrossed ? y + g.other * Pair (x.second(), x.first()) : y;
}

void Imager::bandsOfEngine3 (double& m, double& s) noexcept
{
    if (gainsMoving)
        refreshBandGains();
    if (linear)
    {
        std::array<double, kMaxBands> mb, sb;
        bank.process (m, s, mb.data(), sb.data());
        // out = G_N x + sum (G_b - G_N) band_b, with x the delayed input: exactly x when the gains are alike.
        const int last = bank.bands() - 1;
        double wholeM = mb[(std::size_t) last], wholeS = sb[(std::size_t) last];
        Pair sum;
        for (int b = 0; b < last; ++b)
        {
            const Pair x (mb[(std::size_t) b], sb[(std::size_t) b]);
            sum += applyBand (b, x) - applyBand (last, x);
            wholeM += mb[(std::size_t) b];
            wholeS += sb[(std::size_t) b];
        }
        const Pair y = applyBand (last, Pair (wholeM, wholeS)) + sum;
        m = y.first();
        s = y.second();
        return;
    }
    if (bandState == Bands::Off)
        return;
    const Pair y = tree.process (Pair (m, s), [this] (int b, Pair x) { return applyBand (b, x); });
    m = y.first();
    s = y.second();
    if (bandState == Bands::Entering && tree.isSettled())
    {
        bandState = Bands::On;
        bandDepth.setTarget (1.0);
        gainsMoving = true;
    }
    else if (bandState == Bands::Leaving && bandDepth.value() == 0.0 && ! bandDepth.isSmoothing())
    {
        if (tree.isIdle())
            bandState = Bands::Off;
        else
            tree.setSplits (0, nullptr, true);
    }
}

void Imager::setParameters (const StereoParameters& p, bool glide, int linearBands, bool background) noexcept
{
    if (linearBands < 0)
        linearBands = linearBandsIn (p);
    third = p.engine == EngineVersion::V03;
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
    bands = linearBands > 1 ? linearBands : (on ? std::clamp (p.bands, 1, kMaxBands) : 1);
    bool anySolo = false;
    for (int b = 0; b < bands; ++b)
        anySolo = anySolo || p.bandSolo[(std::size_t) b];
    bool neutralBands = ! anySolo;
    for (int b = 0; b < kMaxBands; ++b)
    {
        double gm = 1.0, gs = 1.0, pan = 0.0;
        if (b < bands && on)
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
    std::array<double, kMaxBands - 1> f {};
    if (multibandWanted || linearBands > 1)
    {
        double last = 20.0;
        for (int j = 0; j < bands - 1; ++j)
        {
            last = std::clamp (p.crossoverHz[(std::size_t) j], last * 1.05, 0.45 * fs);
            f[(std::size_t) j] = last;
        }
        if (! third)
        {
            xM.setBands (bands, f.data());
            xS.setBands (bands, f.data());
        }
    }
    const bool wasLinear = linear;
    linear = linearBands > 1;
    if (linear && ! wasLinear)
        bank.reset();
    if (third || linear)
        setBands (f.data(), glide && linear == wasLinear, background);
    else if (bandState != Bands::Off)
        setBands (f.data(), false, false); // back to engine 0.2 (behind the engine's fade)
    const bool ownBands = third || linear;
    multibandFade.setTarget (multibandWanted && ! ownBands ? 1.0 : 0.0);
    if (! multibandWanted && multibandFade.value() == 0.0 && ! multibandFade.isSmoothing() && bandState == Bands::Off)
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
                          || midGain.value() != 1.0 || sideGain.value() != 1.0 || dynGain != 1.0 || bandState != Bands::Off;
    active = ! neutral || settling;
    settled = third && isSettled();
}

bool Imager::isSettled() const noexcept
{
    for (const auto* s : { &width, &midGain, &sideGain, &modeFade, &multibandFade, &balance, &rotation, &haasMs })
        if (s->isSmoothing())
            return false;
    return bandState == Bands::Off && multibandFade.value() == 0.0 && mode == pendingMode && mode != WidthMode::Haas && modeFade.value() == 1.0
           && haasMs.value() == 0.0 && balance.value() == 0.0 && rotation.value() == 0.0 && transientCenter == 0.0 && tailWidth == 0.0 && dynGain == 1.0;
}

/** Engine 0.3: the decorrelated copy that the extra width asks for. */
double Imager::diffused (double m, double extra) noexcept
{
    if (extra <= 0.0)
    {
        if (diffuserRunning)
            diffuser.reset(); // nothing to add: not computed, and it starts afresh
        diffuserRunning = false;
        return 0.0;
    }
    diffuserRunning = true;
    double x;
    if (mode == WidthMode::Decorrelate)
    {
        x = decorrelationHp.process (m).hp;
    }
    else
    {
        // Spectral: nothing below 300 Hz (24 dB/octave), half the amount up to 2.5 kHz, all of it above.
        x = spectralHp2.process (spectralHp1.process (m).hp).hp;
        spectralLowState = flushTiny (x + spectralLowA * (spectralLowState - x));
        x = kSpectralGain3 * (x - 0.5 * spectralLowState);
    }
    return extra * diffuser.process (x, m, decorrelationGuard);
}

/** The arithmetic of process(), sample for sample, without the stages that are at rest. */
void Imager::processSettled (double& l, double& r) noexcept
{
    double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf;
    const double w = width.value(), extra = std::max (0.0, w - 1.0);
    if (mode == WidthMode::Classic)
        s *= std::min (w, 1.0) + extra;
    else
        s = s * std::min (w, 1.0) + diffused (m, extra);
    m *= midGain.value();
    s *= sideGain.value();
    l = (m + s) * kSqrtHalf;
    r = (m - s) * kSqrtHalf;
}

void Imager::process (double& l, double& r) noexcept
{
    if (settled)
    {
        processSettled (l, r);
        return;
    }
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
    if (bandState != Bands::Off)
        bandsOfEngine3 (m, s);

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
    const bool guardOn = decorrelationGuard > 0.0 && extra > 0.0 && decorrelating && ! third; // 0.3: the Diffuser's own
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
        if (third && decorrelating)
        {
            s += diffused (m, extra);
        }
        else if (mode == WidthMode::Decorrelate)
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
