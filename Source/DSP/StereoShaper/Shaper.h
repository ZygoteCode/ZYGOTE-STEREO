#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Engine/Parameters.h"

#include <array>

namespace zygote::stereo
{
/** ZYGOTE SPATIAL SHAPER (docs/dsp/SHAPER.md). Conventional stereo-field shaping, in M/S:
      centre focus  f > 0: mid +4.5 f dB and side -4.5 f dB in a broad bell at 2.5 kHz (Q 0.7), the
                    presence region where a lead sits; f < 0 the reverse (a softer, more open centre).
      side tilt     first-order-like tilt of the side around 1 kHz (low shelf -t/2, high shelf +t/2):
                    a brighter, airier side, or a darker one, without touching the centre.
      depth         an early pattern in the side only: four taps 7-23 ms of the high-passed mid with
                    alternating signs, low-passed at 6 kHz, at -11 dB d (an impression of depth; no
                    claim of a three-dimensional scene). Side only, so the mono fold-down is unchanged.
      position      moves the centre: the mid is panned (equal power, unity at centre) while the side
                    stays, so the width around the new centre is kept.
    Neutral controls: the stage is skipped (exact identity). */
class Shaper
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        early.prepare ((int) std::ceil (0.030 * fs) + 16);
        depthHp.setParameters (200.0, kButterworthQ, fs);
        depthLp.setParameters (6000.0, kButterworthQ, fs);
        for (auto* s : { &focus, &tilt, &depth, &position })
            s->prepare (fs, 0.03);
        focus.reset (0.0);
        tilt.reset (0.0);
        depth.reset (0.0);
        position.reset (0.0);
        appliedFocus = appliedTilt = 1.0e9;
        reset();
    }

    void reset() noexcept
    {
        midBell.reset();
        sideBell.reset();
        lowShelf.reset();
        highShelf.reset();
        early.reset();
        depthHp.reset();
        depthLp.reset();
    }

    void setParameters (const StereoParameters& p) noexcept
    {
        const bool on = p.shaperOn;
        focus.setTarget (on ? std::clamp (p.centerFocus, -1.0, 1.0) : 0.0);
        tilt.setTarget (on ? std::clamp (p.sideTiltDb, -12.0, 12.0) : 0.0);
        depth.setTarget (on ? clamp01 (p.depth) : 0.0);
        position.setTarget (on ? std::clamp (p.position, -1.0, 1.0) : 0.0);
        active = focus.value() != 0.0 || tilt.value() != 0.0 || depth.value() != 0.0 || position.value() != 0.0
                 || focus.isSmoothing() || tilt.isSmoothing() || depth.isSmoothing() || position.isSmoothing();
    }

    [[nodiscard]] bool isActive() const noexcept { return active; }

    void process (double& l, double& r) noexcept
    {
        double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf;

        const double f = focus.next(), t = tilt.next(), d = depth.next(), p = position.next();
        // Coefficients follow the ramps at a reduced rate (every 32 samples): cheap and smooth.
        if (++coefCounter >= 32 || f != appliedFocus || t != appliedTilt)
        {
            if (coefCounter >= 32 || std::abs (f - appliedFocus) > 0.01 || std::abs (t - appliedTilt) > 0.05)
            {
                coefCounter = 0;
                appliedFocus = f;
                appliedTilt = t;
                midBell.setPeak (2500.0, 4.5 * f, 0.7, fs);
                sideBell.setPeak (2500.0, -4.5 * f, 0.7, fs);
                lowShelf.setLowShelf (1000.0, -0.5 * t, fs, 0.5);
                highShelf.setHighShelf (1000.0, 0.5 * t, fs, 0.5);
            }
        }
        if (f != 0.0)
        {
            m = midBell.process (m);
            s = sideBell.process (s);
        }
        if (t != 0.0)
            s = highShelf.process (lowShelf.process (s));

        early.push (depthHp.process (m).hp);
        if (d > 0.0)
        {
            const double taps = early.read (0.0071 * fs, Interpolation::Linear) - early.read (0.0113 * fs, Interpolation::Linear)
                                + early.read (0.0167 * fs, Interpolation::Linear) - early.read (0.0229 * fs, Interpolation::Linear);
            s += d * 0.28 * depthLp.process (0.5 * taps).lp;
        }

        double gl = 1.0, gr = 1.0;
        if (p != 0.0)
        {
            equalPowerPan (p, gl, gr);
            gl *= kSqrt2;
            gr *= kSqrt2;
        }
        l = (m * gl + s) * kSqrtHalf;
        r = (m * gr - s) * kSqrtHalf;
    }

private:
    double fs = 48000.0;
    bool active = false;
    LinearSmoother focus, tilt, depth, position;
    Biquad midBell, sideBell, lowShelf, highShelf;
    DelayLine early;
    Svf depthHp, depthLp;
    double appliedFocus = 1.0e9, appliedTilt = 1.0e9;
    int coefCounter = 0;
};

} // namespace zygote::stereo
