#pragma once

#include "DSP/Analysis/DefectDetector.h"
#include "DSP/Analysis/Loudness.h"
#include "DSP/Analysis/StereoAnalyzer.h"
#include "DSP/Doubler/Doubler.h"
#include "DSP/Engine/Parameters.h"
#include "DSP/Monitoring/Monitor.h"
#include "DSP/Motion/Motion.h"
#include "DSP/Spatial/IntegrityGuard.h"
#include "DSP/StereoImager/Imager.h"
#include "DSP/StereoRepair/Repair.h"
#include "DSP/StereoShaper/Shaper.h"
#include "DSP/VoiceDoubler/VocalPerformer.h"
#include "DSP/VoiceDoubler/VoiceDoubler.h"

#include <array>
#include <atomic>

namespace zygote::stereo
{
/** What the engine publishes once per block for meters, the integrity report and the advisor. */
struct EngineTelemetry
{
    FieldStats input {}, output {};
    std::array<Defect, kNumDefects> defects {};
    float guardSideGainDb = 0.0f;        // correlation floor (MIG)
    bool bassMonoActive = false;
    float imagerDynamicGainDb = 0.0f;    // transient centre / tail width
    float repairSideReductionDb = 0.0f;
    float repairAlignmentMs = 0.0f;
    bool repairPolarityFlipped = false;
    std::array<float, 3> repairBalanceDb {};
    float doublerDuckDb = 0.0f;
    float vocalVoiced = 0.0f, vocalConsonant = 0.0f, vocalBreath = 0.0f;
    int vocalPhrase = 0;
    float motionLfo = 0.0f;
    float autoGainDb = 0.0f;
    float peakInL = 0.0f, peakInR = 0.0f, peakOutL = 0.0f, peakOutR = 0.0f;
    LoudnessReading loudnessIn {}, loudnessOut {};
    float truePeakOutDb = -120.0f;       // largest true peak of the block (4x interpolation)
    float ceilingReductionDb = 0.0f;     // largest gain reduction of the safety clip in the block
    bool bassFoldFromSide = false;       // Fold: the folded bass comes from the side (out-of-phase bass)
    float bassFoldMakeupDb = 0.0f;
    bool asceAuto = false;
    std::array<float, kNumDefects> autoAmount {}; // ASCE Auto: how far each correction is engaged (0..1)
};

/** ZSIA - ZYGOTE Spatial Intelligence Architecture, top level (docs/architecture/ZSIA.md).
    Owns every module and runs them in the selected topology (Routing), sample by sample, then the
    Spatial Integrity stage, the global mix, auto gain, output gain, monitoring and bypass.
    The analysers measure the input (after the input gain) and the output (before monitoring), so
    the report compares what came in with what goes out. Zero latency. Real-time safe: every buffer
    is allocated in prepare(); process() does not allocate, lock or block. */
class StereoEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset() noexcept;
    /** Audio thread, before process(). */
    void setParameters (const StereoParameters& p) noexcept;
    void setTransport (double bpm, double ppqPosition, bool playing) noexcept;
    /** Any thread: restarts the integrated loudness (input and output) at the next block. */
    void requestLoudnessReset() noexcept { loudnessReset.store (true); }
    /** Any thread: whether anybody reads the analysis (an open editor). Without a reader, and with ASCE in
        Assist, SPAE, the detections, loudness and true peak are skipped (they only feed the display and the
        suggestions): the meters measure while the editor is open. When analysis resumes the field
        statistics start afresh; the integrated loudness continues from where it stopped. */
    void setAnalysisWanted (bool wanted) noexcept { analysisWanted.store (wanted); }

    /** In place, stereo. */
    void process (float* left, float* right, int numSamples) noexcept;

    [[nodiscard]] const EngineTelemetry& telemetry() const noexcept { return tele; }
    [[nodiscard]] double sampleRate() const noexcept { return fs; }

    /** The parameters the modules run with: the user's, plus the corrections ASCE Auto has engaged. */
    [[nodiscard]] StereoParameters effectiveParameters() const noexcept;

private:
    void runChain (double& l, double& r, double dryL, double dryR) noexcept;
    void applyModules (const StereoParameters& p) noexcept;
    [[nodiscard]] bool chainIsIdentity() const noexcept;
    bool updateAuto (double dt) noexcept;

    double fs = 48000.0;

    bool prepared = false;
    bool streaming = false; // audio has been processed since prepare() or reset()
    StereoParameters params {};
    /** Settings that change what the chain is made of, not an amount: while audio runs they are swapped at the
        bottom of a short fade to the dry signal (8 ms down, 8 ms up). */
    struct Structure
    {
        Routing routing = Routing::Standard;
        Quality quality = Quality::Balanced;
        MotionMode motion = MotionMode::AutoPan;
        BassMonoMode monoMode = BassMonoMode::Cut;
        bool operator== (const Structure&) const = default;
    };
    [[nodiscard]] Structure wantedStructure() const noexcept { return { params.routing, params.quality, params.motionMode, params.monoMode }; }
    Structure structure {};
    LinearSmoother structureFade;
    StereoAnalyzer analyzerIn, analyzerOut;
    DefectDetector defects;
    Repair repair;
    Imager imager;
    Shaper shaper;
    Doubler doubler;
    VoiceDoubler vocal;       // ZVPI, engine 0.1
    VocalPerformer performer; // ZVPI, engine 0.2
    Motion motion;
    IntegrityGuard guard;
    MonitorStage monitor;
    LinearSmoother inputGain, outputGain, mix, bypassFade;
    LinearSmoother decodeInput, swapInput, encodeOutput, ceilingMix;
    double ceilingGain = 1.0, ceilingKnee = 1.0;
    LoudnessMeter loudIn, loudOut;
    TruePeakMeter truePeak;
    std::atomic<bool> loudnessReset { false };
    bool outputMirrorsInput = false; // the output analysers are idle while the chain is an identity
    std::atomic<bool> analysisWanted { true };
    bool analysisRunning = true;
    std::array<double, kNumDefects> autoAmount {}, autoHold {};
    bool guardActive = false;
    // auto gain: fold-down power of the dry and of the processed signal over 3 s
    double pDry = 0.0, pWet = 0.0, aAuto = 0.0, autoGain = 1.0, aAutoGain = 0.0;
    EngineTelemetry tele {};
};

} // namespace zygote::stereo
