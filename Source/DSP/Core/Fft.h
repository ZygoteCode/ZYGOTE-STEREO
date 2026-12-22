#pragma once

#include "DSP/Core/MathUtils.h"

#include <complex>
#include <vector>

namespace zygote::stereo
{
/** In-place iterative radix-2 complex FFT (Cooley-Tukey, decimation in time). Twiddles and the
    bit-reversal table are built in prepare(); transform() does not allocate. */
class Fft
{
public:
    using Complex = std::complex<double>;

    void prepare (int sizePowerOfTwo)
    {
        n = sizePowerOfTwo;
        int bits = 0;
        while ((1 << bits) < n)
            ++bits;
        reversed.assign ((std::size_t) n, 0);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                if (i & (1 << b))
                    r |= 1 << (bits - 1 - b);
            reversed[(std::size_t) i] = r;
        }
        twiddles.resize ((std::size_t) (n / 2));
        for (int k = 0; k < n / 2; ++k)
            twiddles[(std::size_t) k] = std::polar (1.0, -kTwoPi * k / n);
    }

    [[nodiscard]] int size() const noexcept { return n; }

    /** Forward transform; inverse = true computes the unscaled inverse (divide by size()). */
    void transform (Complex* data, bool inverse) const noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const int r = reversed[(std::size_t) i];
            if (r > i)
                std::swap (data[i], data[r]);
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const int half = len / 2, step = n / len;
            for (int start = 0; start < n; start += len)
                for (int k = 0; k < half; ++k)
                {
                    Complex w = twiddles[(std::size_t) (k * step)];
                    if (inverse)
                        w = std::conj (w);
                    const Complex t = w * data[start + k + half];
                    data[start + k + half] = data[start + k] - t;
                    data[start + k] += t;
                }
        }
    }

private:
    int n = 0;
    std::vector<int> reversed;
    std::vector<Complex> twiddles;
};

} // namespace zygote::stereo
