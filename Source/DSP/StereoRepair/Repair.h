#pragma once

#include "DSP/Core/BandTree.h"
#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Fft.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Engine/Parameters.h"
#include "DSP/StereoRepair/PhaseAligner.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Estimates the delay between L and R with the generalised cross-correlation with phase transform
    (GCC-PHAT, Knapp & Carter 1976): frames of ~85 ms (Hann, hop 1/2), cross-spectrum normalised to
    unit magnitude and averaged over frames, inverse FFT, peak within +-5 ms refined by a parabola.
    A peak below 0.25 (no common source) leaves the estimate unchanged. */
class DelayEstimator
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    /** Feeds one frame; returns true when a new estimate is available. */
    bool push (double l, double r) noexcept;
    /** Delay of L behind R in samples (positive: L late, delay R to align). */
    [[nodiscard]] double lagSamples() const noexcept { return lag; }
    [[nodiscard]] double strength() const noexcept { return peak; }

private:
    void analyse() noexcept;

    double fs = 48000.0;
    int n = 4096, hop = 2048, filled = 0, sinceHop = 0, maxLag = 240;
    Fft fft;
    std::vector<double> histL, histR, window;
    std::vector<Fft::Complex> bufL, bufR, cross;
    int write = 0;
    double lag = 0.0, peak = 0.0;
};

/** ZYGOTE STEREO REPAIR (docs/dsp/repair.md). In order:
      polarity     manual inversion of one channel, or Auto: the right channel is inverted while the
                   input correlation (1.5 s) stays below -0.5 for 1 s, and restored above -0.2 for 1 s;
                   the correlation above 250 Hz must agree (below -0.3) whenever that band carries more
                   than 0.1 % of the power: an out-of-phase bass alone never flips the whole channel;
                   every change is a 30 ms crossfade.
      delay align  GCC-PHAT estimate (above), applied to the leading channel with a 200 ms ramp.
      phase align  delay, polarity and phase at every frequency (PhaseAligner); while it is on it does the work of delay
                   align.
      bands        3 bands (Linkwitz-Riley at 250 Hz and 4 kHz), so every correction can differ with
                   frequency (an image can lean left in the bass and right in the treble).
      re-centring  per band, the principal axis theta of the coherent component (slow covariance) is
                   brought towards 45 degrees: gains L x tan(theta)^(a w/2), R x tan(theta)^(-a w/2)
                   (geometric mean 1, at most +-6 dB), w = smoothstep(correlation; 0.3, 0.6): no
                   correction, back to unity, when the band is not coherent.
                   Uncorrelated content spread evenly over both channels (ambience, stereo reverb)
                   adds the same to LL and RR and leaves the axis where the coherent image puts it; an
                   uncorrelated element on one side does move it (one as loud as a centred source tilts
                   the correction by 2.1 dB per channel): second-order statistics cannot tell it apart.
      centre       per band, the part of the side that is coherent with the mid (a source panned off
                   centre) is moved back: S' = S - c beta M, beta = E[MS] / E[M^2] (0.5 s); the
                   uncorrelated side (ambience, stereo reverb) is untouched.
      side ceiling side compressor on S / M above the ceiling, ratio 1 + 3 amount, 3 dB knee,
                   30 ms attack, 300 ms release.
    The stage is skipped (exact identity) while every repair is off. Engine 0.3 takes the three bands from a BandTree: the
    same bands, entered and left without the notch of a crossfade. */
class Repair
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    /** glide: the signal is being heard; crossovers slide into place instead of jumping there. */
    void setParameters (const StereoParameters& p, bool glide = false) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return active; }
    void process (double& l, double& r) noexcept;
    /** The phase of the crossovers alone, for the dry signal of the mix (engine 0.3). */
    [[nodiscard]] Pair matchPhase (Pair x) noexcept { return tree.allPass (x); }

    // Telemetry
    [[nodiscard]] bool polarityFlipped() const noexcept { return flipped; }
    [[nodiscard]] double alignmentMs() const noexcept { return appliedLag / fs * 1000.0; }
    [[nodiscard]] double sideReductionDb() const noexcept { return sideGrDb; }
    [[nodiscard]] const PhaseAligner::Report& phaseAlignment() const noexcept { return aligner.report(); }
    [[nodiscard]] double balanceCorrectionDb (int band) const noexcept { return correctionDb[(std::size_t) band]; }

    static constexpr int kBands = 3;

private:
    void repairBand (std::size_t i, double& x, double& y, bool retarget, double centre) noexcept;

    double fs = 48000.0;
    bool active = false, on = false;
    bool third = false, leavingBands = false;
    PhaseAligner aligner;
    BandTree tree;
    double balanceAmount = 0.0, sideCeilingDb = -6.0;
    LinearSmoother centerAmount, sideAmount; // 30 ms ramps (glideTo)
    PolarityMode polarity = PolarityMode::Off;
    bool alignOn = false;

    // polarity
    double cLL = 0.0, cRR = 0.0, cLR = 0.0, aCorr = 0.0;
    double hLL = 0.0, hRR = 0.0, hLR = 0.0; // the same above 250 Hz (polarity decision)
    static constexpr int kBalanceInterval = 32, kCeilingInterval = 8;
    int balanceCount = kBalanceInterval - 1, ceilingCount = kCeilingInterval - 1;
    double ceilingGain = 1.0, ceilingTarget = 1.0, ceilingStep = 0.0;
    Svf polarityHpL, polarityHpR;
    double belowTime = 0.0, aboveTime = 0.0;
    bool flipped = false;
    LinearSmoother flipFadeL, flipFadeR;

    // delay alignment
    DelayEstimator estimator;
    DelayLine delayL, delayR;
    LinearSmoother lagRamp;
    double appliedLag = 0.0;
    std::array<double, 3> recentLags {};
    int recentCount = 0;

    // bands
    LinkwitzRiley4 splitLowL, splitLowR, splitHighL, splitHighR;
    LinkwitzRiley4 compLowL, compLowR; // all-pass of the 4 kHz split for the low band
    std::array<double, kBands> bLL {}, bRR {}, bLR {}, bMM {}, bMS {};
    std::array<double, kBands> theta {};
    std::array<double, kBands> correctionDb {};
    std::array<LinearSmoother, kBands> gainL {}, gainR {}, beta {};
    double aSlow = 0.0, aBeta = 0.0;
    LinearSmoother bandFade;

    // side ceiling
    double eM = 0.0, eS = 0.0, aAtk = 0.0, aRel = 0.0, sideGrDb = 0.0;
};

} // namespace zygote::stereo
