#pragma once

#include "DSP/Core/MathUtils.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace zygote::stereo
{
/** Complex FFT on separate real and imaginary arrays, in place: decimation in time, the first two radix-2 stages
    merged into one radix-4 pass without multiplications, contiguous twiddles per stage so that the compiler can
    vectorise the butterflies. For the streaming stages (linear-phase crossovers, centre extraction). A pair of real
    signals travels as one complex signal. Tables are built in prepare(); transforms do not allocate. */
class FastFft
{
public:
    /** size: a power of two, at least 8. */
    void prepare (int size)
    {
        n = size;
        int bits = 0;
        while ((1 << bits) < n)
            ++bits;
        swaps.clear();
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                if (i & (1 << b))
                    r |= 1 << (bits - 1 - b);
            if (r > i)
                swaps.push_back ({ i, r });
        }
        cosines.clear();
        sines.clear();
        for (int half = 4; half < n; half <<= 1)
            for (int k = 0; k < half; ++k)
            {
                cosines.push_back (std::cos (kPi * k / half));
                sines.push_back (-std::sin (kPi * k / half));
            }
    }

    [[nodiscard]] int size() const noexcept { return n; }

    /** X[k] = sum x[i] exp (-2 pi j i k / n). */
    void forward (double* re, double* im) const noexcept
    {
        for (const auto& s : swaps)
        {
            std::swap (re[s.first], re[s.second]);
            std::swap (im[s.first], im[s.second]);
        }
        for (int i = 0; i < n; i += 4)
        {
            const double s0r = re[i] + re[i + 1], s0i = im[i] + im[i + 1], d0r = re[i] - re[i + 1], d0i = im[i] - im[i + 1];
            const double s1r = re[i + 2] + re[i + 3], s1i = im[i + 2] + im[i + 3], d1r = re[i + 2] - re[i + 3], d1i = im[i + 2] - im[i + 3];
            re[i] = s0r + s1r;
            im[i] = s0i + s1i;
            re[i + 2] = s0r - s1r;
            im[i + 2] = s0i - s1i;
            re[i + 1] = d0r + d1i;
            im[i + 1] = d0i - d1r;
            re[i + 3] = d0r - d1i;
            im[i + 3] = d0i + d1r;
        }
        const double* c = cosines.data();
        const double* s = sines.data();
        for (int half = 4; half < n; half <<= 1)
        {
            for (int start = 0; start < n; start += 2 * half)
                butterflies (re + start, im + start, re + start + half, im + start + half, c, s, half);
            c += half;
            s += half;
        }
    }

    /** Unscaled inverse (divide by size()). */
    void inverse (double* re, double* im) const noexcept { forward (im, re); }

private:
    static void butterflies (double* __restrict ar, double* __restrict ai, double* __restrict br, double* __restrict bi,
                             const double* __restrict c, const double* __restrict s, int half) noexcept
    {
        for (int k = 0; k < half; ++k)
        {
            const double tr = c[k] * br[k] - s[k] * bi[k], ti = c[k] * bi[k] + s[k] * br[k];
            br[k] = ar[k] - tr;
            bi[k] = ai[k] - ti;
            ar[k] += tr;
            ai[k] += ti;
        }
    }

    int n = 0;
    std::vector<std::pair<int, int>> swaps;
    std::vector<double> cosines, sines;
};

} // namespace zygote::stereo
