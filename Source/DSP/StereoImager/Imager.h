#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Engine/Parameters.h"
#include "DSP/StereoImager/Decorrelator.h"

#include <array>

namespace zygote::stereo
{
/** ZYGOTE STEREO IMAGER (docs/dsp/imager.md). Orthonormal M/S (M = (L+R)/sqrt2, S = (L-R)/sqrt2).

      multiband   M and S split by the same N-band Linkwitz-Riley tree (phase-compensated); per band
                  M_b *= g_mid,b, S_b *= w_b g_side,b; then the band's own constant-power pan on its
                  left/right pair (sqrt2 cos / sqrt2 sin of (p + 1) pi/4: unity at centre, the band keeps
                  its stereo power): frequency-dependent placement; solo / mute per band.
      width       Classic      S' = w S
                  Decorrelate  w <= 1: S' = w S;  w > 1: S' = S + (w - 1) c D(HP(M)), c = 0.7
                  Spectral     as Decorrelate, D applied to M above 2.5 kHz in full and to 300-2500 Hz
                               at half weight, nothing below 300 Hz (the bass stays where it is)
                  Haas         w <= 1: S' = w S;  w > 1: the right channel delayed by (w - 1) t_max
                  The decorrelating modes only add to S: (L+R)/2 = M/sqrt2 is unchanged, the mono
                  fold-down is exactly the original. Haas is the widest and the only one that
                  changes the mono fold-down (comb filter): the integrity report measures it.
      dynamics    side x (1 - c_t T) x max(0, 1 + w_t D): T = attack activity, D = decay activity of
                  the mid (power smoothed over 1 ms, followers 1/15 ms against 40/150 ms): attacks stay
                  centred, tails widen.
      guard       in the decorrelating modes the injected copy is lowered on attacks, D x (1 - g T_h)
                  (T_h = attack activity held with a 60 ms release): a decorrelator smears transients
                  (research/user_complaints, gap 10), so the width goes to the sustained part.
      gains       M x g_mid, S x g_side; L/R rotation by phi; balance (linear, unity at centre).
    Every gain is ramped over 20 ms (50 ms for the Haas delay): no zipper noise, no clicks. With all
    controls neutral the stage is skipped and its output is the input, bit for bit. */
class Imager
{
public:
    void prepare (double sampleRate, Quality quality);
    void reset() noexcept;
    void setParameters (const StereoParameters& p) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return active; }

    void process (double& l, double& r) noexcept;

    /** Side gain of the dynamic stage (1 = none), for the meters. */
    [[nodiscard]] double dynamicSideGain() const noexcept { return lastDynGain; }

private:
    void configureQuality (Quality q);

    double fs = 48000.0;
    Quality appliedQuality = Quality::Balanced;
    Interpolation interp = Interpolation::Hermite;
    bool active = false;

    // multiband
    Crossover xM, xS;
    int bands = 1;
    bool multibandWanted = false;
    LinearSmoother multibandFade;
    std::array<LinearSmoother, kMaxBands> bandMidGain {}, bandSideGain {}, bandPan {};

    // width strategies
    WidthMode mode = WidthMode::Classic, pendingMode = WidthMode::Classic;
    bool jumpToMode = true;
    LinearSmoother modeFade;
    Svf decorrelationHp;
    LinkwitzRiley4 spectralLow, spectralHigh;
    Decorrelator decorrelatorA, decorrelatorB;
    double decorrelationLowHz = -1.0;
    DelayLine haasDelay;
    LinearSmoother haasMs;

    // gains
    LinearSmoother width, midGain, sideGain, balance, rotation;

    // dynamics
    double envFast = 0.0, envSlow = 0.0, aFastUp = 0.0, aFastDown = 0.0, aSlowUp = 0.0, aSlowDown = 0.0;
    double transientCenter = 0.0, tailWidth = 0.0, dynGain = 1.0, aDynRelease = 0.0, lastDynGain = 1.0;
    double power1ms = 0.0, aPower1ms = 0.0;
    double decorrelationGuard = 0.0, attackHold = 0.0, aGuardRelease = 0.0;
    static constexpr int kDetectorInterval = 8;
    int detectorCount = 0;
    double detectedAttack = 0.0, detectedDecay = 0.0;
    struct TrigCache
    {
        double pan = 0.0, gl = 1.0, gr = 1.0; // input value, then its cos / sin based gains
    };
    std::array<TrigCache, kMaxBands> panCache {};
    TrigCache rotationCache {};
    double haasMaxMs = 12.0;
};

} // namespace zygote::stereo
