#pragma once

#include <array>
#include <cstdint>

namespace zygote::stereo
{
/** Quality modes (docs/dsp/engine.md): interpolation of the modulated delays and design of the decorrelators. None adds
    latency; Eco and Low Latency shorten the centre extraction, which has one of its own. */
enum class Quality
{
    Eco = 0,
    LowLatency,
    Balanced,
    High,
    Ultra
};

/** Width strategies of the imager (docs/dsp/imager.md). */
enum class WidthMode
{
    Classic = 0,     // S' = w S
    Decorrelate,     // S' = S + (w - 1) c AP(M_hp): widens mono sources, mono fold-down unchanged
    Spectral,        // as Decorrelate, amount rising with frequency (none in the bass)
    Haas             // interchannel delay (widest, not mono-safe: comb filter in mono)
};

/** Processing topologies (docs/dsp/engine.md). */
enum class Routing
{
    Standard = 0,    // Repair > Imager > Shaper > Doublers > Motion
    DoubleThenImage, // Repair > Doublers > Imager > Shaper > Motion (the doubles are imaged too)
    DoubleFirst,     // Doublers > Repair > Imager > Shaper > Motion
    ParallelDoubles  // Doublers fed from the dry input, mixed after the imaging chain
};

/** Monitoring outputs (docs/dsp/monitoring.md). */
enum class Monitor
{
    Stereo = 0,
    Mono,
    Mid,
    Side,
    Left,
    Right,
    Delta,
    MonoDelta
};

enum class PolarityMode
{
    Off = 0,
    Auto,
    InvertLeft,
    InvertRight
};

enum class MotionMode
{
    AutoPan = 0,
    WidthLfo,
    Rotation,
    Tremolo
};

/** Channel format of the input or of the output: left/right, or mid/side (left channel = M, right = S,
    orthonormal: L = (M + S)/sqrt2, R = (M - S)/sqrt2). Used for M/S microphone recordings and M/S buses. */
enum class ChannelMode
{
    LeftRight = 0,
    MidSide
};

/** Bass mono (Integrity): Cut removes the side below the frequency (the mono fold-down is unchanged,
    the stereo loses the side energy); Fold folds the low band into the centre keeping its energy,
    taking the side when the bass is mostly out of phase (docs/dsp/integrity.md). */
enum class BassMonoMode
{
    Cut = 0,
    Fold
};

/** ASCE (Adaptive Spatial Correction Engine): Assist proposes corrections (applied by the user);
    Auto applies them by itself while the detection lasts (docs/architecture/ZSIA.md). */
enum class AsceMode
{
    Assist = 0,
    Auto
};

/** Sound of the two doublers. V01 is the engine of version 0.1, kept bit for bit: sessions and presets made
    with it open with it. V02 (docs/dsp/doubler.md, docs/dsp/voice_doubler.md) splices in phase, and gives the
    voice doubles their own notes. */
enum class DoublingEngine
{
    V01 = 0,
    V02,
    V03 // not a choice of its own: the doublers of EngineVersion::V03
};

/** Sound of the modules. V02: version 0.2, kept bit for bit (its sessions and presets open with it; the doublers follow
    DoublingEngine). V03 (docs/dsp/engine.md, "Versions"): lighter decorrelator with look-ahead, crossovers that switch
    without a notch, voice doubles with a steadier level and a vibrato of their own, phase-matched Shaper, continuous
    Motion, loudness-matched auto gain, detections that do not depend on the host's block size. */
enum class EngineVersion
{
    V02 = 0,
    V03
};

/** Slope of the bass mono crossover (Linkwitz-Riley 2, 4, 8). */
enum class BassSlope
{
    Db12 = 0,
    Db24,
    Db48
};

/** Loudspeaker simulated after the monitor selection (docs/dsp/monitoring.md): never in the exported sound by mistake,
    because it is switched off with the monitor. */
enum class Speaker
{
    Full = 0,
    Phone, // one small loudspeaker: mono, no bass
    Club   // mono subwoofer, stereo tops
};

/** Voice Doubler styles (docs/dsp/voice_doubler.md, table of style profiles). */
enum class VoiceStyle
{
    TightDouble = 0,
    NaturalDouble,
    WideDouble,
    IntimateDouble,
    SoftBacking,
    PopDouble,
    RockDouble,
    ThickVocal,
    ChoirLike,
    SubtleEnsemble,
    AggressiveEnsemble,
    CinematicVocal,
    StereoLayer,
    ArtificialDoubleTracking,
    CreativePitchDouble,
    Count
};

inline constexpr int kMaxBands = 8;
inline constexpr int kMaxVoices = 8;

/** Every user parameter of the engine, in engineering units. Defaults are an exact identity:
    with them the engine outputs its input unchanged (bit for bit). */
struct StereoParameters
{
    // Global
    bool bypass = false;
    double inputGainDb = 0.0, outputGainDb = 0.0;
    double mix = 1.0;                       // 0..1, dry/wet of the whole chain
    Quality quality = Quality::Balanced;
    Routing routing = Routing::Standard;
    Monitor monitor = Monitor::Stereo;
    bool autoGain = false;                  // slow loudness match of the output to the input
    ChannelMode inputMode = ChannelMode::LeftRight, outputMode = ChannelMode::LeftRight;
    bool swapChannels = false;              // left and right exchanged at the input
    bool ceilingOn = false;                 // output safety: soft clip towards the ceiling
    double ceilingDb = -0.3;                // -12..0 dBFS
    AsceMode asce = AsceMode::Assist;
    DoublingEngine doublingEngine = DoublingEngine::V02; // read by engine version 0.2 only
    EngineVersion engine = EngineVersion::V03;
    bool matchedBypass = false;             // the bypassed signal plays at the loudness of the processed one
    Speaker speaker = Speaker::Full;

    // Look-ahead (each adds latency while it is on; everything else has none)
    bool linearPhase = false;               // crossovers of the imager's bands, of the bass mono and of the repair
    bool centreOn = false;                  // centre extraction
    double centreDb = 0.0, sidesDb = 0.0;   // -60 (silent) .. 12
    double centreFocus = 0.5;               // 0..1
    bool limiterOn = false;                 // true-peak limiter
    double limiterCeilingDb = -1.0;         // -12..0 dBTP
    double limiterReleaseMs = 120.0;        // 10..1000

    // Spatial Integrity (MIG)
    double integrity = 0.0;                 // 0..1, side limiting towards the correlation floor
    double correlationFloor = -0.1;         // -1..0.6
    double monoBelowHz = 0.0;               // 0 = off, else 20..500 Hz: side removed below
    double monoBelowAmount = 1.0;           // 0..1
    BassMonoMode monoMode = BassMonoMode::Cut;
    BassSlope monoSlope = BassSlope::Db24;
    bool guardPerBand = false;              // the correlation floor holds in every band, not only in the sum

    // Imager
    bool imagerOn = true;
    double width = 1.0;                     // 0..2
    WidthMode widthMode = WidthMode::Classic;
    double midGainDb = 0.0, sideGainDb = 0.0;
    double balance = 0.0;                   // -1..1
    double rotationDeg = 0.0;               // -45..45
    double decorrelationLowHz = 250.0;      // decorrelated widening starts above this
    double haasMaxMs = 12.0;                // Haas width at w = 2
    int bands = 1;                          // 1..8 (1 = broadband only)
    std::array<double, kMaxBands - 1> crossoverHz { 120.0, 400.0, 1200.0, 3000.0, 6000.0, 10000.0, 14000.0 };
    std::array<double, kMaxBands> bandWidth { 1, 1, 1, 1, 1, 1, 1, 1 };       // 0..2
    std::array<double, kMaxBands> bandMidDb {};                               // -12..12
    std::array<double, kMaxBands> bandSideDb {};                              // -24..12
    std::array<double, kMaxBands> bandPan {};                                 // -1..1, balance of each band
    std::array<bool, kMaxBands> bandSolo {}, bandMute {};
    double transientCenter = 0.0;           // 0..1: side lowered during attacks
    double tailWidth = 0.0;                 // -1..1: side raised (+) or lowered (-) while the sound decays
    double decorrelationGuard = 0.5;        // 0..1: decorrelated widening lowered on attacks (less smearing)

    // Repair
    bool repairOn = false;
    double balanceCorrection = 0.0;         // 0..1, re-centres the coherent image (per band)
    double centerRecovery = 0.0;            // 0..1, removes the mid-coherent part of the side
    double sideReduction = 0.0;             // 0..1, side compression above the ceiling
    double sideCeilingDb = -6.0;            // side-to-mid ratio where the reduction starts
    PolarityMode polarity = PolarityMode::Off;
    bool delayAlign = false;                // estimates and removes an interchannel delay (<= 5 ms)
    bool phaseAlign = false;                // delay, polarity and phase aligned at every frequency

    // Shaper
    bool shaperOn = false;
    double centerFocus = 0.0;               // -1..1
    double sideTiltDb = 0.0;                // -12..12, side tilt around 1 kHz
    double depth = 0.0;                     // 0..1, decorrelated early pattern in the side
    double position = 0.0;                  // -1..1, moves the centre (mid pan)

    // Doubler (ZVDA)
    bool doublerOn = false;
    int doublerVoices = 2;                  // 1..8
    double doublerMix = 0.5;                // 0..1, level of the doubles
    double doublerSpread = 0.8;             // 0..1
    double doublerDetuneScale = 1.0;        // 0..2, scales the voices' static detune
    double doublerDelayScale = 1.0;         // 0..2, scales the voices' delays
    double doublerModRateHz = 0.4, doublerModCents = 0.0;   // periodic vibrato off: a periodic LFO reads as chorus (research/vocal_doubling)
    double doublerDrift = 0.3;              // 0..1, natural variation
    double doublerTone = 0.0;               // -1..1 darker / brighter doubles
    double doublerHpfHz = 120.0;
    double doublerAttack = 0.5;             // 0..1, transient preservation (doubles ducked on attacks)
    double doublerVanish = 0.0;             // 0..1: the doubles leave the mono fold-down (1 = entirely)
    std::uint32_t doublerSeed = 1;
    std::array<double, kMaxVoices> voiceLevelDb { 0, 0, -1, -1, -2, -2, -3, -3 };
    std::array<double, kMaxVoices> voicePan { -0.8, 0.8, -0.45, 0.45, -1.0, 1.0, -0.2, 0.2 };
    std::array<double, kMaxVoices> voiceDelayMs { 14, 21, 11, 27, 18, 33, 24, 12 }; // >= 10 ms: shorter reads as comb / flanging (research/vocal_doubling)
    std::array<double, kMaxVoices> voiceDetuneCents { -7, 6, -11, 10, -4, 4, -14, 13 };

    // Voice Doubler (ZVPI)
    bool vocalOn = false;
    VoiceStyle vocalStyle = VoiceStyle::NaturalDouble;
    int vocalVoices = 2;                    // 1..8
    double vocalMix = 0.5;
    double vocalSpread = 0.8;
    double vocalTiming = 0.5;               // 0..1 scales the style's timing variation
    double vocalPitch = 0.5;                // 0..1 scales the style's pitch variation
    double vocalTimbre = 0.3;               // 0..1 per-voice spectral variation
    double vocalConsonants = 0.6;           // 0..1 consonant anchoring (doubled consonants tamed)
    double vocalBreaths = 0.5;              // 0..1 breaths kept out of the doubles
    bool vocalPhraseAware = true;           // new variation per phrase, changed in the pauses
    double vocalNotes = 0.5;                // 0..1 new pitch offset per sung syllable (note), on top of the phrase's
    double vocalVibrato = 0.5;              // 0..1 how independent the doubles' vibrato is (engine 0.2)
    double vocalVanish = 0.0;               // 0..1, as doublerVanish
    double vocalHpfHz = 150.0;
    double vocalTone = 0.0;
    std::uint32_t vocalSeed = 1;

    // Motion
    bool motionOn = false;
    MotionMode motionMode = MotionMode::AutoPan;
    double motionRateHz = 0.5;
    bool motionSync = false;
    double motionBeats = 1.0;               // cycle length in quarter notes when synced
    double motionDepth = 0.5;               // 0..1
    int motionShape = 0;                    // LfoShape
    double motionPhaseDeg = 0.0;            // offset (and right-channel offset for tremolo)

    bool operator== (const StereoParameters&) const = default;
};

/** The doubling engine that plays with these settings. */
[[nodiscard]] inline DoublingEngine doublingEngineOf (const StereoParameters& p) noexcept
{
    return p.engine == EngineVersion::V03 ? DoublingEngine::V03 : p.doublingEngine;
}

} // namespace zygote::stereo
