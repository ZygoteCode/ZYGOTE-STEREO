#pragma once

#include "DSP/Engine/Parameters.h"

#include <cstdlib>
#include <cstring>
#include <string>

namespace zygote::tools
{
/** Applies one "key=value" setting to the engine parameters. Keys are the plug-in parameter IDs
    (Source/Parameters/ParameterLayout.h); values are in the engine's units (width 0..2, gains in dB,
    percentages as 0..1, choices as their index). Returns false for an unknown key. */
inline bool applySetting (stereo::StereoParameters& p, const std::string& key, const std::string& text)
{
    const double v = std::atof (text.c_str());
    const int i = (int) std::lround (v);
    const bool b = v >= 0.5;
    auto indexed = [&key] (const char* prefix, int& index) {
        const size_t n = std::strlen (prefix);
        if (key.size() <= n || key.compare (0, n, prefix) != 0)
            return false;
        index = std::atoi (key.c_str() + n) - 1;
        return index >= 0 && index < 8;
    };
    int k = 0;
    using namespace stereo;
    if (key == "bypass") p.bypass = b;
    else if (key == "inputGain") p.inputGainDb = v;
    else if (key == "outputGain") p.outputGainDb = v;
    else if (key == "mix") p.mix = v;
    else if (key == "quality") p.quality = (Quality) i;
    else if (key == "routing") p.routing = (Routing) i;
    else if (key == "monitor") p.monitor = (Monitor) i;
    else if (key == "autoGain") p.autoGain = b;
    else if (key == "inputMode") p.inputMode = (ChannelMode) i;
    else if (key == "outputMode") p.outputMode = (ChannelMode) i;
    else if (key == "swapChannels") p.swapChannels = b;
    else if (key == "ceilingOn") p.ceilingOn = b;
    else if (key == "ceiling") p.ceilingDb = v;
    else if (key == "asceMode") p.asce = (AsceMode) i;
    else if (key == "monoMode") p.monoMode = (BassMonoMode) i;
    else if (key == "decorrelationGuard") p.decorrelationGuard = v;
    else if (key == "vocalNotes") p.vocalNotes = v;
    else if (key == "vocalVibrato") p.vocalVibrato = v;
    else if (key == "doublingEngine") p.doublingEngine = (DoublingEngine) i;
    else if (key == "engine") p.engine = (EngineVersion) i;
    else if (key == "linearPhase") p.linearPhase = b;
    else if (key == "matchedBypass") p.matchedBypass = b;
    else if (key == "speaker") p.speaker = (Speaker) i;
    else if (key == "extractOn") p.centreOn = b;
    else if (key == "extractCenter") p.centreDb = v;
    else if (key == "extractSides") p.sidesDb = v;
    else if (key == "extractFocus") p.centreFocus = v;
    else if (key == "limiterOn") p.limiterOn = b;
    else if (key == "limiterCeiling") p.limiterCeilingDb = v;
    else if (key == "limiterRelease") p.limiterReleaseMs = v;
    else if (key == "monoSlope") p.monoSlope = (BassSlope) i;
    else if (key == "guardPerBand") p.guardPerBand = b;
    else if (key == "phaseAlign") p.phaseAlign = b;
    else if (key == "doublerVanish") p.doublerVanish = v;
    else if (key == "vocalVanish") p.vocalVanish = v;
    else if (key == "integrity") p.integrity = v;
    else if (key == "correlationFloor") p.correlationFloor = v;
    else if (key == "monoBelow") p.monoBelowHz = v < 20.0 ? 0.0 : v;
    else if (key == "monoAmount") p.monoBelowAmount = v;
    else if (key == "imagerOn") p.imagerOn = b;
    else if (key == "width") p.width = v;
    else if (key == "widthMode") p.widthMode = (WidthMode) i;
    else if (key == "midGain") p.midGainDb = v;
    else if (key == "sideGain") p.sideGainDb = v;
    else if (key == "balance") p.balance = v;
    else if (key == "rotation") p.rotationDeg = v;
    else if (key == "decorrelationLow") p.decorrelationLowHz = v;
    else if (key == "haasMax") p.haasMaxMs = v;
    else if (key == "bands") p.bands = i;
    else if (key == "transientCenter") p.transientCenter = v;
    else if (key == "tailWidth") p.tailWidth = v;
    else if (key == "repairOn") p.repairOn = b;
    else if (key == "balanceFix") p.balanceCorrection = v;
    else if (key == "centerRecovery") p.centerRecovery = v;
    else if (key == "sideReduction") p.sideReduction = v;
    else if (key == "sideCeiling") p.sideCeilingDb = v;
    else if (key == "polarity") p.polarity = (PolarityMode) i;
    else if (key == "delayAlign") p.delayAlign = b;
    else if (key == "shaperOn") p.shaperOn = b;
    else if (key == "centerFocus") p.centerFocus = v;
    else if (key == "sideTilt") p.sideTiltDb = v;
    else if (key == "depth") p.depth = v;
    else if (key == "position") p.position = v;
    else if (key == "doublerOn") p.doublerOn = b;
    else if (key == "doublerVoices") p.doublerVoices = i;
    else if (key == "doublerMix") p.doublerMix = v;
    else if (key == "doublerSpread") p.doublerSpread = v;
    else if (key == "doublerDetune") p.doublerDetuneScale = v;
    else if (key == "doublerDelay") p.doublerDelayScale = v;
    else if (key == "doublerModRate") p.doublerModRateHz = v;
    else if (key == "doublerModDepth") p.doublerModCents = v;
    else if (key == "doublerDrift") p.doublerDrift = v;
    else if (key == "doublerTone") p.doublerTone = v;
    else if (key == "doublerHpf") p.doublerHpfHz = v;
    else if (key == "doublerAttack") p.doublerAttack = v;
    else if (key == "doublerSeed") p.doublerSeed = (std::uint32_t) i;
    else if (key == "vocalOn") p.vocalOn = b;
    else if (key == "vocalStyle") p.vocalStyle = (VoiceStyle) i;
    else if (key == "vocalVoices") p.vocalVoices = i;
    else if (key == "vocalMix") p.vocalMix = v;
    else if (key == "vocalSpread") p.vocalSpread = v;
    else if (key == "vocalTiming") p.vocalTiming = v;
    else if (key == "vocalPitch") p.vocalPitch = v;
    else if (key == "vocalTimbre") p.vocalTimbre = v;
    else if (key == "vocalConsonants") p.vocalConsonants = v;
    else if (key == "vocalBreaths") p.vocalBreaths = v;
    else if (key == "vocalPhrase") p.vocalPhraseAware = b;
    else if (key == "vocalHpf") p.vocalHpfHz = v;
    else if (key == "vocalTone") p.vocalTone = v;
    else if (key == "vocalSeed") p.vocalSeed = (std::uint32_t) i;
    else if (key == "motionOn") p.motionOn = b;
    else if (key == "motionMode") p.motionMode = (MotionMode) i;
    else if (key == "motionRate") p.motionRateHz = v;
    else if (key == "motionSync") p.motionSync = b;
    else if (key == "motionBeats") p.motionBeats = v;
    else if (key == "motionDepth") p.motionDepth = v;
    else if (key == "motionShape") p.motionShape = i;
    else if (key == "motionPhase") p.motionPhaseDeg = v;
    else if (indexed ("crossover", k)) { if (k < 7) p.crossoverHz[(std::size_t) k] = v; }
    else if (indexed ("bandWidth", k)) p.bandWidth[(std::size_t) k] = v;
    else if (indexed ("bandMid", k)) p.bandMidDb[(std::size_t) k] = v;
    else if (indexed ("bandSide", k)) p.bandSideDb[(std::size_t) k] = v;
    else if (indexed ("bandPan", k)) p.bandPan[(std::size_t) k] = v;
    else if (indexed ("bandSolo", k)) p.bandSolo[(std::size_t) k] = b;
    else if (indexed ("bandMute", k)) p.bandMute[(std::size_t) k] = b;
    else if (indexed ("voiceLevel", k)) p.voiceLevelDb[(std::size_t) k] = v;
    else if (indexed ("voicePan", k)) p.voicePan[(std::size_t) k] = v;
    else if (indexed ("voiceDelay", k)) p.voiceDelayMs[(std::size_t) k] = v;
    else if (indexed ("voiceDetune", k)) p.voiceDetuneCents[(std::size_t) k] = v;
    else
        return false;
    return true;
}

} // namespace zygote::tools
