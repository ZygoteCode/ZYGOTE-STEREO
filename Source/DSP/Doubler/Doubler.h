#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Doubler/DoubleVoice.h"
#include "DSP/Doubler/SourceEq.h"
#include "DSP/Doubler/SyncTap.h"
#include "DSP/Engine/Parameters.h"

#include <array>

namespace zygote::stereo
{
/** ZYGOTE DOUBLER, ZVDA - Variable-Difference Doubling Architecture (docs/dsp/doubler.md).

    Source: the mid of the incoming signal, high-passed (the doubles leave the bass to the original)
    and tilted (tone), written once into a shared delay line. Each of the 1-8 voices reads it with
      delay     its own base delay (x delay scale) + vibrato (sine, its own rate 0.8-1.25 x and phase)
                + drift (smooth random timing, +-3 ms x drift)
      pitch     static detune (x detune scale) + smooth random micro-pitch (+-4 cents x drift),
                rendered by the splicing voice tap (DoubleVoice)
      level     its own level + smooth random micro-dynamics (+-1 dB x drift)
      pan       equal-power, its own position x spread.
    Every random motion is a seeded SmoothRandom stream (voice, purpose): the same seed renders the
    same doubles. Transient preservation ducks every double by up to 100 % during an attack of the
    source (instant, 40 ms release): the original leads, the copies do not repeat the attack.
    Engine 0.2 reads the same source through SyncVoice (splices in phase, power-true crossfades); everything
    else, and engine 0.1 as a whole, is unchanged. Switching engines fades the doubles out and in (30 ms).
    Engine 0.3 makes the vibrato a pitch change of the voice instead of a movement of its delay: the delay stays within the
    splice window however slow and deep the modulation (30 cents at 0.01 Hz used to need 345 ms of line, and was cut), on
    a line long enough for 160 ms of delay with everything on top. Its splices carry the level across. */
class Doubler
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    /** midStream: audio has been running; a module switched on now fades its source into the empty line. */
    void setParameters (const StereoParameters& p, bool midStream = false) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return active; }

    /** Adds the doubles generated from (l, r) into (outL, outR). */
    void process (double l, double r, double& outL, double& outR) noexcept;

    [[nodiscard]] double duckGain() const noexcept { return duck; }
    [[nodiscard]] int voices() const noexcept { return numVoices; }

private:
    void reseed (std::uint32_t seed) noexcept;
    void firstEngine (double mix, bool quiet, double& sumL, double& sumR) noexcept;
    void secondEngine (bool tick, bool quiet, double& sumL, double& sumR) noexcept;
    [[nodiscard]] const SpliceSource& sourceInUse() const noexcept { return engine == DoublingEngine::V03 ? longSource : source; }

    double fs = 48000.0;
    bool active = false;
    int numVoices = 2;
    Interpolation interp = Interpolation::Hermite;
    StereoParameters params {};
    std::uint32_t appliedSeed = 0;

    DelayLine line;
    LineEntry entry;
    SourceEq eq;
    LinearSmoother mixGain;

    std::array<DoubleVoice, kMaxVoices> voice {};
    DoublingEngine engine = DoublingEngine::V02;
    bool engineChosen = false;
    SpliceSource source, longSource; // engine 0.2, engine 0.3
    std::array<SyncVoice, kMaxVoices> syncVoice {};
    std::array<double, kMaxVoices> outGainL {}, outGainR {}, slopeL {}, slopeR {};
    std::array<SmoothRandom, kMaxVoices> timingDrift {}, pitchDrift {}, levelDrift {};
    std::array<double, kMaxVoices> vibPhase {}, vibRateFactor {};
    std::array<LinearSmoother, kMaxVoices> voiceGain {};

    // transient preservation and splice points
    double envFast = 0.0, envSlow = 0.0, envPeak = 0.0, aFastUp = 0.0, aFastDown = 0.0, aSlow = 0.0, aPeak = 0.0;
    double duck = 1.0, aDuckAttack = 0.0, aDuckRelease = 0.0, attack = 0.0;
    static constexpr int kControl = 16;
    int controlCount = 0;
    std::array<double, kMaxVoices> panL {}, panR {};
};

} // namespace zygote::stereo
