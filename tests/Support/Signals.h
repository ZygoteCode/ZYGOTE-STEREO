#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace zygote::test
{
/** Deterministic white noise in [-a, a]. */
inline std::vector<float> noise (int n, std::uint32_t seed, float a = 0.3f)
{
    std::vector<float> v ((size_t) n);
    std::uint32_t s = seed * 2654435761u + 1u;
    for (auto& x : v)
    {
        s = s * 1664525u + 1013904223u;
        x = a * ((float) (s >> 8) / 8388608.0f - 1.0f); // uniform in [-a, a)
    }
    return v;
}

inline std::vector<float> sine (int n, double hz, double fs, float a = 0.3f, double phase = 0.0)
{
    std::vector<float> v ((size_t) n);
    for (int i = 0; i < n; ++i)
        v[(size_t) i] = a * (float) std::sin (2.0 * 3.14159265358979323846 * hz * i / fs + phase);
    return v;
}

struct Stats
{
    double ll = 0, rr = 0, lr = 0;
    [[nodiscard]] double correlation() const { return lr / std::sqrt (ll * rr + 1e-30); }
    [[nodiscard]] double mid() const { return 0.5 * (ll + rr + 2 * lr); }
    [[nodiscard]] double side() const { return 0.5 * (ll + rr - 2 * lr); }
    [[nodiscard]] double widthDb() const { return 10.0 * std::log10 ((side() + 1e-30) / (mid() + 1e-30)); }
};

inline Stats stats (const std::vector<float>& l, const std::vector<float>& r, int from, int to)
{
    Stats s;
    for (int i = from; i < to; ++i)
    {
        s.ll += (double) l[(size_t) i] * l[(size_t) i];
        s.rr += (double) r[(size_t) i] * r[(size_t) i];
        s.lr += (double) l[(size_t) i] * r[(size_t) i];
    }
    return s;
}

inline double rmsDb (const std::vector<float>& x, int from, int to)
{
    double e = 0;
    for (int i = from; i < to; ++i)
        e += (double) x[(size_t) i] * x[(size_t) i];
    return 10.0 * std::log10 (e / std::max (1, to - from) + 1e-30);
}

} // namespace zygote::test
