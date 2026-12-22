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
    aCorr = onePoleCoefficient (1.5, fs);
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
    cLL = cRR = cLR = 0.0;
    belowTime = aboveTime = 0.0;
    bLL = bRR = bLR = bMM = bMS = {};
    theta.fill (0.25 * kPi);
    correctionDb = {};
    eM = eS = 0.0;
    sideGrDb = 0.0;
    recentCount = 0;
}

void Repair::setParameters (const StereoParameters& p) noexcept
{
    on = p.repairOn;
    balanceAmount = on ? clamp01 (p.balanceCorrection) : 0.0;
    centerAmount = on ? clamp01 (p.centerRecovery) : 0.0;
    sideAmount = on ? clamp01 (p.sideReduction) : 0.0;
    sideCeilingDb = std::clamp (p.sideCeilingDb, -30.0, 6.0);
    polarity = on ? p.polarity : PolarityMode::Off;
    alignOn = on && p.delayAlign;

    flipFadeL.setTarget (polarity == PolarityMode::InvertLeft ? 1.0 : 0.0);
    const bool flipR = polarity == PolarityMode::InvertRight || (polarity == PolarityMode::Auto && flipped);
    flipFadeR.setTarget (flipR ? 1.0 : 0.0);
    if (! alignOn)
        lagRamp.setTarget (0.0);
    bandFade.setTarget ((balanceAmount > 0.0 || centerAmount > 0.0) ? 1.0 : 0.0);

    active = balanceAmount > 0.0 || centerAmount > 0.0 || sideAmount > 0.0 || polarity != PolarityMode::Off || alignOn
             || flipFadeL.value() != 0.0 || flipFadeR.value() != 0.0 || flipFadeL.isSmoothing() || flipFadeR.isSmoothing()
             || lagRamp.value() != 0.0 || lagRamp.isSmoothing() || bandFade.value() != 0.0 || bandFade.isSmoothing()
             || sideGrDb > 0.0;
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
        const double dt = 1.0 / fs;
        belowTime = rho < -0.5 ? belowTime + dt : 0.0;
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

    // Band-wise re-centring and centre recovery.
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
        for (int b = 0; b < kBands; ++b)
        {
            const auto i = (std::size_t) b;
            double x = bl[i], y = br[i];
            bLL[i] = flushTiny (x * x + aSlow * (bLL[i] - x * x));
            bRR[i] = flushTiny (y * y + aSlow * (bRR[i] - y * y));
            bLR[i] = flushTiny (x * y + aSlow * (bLR[i] - x * y));
            const double d = std::sqrt (bLL[i] * bRR[i]);
            if (balanceAmount > 0.0 && d > 1.0e-12 && bLR[i] / d > 0.3)
            {
                theta[i] = 0.5 * std::atan2 (2.0 * bLR[i], bLL[i] - bRR[i]);
                const double t = std::clamp (std::tan (std::clamp (theta[i], 0.05, 0.5 * kPi - 0.05)), 0.25, 4.0);
                const double gl = std::clamp (std::pow (t, 0.5 * balanceAmount), 0.5, 2.0);
                gainL[i].setTarget (gl);
                gainR[i].setTarget (1.0 / gl);
                correctionDb[i] = gainToDb (gl);
            }
            else if (balanceAmount <= 0.0)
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
            s -= centerAmount * beta[i].next() * m;
            sumL += (m + s) * kSqrtHalf;
            sumR += (m - s) * kSqrtHalf;
        }
        l += fade * (sumL - l);
        r += fade * (sumR - r);
    }

    // Side ceiling.
    if (sideAmount > 0.0 || sideGrDb > 0.0)
    {
        const double m = (l + r) * kSqrtHalf;
        double s = (l - r) * kSqrtHalf;
        eM = flushTiny (m * m + (m * m > eM ? aAtk : aRel) * (eM - m * m));
        eS = flushTiny (s * s + (s * s > eS ? aAtk : aRel) * (eS - s * s));
        const double over = powerToDb (eS) - powerToDb (eM) - sideCeilingDb;
        constexpr double knee = 3.0;
        double excess = 0.0;
        if (over > knee * 0.5)
            excess = over;
        else if (over > -knee * 0.5)
            excess = (over + knee * 0.5) * (over + knee * 0.5) / (2.0 * knee);
        const double ratio = 1.0 + 3.0 * sideAmount;
        sideGrDb = sideAmount > 0.0 ? excess * (1.0 - 1.0 / ratio) : 0.0;
        s *= dbToGain (-sideGrDb);
        l = (m + s) * kSqrtHalf;
        r = (m - s) * kSqrtHalf;
    }
}

} // namespace zygote::stereo
