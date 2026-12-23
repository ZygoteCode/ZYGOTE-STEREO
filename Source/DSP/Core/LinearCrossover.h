#pragma once

#include "DSP/Core/FastFft.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Linear-phase crossover tree for a pair of signals (docs/dsp/linear_phase.md): the bands of the Linkwitz-Riley tree with
    the same magnitudes and no phase rotation at all, for a declared latency.

    Response. With w = tan (pi f / fs) / tan (pi fc / fs) (the warping of the zero-latency filters), a split is
      low = 1 / (1 + w^(2p)),  high = w^(2p) / (1 + w^(2p))        p = 2: Linkwitz-Riley 4 (1: LR 2, 4: LR 8)
    real, zero-phase and complementary: low + high = 1. The bands of the tree are products of these and add up to one at
    every frequency, so with neutral gains the output is the input, delayed (the last band is made by subtraction).
    FIR. Each band is the inverse transform of its response on a grid of 4 H points, windowed to +-H samples (cosine
    tapers over the outer half) and delayed by H. The window is one at the centre: the windowed bands still add up to a
    pure delay.
    Convolution. Uniformly partitioned overlap-save in blocks of P: the two signals are one complex signal, so a block
    costs one transform, a few complex products and one inverse transform per band. Latency H + P samples.
    Moving crossovers. A new set of responses is computed on the audio thread, one band per block (nothing is allocated),
    in the set of partitions that is not playing; then the two sets are crossfaded over one block. Renders do not
    depend on the host's block size or on other threads. */
class LinearCrossover
{
public:
    static constexpr int kMaxSplits = 7;

    struct Spec
    {
        int splits = 0, power = 2;
        std::array<double, kMaxSplits> hz {};
        bool operator== (const Spec&) const = default;
    };

    /** halfSeconds: length of each side of the responses (rounded up to a power of two of samples). */
    void prepare (double sampleRate, double halfSeconds, int maxSplits)
    {
        fs = sampleRate;
        half = 64;
        while (half < halfSeconds * fs * 0.999)
            half <<= 1;
        block = half / 8;
        partitions = 2 * half / block;
        filters = std::clamp (maxSplits, 1, kMaxSplits);
        fft.prepare (2 * block);
        designFft.prepare (4 * half);
        designRe.assign ((std::size_t) (4 * half), 0.0);
        designIm.assign ((std::size_t) (4 * half), 0.0);
        for (auto& slot : response)
        {
            slot.re.assign ((std::size_t) (filters * partitions * (block + 1)), 0.0);
            slot.im.assign ((std::size_t) (filters * partitions * (block + 1)), 0.0);
            slot.used.assign ((std::size_t) (filters * partitions), 0);
        }
        const auto spectrum = (std::size_t) (2 * block);
        for (auto* v : { &lowerRe, &lowerIm, &upperRe, &upperIm })
            v->assign ((std::size_t) (partitions * (block + 1)), 0.0);
        for (auto* v : { &sumLowerRe, &sumLowerIm, &sumUpperRe, &sumUpperIm })
            v->assign ((std::size_t) (block + 1), 0.0);
        inputRe.assign (spectrum, 0.0);
        inputIm.assign (spectrum, 0.0);
        workRe.assign (spectrum, 0.0);
        workIm.assign (spectrum, 0.0);
        outRe.assign ((std::size_t) (filters * block), 0.0);
        outIm.assign ((std::size_t) (filters * block), 0.0);
        delayMask = 1;
        while (delayMask < half + 2 * block)
            delayMask <<= 1;
        delayRe.assign ((std::size_t) delayMask, 0.0);
        delayIm.assign ((std::size_t) delayMask, 0.0);
        --delayMask;
        window.resize ((std::size_t) half);
        for (int i = 0; i < half; ++i)
        {
            const double u = 2.0 * i / half - 1.0; // 0 in the middle of a side, 1 at its end
            window[(std::size_t) i] = u <= 0.0 ? 1.0 : 0.5 + 0.5 * std::cos (kPi * u);
        }
        wantedSpec = {};
        playing = 0;
        loading = -1;
        spec[0] = spec[1] = {};
        reset();
    }

    [[nodiscard]] int latency() const noexcept { return half + block; }

    /** Clears the signal (keeps the responses). */
    void reset() noexcept
    {
        for (auto* v : { &lowerRe, &lowerIm, &upperRe, &upperIm, &inputRe, &inputIm, &outRe, &outIm, &delayRe, &delayIm })
            std::fill (v->begin(), v->end(), 0.0);
        position = head = write = 0;
    }

    /** atOnce: nothing is being heard, the responses are computed now (a few ms of work); otherwise over the next blocks. */
    void setSpec (const Spec& s, bool atOnce) noexcept
    {
        wantedSpec = s;
        wantedSpec.splits = std::clamp (s.splits, 0, filters);
        for (int j = wantedSpec.splits; j < kMaxSplits; ++j)
            wantedSpec.hz[(std::size_t) j] = 0.0;
        if (! atOnce || wantedSpec == spec[playing])
            return;
        loading = -1;
        spec[playing] = wantedSpec;
        for (int b = 0; b < wantedSpec.splits; ++b)
            design (playing, b);
    }

    [[nodiscard]] int bands() const noexcept { return spec[playing].splits + 1; }
    /** The bands asked for are playing (their crossovers may still be on the way). */
    [[nodiscard]] bool isReady() const noexcept { return spec[playing].splits == wantedSpec.splits && spec[playing].power == wantedSpec.power; }

    /** One sample of the pair in; the bands (latency() samples late) into outA and outB, bands() of them. */
    void process (double a, double b, double* outA, double* outB) noexcept
    {
        const int n = spec[playing].splits;
        delayRe[(std::size_t) write] = a;
        delayIm[(std::size_t) write] = b;
        const auto late = (std::size_t) ((write - latency()) & delayMask);
        double restA = delayRe[late], restB = delayIm[late];
        write = (write + 1) & delayMask;
        for (int k = 0; k < n; ++k)
        {
            const auto i = (std::size_t) (k * block + position);
            outA[k] = outRe[i];
            outB[k] = outIm[i];
            restA -= outRe[i];
            restB -= outIm[i];
        }
        outA[n] = restA;
        outB[n] = restB;
        inputRe[(std::size_t) (block + position)] = a;
        inputIm[(std::size_t) (block + position)] = b;
        if (++position >= block)
        {
            position = 0;
            runBlock();
        }
    }

private:
    struct Slot
    {
        std::vector<double> re, im; // [filter][partition][bin 0 .. block]: the rest follows by symmetry (real responses)
        std::vector<char> used;     // partitions with anything in them: the upper bands are short
    };

    [[nodiscard]] std::size_t offset (int filter, int partition) const noexcept
    {
        return (std::size_t) ((filter * partitions + partition) * (block + 1));
    }

    /** The response of one band of spec[slot], and its partitions. */
    void design (int slot, int band) noexcept
    {
        const auto& s = spec[(std::size_t) slot];
        const int n = 4 * half;
        std::array<double, kMaxSplits> inverse {};
        for (int j = 0; j <= band; ++j)
            inverse[(std::size_t) j] = 1.0 / std::tan (kPi * std::clamp (s.hz[(std::size_t) j], 5.0, 0.49 * fs) / fs);
        for (int i = 0; i <= n / 2; ++i)
        {
            const double t = i < n / 2 ? std::tan (kPi * i / n) : 1.0e9;
            double value = 1.0;
            for (int j = 0; j <= band; ++j)
            {
                double x = std::min (1.0e9, t * inverse[(std::size_t) j]);
                x *= x;
                for (int p = s.power; p > 1; p >>= 1)
                    x *= x;
                value *= j == band ? 1.0 / (1.0 + x) : x / (1.0 + x);
            }
            designRe[(std::size_t) i] = value;
            designRe[(std::size_t) ((n - i) % n)] = value;
        }
        std::fill (designIm.begin(), designIm.end(), 0.0);
        designFft.inverse (designRe.data(), designIm.data());
        // tap t of the FIR (0 .. 2 H - 1, centre at H) is sample t - H of the zero-phase response
        for (int q = 0; q < partitions; ++q)
        {
            double largest = 0.0;
            for (int i = 0; i < block; ++i)
            {
                const int lag = q * block + i - half, distance = std::abs (lag);
                workRe[(std::size_t) i] = distance < half ? designRe[(std::size_t) ((lag + n) % n)] * window[(std::size_t) distance] / n : 0.0;
                workRe[(std::size_t) (block + i)] = 0.0;
                largest = std::max (largest, std::abs (workRe[(std::size_t) i]));
            }
            auto& used = response[(std::size_t) slot].used[(std::size_t) (band * partitions + q)];
            used = largest > 1.0e-11; // -220 dB
            if (! used)
                continue;
            std::fill (workIm.begin(), workIm.end(), 0.0);
            fft.forward (workRe.data(), workIm.data());
            const auto at = offset (band, q);
            std::copy_n (workRe.begin(), block + 1, response[(std::size_t) slot].re.begin() + (std::ptrdiff_t) at);
            std::copy_n (workIm.begin(), block + 1, response[(std::size_t) slot].im.begin() + (std::ptrdiff_t) at);
        }
    }

    /** y += x h and z += w conj (h) over the bins 0 .. block. */
    static void accumulate (int count, const double* __restrict xr, const double* __restrict xi, const double* __restrict wr, const double* __restrict wi,
                            const double* __restrict hr, const double* __restrict hi, double* __restrict yr, double* __restrict yi,
                            double* __restrict zr, double* __restrict zi) noexcept
    {
        for (int k = 0; k < count; ++k)
        {
            yr[k] += xr[k] * hr[k] - xi[k] * hi[k];
            yi[k] += xr[k] * hi[k] + xi[k] * hr[k];
        }
        for (int k = 0; k < count; ++k)
        {
            zr[k] += wr[k] * hr[k] + wi[k] * hi[k];
            zi[k] += wi[k] * hr[k] - wr[k] * hi[k];
        }
    }

    /** Convolves the history with one band of a slot; the block of output is workRe / workIm [block .. 2 block). The
        spectra are kept in two halves, the bins 0 .. block and the bins 2 block .. block read backwards: a real response
        has conjugate halves, so one stored half serves both. */
    void convolve (int slot, int band) noexcept
    {
        for (auto* v : { &sumLowerRe, &sumLowerIm, &sumUpperRe, &sumUpperIm })
            std::fill (v->begin(), v->end(), 0.0);
        const auto& h = response[(std::size_t) slot];
        for (int q = 0; q < partitions; ++q)
        {
            if (! h.used[(std::size_t) (band * partitions + q)])
                continue;
            const auto x = (std::size_t) (((head - q + partitions) % partitions) * (block + 1)), at = offset (band, q);
            accumulate (block + 1, lowerRe.data() + x, lowerIm.data() + x, upperRe.data() + x, upperIm.data() + x, h.re.data() + at, h.im.data() + at,
                        sumLowerRe.data(), sumLowerIm.data(), sumUpperRe.data(), sumUpperIm.data());
        }
        std::copy (sumLowerRe.begin(), sumLowerRe.end(), workRe.begin());
        std::copy (sumLowerIm.begin(), sumLowerIm.end(), workIm.begin());
        for (int k = 1; k < block; ++k)
        {
            workRe[(std::size_t) (2 * block - k)] = sumUpperRe[(std::size_t) k];
            workIm[(std::size_t) (2 * block - k)] = sumUpperIm[(std::size_t) k];
        }
        fft.inverse (workRe.data(), workIm.data());
    }

    void runBlock() noexcept
    {
        const int size = 2 * block;
        head = (head + 1) % partitions;
        std::copy (inputRe.begin(), inputRe.end(), workRe.begin());
        std::copy (inputIm.begin(), inputIm.end(), workIm.begin());
        std::copy_n (inputRe.begin() + block, block, inputRe.begin());
        std::copy_n (inputIm.begin() + block, block, inputIm.begin());
        fft.forward (workRe.data(), workIm.data());
        const auto at = (std::size_t) (head * (block + 1));
        for (int k = 0; k <= block; ++k)
        {
            const auto i = (std::size_t) k, mirrored = (std::size_t) ((size - k) % size);
            lowerRe[at + i] = workRe[i];
            lowerIm[at + i] = workIm[i];
            upperRe[at + i] = workRe[mirrored];
            upperIm[at + i] = workIm[mirrored];
        }

        const int other = 1 - playing;
        const bool ready = loading >= 0 && loading >= spec[(std::size_t) other].splits;
        const double scale = 1.0 / size;
        // The two sets have the same number of bands: another number is a change of structure (the engine fades around it).
        const int n = std::max (spec[(std::size_t) playing].splits, ready ? spec[(std::size_t) other].splits : 0);
        for (int b = 0; b < n; ++b)
        {
            double* re = outRe.data() + (std::size_t) (b * block);
            double* im = outIm.data() + (std::size_t) (b * block);
            if (b < spec[(std::size_t) playing].splits)
            {
                convolve (playing, b);
                for (int i = 0; i < block; ++i)
                {
                    re[i] = workRe[(std::size_t) (block + i)] * scale;
                    im[i] = workIm[(std::size_t) (block + i)] * scale;
                }
            }
            else
            {
                std::fill_n (re, block, 0.0);
                std::fill_n (im, block, 0.0);
            }
            if (ready)
            {
                const bool has = b < spec[(std::size_t) other].splits;
                if (has)
                    convolve (other, b);
                for (int i = 0; i < block; ++i)
                {
                    const double u = (i + 1.0) / block, g = u * u * (3.0 - 2.0 * u);
                    re[i] += g * ((has ? workRe[(std::size_t) (block + i)] * scale : 0.0) - re[i]);
                    im[i] += g * ((has ? workIm[(std::size_t) (block + i)] * scale : 0.0) - im[i]);
                }
            }
        }
        if (ready)
        {
            playing = other;
            loading = -1;
        }
        else if (loading >= 0)
        {
            design (other, loading++);
        }
        else if (! (wantedSpec == spec[(std::size_t) playing]))
        {
            spec[(std::size_t) other] = wantedSpec;
            loading = 0;
            if (wantedSpec.splits > 0)
                design (other, loading++);
        }
    }

    double fs = 48000.0;
    int half = 2048, block = 256, partitions = 16, filters = kMaxSplits;
    int position = 0, head = 0, write = 0, delayMask = 0, playing = 0, loading = -1;
    FastFft fft, designFft;
    Spec wantedSpec;
    std::array<Spec, 2> spec {};
    std::array<Slot, 2> response;
    std::vector<double> designRe, designIm, window, lowerRe, lowerIm, upperRe, upperIm, sumLowerRe, sumLowerIm, sumUpperRe, sumUpperIm, inputRe, inputIm, workRe, workIm, outRe, outIm, delayRe, delayIm;
};

} // namespace zygote::stereo
