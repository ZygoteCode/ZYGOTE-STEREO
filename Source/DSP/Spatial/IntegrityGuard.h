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
        reset();
    }

    void reset() noexcept
    {
        splitM.reset();
        splitS.reset();
        eM = eS = 0.0;
        gain = 1.0;
        fade.reset (bassMonoOn ? 1.0 : 0.0);
    }

    void setParameters (double integrityAmount, double correlationFloor, double monoBelowHz, double monoAmount) noexcept
    {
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
        monoAmount_ = clamp01 (monoAmount);
        fade.setTarget (bassMonoOn ? 1.0 : 0.0);
    }

    void process (double& m, double& s) noexcept
    {
        // 1. Bass mono, crossfaded in and out over 20 ms (the all-pass changes the phase).
        const double f = fade.next();
        if (f > 0.0 || fade.isSmoothing())
        {
            double ml, mh, sl, sh;
            splitM.split (m, ml, mh);
            splitS.split (s, sl, sh);
            const double m2 = ml + mh, s2 = sh + (1.0 - monoAmount_) * sl;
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
        else
        {
            gain = 1.0;
        }
    }

    /** Present side gain of the correlation floor (1 = no reduction). */
    [[nodiscard]] double sideGain() const noexcept { return gain; }
    [[nodiscard]] bool bassMonoActive() const noexcept { return bassMonoOn; }

private:
    double fs = 48000.0, aPower = 0.0, aDown = 0.0, aUp = 0.0;
    double amount = 0.0, ratioMax = 1.0, crossoverHz = -1.0, monoAmount_ = 1.0;
    bool bassMonoOn = false;
    LinkwitzRiley4 splitM, splitS;
    LinearSmoother fade;
    double eM = 0.0, eS = 0.0, gain = 1.0;
};

} // namespace zygote::stereo
