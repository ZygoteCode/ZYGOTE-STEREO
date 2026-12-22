#pragma once

#include "DSP/Core/MathUtils.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Interpolation used to read a delay line between samples (docs/mathematics/CONVENTIONS.md).
    Linear: 2 taps, low-pass error that grows towards fs/2. Hermite: 4-point cubic, the usual
    compromise for modulated delays. Lagrange5 / Lagrange7: 6 and 8 taps, maximally flat at DC
    (Laakso et al. 1996), centred on the read position so the error is smallest mid-interval. */
enum class Interpolation
{
    Linear = 0,
    Hermite,
    Lagrange5,
    Lagrange7
};

/** Power-of-two ring buffer with fractional reads. Storage is allocated in prepare() only. */
class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        int size = 16;
        while (size < maxDelaySamples + 16)
            size <<= 1;
        buffer.assign ((std::size_t) size, 0.0);
        mask = size - 1;
        write = 0;
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0);
        write = 0;
    }

    void push (double x) noexcept
    {
        buffer[(std::size_t) write] = x;
        write = (write + 1) & mask;
    }

    /** Sample written `delay` samples before the most recent one (delay >= 0; integer part
        clamped to the buffer). */
    [[nodiscard]] double read (double delay, Interpolation mode) const noexcept
    {
        delay = std::clamp (delay, 0.0, (double) (mask - 8));
        const int whole = (int) delay;
        const double f = delay - whole;
        switch (mode)
        {
            case Interpolation::Linear:
            {
                const double a = tap (whole), b = tap (whole + 1);
                return a + f * (b - a);
            }
            case Interpolation::Hermite:
            {
                // Points at delays whole-1 .. whole+2; t runs from x0 (whole) towards x1 (whole + 1).
                const double xm1 = tap (whole - 1), x0 = tap (whole), x1 = tap (whole + 1), x2 = tap (whole + 2);
                const double c1 = 0.5 * (x1 - xm1);
                const double c2 = xm1 - 2.5 * x0 + 2.0 * x1 - 0.5 * x2;
                const double c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
                return ((c3 * f + c2) * f + c1) * f + x0;
            }
            case Interpolation::Lagrange5:
                return lagrange<6> (whole, f);
            case Interpolation::Lagrange7:
                return lagrange<8> (whole, f);
        }
        return tap (whole);
    }

    [[nodiscard]] int capacity() const noexcept { return mask - 8; }
    /** Sample written d samples ago (d >= 0), no interpolation. */
    [[nodiscard]] double at (int d) const noexcept { return tap (d); }

private:
    [[nodiscard]] double tap (int d) const noexcept { return buffer[(std::size_t) ((write - 1 - std::max (d, 0)) & mask)]; }

    /** Lagrange interpolation over N taps centred on [whole, whole + 1]. */
    template <int N>
    [[nodiscard]] double lagrange (int whole, double f) const noexcept
    {
        constexpr int half = N / 2 - 1;      // taps before `whole`
        const double x = f + half;            // fractional position inside the N-point window
        double sum = 0.0;
        for (int i = 0; i < N; ++i)
        {
            double w = 1.0;
            for (int m = 0; m < N; ++m)
                if (m != i)
                    w *= (x - m) / (double) (i - m);
            sum += w * tap (whole - half + i);
        }
        return sum;
    }

    std::vector<double> buffer;
    int mask = 0, write = 0;
};

} // namespace zygote::stereo
