#pragma once

#include "DSP/Core/Filters.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Core/Modulation.h"

namespace zygote::stereo
{
/** Spatial Integrity Engine / Mono Integrity Guardian (SIE / MIG), docs/architecture/ZSIA.md
    section 5. Works on the final mid/side signal (orthonormal M/S) after every module:

    1. Bass mono: below f the side is removed (amount a): S' = S_high + (1 - a) S_low, with the
       mid passed through the matching all-pass (M' = M_low + M_high), so mid and side keep one
       phase and the crossover sums flat. Off (f = 0): exact identity.
       Fold (BassMonoMode::Fold) keeps the energy of the low band instead of discarding its side:
       the centre takes the low mid, or the low side when the bass is mostly out of phase (side
       more than 3 dB above mid for 0.4 s; back to the mid when the mid is the stronger again for
       0.4 s; 100 ms crossfade), times g = sqrt((E[M_low^2] + E[S_low^2]) / E[selected^2]) (300 ms
       powers, g <= +5 dB, 200 ms smoothing): M'_low = M_low + a (g sel - M_low). An out-of-phase
       bass, which Cut would delete, comes back in the centre; a hard-panned bass keeps its level.
    2. Correlation floor: for M and S uncorrelated, rho = (E[M^2] - E[S^2]) / (E[M^2] + E[S^2]),
       so rho >= rho_f is equivalent to E[S^2] / E[M^2] <= r = (1 - rho_f) / (1 + rho_f). The side
       gain needed, g* = min(1, sqrt(r E[M^2] / E[S^2])) (powers over 50 ms), is applied as far as
       the Integrity amount says, g = 1 - i (1 - g*), and smoothed (20 ms down, 250 ms up) so it
       does not pump. Only the side is touched: the mono fold-down is never changed by this stage.
    Both stages report what they do (side reduction, bass-mono state) for the integrity report. */
class IntegrityGuard
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        aPower = onePoleCoefficient (0.050, fs);
        aDown = onePoleCoefficient (0.020, fs);
        aUp = onePoleCoefficient (0.250, fs);
        fade.prepare (fs, 0.02);
        selectFade.prepare (fs, 0.10);
        lowAmount.prepare (fs, 0.02);
        lowAmount.reset (1.0);
        aFold = onePoleCoefficient (0.300, fs);
        aMakeup = onePoleCoefficient (0.200, fs);
        reset();
    }

    void reset() noexcept
    {
        splitM.reset();
        splitS.reset();
        eM = eS = 0.0;
        gain = 1.0;
        fade.reset (bassMonoOn ? 1.0 : 0.0);
        eLowM = eLowS = 0.0;
        useSide = false;
        switchTimer = 0.0;
        selectFade.reset (0.0);
        makeup = 1.0;
    }

    void setParameters (double integrityAmount, double correlationFloor, double monoBelowHz, double monoAmount,
                        bool foldMode = false) noexcept
    {
        fold = foldMode;
        amount = clamp01 (integrityAmount);
        const double rf = std::clamp (correlationFloor, -0.999, 0.95);
        ratioMax = (1.0 - rf) / (1.0 + rf);
        bassMonoOn = monoBelowHz >= 20.0;
        if (bassMonoOn && monoBelowHz != crossoverHz)
        {
            crossoverHz = monoBelowHz;
            splitM.setFrequency (crossoverHz, fs);
            splitS.setFrequency (crossoverHz, fs);
        }
        glideTo (lowAmount, clamp01 (monoAmount), fade.value() == 0.0 && ! fade.isSmoothing());
        fade.setTarget (bassMonoOn ? 1.0 : 0.0);
    }

    void process (double& m, double& s) noexcept
    {
        // 1. Bass mono, crossfaded in and out over 20 ms (the all-pass changes the phase).
        const double f = fade.next();
        if (f > 0.0 || fade.isSmoothing())
        {
            double ml, mh, sl, sh;
            const double a = lowAmount.next();
            splitM.split (m, ml, mh);
            splitS.split (s, sl, sh);
            double lowM = ml;
            if (fold)
            {
                eLowM = flushTiny (ml * ml + aFold * (eLowM - ml * ml));
                eLowS = flushTiny (sl * sl + aFold * (eLowS - sl * sl));
                const bool wantSide = useSide ? ! (eLowM > eLowS) : (eLowS > 2.0 * eLowM && eLowS > 1.0e-12);
                switchTimer = (wantSide != useSide) ? switchTimer + 1.0 / fs : 0.0;
                if (switchTimer >= 0.4)
                {
                    useSide = wantSide;
                    switchTimer = 0.0;
                    selectFade.setTarget (useSide ? 1.0 : 0.0);
                }
                const double t = selectFade.next();
                const double selected = (1.0 - t) * eLowM + t * eLowS;
                const double target = selected > 1.0e-14 ? std::clamp (std::sqrt ((eLowM + eLowS) / selected), 1.0, kMaxMakeup) : 1.0;
                makeup = target + aMakeup * (makeup - target);
                lowM = ml + a * (makeup * ((1.0 - t) * ml + t * sl) - ml);
            }
            const double m2 = lowM + mh, s2 = sh + (1.0 - a) * sl;
            m += f * (m2 - m);
            s += f * (s2 - s);
        }

        // 2. Correlation floor.
        if (amount > 0.0)
        {
            eM = flushTiny (m * m + aPower * (eM - m * m));
            eS = flushTiny (s * s + aPower * (eS - s * s));
            double target = 1.0;
            if (eS > 1.0e-14 && eS > ratioMax * eM)
                target = std::sqrt (ratioMax * eM / eS);
            target = 1.0 - amount * (1.0 - target);
            const double a = target < gain ? aDown : aUp;
            gain = target + a * (gain - target);
            s *= gain;
        }
        else if (gain < 1.0)
        {
            // Switched off: back to unity over 20 ms, not in one step.
            gain = 1.0 + aDown * (gain - 1.0);
            if (gain > 1.0 - 1.0e-6)
                gain = 1.0;
            s *= gain;
        }
    }

    /** Present side gain of the correlation floor (1 = no reduction). */
    [[nodiscard]] double sideGain() const noexcept { return gain; }
    [[nodiscard]] bool bassMonoActive() const noexcept { return bassMonoOn; }
    /** True while the stage changes the signal or is still fading out (bass mono switched off, side gain
        returning to unity): the engine keeps calling process() until it is a true identity. */
    [[nodiscard]] bool needsProcessing() const noexcept
    {
        return amount > 0.0 || bassMonoOn || fade.isSmoothing() || fade.value() > 0.0 || gain < 1.0;
    }
    /** Fold mode: true while the folded bass is taken from the side (out-of-phase bass). */
    [[nodiscard]] bool foldUsesSide() const noexcept { return fold && useSide; }
    /** Fold mode: present energy make-up of the folded bass (1 = none). */
    [[nodiscard]] double foldMakeup() const noexcept { return fold ? makeup : 1.0; }

private:
    double fs = 48000.0, aPower = 0.0, aDown = 0.0, aUp = 0.0;
    double amount = 0.0, ratioMax = 1.0, crossoverHz = -1.0;
    bool bassMonoOn = false, fold = false;
    LinkwitzRiley4 splitM, splitS;
    // Fold
    static constexpr double kMaxMakeup = 1.7782794100389228; // +5 dB
    double aFold = 0.0, aMakeup = 0.0, eLowM = 0.0, eLowS = 0.0, switchTimer = 0.0, makeup = 1.0;
    bool useSide = false;
    LinearSmoother selectFade;
    LinearSmoother fade, lowAmount;
    double eM = 0.0, eS = 0.0, gain = 1.0;
};

} // namespace zygote::stereo
