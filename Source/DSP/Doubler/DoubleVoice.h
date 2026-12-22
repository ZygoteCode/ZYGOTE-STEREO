#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/MathUtils.h"

namespace zygote::stereo
{
/** One secondary voice read from a shared delay line (docs/dsp/DOUBLER.md, "Voice tap").

    Delay d(n) = base + mod(n) + ramp(n). A static detune of ratio rho is a delay that changes by
    (1 - rho) per sample (Doppler); the ramp is kept inside +-W/2 by splices: when it must leave the
    window, or earlier when the input is quiet and the ramp has used a quarter of the window, a
    second tap starts at the mirrored position -ramp and the two are crossfaded (equal power, 25 ms).
    A splice placed in a pause is inaudible; one forced inside a note is a 25 ms crossfade, every
    W / |1 - rho| seconds (about 7 s for 10 cents and W = 40 ms). Without detune (rho = 1) the voice
    is a pure modulated delay and never splices. mod(n) carries vibrato and drift: its slope is the
    pitch deviation (cents ~ 1731 d mod / dt). */
class DoubleVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        crossfadeSamples = std::max (1.0, 0.025 * fs);
        reset();
    }

    void reset() noexcept
    {
        ramp = ramp2 = 0.0;
        fading = false;
        xfade = 0.0;
        splices = 0;
    }

    /** windowSamples: splice window W; quiet: the input is in a pause (preferred splice point). */
    double process (const DelayLine& line, double baseSamples, double modSamples, double ratio, double windowSamples,
                    bool quiet, Interpolation interp) noexcept
    {
        const double step = 1.0 - ratio;
        const double half = 0.5 * windowSamples;
        ramp += step;
        if (fading)
            ramp2 += step;
        else if (step != 0.0 && (std::abs (ramp) > half || (quiet && std::abs (ramp) > 0.25 * windowSamples)))
        {
            fading = true;
            ramp2 = -std::clamp (ramp, -half, half);
            xfade = 0.0;
            ++splices;
        }
        else if (step == 0.0 && ramp != 0.0 && quiet)
        {
            // Detune switched off: return to the base delay during a pause.
            fading = true;
            ramp2 = 0.0;
            xfade = 0.0;
        }

        const double centre = baseSamples + modSamples;
        double out = line.read (std::max (1.0, centre + ramp), interp);
        if (fading)
        {
            const double other = line.read (std::max (1.0, centre + ramp2), interp);
            xfade = std::min (1.0, xfade + 1.0 / crossfadeSamples);
            const double a = 0.5 * kPi * xfade;
            out = std::cos (a) * out + std::sin (a) * other;
            if (xfade >= 1.0)
            {
                ramp = ramp2;
                fading = false;
            }
        }
        return out;
    }

    [[nodiscard]] int spliceCount() const noexcept { return splices; }

private:
    double fs = 48000.0, crossfadeSamples = 1200.0;
    double ramp = 0.0, ramp2 = 0.0, xfade = 0.0;
    bool fading = false;
    int splices = 0;
};

} // namespace zygote::stereo
