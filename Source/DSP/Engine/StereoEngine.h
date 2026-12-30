#pragma once

#include "DSP/Analysis/DefectDetector.h"
#include "DSP/Analysis/Loudness.h"
#include "DSP/Analysis/LoudnessMatch.h"
#include "DSP/Analysis/StereoAnalyzer.h"
#include "DSP/Assistant/Watch.h"
#include "DSP/Centre/CentreExtractor.h"
#include "DSP/Doubler/Doubler.h"
#include "DSP/Engine/Parameters.h"
#include "DSP/Limiter/TruePeakLimiter.h"
#include "DSP/Monitoring/Monitor.h"
#include "DSP/Monitoring/Speaker.h"
#include "DSP/Motion/Motion.h"
#include "DSP/Spatial/IntegrityGuard.h"
#include "DSP/Spatial/IntegrityStage.h"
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
    int latencySamples = 0;              // latency of the stages now in the path
    float limiterReductionDb = 0.0f;     // true-peak limiter, largest of the block
    float centreShare = 0.0f;            // power of the extracted centre against the whole (0..1)
    bool guardPerBand = false;
    std::array<float, IntegrityStage::kGuardBands> guardBandGainDb {};
    bool phaseAlignOn = false;
    PhaseAligner::Report phaseAlignment {};
    float bypassMatchDb = 0.0f;          // gain of the bypassed signal (loudness-matched bypass)
};

/** ZSIA - ZYGOTE Spatial Intelligence Architecture, top level (docs/architecture/ZSIA.md).
    Owns every module and runs them in the selected topology (Routing), sample by sample, then the
    Spatial Integrity stage, the global mix, auto gain, output gain, monitoring and bypass.
    The analysers measure the input (after the input gain) and the output (before monitoring), so
    the report compares what came in with what goes out. Real-time safe: every buffer is allocated in prepare(); process()
    does not allocate, lock or block.
    Latency: none, unless one of the look-ahead stages is on (centre extraction, linear-phase crossovers, true-peak
    limiter); latencyFor() tells how much. The dry signal, the parallel doubles, the bypassed signal and the reference of
    the difference monitors are delayed to match.
    Changes of structure. What the chain is made of changes behind a fade (Structure): to the dry signal if the latency
    stays the same, to silence if it does not, because then the timeline itself moves. */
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
    /** Audio thread: the assistant's eye on the mono fold-down, fed with the input and with the output before monitoring. It only looks. */
    [[nodiscard]] assistant::FoldWatch& foldWatch() noexcept { return watch; }
    [[nodiscard]] double sampleRate() const noexcept { return fs; }
    /** Latency in samples with these settings, at the prepared sample rate. */
    [[nodiscard]] int latencyFor (const StereoParameters& p) const noexcept { return latencyOf (structureOf (p)).total; }

    /** The parameters the modules run with: the user's, plus the corrections ASCE Auto has engaged. */
    [[nodiscard]] StereoParameters effectiveParameters() const noexcept;

private:
    /** Settings that change what the chain is made of, not an amount. */
    struct Structure
    {
        Routing routing = Routing::Standard;
        Quality quality = Quality::Balanced;
        MotionMode motion = MotionMode::AutoPan;
        BassMonoMode monoMode = BassMonoMode::Cut;
        EngineVersion engine = EngineVersion::V03;
        BassSlope monoSlope = BassSlope::Db24;
        bool newGuard = true;     // IntegrityStage instead of the IntegrityGuard of version 0.2
        int linearBands = 0;      // imager bands with linear-phase crossovers
        bool linearBass = false, centre = false, limiter = false;
        bool operator== (const Structure&) const = default;
    };
    struct Latency
    {
        int centre = 0, imager = 0, guard = 0, limiter = 0, chain = 0, total = 0; // chain: up to the mix
    };
    [[nodiscard]] static Structure structureOf (const StereoParameters& p) noexcept;
    [[nodiscard]] Latency latencyOf (const Structure& s) const noexcept;
    void adopt (const Structure& s, bool heard) noexcept;
    void stepSwap() noexcept;
    void shutWhatChanges (const Structure& next) noexcept;
    /** How far a change of structure has got. The output fades to the dry signal, or to silence if the latency changes (Closing).
        The points inside the chain whose signal is about to jump are shut (Emptying): a jump there would come back out of the
        delay lines behind it, the doubles' above all, when the output has long returned. The new structure takes over, and
        long responses are computed block by block (Loading). The points open again, and what is late arrives (Filling). */
    enum class Swap
    {
        None,
        Closing,
        Emptying,
        Loading,
        Filling
    };

    struct Peaks
    {
        float inL = 0.0f, inR = 0.0f, outL = 0.0f, outR = 0.0f;
    };
    /** Nothing but the chain and two fixed gains between input and output: the usual case, and the cheap one. */
    [[nodiscard]] bool isPlain() const noexcept;
    void runPlain (float* left, float* right, int numSamples, bool analyse, Peaks& peaks) noexcept;
    /** Every stage, faded or not. Both paths do the same arithmetic, sample for sample. */
    void runFull (float* left, float* right, int numSamples, bool analyse, Peaks& peaks) noexcept;
    void runGuard (double& l, double& r) noexcept;
    void runChain (double& l, double& r, double dryL, double dryR) noexcept;
    void applyModules (const StereoParameters& p, bool glide, bool background = false) noexcept;
    [[nodiscard]] bool chainIsIdentity() const noexcept;
    bool updateAuto (double dt) noexcept;
    void controlTick (bool analyse) noexcept;

    /** Two samples per step in a ring: the input and the raw input, for everything that must wait for the latency. */
    class PairLine
    {
    public:
        void prepare (int maxDelay)
        {
            int size = 16;
            while (size < maxDelay + 1)
                size <<= 1;
            data.assign ((std::size_t) size, Pair());
            write = 0;
        }
        void reset() noexcept { std::fill (data.begin(), data.end(), Pair()); }
        void push (Pair x) noexcept
        {
            write = (write + 1) & (int) (data.size() - 1);
            data[(std::size_t) write] = x;
        }
        [[nodiscard]] Pair at (int delay) const noexcept { return data[(std::size_t) ((write - delay) & (int) (data.size() - 1))]; }

    private:
        std::vector<Pair> data;
        int write = 0;
    };

    double fs = 48000.0;

    bool prepared = false;
    bool streaming = false; // audio has been processed since prepare() or reset()
    StereoParameters params {};
    Structure structure {};
    Latency latency {};
    PairLine inputLine, rawLine;
    Swap swap = Swap::None;
    int waiting = 0, filling = 0; // samples left until the look-ahead stages play, and until what is late has arrived
    LinearSmoother structureFade; // 1: the processed signal, 0: the dry one
    LinearSmoother latencyGate;   // output level around a change of latency
    LinearSmoother gateCentre, gateImager, gateDoubles; // after the centre extractor, after the imager, in and out of the doubles
    double openImager = 1.0, openDoubles = 1.0;         // their levels at this sample
    StereoAnalyzer analyzerIn, analyzerOut;
    DefectDetector defects;
    Repair repair;
    Imager imager;
    Shaper shaper;
    Doubler doubler;
    VoiceDoubler vocal;       // ZVPI, engine 0.1
    VocalPerformer performer; // ZVPI, engine 0.2
    Motion motion;
    IntegrityGuard guard;     // version 0.2
    IntegrityStage integrity; // version 0.3
    CentreExtractor centre;
    TruePeakLimiter limiter;
    SpeakerStage speaker;
    LoudnessMatch autoMatch, bypassMatch;
    double bypassGain = 1.0;
    LinearSmoother dryMatch;  // 1: the dry signal of the mix has the phase of the crossovers; 0 at Mix 0 %: the exact input
    MonitorStage monitor;
    LinearSmoother inputGain, outputGain, mix, bypassFade;
    LinearSmoother decodeInput, swapInput, encodeOutput, ceilingMix;
    double ceilingGain = 1.0, ceilingKnee = 1.0;
    LoudnessMeter loudIn, loudOut;
    TruePeakMeter truePeak;
    assistant::FoldWatch watch;
    std::atomic<bool> loudnessReset { false };
    bool outputMirrorsInput = false; // the output analysers are idle while the chain is an identity
    std::atomic<bool> analysisWanted { true };
    bool analysisRunning = true;
    std::array<double, kNumDefects> autoAmount {}, autoHold {};
    bool guardActive = false;
    bool identity = false;    // the chain does nothing: the output analysis mirrors the input's
    int controlCount = 0, controlPeriod = 480;
    double clipReduction = 1.0, limiterGain = 1.0;
    // auto gain: fold-down power of the dry and of the processed signal over 3 s
    double pDry = 0.0, pWet = 0.0, aAuto = 0.0, autoGain = 1.0, aAutoGain = 0.0;
    EngineTelemetry tele {};
};

} // namespace zygote::stereo
