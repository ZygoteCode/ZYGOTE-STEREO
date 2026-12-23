#include "DSP/StereoRepair/Repair.h"

namespace zygote::stereo
{
//==================================================================================================
void DelayEstimator::prepare (double sampleRate)
{
    fs = sampleRate;
    n = 1024;
    while (n < (int) (0.085 * fs))
        n <<= 1;
    hop = n / 2;
    maxLag = (int) std::lround (0.005 * fs);
    fft.prepare (n);
    histL.assign ((std::size_t) n, 0.0);
    histR.assign ((std::size_t) n, 0.0);
    window.resize ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        window[(std::size_t) i] = 0.5 - 0.5 * std::cos (kTwoPi * i / n);
    bufL.assign ((std::size_t) n, {});
    bufR.assign ((std::size_t) n, {});
    cross.assign ((std::size_t) n, {});
    reset();
}

void DelayEstimator::reset() noexcept
{
    std::fill (histL.begin(), histL.end(), 0.0);
    std::fill (histR.begin(), histR.end(), 0.0);
    std::fill (cross.begin(), cross.end(), Fft::Complex {});
    write = filled = sinceHop = 0;
    lag = peak = 0.0;
}

bool DelayEstimator::push (double l, double r) noexcept
{
    histL[(std::size_t) write] = l;
    histR[(std::size_t) write] = r;
    write = (write + 1) % n;
    filled = std::min (filled + 1, n);
    if (++sinceHop < hop || filled < n)
        return false;
    sinceHop = 0;
    analyse();
    return true;
}

void DelayEstimator::analyse() noexcept
{
    double energyL = 0.0, energyR = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const int idx = (write + i) % n; // oldest first
        const double w = window[(std::size_t) i];
        bufL[(std::size_t) i] = { histL[(std::size_t) idx] * w, 0.0 };
        bufR[(std::size_t) i] = { histR[(std::size_t) idx] * w, 0.0 };
        energyL += histL[(std::size_t) idx] * histL[(std::size_t) idx];
        energyR += histR[(std::size_t) idx] * histR[(std::size_t) idx];
    }
    if (energyL < 1.0e-9 * n || energyR < 1.0e-9 * n)
        return; // silence in one channel: nothing to align
    fft.transform (bufL.data(), false);
    fft.transform (bufR.data(), false);
    for (int k = 0; k < n; ++k)
    {
        const Fft::Complex g = bufL[(std::size_t) k] * std::conj (bufR[(std::size_t) k]);
        const double mag = std::abs (g);
        const Fft::Complex unit = mag > 1.0e-18 ? g / mag : Fft::Complex {};
        cross[(std::size_t) k] = 0.6 * cross[(std::size_t) k] + 0.4 * unit;
        bufL[(std::size_t) k] = cross[(std::size_t) k];
    }
    fft.transform (bufL.data(), true);
    const double scale = 1.0 / n;
    auto value = [this, scale] (int k) { return bufL[(std::size_t) ((k + n) % n)].real() * scale; };
    int best = 0;
    double bestValue = -1.0;
    for (int k = -maxLag; k <= maxLag; ++k)
    {
        const double v = value (k);
        if (v > bestValue)
        {
            bestValue = v;
            best = k;
        }
    }
    peak = bestValue;
    if (bestValue < 0.25)
        return;
    const double a = value (best - 1), b = bestValue, c = value (best + 1);
    const double den = a - 2.0 * b + c;
    const double frac = (std::abs (den) > 1.0e-12) ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
    lag = best + frac;
}

//==================================================================================================
void Repair::prepare (double sampleRate)
{
    fs = sampleRate;
    estimator.prepare (fs);
    delayL.prepare ((int) std::ceil (0.006 * fs) + 16);
    delayR.prepare ((int) std::ceil (0.006 * fs) + 16);
    lagRamp.prepare (fs, 0.2);
    lagRamp.reset (0.0);
    flipFadeL.prepare (fs, 0.03);
    flipFadeR.prepare (fs, 0.03);
    flipFadeL.reset (0.0);
    flipFadeR.reset (0.0);
    bandFade.prepare (fs, 0.03);
    bandFade.reset (0.0);
    centerAmount.prepare (fs, 0.03);
    centerAmount.reset (0.0);
    sideAmount.prepare (fs, 0.03);
    sideAmount.reset (0.0);
    splitLowL.setFrequency (250.0, fs);
    splitLowR.setFrequency (250.0, fs);
    splitHighL.setFrequency (4000.0, fs);
    splitHighR.setFrequency (4000.0, fs);
    compLowL.setFrequency (4000.0, fs);
    compLowR.setFrequency (4000.0, fs);
    for (int b = 0; b < kBands; ++b)
    {
        gainL[(std::size_t) b].prepare (fs, 0.3);
        gainR[(std::size_t) b].prepare (fs, 0.3);
        beta[(std::size_t) b].prepare (fs, 0.05);
        gainL[(std::size_t) b].reset (1.0);
        gainR[(std::size_t) b].reset (1.0);
        beta[(std::size_t) b].reset (0.0);
    }
    aligner.prepare (fs);
    tree.prepare (fs);
    aCorr = onePoleCoefficient (1.5, fs);
    polarityHpL.setParameters (250.0, kButterworthQ, fs);
    polarityHpR.setParameters (250.0, kButterworthQ, fs);
    aSlow = onePoleCoefficient (3.0, fs);
    aBeta = onePoleCoefficient (0.5, fs);
    aAtk = onePoleCoefficient (0.030, fs);
    aRel = onePoleCoefficient (0.300, fs);
    reset();
}

void Repair::reset() noexcept
{
    estimator.reset();
    delayL.reset();
    delayR.reset();
    for (auto* s : { &splitLowL, &splitLowR, &splitHighL, &splitHighR, &compLowL, &compLowR })
        s->reset();
    aligner.reset();
    tree.reset();
    cLL = cRR = cLR = 0.0;
    hLL = hRR = hLR = 0.0;
    balanceCount = kBalanceInterval - 1;
    ceilingCount = kCeilingInterval - 1;
    ceilingGain = ceilingTarget = 1.0;
    ceilingStep = 0.0;
    polarityHpL.reset();
    polarityHpR.reset();
    belowTime = aboveTime = 0.0;
    bLL = bRR = bLR = bMM = bMS = {};
    theta.fill (0.25 * kPi);
    correctionDb = {};
    eM = eS = 0.0;
    sideGrDb = 0.0;
    recentCount = 0;
}

void Repair::setParameters (const StereoParameters& p, bool glide) noexcept
{
    third = p.engine == EngineVersion::V03;
    on = p.repairOn;
    balanceAmount = on ? clamp01 (p.balanceCorrection) : 0.0;
    const double centre = on ? clamp01 (p.centerRecovery) : 0.0, side = on ? clamp01 (p.sideReduction) : 0.0;
    glideTo (centerAmount, centre, bandFade.value() == 0.0 && ! bandFade.isSmoothing() && tree.isIdle());
    glideTo (sideAmount, side, sideGrDb == 0.0 && ceilingGain == 1.0);
    sideCeilingDb = std::clamp (p.sideCeilingDb, -30.0, 6.0);
    polarity = on ? p.polarity : PolarityMode::Off;
    aligner.setEnabled (on && p.phaseAlign, glide);
    alignOn = on && p.delayAlign && ! p.phaseAlign;

    flipFadeL.setTarget (polarity == PolarityMode::InvertLeft ? 1.0 : 0.0);
    const bool flipR = polarity == PolarityMode::InvertRight || (polarity == PolarityMode::Auto && flipped);
    flipFadeR.setTarget (flipR ? 1.0 : 0.0);
    if (! alignOn)
        lagRamp.setTarget (0.0);
    const bool wantsBands = balanceAmount > 0.0 || centre > 0.0;
    bandFade.setTarget (wantsBands && ! third ? 1.0 : 0.0);
    if (third)
    {
        constexpr double edges[] = { 250.0, 4000.0 };
        if (wantsBands)
            tree.setSplits (2, edges, glide);
        else if (! glide)
            tree.setSplits (0, nullptr, false);
        leavingBands = ! wantsBands; // process() lets them go once the corrections are back at unity
    }
    else if (! tree.isIdle())
    {
        tree.setSplits (0, nullptr, false);
    }

    active = balanceAmount > 0.0 || centre > 0.0 || side > 0.0 || sideAmount.value() > 0.0 || polarity != PolarityMode::Off || alignOn
             || flipFadeL.value() != 0.0 || flipFadeR.value() != 0.0 || flipFadeL.isSmoothing() || flipFadeR.isSmoothing()
             || lagRamp.value() != 0.0 || lagRamp.isSmoothing() || bandFade.value() != 0.0 || bandFade.isSmoothing()
             || sideGrDb > 0.0 || ceilingGain != 1.0 || aligner.isActive() || ! tree.isIdle();
    if (! active)
        flipped = false;
}

void Repair::process (double& l, double& r) noexcept
{
    // Polarity.
    if (polarity == PolarityMode::Auto)
    {
        cLL = flushTiny (l * l + aCorr * (cLL - l * l));
        cRR = flushTiny (r * r + aCorr * (cRR - r * r));
        cLR = flushTiny (l * r + aCorr * (cLR - l * r));
        const double d = std::sqrt (cLL * cRR);
        const double rho = d > 1.0e-14 ? cLR / d : 0.0;
        // A channel wired in reverse is negative at every frequency; an out-of-phase bass alone makes the
        // broadband correlation negative too, but the band above 250 Hz stays positive: no flip then
        // (the bass is a job for Fold). The upper band decides only while it carries real energy.
        const double hl = polarityHpL.process (l).hp, hr = polarityHpR.process (r).hp;
        hLL = flushTiny (hl * hl + aCorr * (hLL - hl * hl));
        hRR = flushTiny (hr * hr + aCorr * (hRR - hr * hr));
        hLR = flushTiny (hl * hr + aCorr * (hLR - hl * hr));
        const double dh = std::sqrt (hLL * hRR);
        const bool upperCounts = (hLL + hRR) > 1.0e-3 * (cLL + cRR);
        const bool upperAgrees = ! upperCounts || (dh > 1.0e-14 && hLR / dh < -0.3);
        const double dt = 1.0 / fs;
        belowTime = (rho < -0.5 && upperAgrees) ? belowTime + dt : 0.0;
        aboveTime = rho > -0.2 ? aboveTime + dt : 0.0;
        if (! flipped && belowTime > 1.0)
        {
            flipped = true;
            flipFadeR.setTarget (1.0);
        }
        else if (flipped && aboveTime > 1.0)
        {
            flipped = false;
            flipFadeR.setTarget (0.0);
        }
    }
    l *= 1.0 - 2.0 * flipFadeL.next();
    r *= 1.0 - 2.0 * flipFadeR.next();

    // Interchannel delay.
    if (alignOn || lagRamp.value() != 0.0 || lagRamp.isSmoothing())
    {
        if (alignOn && estimator.push (l, r) && estimator.strength() >= 0.25)
        {
            recentLags[(std::size_t) (recentCount % 3)] = estimator.lagSamples();
            ++recentCount;
            if (recentCount >= 3)
            {
                auto sorted = recentLags;
                std::sort (sorted.begin(), sorted.end());
                if (sorted[2] - sorted[0] <= 0.75)
                    lagRamp.setTarget (sorted[1]);
            }
        }
        delayL.push (l);
        delayR.push (r);
        appliedLag = lagRamp.next();
        if (appliedLag > 0.0)
            r = delayR.read (appliedLag, Interpolation::Hermite);
        else if (appliedLag < 0.0)
            l = delayL.read (-appliedLag, Interpolation::Hermite);
    }

    if (aligner.isActive())
        aligner.process (l, r);

    // Band-wise re-centring and centre recovery.
    if (! tree.isIdle())
    {
        const double centre = centerAmount.next();
        const bool retarget = ++balanceCount >= kBalanceInterval;
        if (retarget)
            balanceCount = 0;
        const Pair y = tree.process (Pair (l, r), [this, retarget, centre] (int b, Pair v) {
            if (b >= kBands)
                return v;
            double x = v.first(), z = v.second();
            repairBand ((std::size_t) b, x, z, retarget, centre);
            return Pair (x, z);
        });
        l = y.first();
        r = y.second();
        if (leavingBands && tree.isSettled())
        {
            bool atRest = centre == 0.0;
            for (int b = 0; b < kBands; ++b)
                atRest = atRest && gainL[(std::size_t) b].value() == 1.0 && gainR[(std::size_t) b].value() == 1.0;
            if (atRest)
                tree.setSplits (0, nullptr, true);
        }
    }
    const double fade = bandFade.next();
    if (fade > 0.0)
    {
        std::array<double, kBands> bl {}, br {};
        double rest;
        splitLowL.split (l, bl[0], rest);
        splitHighL.split (rest, bl[1], bl[2]);
        bl[0] = compLowL.allPass (bl[0]);
        splitLowR.split (r, br[0], rest);
        splitHighR.split (rest, br[1], br[2]);
        br[0] = compLowR.allPass (br[0]);

        double sumL = 0.0, sumR = 0.0;
        const double centre = centerAmount.next();
        // The re-centring targets follow 3 s statistics and are ramped over 300 ms: they are recomputed at
        // control rate (every 32 samples), not per sample (atan2, tan and pow).
        const bool retarget = ++balanceCount >= kBalanceInterval;
        if (retarget)
            balanceCount = 0;
        for (int b = 0; b < kBands; ++b)
        {
            const auto i = (std::size_t) b;
            double x = bl[i], y = br[i];
            bLL[i] = flushTiny (x * x + aSlow * (bLL[i] - x * x));
            bRR[i] = flushTiny (y * y + aSlow * (bRR[i] - y * y));
            bLR[i] = flushTiny (x * y + aSlow * (bLR[i] - x * y));
            if (! retarget)
            {
                x *= gainL[i].next();
                y *= gainR[i].next();
                double m = (x + y) * kSqrtHalf, s = (x - y) * kSqrtHalf;
                bMM[i] = flushTiny (m * m + aBeta * (bMM[i] - m * m));
                bMS[i] = flushTiny (m * s + aBeta * (bMS[i] - m * s));
                beta[i].setTarget (bMM[i] > 1.0e-14 ? std::clamp (bMS[i] / bMM[i], -1.0, 1.0) : 0.0);
                s -= centre * beta[i].next() * m;
                sumL += (m + s) * kSqrtHalf;
                sumR += (m - s) * kSqrtHalf;
                continue;
            }
            const double d = std::sqrt (bLL[i] * bRR[i]);
            // The correction follows the coherent image only: it fades in with the band's correlation
            // (0.3 .. 0.6) and returns to unity when the band is not coherent (an out-of-phase bass, a
            // decorrelated pad): a stale correction is never held.
            const double coherence = d > 1.0e-12 ? smoothstep (bLR[i] / d, 0.3, 0.6) : 0.0;
            if (balanceAmount > 0.0 && coherence > 0.0)
            {
                theta[i] = 0.5 * std::atan2 (2.0 * bLR[i], bLL[i] - bRR[i]);
                const double t = std::clamp (std::tan (std::clamp (theta[i], 0.05, 0.5 * kPi - 0.05)), 0.25, 4.0);
                const double gl = std::clamp (std::pow (t, 0.5 * balanceAmount * coherence), 0.5, 2.0);
                gainL[i].setTarget (gl);
                gainR[i].setTarget (1.0 / gl);
                correctionDb[i] = gainToDb (gl);
            }
            else
            {
                gainL[i].setTarget (1.0);
                gainR[i].setTarget (1.0);
                correctionDb[i] = 0.0;
            }
            x *= gainL[i].next();
            y *= gainR[i].next();

            double m = (x + y) * kSqrtHalf, s = (x - y) * kSqrtHalf;
            bMM[i] = flushTiny (m * m + aBeta * (bMM[i] - m * m));
            bMS[i] = flushTiny (m * s + aBeta * (bMS[i] - m * s));
            beta[i].setTarget (bMM[i] > 1.0e-14 ? std::clamp (bMS[i] / bMM[i], -1.0, 1.0) : 0.0);
            s -= centre * beta[i].next() * m;
            sumL += (m + s) * kSqrtHalf;
            sumR += (m - s) * kSqrtHalf;
        }
        l += fade * (sumL - l);
        r += fade * (sumR - r);
    }

    // Side ceiling.
    if (const double side = sideAmount.next(); side > 0.0 || sideGrDb > 0.0 || ceilingGain != 1.0)
    {
        const double m = (l + r) * kSqrtHalf;
        double s = (l - r) * kSqrtHalf;
        eM = flushTiny (m * m + (m * m > eM ? aAtk : aRel) * (eM - m * m));
        eS = flushTiny (s * s + (s * s > eS ? aAtk : aRel) * (eS - s * s));
        if (++ceilingCount >= kCeilingInterval)
        {
            // Gain computer at control rate (every 8 samples; the envelopes have 30 ms attack), the gain
            // itself interpolated per sample towards the new value.
            ceilingCount = 0;
            const double over = powerToDb (eS) - powerToDb (eM) - sideCeilingDb;
            constexpr double knee = 3.0;
            double excess = 0.0;
            if (over > knee * 0.5)
                excess = over;
            else if (over > -knee * 0.5)
                excess = (over + knee * 0.5) * (over + knee * 0.5) / (2.0 * knee);
            const double ratio = 1.0 + 3.0 * side;
            sideGrDb = side > 0.0 ? excess * (1.0 - 1.0 / ratio) : 0.0;
            ceilingTarget = dbToGain (-sideGrDb);
            ceilingStep = (ceilingTarget - ceilingGain) / kCeilingInterval;
        }
        ceilingGain += ceilingStep;
        if (ceilingTarget == 1.0 && std::abs (ceilingGain - 1.0) < 1.0e-9)
        {
            ceilingGain = 1.0; // back to unity: the stage stops here
            ceilingStep = 0.0;
        }
        s *= ceilingGain;
        l = (m + s) * kSqrtHalf;
        r = (m - s) * kSqrtHalf;
    }
}

/** One band of engine 0.3: the statistics and corrections of the loop above. */
void Repair::repairBand (std::size_t i, double& x, double& y, bool retarget, double centre) noexcept
{
    bLL[i] = flushTiny (x * x + aSlow * (bLL[i] - x * x));
    bRR[i] = flushTiny (y * y + aSlow * (bRR[i] - y * y));
    bLR[i] = flushTiny (x * y + aSlow * (bLR[i] - x * y));
    if (retarget)
    {
        const double d = std::sqrt (bLL[i] * bRR[i]);
        const double coherence = d > 1.0e-12 ? smoothstep (bLR[i] / d, 0.3, 0.6) : 0.0;
        double gl = 1.0;
        if (balanceAmount > 0.0 && coherence > 0.0)
        {
            theta[i] = 0.5 * std::atan2 (2.0 * bLR[i], bLL[i] - bRR[i]);
            const double t = std::clamp (std::tan (std::clamp (theta[i], 0.05, 0.5 * kPi - 0.05)), 0.25, 4.0);
            gl = std::clamp (std::pow (t, 0.5 * balanceAmount * coherence), 0.5, 2.0);
        }
        gainL[i].setTarget (gl);
        gainR[i].setTarget (1.0 / gl);
        correctionDb[i] = gl == 1.0 ? 0.0 : gainToDb (gl);
    }
    x *= gainL[i].next();
    y *= gainR[i].next();
    const double m = (x + y) * kSqrtHalf;
    double s = (x - y) * kSqrtHalf;
    bMM[i] = flushTiny (m * m + aBeta * (bMM[i] - m * m));
    bMS[i] = flushTiny (m * s + aBeta * (bMS[i] - m * s));
    beta[i].setTarget (bMM[i] > 1.0e-14 ? std::clamp (bMS[i] / bMM[i], -1.0, 1.0) : 0.0);
    s -= centre * beta[i].next() * m;
    x = (m + s) * kSqrtHalf;
    y = (m - s) * kSqrtHalf;
}

} // namespace zygote::stereo
