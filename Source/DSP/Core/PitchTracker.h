#pragma once

#include "DSP/Core/Filters.h"
#include "DSP/Core/MathUtils.h"

#include <array>

namespace zygote::stereo
{
/** Causal fundamental-frequency tracker for one voice (docs/dsp/voice_doubler.md, "Pitch").

    The signal is band-limited (70 Hz - 2.2 kHz) and decimated to about 12 kHz. A bank of leaky products
    r_k = a r_k + x[n] x[n - k] keeps the autocorrelation for every lag up to date with one multiply-add
    per lag and decimated sample (no block transform, no burst of work); with the leaky energy e[n],
      nsdf(k) = 2 r_k / (e[n] + e[n - k])       (McLeod and Wyvill 2005, exponential window, 12 ms)
    is exactly 1 at the period of a periodic signal whatever its level. Every 2.5 ms the first peak within
    90 % of the highest one gives the period (parabolic interpolation), its height the clarity.
    The estimate describes the signal about 12 ms plus half a period ago (latencySeconds()): the doubles
    read the past anyway, so they always find the pitch of what they are playing. */
class PitchTracker
{
public:
    struct Frame
    {
        double hz = 0.0;       // last voiced frequency (held while unvoiced)
        double cents = 0.0;    // 1200 log2(hz / 55)
        double clarity = 0.0;  // 0..1
        bool voiced = false;
    };

    static constexpr double kHopSeconds = 0.0025, kWindowSeconds = 0.012;
    static constexpr double kMinHz = 65.0, kMaxHz = 1000.0;

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        decimation = std::max (1, (int) std::lround (fs / 12000.0));
        rate = fs / decimation;
        highPass.setParameters (70.0, kButterworthQ, fs);
        lowPass1.setParameters (2200.0, 0.5412, fs);
        lowPass2.setParameters (2200.0, 1.3066, fs);
        leak = (float) std::exp (-1.0 / (kWindowSeconds * rate));
        minLag = std::max (3, (int) (rate / kMaxHz));
        maxLag = std::min (kLags - 2, (int) std::ceil (rate / kMinHz) + 1);
        hop = std::max (1, (int) std::lround (kHopSeconds * rate));
        reset();
    }

    void reset() noexcept
    {
        highPass.reset();
        lowPass1.reset();
        lowPass2.reset();
        r.fill (0.0f);
        history.fill (0.0f);
        energy.fill (0.0f);
        position = 0;
        phase = count = 0;
        peak = 0.0;
        out = {};
        recent.fill (0.0);
        recentCount = 0;
    }

    /** One sample; true when a new frame is ready (every hopSamples()). */
    bool push (double x) noexcept
    {
        const double y = lowPass2.process (lowPass1.process (highPass.process (x).hp).lp).lp;
        if (++phase < decimation)
            return false;
        phase = 0;

        // Newest sample first in memory, written twice: h[position + k] is the sample k steps ago.
        position = position == 0 ? kLags - 1 : position - 1;
        const auto s = (float) y;
        history[(std::size_t) position] = history[(std::size_t) (position + kLags)] = s;
        const float* h = history.data() + position;
        const float a = leak;
        float* acc = r.data();
        const int n = maxLag + 1;
        for (int k = 0; k < n; ++k)
            acc[k] = a * acc[k] + s * h[k];
        if (r[0] < 1.0e-20f)
            r.fill (0.0f); // silence: no denormals in the bank
        energy[(std::size_t) position] = energy[(std::size_t) (position + kLags)] = r[0];
        if (++count < hop)
            return false;
        count = 0;
        analyse();
        return true;
    }

    [[nodiscard]] const Frame& frame() const noexcept { return out; }
    [[nodiscard]] int hopSamples() const noexcept { return hop * decimation; }
    /** Age of the signal the estimate describes, for the present period. */
    [[nodiscard]] double latencySeconds() const noexcept { return kWindowSeconds + 0.5 / std::max (out.hz, 100.0); }

private:
    static constexpr int kLags = 208;

    void analyse() noexcept
    {
        const float* e = energy.data() + position;
        const float e0 = e[0];
        peak = std::max ((double) e0, peak * 0.9995); // about 5 s of memory at 400 frames per second
        const bool loud = e0 > 1.0e-9f && (double) e0 > 1.0e-4 * peak;
        double best = 0.0;
        int lag = 0;
        if (loud)
        {
            for (int k = 1; k <= maxLag; ++k)
                nsdf[(std::size_t) k] = 2.0f * r[(std::size_t) k] / (e0 + e[k] + 1.0e-20f);
            // Key maxima: the highest point of every positive stretch after the first zero crossing.
            int k = 1;
            while (k < maxLag && nsdf[(std::size_t) k] > 0.0f)
                ++k;
            int peaks = 0;
            while (k < maxLag && peaks < kPeaks)
            {
                while (k < maxLag && ! (nsdf[(std::size_t) k] > 0.0f)) // also past a NaN: this loop must always end
                    ++k;
                int top = k;
                while (k < maxLag && nsdf[(std::size_t) k] > 0.0f)
                {
                    if (nsdf[(std::size_t) k] > nsdf[(std::size_t) top])
                        top = k;
                    ++k;
                }
                if (top >= minLag && top < maxLag)
                {
                    keys[(std::size_t) peaks++] = top;
                    best = std::max (best, (double) nsdf[(std::size_t) top]);
                }
            }
            for (int i = 0; i < peaks && lag == 0; ++i)
                if ((double) nsdf[(std::size_t) keys[(std::size_t) i]] >= 0.9 * best)
                    lag = keys[(std::size_t) i];
            // Continuity: when the choice is an octave away from the last period and a peak near the last
            // period is almost as good, stay there.
            if (lag > 0 && out.voiced)
            {
                const double last = rate / out.hz;
                const double ratio = lag / last;
                if (std::abs (ratio - 2.0) < 0.12 || std::abs (ratio - 0.5) < 0.04)
                    for (int i = 0; i < peaks; ++i)
                        if (std::abs (keys[(std::size_t) i] - last) < 0.06 * last && (double) nsdf[(std::size_t) keys[(std::size_t) i]] > 0.8 * best)
                            lag = keys[(std::size_t) i];
            }
        }
        out.clarity = lag > 0 ? (double) nsdf[(std::size_t) lag] : 0.0;
        out.voiced = lag > 0 && out.clarity > (out.voiced ? 0.70 : 0.82);
        if (! out.voiced)
        {
            recentCount = 0;
            return;
        }
        const double p = nsdf[(std::size_t) (lag - 1)], q = nsdf[(std::size_t) lag], s = nsdf[(std::size_t) (lag + 1)];
        const double curvature = p - 2.0 * q + s;
        const double period = lag + (std::abs (curvature) > 1.0e-9 ? std::clamp (0.5 * (p - s) / curvature, -0.5, 0.5) : 0.0);
        // Median of three frames: single wrong frames never reach the voices.
        const double c = 1200.0 * std::log2 (rate / period / 55.0);
        recent[(std::size_t) (recentCount % 3)] = c;
        ++recentCount;
        double m = c;
        if (recentCount >= 3)
            m = std::max (std::min (recent[0], recent[1]), std::min (std::max (recent[0], recent[1]), recent[2]));
        out.cents = m;
        out.hz = 55.0 * std::exp2 (m / 1200.0);
    }

    static constexpr int kPeaks = 24;
    double fs = 48000.0, rate = 12000.0, peak = 0.0;
    int decimation = 4, hop = 30, minLag = 12, maxLag = 186, position = 0, phase = 0, count = 0, recentCount = 0;
    float leak = 0.0f;
    Svf highPass, lowPass1, lowPass2;
    std::array<float, kLags> r {}, nsdf {};
    std::array<float, 2 * kLags> history {}, energy {};
    std::array<int, kPeaks> keys {};
    std::array<double, 3> recent {};
    Frame out {};
};

} // namespace zygote::stereo
