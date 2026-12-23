#pragma once

#if defined(_M_X64) || defined(__SSE2__)
    #include <emmintrin.h>
    #define ZYGOTE_PAIR_SSE2 1
#endif

#include "DSP/Core/MathUtils.h"

namespace zygote::stereo
{
/** Two doubles processed together: mid and side, or left and right, through filters with the same coefficients. */
struct Pair
{
#if ZYGOTE_PAIR_SSE2
    __m128d v;
    Pair() noexcept : v (_mm_setzero_pd()) {}
    Pair (__m128d x) noexcept : v (x) {}
    Pair (double a, double b) noexcept : v (_mm_set_pd (b, a)) {}
    explicit Pair (double both) noexcept : v (_mm_set1_pd (both)) {}
    [[nodiscard]] double first() const noexcept { return _mm_cvtsd_f64 (v); }
    [[nodiscard]] double second() const noexcept { return _mm_cvtsd_f64 (_mm_unpackhi_pd (v, v)); }
    /** Two neighbours in memory, at any address. */
    [[nodiscard]] static Pair load (const double* p) noexcept { return _mm_loadu_pd (p); }
    void store (double* p) const noexcept { _mm_storeu_pd (p, v); }
    friend Pair operator+ (Pair a, Pair b) noexcept { return _mm_add_pd (a.v, b.v); }
    friend Pair operator- (Pair a, Pair b) noexcept { return _mm_sub_pd (a.v, b.v); }
    friend Pair operator* (Pair a, Pair b) noexcept { return _mm_mul_pd (a.v, b.v); }
#else
    double a, b;
    Pair() noexcept : a (0.0), b (0.0) {}
    Pair (double x, double y) noexcept : a (x), b (y) {}
    explicit Pair (double both) noexcept : a (both), b (both) {}
    [[nodiscard]] double first() const noexcept { return a; }
    [[nodiscard]] double second() const noexcept { return b; }
    [[nodiscard]] static Pair load (const double* p) noexcept { return { p[0], p[1] }; }
    void store (double* p) const noexcept
    {
        p[0] = a;
        p[1] = b;
    }
    friend Pair operator+ (Pair x, Pair y) noexcept { return { x.a + y.a, x.b + y.b }; }
    friend Pair operator- (Pair x, Pair y) noexcept { return { x.a - y.a, x.b - y.b }; }
    friend Pair operator* (Pair x, Pair y) noexcept { return { x.a * y.a, x.b * y.b }; }
#endif
    friend Pair operator* (Pair x, double k) noexcept { return x * Pair (k); }
    friend Pair operator* (double k, Pair x) noexcept { return x * Pair (k); }
    Pair& operator+= (Pair o) noexcept { return *this = *this + o; }
};

[[nodiscard]] inline Pair magnitude (Pair x) noexcept
{
#if ZYGOTE_PAIR_SSE2
    return _mm_andnot_pd (_mm_set1_pd (-0.0), x.v);
#else
    return { std::abs (x.a), std::abs (x.b) };
#endif
}

[[nodiscard]] inline Pair larger (Pair x, Pair y) noexcept
{
#if ZYGOTE_PAIR_SSE2
    return _mm_max_pd (x.v, y.v);
#else
    return { std::max (x.a, y.a), std::max (x.b, y.b) };
#endif
}

/** Values under 1e-30 to zero (the states of recursive filters, every few dozen samples). */
inline void flushTiny (Pair& p) noexcept { p = { flushTiny (p.first()), flushTiny (p.second()) }; }

/** The state-variable section of Svf for a Pair; coefficients and states apart, so that several filters can share the
    coefficients (and one tan() when a frequency moves). */
struct SvfCoefficients
{
    double k = kSqrt2, a1 = 1.0, a2 = 0.0, a3 = 0.0;

    void set (double hz, double q, double fs) noexcept { setTangent (std::tan (kPi * std::clamp (hz, 1.0, 0.49 * fs) / fs), q); }
    void setTangent (double g, double q) noexcept
    {
        k = 1.0 / q;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
};

struct PairSvf
{
    Pair ic1, ic2;

    struct Out
    {
        Pair lp, bp, hp;
    };
    Out process (Pair x, const SvfCoefficients& c) noexcept
    {
        const Pair v3 = x - ic2;
        const Pair v1 = c.a1 * ic1 + c.a2 * v3;
        const Pair v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
        ic1 = v1 + v1 - ic1;
        ic2 = v2 + v2 - ic2;
        return { v2, v1, x - c.k * v1 - v2 };
    }
    /** Second-order all-pass at the section's frequency. */
    Pair allPass (Pair x, const SvfCoefficients& c) noexcept { return x - (2.0 * c.k) * process (x, c).bp; }
    void reset() noexcept { ic1 = ic2 = Pair(); }
    void flush() noexcept
    {
        flushTiny (ic1);
        flushTiny (ic2);
    }
};

} // namespace zygote::stereo
