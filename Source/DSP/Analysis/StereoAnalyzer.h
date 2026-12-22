#pragma once

#include "DSP/Core/Filters.h"
#include "DSP/Core/MathUtils.h"

#include <array>

namespace zygote::stereo
{
inline constexpr int kAnalysisBands = 6;
/** Analysis band edges (Hz): bass / low-mid / mid / presence / brilliance / air. */
inline constexpr std::array<double, kAnalysisBands - 1> kAnalysisEdgesHz { 150.0, 500.0, 1500.0, 4000.0, 10000.0 };

/** Second-order statistics of one band (or of the full band): from these every SPAE measure follows.
    With M = (L+R)/sqrt2, S = (L-R)/sqrt2 (orthonormal M/S, docs/mathematics/CONVENTIONS.md):
      E[M^2] = (LL + RR + 2 LR) / 2,  E[S^2] = (LL + RR - 2 LR) / 2,
      rho = LR / sqrt(LL RR),  balance = 10 log10(LL / RR),
      mono ratio = E[((L+R)/2)^2] / ((LL + RR) / 2) = (LL + RR + 2 LR) / (2 (LL + RR))
        (1 = identical channels, 0.5 = uncorrelated, 0 = opposite polarity),
      principal axis theta = 0.5 atan2(2 LR, LL - RR) (45 deg = centred), eigenvalues
      lambda = (LL + RR)/2 +- sqrt(((LL - RR)/2)^2 + LR^2), spread = lambda_min / lambda_max. */
struct Moments
{
    double ll = 0.0, rr = 0.0, lr = 0.0;

    [[nodiscard]] double midPower() const noexcept { return 0.5 * (ll + rr + 2.0 * lr); }
    [[nodiscard]] double sidePower() const noexcept { return std::max (0.0, 0.5 * (ll + rr - 2.0 * lr)); }
    [[nodiscard]] double total() const noexcept { return 0.5 * (ll + rr); }
    [[nodiscard]] double correlation() const noexcept
    {
        const double d = std::sqrt (ll * rr);
        return d > 1.0e-20 ? std::clamp (lr / d, -1.0, 1.0) : 1.0;
    }
    [[nodiscard]] double balanceDb() const noexcept { return (ll > 1.0e-20 && rr > 1.0e-20) ? 10.0 * std::log10 (ll / rr) : 0.0; }
    [[nodiscard]] double widthDb() const noexcept { return powerToDb (sidePower()) - powerToDb (midPower()); }
    [[nodiscard]] double monoRatio() const noexcept
    {
        const double t = ll + rr;
        return t > 1.0e-20 ? std::max (0.0, (ll + rr + 2.0 * lr) / (2.0 * t)) : 1.0;
    }
    [[nodiscard]] double angleDeg() const noexcept { return 0.5 * std::atan2 (2.0 * lr, ll - rr) * 180.0 / kPi; }
    [[nodiscard]] double spread() const noexcept
    {
        const double m = 0.5 * (ll + rr), d = std::sqrt (0.25 * (ll - rr) * (ll - rr) + lr * lr);
        return (m + d) > 1.0e-20 ? std::max (0.0, m - d) / (m + d) : 0.0;
    }
};

struct BandStats
{
    float levelDb = -120.0f;     // band power (mean of L and R), dB
    float widthDb = -60.0f;      // side-to-mid power ratio, dB
    float correlation = 1.0f;
    float balanceDb = 0.0f;
    float monoRatioDb = 0.0f;    // 10 log10(mono ratio): 0 dB identical, -3 dB uncorrelated, -inf opposite
};

/** Snapshot of the stereo field (SPAE), refreshed every control tick. "fast" statistics use a 0.3 s
    window (display), "slow" ones 3 s (defect detection, repair decisions). */
struct FieldStats
{
    float levelL = -120.0f, levelR = -120.0f, levelM = -120.0f, levelS = -120.0f; // dB, fast
    float correlation = 1.0f, balanceDb = 0.0f, widthDb = -60.0f, monoRatioDb = 0.0f;
    float angleDeg = 45.0f, spread = 0.0f;                                         // principal axis, eigen spread
    float transient = 0.0f;                                                        // 0..1, attack activity of the mid
    std::array<BandStats, kAnalysisBands> bands {};
    // slow (3 s) versions used by the detectors
    float slowCorrelation = 1.0f, slowBalanceDb = 0.0f, slowWidthDb = -60.0f, slowAngleDeg = 45.0f, slowLevelDb = -120.0f;
    std::array<BandStats, kAnalysisBands> slowBands {};
};

/** Spatial Perception Analysis Engine (SPAE), docs/architecture/ZSIA.md section 1.
    Multi-resolution: a 6-band filterbank (time domain, no block latency): the bass band is split at
    150 Hz by a Linkwitz-Riley 4 (24 dB/octave: it decides bass mono and its detection), the upper
    splits are 2nd-order Butterworth (12 dB/octave, enough for statistics); per-band second-order moments
    on two time scales, the broadband covariance eigen-structure and a mid transient detector.
    Cost per sample and channel: 8 state-variable filter updates and a few accumulations; the derived
    measures (dB, angles) are computed once per audio block (refreshField), not per sample. */
class StereoAnalyzer
{
public:
    static constexpr int kControlInterval = 32;

    void prepare (double sampleRate) noexcept;
    void reset() noexcept;

    /** One stereo sample frame. */
    void push (double l, double r) noexcept;

    /** Computes the derived measures of stats() from the smoothed moments (once per audio block). */
    void refreshField() noexcept;

    [[nodiscard]] const FieldStats& stats() const noexcept { return field; }
    [[nodiscard]] const Moments& slowBroadband() const noexcept { return slowAll; }
    [[nodiscard]] const Moments& slowBand (int b) const noexcept { return slow[(std::size_t) b]; }

private:
    void tick() noexcept;

    double fs = 48000.0;
    LinkwitzRiley4 bassL, bassR;
    std::array<Svf, kAnalysisBands - 2> upperL {}, upperR {};
    std::array<Moments, kAnalysisBands> acc {}, fast {}, slow {};
    Moments accAll {}, fastAll {}, slowAll {};
    double aFast = 0.0, aSlow = 0.0;
    double envFast = 0.0, envSlow = 0.0, aEnvFast = 0.0, aEnvSlow = 0.0;
    int count = 0;
    FieldStats field {};
};

} // namespace zygote::stereo
