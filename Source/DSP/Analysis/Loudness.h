#pragma once

#include "DSP/Core/MathUtils.h"

#include <array>
#include <cmath>

namespace zygote::stereo
{
/** Biquad with explicit coefficients (transposed direct form II), a0 = 1. */
struct DirectBiquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;

    double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = flushTiny (b1 * x - a1 * y + z2);
        z2 = flushTiny (b2 * x - a2 * y);
        return y;
    }
    void reset() noexcept { z1 = z2 = 0.0; }
};

/** ITU-R BS.1770-4 K-weighting: the high-shelf "pre-filter" and the RLB high-pass, derived for any
    sample rate from their analog prototypes (shelf f0 = 1681.97 Hz, G = +4.00 dB, Q = 0.7072; high-pass
    f0 = 38.135 Hz, Q = 0.5003). At 48 kHz the coefficients equal the tables of the recommendation
    (tests/Unit/AnalysisTests.cpp checks them to 1e-6). */
inline void designKWeighting (double fs, DirectBiquad& shelf, DirectBiquad& highPass) noexcept
{
    {
        const double f0 = 1681.974450955533, gainDb = 3.999843853973347, q = 0.7071752369554196;
        const double k = std::tan (kPi * f0 / fs);
        const double vh = std::pow (10.0, gainDb / 20.0);
        const double vb = std::pow (vh, 0.4996667741545416);
        const double a0 = 1.0 + k / q + k * k;
        shelf.b0 = (vh + vb * k / q + k * k) / a0;
        shelf.b1 = 2.0 * (k * k - vh) / a0;
        shelf.b2 = (vh - vb * k / q + k * k) / a0;
        shelf.a1 = 2.0 * (k * k - 1.0) / a0;
        shelf.a2 = (1.0 - k / q + k * k) / a0;
    }
    {
        const double f0 = 38.13547087602444, q = 0.5003270373238773;
        const double k = std::tan (kPi * f0 / fs);
        const double a0 = 1.0 + k / q + k * k;
        highPass.b0 = 1.0;
        highPass.b1 = -2.0;
        highPass.b2 = 1.0;
        highPass.a1 = 2.0 * (k * k - 1.0) / a0;
        highPass.a2 = (1.0 - k / q + k * k) / a0;
    }
}

/** Loudness readings in LUFS (-120 = silence / not enough signal yet). */
struct LoudnessReading
{
    float momentary = -120.0f, shortTerm = -120.0f, integrated = -120.0f;             // stereo (L + R)
    float monoMomentary = -120.0f, monoShortTerm = -120.0f, monoIntegrated = -120.0f; // mono fold-down
};

/** BS.1770-4 / EBU R128 loudness of a stereo signal and of its mono fold-down, side by side.
    Stereo: L_K = -0.691 + 10 log10(z_L + z_R) (channel weights 1). Mono fold-down: (L + R)/2 played on
    both channels, -0.691 + 10 log10(2 z_mono): identical channels read the same in both, uncorrelated
    channels 3 dB less in mono, out-of-phase content nothing. BS.1770 alone does not see mono
    cancellation (research/mono_compatibility): the difference mono - stereo is the "mono gap".
    Momentary 400 ms, short-term 3 s (sliding, 100 ms steps), integrated with the absolute (-70 LUFS)
    and relative (-10 LU) gates over 400 ms blocks with 75 % overlap, since the last resetIntegrated().
    Real-time safe: fixed arrays, no allocation. */
class LoudnessMeter
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        for (int c = 0; c < 3; ++c)
            designKWeighting (fs, shelf[(std::size_t) c], highPass[(std::size_t) c]);
        blockLength = std::max (1, (int) std::lround (0.1 * fs));
        reset();
    }

    void reset() noexcept
    {
        for (int c = 0; c < 3; ++c)
        {
            shelf[(std::size_t) c].reset();
            highPass[(std::size_t) c].reset();
        }
        sumStereo = sumMono = 0.0;
        count = 0;
        ringStereo.fill (0.0);
        ringMono.fill (0.0);
        position = filled = 0;
        resetIntegrated();
        reading = {};
    }

    void resetIntegrated() noexcept
    {
        histStereoZ.fill (0.0);
        histMonoZ.fill (0.0);
        histStereoN.fill (0);
        histMonoN.fill (0);
        reading.integrated = reading.monoIntegrated = -120.0f;
    }

    void push (double l, double r) noexcept
    {
        const double kl = highPass[0].process (shelf[0].process (l));
        const double kr = highPass[1].process (shelf[1].process (r));
        const double km = highPass[2].process (shelf[2].process (0.5 * (l + r)));
        sumStereo += kl * kl + kr * kr;
        sumMono += 2.0 * km * km;
        if (++count >= blockLength)
            closeBlock();
    }

    [[nodiscard]] const LoudnessReading& get() const noexcept { return reading; }

    /** -0.691 + 10 log10(z), -120 for silence. */
    [[nodiscard]] static float lufs (double z) noexcept
    {
        return z > 1.0e-15 ? (float) (-0.691 + 10.0 * std::log10 (z)) : -120.0f;
    }

private:
    static constexpr int kRing = 30;              // 3 s of 100 ms steps
    static constexpr int kBins = 1000;            // 0.1 LU bins from -70 to +30 LUFS
    static constexpr double kHistLow = -70.0, kHistStep = 0.1;

    void closeBlock() noexcept
    {
        ringStereo[(std::size_t) position] = sumStereo / blockLength;
        ringMono[(std::size_t) position] = sumMono / blockLength;
        position = (position + 1) % kRing;
        filled = std::min (filled + 1, kRing);
        sumStereo = sumMono = 0.0;
        count = 0;

        const double zs4 = mean (ringStereo, 4), zm4 = mean (ringMono, 4);
        reading.momentary = lufs (zs4);
        reading.monoMomentary = lufs (zm4);
        reading.shortTerm = lufs (mean (ringStereo, kRing));
        reading.monoShortTerm = lufs (mean (ringMono, kRing));
        if (filled >= 4)
        {
            addToHistogram (histStereoZ, histStereoN, zs4);
            addToHistogram (histMonoZ, histMonoN, zm4);
            reading.integrated = gatedLoudness (histStereoZ, histStereoN);
            reading.monoIntegrated = gatedLoudness (histMonoZ, histMonoN);
        }
    }

    [[nodiscard]] double mean (const std::array<double, kRing>& ring, int n) const noexcept
    {
        const int k = std::min (n, filled);
        if (k <= 0)
            return 0.0;
        double s = 0.0;
        for (int i = 1; i <= k; ++i)
            s += ring[(std::size_t) ((position - i + kRing) % kRing)];
        return s / k;
    }

    static void addToHistogram (std::array<double, kBins>& z, std::array<int, kBins>& n, double block) noexcept
    {
        const double l = -0.691 + 10.0 * std::log10 (std::max (block, 1.0e-30));
        if (l <= kHistLow)
            return;
        const int bin = std::clamp ((int) ((l - kHistLow) / kHistStep), 0, kBins - 1);
        z[(std::size_t) bin] += block;
        ++n[(std::size_t) bin];
    }

    static float gatedLoudness (const std::array<double, kBins>& z, const std::array<int, kBins>& n) noexcept
    {
        double sum = 0.0;
        long count = 0;
        for (int b = 0; b < kBins; ++b)
        {
            sum += z[(std::size_t) b];
            count += n[(std::size_t) b];
        }
        if (count == 0)
            return -120.0f;
        const double relative = -0.691 + 10.0 * std::log10 (sum / (double) count) - 10.0;
        const int first = std::clamp ((int) std::ceil ((relative - kHistLow) / kHistStep), 0, kBins);
        double gated = 0.0;
        long gatedCount = 0;
        for (int b = first; b < kBins; ++b)
        {
            gated += z[(std::size_t) b];
            gatedCount += n[(std::size_t) b];
        }
        return gatedCount > 0 ? lufs (gated / (double) gatedCount) : -120.0f;
    }

    double fs = 48000.0;
    std::array<DirectBiquad, 3> shelf {}, highPass {};
    int blockLength = 4800, count = 0, position = 0, filled = 0;
    double sumStereo = 0.0, sumMono = 0.0;
    std::array<double, kRing> ringStereo {}, ringMono {};
    std::array<double, kBins> histStereoZ {}, histMonoZ {};
    std::array<int, kBins> histStereoN {}, histMonoN {};
    LoudnessReading reading {};
};

/** True-peak meter (BS.1770-4 annex 2 method: 4x oversampling): every sample is interpolated at
    +1/4, +1/2 and +3/4 of a sample with 12-tap Kaiser-windowed sinc interpolators (beta 6, our own
    coefficients); the peak is the largest absolute value of the samples and of the interpolated
    points. 6 samples of internal delay (a meter, not in the signal path). */
class TruePeakMeter
{
public:
    void prepare() noexcept
    {
        auto bessel0 = [] (double x) {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 30; ++k)
            {
                term *= (x / (2.0 * k)) * (x / (2.0 * k));
                sum += term;
            }
            return sum;
        };
        constexpr double beta = 6.0, half = 6.0;
        for (int k = 0; k < 3; ++k)
        {
            const double frac = 0.25 * (k + 1);
            double norm = 0.0;
            for (int i = 0; i < kTaps; ++i)
            {
                const double t = (double) i - 5.0 - frac;
                const double sinc = std::abs (t) < 1.0e-12 ? 1.0 : std::sin (kPi * t) / (kPi * t);
                const double u = t / half;
                const double w = std::abs (u) < 1.0 ? bessel0 (beta * std::sqrt (1.0 - u * u)) / bessel0 (beta) : 0.0;
                taps[(std::size_t) k][(std::size_t) i] = sinc * w;
                norm += sinc * w;
            }
            for (auto& c : taps[(std::size_t) k])
                c /= norm;
        }
        reset();
    }

    void reset() noexcept
    {
        for (auto& h : history)
            h.fill (0.0);
        write = 0;
        peak = 0.0;
    }

    void push (double l, double r) noexcept
    {
        const double x[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            // Each sample is written twice, at write and write + 12, so the last 12 samples are always the
            // contiguous run h[write + 1 .. write + 12] (oldest first): no modulo in the inner loop.
            auto& h = history[(std::size_t) c];
            h[(std::size_t) write] = h[(std::size_t) (write + kTaps)] = x[c];
            const double* w = h.data() + write + 1;
            double best = std::abs (x[c]);
            for (int k = 0; k < 3; ++k)
            {
                const auto& t = taps[(std::size_t) k];
                double y = 0.0;
                for (int i = 0; i < kTaps; ++i)
                    y += t[(std::size_t) i] * w[i];
                best = std::max (best, std::abs (y));
            }
            peak = std::max (peak, best);
        }
        write = write + 1 < kTaps ? write + 1 : 0;
    }

    /** Largest true peak since the last call (linear), then restarts. */
    double takePeak() noexcept
    {
        const double p = peak;
        peak = 0.0;
        return p;
    }

private:
    static constexpr int kTaps = 12;
    std::array<std::array<double, kTaps>, 3> taps {};
    std::array<std::array<double, 2 * kTaps + 1>, 2> history {};
    int write = 0;
    double peak = 0.0;
};

} // namespace zygote::stereo
