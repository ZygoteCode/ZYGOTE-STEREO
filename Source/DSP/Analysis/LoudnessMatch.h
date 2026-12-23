#pragma once

#include "DSP/Analysis/Loudness.h"
#include "DSP/Core/Pair.h"

namespace zygote::stereo
{
/** Gain that brings one signal to the loudness of another (docs/dsp/engine.md): both K-weighted as in BS.1770, left and right
    powers added, averaged over 3 s in steps of 100 ms (over what has been heard so far during the first 3 s); steps in
    which either is under -60 LUFS do not count, so a pause leaves the gain where it was. Limited to +-12 dB. Low
    bass, which weighs on a level meter more than on the ear, moves it little. The gain never jumps: it glides, fast (50 ms)
    during the first half second of a measure, then slowly (0.25 s). */
class LoudnessMatch
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        designKWeighting (fs, shelf, highPass);
        step = std::max (1, (int) std::lround (0.1 * fs));
        aGlide = onePoleCoefficient (0.25, fs);
        aFirst = onePoleCoefficient (0.05, fs);
        reset();
    }

    void reset() noexcept
    {
        state = {};
        sum = {};
        count = heard = 0;
        meanReference = meanSignal = 0.0;
        target = value = 1.0;
    }

    /** A new measure, from the gain that is being applied now. */
    void begin (double present) noexcept
    {
        reset();
        target = value = present;
    }

    /** reference and signal: one stereo sample of each. */
    void push (Pair reference, Pair signal) noexcept
    {
        const Pair r = weigh (reference, 0), s = weigh (signal, 1);
        sum[0] += r * r;
        sum[1] += s * s;
        if (++count < step)
            return;
        count = 0;
        const double zr = (sum[0].first() + sum[0].second()) / step, zs = (sum[1].first() + sum[1].second()) / step;
        sum = {};
        for (auto& f : state)
            for (auto& z : f)
                flushTiny (z);
        constexpr double quiet = 1.17e-6; // -60 LUFS
        if (zr < quiet || zs < quiet)
            return;
        heard = std::min (heard + 1, 30);
        meanReference += (zr - meanReference) / heard;
        meanSignal += (zs - meanSignal) / heard;
        target = std::clamp (std::sqrt (meanReference / meanSignal), 0.25118864315, 3.98107170553);
    }

    /** Gain for the signal, gliding (one call per sample). */
    double next() noexcept
    {
        value = target + (heard <= 5 ? aFirst : aGlide) * (value - target);
        return value;
    }

private:
    Pair weigh (Pair x, int which) noexcept
    {
        auto& z = state[(std::size_t) which];
        const Pair a = shelf.b0 * x + z[0];
        z[0] = shelf.b1 * x - shelf.a1 * a + z[1];
        z[1] = shelf.b2 * x - shelf.a2 * a;
        const Pair b = a + z[2];
        z[2] = highPass.b1 * a - highPass.a1 * b + z[3];
        z[3] = highPass.b2 * a - highPass.a2 * b;
        return b;
    }

    double fs = 48000.0, aGlide = 0.0, aFirst = 0.0;
    DirectBiquad shelf, highPass;
    std::array<std::array<Pair, 4>, 2> state {};
    std::array<Pair, 2> sum {};
    int step = 4800, count = 0, heard = 0;
    double meanReference = 0.0, meanSignal = 0.0, target = 1.0, value = 1.0;
};

} // namespace zygote::stereo
