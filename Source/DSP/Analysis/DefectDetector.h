#pragma once

#include "DSP/Analysis/StereoAnalyzer.h"

#include <array>

namespace zygote::stereo
{
/** Spatial Defect Detection Engine (SDDE), docs/architecture/ZSIA.md section 2.
    Every detector produces a confidence from the slow (3 s) statistics; a defect becomes active
    after 1 s above 0.6 and inactive after 1 s below 0.3 (hysteresis). Nothing is corrected here:
    the detections feed the Spatial Integrity Report and the assisted suggestions, because a
    "defect" can be an artistic choice (a hard-panned guitar is an imbalance only for a meter). */
enum class DefectType
{
    Imbalance = 0,       // coherent image shifted off centre (level difference with correlated channels)
    LowFrequencySide,    // side energy in the bass band
    PhaseProblem,        // negative correlation, also above the bass band (not only an out-of-phase bass)
    PolarityInverted,    // strongly negative correlation at every frequency: one channel probably inverted
    ExcessiveSide,       // side louder than mid
    MonoCancellation,    // the processing lowered the mono fold-down of a band (output vs input)
    UnstableImage,       // the principal axis moves quickly against its slow average
    OverDecorrelated,    // output near zero correlation with side ~ mid: artificial width
    Count
};

inline constexpr int kNumDefects = (int) DefectType::Count;

struct Defect
{
    bool active = false;
    float confidence = 0.0f; // 0..1 (smoothed)
    float intensity = 0.0f;  // dB or degrees, as documented per type
    float seconds = 0.0f;    // time active
    int band = -1;           // analysis band, -1 = broadband
};

class DefectDetector
{
public:
    void reset() noexcept
    {
        defects = {};
        above = {};
        below = {};
    }

    /** dt: time since the last update (s). in: input analysis; out: output analysis. smoothing: how much of the previous
        confidence is kept. Engine 0.3 updates every 10 ms of audio with exp (-dt / 48 ms); 0.2 kept 0.8 per host block. */
    void update (const FieldStats& in, const FieldStats& out, double dt, double smoothing = 0.8) noexcept
    {
        const bool signal = in.slowLevelDb > -60.0f;
        std::array<double, kNumDefects> c {};
        std::array<double, kNumDefects> intensity {};
        std::array<int, kNumDefects> band {};
        band.fill (-1);

        if (signal)
        {
            const double bal = in.slowBalanceDb, corr = in.slowCorrelation;
            c[0] = smoothstep (std::abs (bal), 1.0, 3.0) * smoothstep (corr, 0.2, 0.5);
            intensity[0] = (float) bal;

            const auto& b0 = in.slowBands[0];
            c[1] = smoothstep (b0.widthDb, -14.0, -6.0) * smoothstep (b0.levelDb - in.slowLevelDb, -30.0, -20.0);
            intensity[1] = b0.widthDb;
            band[1] = 0;

            // Correlation above the bass band, weighted by band power: an out-of-phase bass makes the
            // broadband value negative while everything above it is fine; that is "side energy in the
            // bass" (detected above), not a phase or polarity problem of the whole image.
            double wSum = 0.0, cSum = 0.0;
            for (int b = 1; b < kAnalysisBands; ++b)
            {
                const auto& bs = in.slowBands[(std::size_t) b];
                if (bs.levelDb < in.slowLevelDb - 40.0f)
                    continue;
                const double w = std::pow (10.0, 0.1 * (double) bs.levelDb);
                wSum += w;
                cSum += w * (double) bs.correlation;
            }
            const double upper = wSum > 0.0 ? cSum / wSum : corr;
            c[2] = smoothstep (-corr, 0.1, 0.4) * smoothstep (-upper, 0.05, 0.3);
            intensity[2] = (float) corr;
            c[3] = smoothstep (-corr, 0.6, 0.85) * smoothstep (-upper, 0.3, 0.6);
            intensity[3] = (float) corr;
            c[4] = smoothstep (in.slowWidthDb, -1.0, 2.0);
            intensity[4] = in.slowWidthDb;

            double worst = 0.0;
            for (int b = 0; b < kAnalysisBands; ++b)
            {
                const auto& bi = in.slowBands[(std::size_t) b];
                const auto& bo = out.slowBands[(std::size_t) b];
                if (bi.levelDb < in.slowLevelDb - 30.0f)
                    continue;
                const double drop = bi.monoRatioDb - bo.monoRatioDb;
                if (drop > worst)
                {
                    worst = drop;
                    band[5] = b;
                }
            }
            c[5] = smoothstep (worst, 2.0, 5.0);
            intensity[5] = (float) worst;

            const double drift = std::abs (in.angleDeg - in.slowAngleDeg);
            c[6] = smoothstep (drift, 8.0, 20.0) * smoothstep (corr, 0.3, 0.6);
            intensity[6] = (float) drift;

            c[7] = (1.0 - smoothstep (std::abs (out.slowCorrelation), 0.1, 0.25)) * smoothstep (out.slowWidthDb, -4.0, -1.0)
                   * (1.0 - smoothstep (in.slowWidthDb, -4.0, -1.0)); // only when the processing made it so
            intensity[7] = out.slowCorrelation;
        }

        for (int i = 0; i < kNumDefects; ++i)
        {
            auto& d = defects[(std::size_t) i];
            d.confidence = (float) (c[(std::size_t) i] + smoothing * ((double) d.confidence - c[(std::size_t) i]));
            d.intensity = (float) intensity[(std::size_t) i];
            d.band = band[(std::size_t) i];
            if (d.confidence >= 0.6f)
            {
                above[(std::size_t) i] += dt;
                below[(std::size_t) i] = 0.0;
            }
            else if (d.confidence < 0.3f)
            {
                below[(std::size_t) i] += dt;
                above[(std::size_t) i] = 0.0;
            }
            if (! d.active && above[(std::size_t) i] >= 1.0)
                d.active = true;
            else if (d.active && below[(std::size_t) i] >= 1.0)
                d.active = false;
            d.seconds = d.active ? d.seconds + (float) dt : 0.0f;
        }
    }

    [[nodiscard]] const std::array<Defect, kNumDefects>& get() const noexcept { return defects; }

private:
    std::array<Defect, kNumDefects> defects {};
    std::array<double, kNumDefects> above {}, below {};
};

} // namespace zygote::stereo
