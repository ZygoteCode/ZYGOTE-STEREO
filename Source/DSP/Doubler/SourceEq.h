#pragma once

#include "DSP/Core/Filters.h"
#include "DSP/Core/MathUtils.h"

namespace zygote::stereo
{
/** High-pass and tilt of the signal the doubles are made from (Tone: low shelf at 900 Hz, high shelf at 2.5 kHz),
    shared by the doublers. While the doubles sound, a change glides (the full range takes 25 to 35 ms), the
    coefficients redesigned every 8 samples in small steps: a jump of the coefficients would be printed into
    the delay line as a click. With the controls at rest the output is the plain filters', sample for sample. */
class SourceEq
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        hz = targetHz = -1.0;
        tone = targetTone = 1.0e9;
        reset();
    }

    void reset() noexcept
    {
        hpf.reset();
        low.reset();
        high.reset();
        count = 0;
    }

    /** glide: the doubles are sounding, move there gradually. */
    void set (double hpfHz, double toneAmount, bool glide) noexcept
    {
        targetHz = std::clamp (hpfHz, 20.0, 1000.0);
        targetTone = std::clamp (toneAmount, -1.0, 1.0);
        if (! glide || hz < 0.0)
        {
            setHz (targetHz);
            setTone (targetTone);
        }
        moving = hz != targetHz || tone != targetTone;
    }

    double process (double x) noexcept
    {
        if (moving && ++count >= 8)
        {
            count = 0;
            constexpr double ratio = 1.025, step = 0.01;
            setHz (targetHz > hz ? std::min (targetHz, hz * ratio) : std::max (targetHz, hz / ratio));
            setTone (targetTone > tone ? std::min (targetTone, tone + step) : std::max (targetTone, tone - step));
            moving = hz != targetHz || tone != targetTone;
        }
        x = hpf.process (x).hp;
        return tone != 0.0 ? high.process (low.process (x)) : x;
    }

private:
    void setHz (double v) noexcept
    {
        if (v == hz)
            return;
        hz = v;
        hpf.setParameters (hz, kButterworthQ, fs);
    }

    void setTone (double v) noexcept
    {
        if (v == tone)
            return;
        tone = v;
        low.setLowShelf (900.0, -3.0 * tone, fs, 0.6);
        high.setHighShelf (2500.0, 6.0 * tone, fs, 0.6);
        if (tone == 0.0)
        {
            low.reset(); // out of the path: zero is the state a flat shelf would have
            high.reset();
        }
    }

    double fs = 48000.0, hz = -1.0, targetHz = -1.0, tone = 1.0e9, targetTone = 1.0e9;
    bool moving = false;
    int count = 0;
    Svf hpf;
    Biquad low, high;
};

} // namespace zygote::stereo
