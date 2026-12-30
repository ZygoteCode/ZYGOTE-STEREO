#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/Engine/Parameters.h"

#include <functional>
#include <vector>

namespace zygote::params
{
/** Stable parameter identifiers. NEVER rename or reuse an ID: hosts store automation and sessions
    by ID. The integer passed to juce::ParameterID is the version hint (1 = v0.1, 2 = v0.2, 3 = v0.3). */
namespace id
{
    // global
    inline constexpr const char* bypass = "bypass";
    inline constexpr const char* inputGain = "inputGain";
    inline constexpr const char* outputGain = "outputGain";
    inline constexpr const char* mix = "mix";
    inline constexpr const char* quality = "quality";
    inline constexpr const char* routing = "routing";
    inline constexpr const char* monitor = "monitor";
    inline constexpr const char* autoGain = "autoGain";
    inline constexpr const char* inputMode = "inputMode";
    inline constexpr const char* outputMode = "outputMode";
    inline constexpr const char* swapChannels = "swapChannels";
    inline constexpr const char* ceilingOn = "ceilingOn";
    inline constexpr const char* ceiling = "ceiling";
    inline constexpr const char* asceMode = "asceMode";
    // spatial integrity
    inline constexpr const char* integrity = "integrity";
    inline constexpr const char* correlationFloor = "correlationFloor";
    inline constexpr const char* monoBelow = "monoBelow";
    inline constexpr const char* monoAmount = "monoAmount";
    inline constexpr const char* monoMode = "monoMode";
    // imager
    inline constexpr const char* imagerOn = "imagerOn";
    inline constexpr const char* width = "width";
    inline constexpr const char* widthMode = "widthMode";
    inline constexpr const char* midGain = "midGain";
    inline constexpr const char* sideGain = "sideGain";
    inline constexpr const char* balance = "balance";
    inline constexpr const char* rotation = "rotation";
    inline constexpr const char* decorrelationLow = "decorrelationLow";
    inline constexpr const char* haasMax = "haasMax";
    inline constexpr const char* bands = "bands";
    inline constexpr const char* transientCenter = "transientCenter";
    inline constexpr const char* tailWidth = "tailWidth";
    inline constexpr const char* decorrelationGuard = "decorrelationGuard";
    // repair
    inline constexpr const char* repairOn = "repairOn";
    inline constexpr const char* balanceFix = "balanceFix";
    inline constexpr const char* centerRecovery = "centerRecovery";
    inline constexpr const char* sideReduction = "sideReduction";
    inline constexpr const char* sideCeiling = "sideCeiling";
    inline constexpr const char* polarity = "polarity";
    inline constexpr const char* delayAlign = "delayAlign";
    // shaper
    inline constexpr const char* shaperOn = "shaperOn";
    inline constexpr const char* centerFocus = "centerFocus";
    inline constexpr const char* sideTilt = "sideTilt";
    inline constexpr const char* depth = "depth";
    inline constexpr const char* position = "position";
    // doubler
    inline constexpr const char* doublerOn = "doublerOn";
    inline constexpr const char* doublerVoices = "doublerVoices";
    inline constexpr const char* doublerMix = "doublerMix";
    inline constexpr const char* doublerSpread = "doublerSpread";
    inline constexpr const char* doublerDetune = "doublerDetune";
    inline constexpr const char* doublerDelay = "doublerDelay";
    inline constexpr const char* doublerModRate = "doublerModRate";
    inline constexpr const char* doublerModDepth = "doublerModDepth";
    inline constexpr const char* doublerDrift = "doublerDrift";
    inline constexpr const char* doublerTone = "doublerTone";
    inline constexpr const char* doublerHpf = "doublerHpf";
    inline constexpr const char* doublerAttack = "doublerAttack";
    inline constexpr const char* doublerSeed = "doublerSeed";
    // voice doubler
    inline constexpr const char* vocalOn = "vocalOn";
    inline constexpr const char* vocalStyle = "vocalStyle";
    inline constexpr const char* vocalVoices = "vocalVoices";
    inline constexpr const char* vocalMix = "vocalMix";
    inline constexpr const char* vocalSpread = "vocalSpread";
    inline constexpr const char* vocalTiming = "vocalTiming";
    inline constexpr const char* vocalPitch = "vocalPitch";
    inline constexpr const char* vocalTimbre = "vocalTimbre";
    inline constexpr const char* vocalConsonants = "vocalConsonants";
    inline constexpr const char* vocalBreaths = "vocalBreaths";
    inline constexpr const char* vocalPhrase = "vocalPhrase";
    inline constexpr const char* vocalHpf = "vocalHpf";
    inline constexpr const char* vocalTone = "vocalTone";
    inline constexpr const char* vocalSeed = "vocalSeed";
    inline constexpr const char* vocalNotes = "vocalNotes";
    inline constexpr const char* vocalVibrato = "vocalVibrato";     // since 0.2
    // both doublers
    inline constexpr const char* doublingEngine = "doublingEngine"; // since 0.2
    // motion
    inline constexpr const char* motionOn = "motionOn";
    inline constexpr const char* motionMode = "motionMode";
    inline constexpr const char* motionRate = "motionRate";
    inline constexpr const char* motionSync = "motionSync";
    inline constexpr const char* motionDivision = "motionDivision";
    inline constexpr const char* motionDepth = "motionDepth";
    inline constexpr const char* motionShape = "motionShape";
    inline constexpr const char* motionPhase = "motionPhase";
    // since 0.3
    inline constexpr const char* engine = "engine";
    inline constexpr const char* linearPhase = "linearPhase";       // look-ahead stages: these three add latency
    inline constexpr const char* extractOn = "extractOn";
    inline constexpr const char* limiterOn = "limiterOn";
    inline constexpr const char* extractCenter = "extractCenter";
    inline constexpr const char* extractSides = "extractSides";
    inline constexpr const char* extractFocus = "extractFocus";
    inline constexpr const char* limiterCeiling = "limiterCeiling";
    inline constexpr const char* limiterRelease = "limiterRelease";
    inline constexpr const char* monoSlope = "monoSlope";
    inline constexpr const char* guardPerBand = "guardPerBand";
    inline constexpr const char* phaseAlign = "phaseAlign";
    inline constexpr const char* doublerVanish = "doublerVanish";
    inline constexpr const char* vocalVanish = "vocalVanish";
    inline constexpr const char* speaker = "speaker";
    inline constexpr const char* matchedBypass = "matchedBypass";
} // namespace id

/** Indexed parameters: crossover k (1-7), band k (1-8), voice k (1-8). */
juce::String crossoverId (int k);
juce::String bandWidthId (int k);
juce::String bandMidId (int k);
juce::String bandSideId (int k);
juce::String bandSoloId (int k);
juce::String bandMuteId (int k);
juce::String bandPanId (int k);
juce::String voiceLevelId (int k);
juce::String voicePanId (int k);
juce::String voiceDelayId (int k);
juce::String voiceDetuneId (int k);

/** Band-count choices (index -> bands). */
inline constexpr int kBandChoices[] = { 1, 2, 3, 4, 6, 8 };
/** Tempo divisions of the motion LFO (index -> cycle length in quarter notes). */
inline constexpr double kDivisionBeats[] = { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 1.5, 0.75 };

/** Version of the saved state layout (stored as an attribute; used to migrate old sessions). Preset files count the same
    way (schemaVersion). */
inline constexpr int kStateVersion = 3; // 1: v0.1, 2: v0.2 (doubling engine), 3: v0.3 (engine)

/** Normalised value for a parameter that a file does not contain, given the version of the file. New parameters take their
    default, with two exceptions, so that what an older version saved sounds as it did: a file of version 0.1 or 0.2 opens
    with engine 0.2, and one of version 0.1 with doubling engine 0.1 as well. */
float valueForOlderFile (const juce::RangedAudioParameter& parameter, int fileVersion);

/** Parameters presets neither store nor apply: bypass and the monitoring selector (listening
    choices), the quality mode (an engineering choice of CPU against precision), linear phase (of latency against
    phase), the input / output channel format and swap (a property of the session's wiring) and what protects the output
    (safety clip and limiter). */
bool isExcludedFromPresets (const juce::String& parameterId);
/** Monitoring and wiring switches (bypass and its level match, monitor, speaker, input / output format, swap): undo /
    redo and A/B leave them alone. */
bool isMonitoringParameter (const juce::String& parameterId);

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** A parameter and a value in its natural unit. */
using ParameterValue = std::pair<juce::String, float>;

/** The other way round: the value of every host parameter for these engine settings. ParameterReader gives the same settings back. */
std::vector<ParameterValue> parameterValues (const stereo::StereoParameters& settings);

/** Cached raw-value pointers, read once per audio block into the engine parameters (RT-safe). */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState& state);
    [[nodiscard]] stereo::StereoParameters read() const noexcept;
    /** The settings the engine would receive if the host were given these: every value on the steps and in the precision of its
        parameter. Any thread. */
    [[nodiscard]] stereo::StereoParameters asHeld (const stereo::StereoParameters& settings) const;

private:
    struct Binding
    {
        std::atomic<float>* value;
        void (*apply) (stereo::StereoParameters&, float, int);
        int index;
        const juce::RangedAudioParameter* parameter;
    };
    std::vector<Binding> bindings;
};

} // namespace zygote::params
