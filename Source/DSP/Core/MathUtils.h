#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace zygote::stereo
{
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 2.0 * kPi;
inline constexpr double kSqrtHalf = 0.70710678118654752440;
inline constexpr double kSqrt2 = 1.41421356237309504880;
inline constexpr double kButterworthQ = 0.70710678118654752440;

[[nodiscard]] inline double dbToGain (double db) noexcept { return std::pow (10.0, db / 20.0); }
[[nodiscard]] inline double gainToDb (double g) noexcept { return g > 1.0e-12 ? 20.0 * std::log10 (g) : -240.0; }
[[nodiscard]] inline double powerToDb (double p) noexcept { return p > 1.0e-24 ? 10.0 * std::log10 (p) : -240.0; }
[[nodiscard]] inline double dbToPower (double db) noexcept { return std::pow (10.0, db / 10.0); }
[[nodiscard]] inline double clamp01 (double x) noexcept { return std::clamp (x, 0.0, 1.0); }

/** Cubic Hermite step: 0 below lo, 1 above hi, smooth in between. */
[[nodiscard]] inline double smoothstep (double x, double lo, double hi) noexcept
{
    const double t = clamp01 ((x - lo) / (hi - lo));
    return t * t * (3.0 - 2.0 * t);
}

/** What a host sends is not always finite, nor always sane: NaN and infinities become 0, and nothing exceeds +120 dBFS (a
    runaway feedback loop grows without end, and the squares of 1e19 no longer fit in the floats of the analyses). */
[[nodiscard]] inline double sanitise (double x) noexcept { return std::isfinite (x) ? std::clamp (x, -1.0e6, 1.0e6) : 0.0; }

/** Coefficient a of y += (1 - a)(x - y) for a time constant tau (63 % convention). */
[[nodiscard]] inline double onePoleCoefficient (double tauSeconds, double sampleRate) noexcept
{
    return (tauSeconds > 0.0 && sampleRate > 0.0) ? std::exp (-1.0 / (tauSeconds * sampleRate)) : 0.0;
}

/** Cents to frequency ratio. */
[[nodiscard]] inline double centsToRatio (double cents) noexcept { return std::pow (2.0, cents / 1200.0); }

/** e^x for |x| <= 0.25 by its Taylor polynomial to x^5 (relative error < 4e-7 at 0.25, < 1e-10 under 0.06):
    for per-sample conversions of small cents and dB values without std::pow. */
[[nodiscard]] inline double expSmall (double x) noexcept
{
    return 1.0 + x * (1.0 + x * (0.5 + x * (1.0 / 6.0 + x * (1.0 / 24.0 + x * (1.0 / 120.0)))));
}

/** centsToRatio for |cents| <= 400 (expSmall of cents ln2 / 1200). */
[[nodiscard]] inline double centsToRatioFast (double cents) noexcept { return expSmall (cents * 5.776226504666211e-4); }

/** dbToGain for |db| <= 2 (expSmall of db ln10 / 20). */
[[nodiscard]] inline double smallDbToGain (double db) noexcept { return expSmall (db * 0.11512925464970229); }

/** Equal-power pan gains for p in [-1, 1] (-1 = left, 0 = centre with -3 dB, +1 = right). */
inline void equalPowerPan (double p, double& gl, double& gr) noexcept
{
    const double a = (std::clamp (p, -1.0, 1.0) + 1.0) * 0.25 * kPi;
    gl = std::cos (a);
    gr = std::sin (a);
}

/** Moves the pan gains of doubling voice v out of the mono fold-down, by amount 0..1: at 1 the voice is as loud, on both
    channels with opposite polarity, and cancels in mono; the voices of a pair take opposite signs, so that each keeps its
    positive side where it was panned. The power stays the same on the way. */
inline void vanishInMono (int v, double amount, double& gl, double& gr) noexcept
{
    if (amount <= 0.0)
        return;
    const double before = gl * gl + gr * gr, side = (v % 2 == 0 ? 1.0 : -1.0) * std::sqrt (0.5 * before);
    gl += amount * (side - gl);
    gr += amount * (-side - gr);
    const double k = std::sqrt (before / std::max (1.0e-12, gl * gl + gr * gr));
    gl *= k;
    gr *= k;
}

/** Flushes values that would become denormal in recursive filters. */
[[nodiscard]] inline double flushTiny (double x) noexcept { return std::abs (x) < 1.0e-30 ? 0.0 : x; }

} // namespace zygote::stereo
