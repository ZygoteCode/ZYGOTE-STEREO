#include "Parameters/ParameterLayout.h"

#include "DSP/VoiceDoubler/VoiceDoubler.h"

namespace zygote::params
{
using namespace juce;
using stereo::StereoParameters;

juce::String crossoverId (int k) { return "crossover" + String (k); }
juce::String bandWidthId (int k) { return "bandWidth" + String (k); }
juce::String bandMidId (int k) { return "bandMid" + String (k); }
juce::String bandSideId (int k) { return "bandSide" + String (k); }
juce::String bandSoloId (int k) { return "bandSolo" + String (k); }
juce::String bandMuteId (int k) { return "bandMute" + String (k); }
juce::String bandPanId (int k) { return "bandPan" + String (k); }
juce::String voiceLevelId (int k) { return "voiceLevel" + String (k); }
juce::String voicePanId (int k) { return "voicePan" + String (k); }
juce::String voiceDelayId (int k) { return "voiceDelay" + String (k); }
juce::String voiceDetuneId (int k) { return "voiceDetune" + String (k); }

bool isMonitoringParameter (const juce::String& parameterId)
{
    return parameterId == id::bypass || parameterId == id::monitor || parameterId == id::inputMode || parameterId == id::outputMode
           || parameterId == id::swapChannels || parameterId == id::speaker || parameterId == id::matchedBypass;
}

bool isExcludedFromPresets (const juce::String& parameterId)
{
    return isMonitoringParameter (parameterId) || parameterId == id::quality || parameterId == id::linearPhase || parameterId == id::ceilingOn
           || parameterId == id::ceiling || parameterId == id::limiterOn || parameterId == id::limiterCeiling || parameterId == id::limiterRelease;
}

float valueForOlderFile (const juce::RangedAudioParameter& parameter, int fileVersion)
{
    if (parameter.getParameterID() == id::engine && fileVersion < 3)
        return parameter.convertTo0to1 ((float) (int) stereo::EngineVersion::V02);
    if (parameter.getParameterID() == id::doublingEngine && fileVersion < 2)
        return parameter.convertTo0to1 ((float) (int) stereo::DoublingEngine::V01);
    return parameter.getDefaultValue();
}

namespace
{
    using Layout = AudioProcessorValueTreeState::ParameterLayout;
    using Formatter = std::function<String (float, int)>;

    String trimmed (float v, int decimals)
    {
        return String (v, decimals);
    }

    const Formatter dB = [] (float v, int) { return (v > 0.05f ? "+" : "") + trimmed (v, 1) + " dB"; };
    const Formatter pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    const Formatter signedPct = [] (float v, int) { return (v > 0.004f ? "+" : "") + String (roundToInt (v * 100.0f)) + " %"; };
    const Formatter hz = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; };
    const Formatter hzOff = [] (float v, int) { return v < 20.0f ? String ("Off") : (v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"); };
    const Formatter dBOff = [] (float v, int) { return v <= -59.9f ? String ("Off") : (v > 0.05f ? "+" : "") + trimmed (v, 1) + " dB"; };
    const Formatter dBTP = [] (float v, int) { return trimmed (v, 1) + " dBTP"; };
    const Formatter ms = [] (float v, int) { return String (v, v < 10.0f ? 1 : 0) + " ms"; };
    const Formatter cents = [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " ct"; };
    const Formatter deg = [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " deg"; };
    const Formatter rateHz = [] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; };
    const Formatter corr = [] (float v, int) { return (v > 0.004f ? "+" : "") + String (v, 2); };
    const Formatter balance = [] (float v, int) {
        const int p = roundToInt (std::abs (v) * 100.0f);
        return p == 0 ? String ("C") : String (p) + (v < 0 ? " L" : " R");
    };

    std::function<float (const String&)> numberParser (float scale = 1.0f)
    {
        return [scale] (const String& t) {
            const auto s = t.trim();
            if (s.equalsIgnoreCase ("off"))
                return 0.0f;
            float v = s.getFloatValue();
            if (s.containsIgnoreCase ("khz"))
                v *= 1000.0f;
            return v / scale;
        };
    }

    void addFloat (Layout& layout, const String& pid, const String& name, NormalisableRange<float> range, float def, Formatter fmt,
                   const String& label = {}, float parseScale = 1.0f, int since = 1)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid, since }, name, range, def,
                                                           AudioParameterFloatAttributes().withLabel (label).withStringFromValueFunction (fmt).withValueFromStringFunction (numberParser (parseScale))));
    }

    /** automatable false: switches that change the latency or the version of the engine, not something to play with. */
    void addBool (Layout& layout, const String& pid, const String& name, bool def, int since = 1, bool automatable = true)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { pid, since }, name, def, AudioParameterBoolAttributes().withAutomatable (automatable)));
    }

    void addChoice (Layout& layout, const String& pid, const String& name, const StringArray& choices, int def, int since = 1, bool automatable = true)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { pid, since }, name, choices, def, AudioParameterChoiceAttributes().withAutomatable (automatable)));
    }

    void addInt (Layout& layout, const String& pid, const String& name, int lo, int hi, int def)
    {
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { pid, 1 }, name, lo, hi, def));
    }

    NormalisableRange<float> skewed (float lo, float hi, float centre, float step = 0.0f)
    {
        NormalisableRange<float> r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    NormalisableRange<float> linear (float lo, float hi, float step = 0.0f) { return { lo, hi, step }; }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    Layout layout;
    const StereoParameters d;

    // Global
    addBool (layout, id::bypass, "Bypass", false);
    addFloat (layout, id::inputGain, "Input Gain", linear (-24.0f, 24.0f, 0.1f), 0.0f, dB, "dB");
    addFloat (layout, id::outputGain, "Output Gain", linear (-24.0f, 24.0f, 0.1f), 0.0f, dB, "dB");
    addFloat (layout, id::mix, "Mix", linear (0.0f, 1.0f, 0.001f), 1.0f, pct, "%", 100.0f);
    addChoice (layout, id::quality, "Quality", { "Eco", "Low Latency", "Balanced", "High", "Ultra" }, 2);
    addChoice (layout, id::routing, "Routing", { "Repair > Image > Shape > Double", "Repair > Double > Image > Shape", "Double > Repair > Image > Shape", "Parallel Doubles" }, 0);
    addChoice (layout, id::monitor, "Monitor", { "Stereo", "Mono", "Mid", "Side", "Left", "Right", "Delta", "Mono Delta" }, 0);
    addBool (layout, id::autoGain, "Auto Gain", false);
    addChoice (layout, id::inputMode, "Input Format", { "L/R", "M/S" }, 0);
    addChoice (layout, id::outputMode, "Output Format", { "L/R", "M/S" }, 0);
    addBool (layout, id::swapChannels, "Swap L/R", false);
    addBool (layout, id::ceilingOn, "Safety Clip", false);
    addFloat (layout, id::ceiling, "Ceiling", linear (-12.0f, 0.0f, 0.1f), (float) d.ceilingDb, dB, "dBFS");
    addChoice (layout, id::asceMode, "ASCE", { "Assist", "Auto" }, 0);

    // Spatial integrity
    addFloat (layout, id::integrity, "Integrity", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::correlationFloor, "Correlation Floor", linear (-1.0f, 0.6f, 0.01f), (float) d.correlationFloor, corr);
    addFloat (layout, id::monoBelow, "Mono Below", skewed (0.0f, 500.0f, 120.0f, 1.0f), 0.0f, hzOff, "Hz");
    addFloat (layout, id::monoAmount, "Mono Amount", linear (0.0f, 1.0f, 0.001f), 1.0f, pct, "%", 100.0f);
    addChoice (layout, id::monoMode, "Bass Mono Mode", { "Cut", "Fold" }, 0);

    // Imager
    addBool (layout, id::imagerOn, "Imager On", true);
    addFloat (layout, id::width, "Width", linear (0.0f, 2.0f, 0.001f), 1.0f, pct, "%", 100.0f);
    addChoice (layout, id::widthMode, "Width Mode", { "Classic", "Decorrelate", "Spectral", "Haas" }, 0);
    addFloat (layout, id::midGain, "Mid Gain", linear (-24.0f, 12.0f, 0.1f), 0.0f, dB, "dB");
    addFloat (layout, id::sideGain, "Side Gain", linear (-30.0f, 12.0f, 0.1f), 0.0f, dB, "dB");
    addFloat (layout, id::balance, "Balance", linear (-1.0f, 1.0f, 0.001f), 0.0f, balance, "", 100.0f);
    addFloat (layout, id::rotation, "Rotation", linear (-45.0f, 45.0f, 0.1f), 0.0f, deg, "deg");
    addFloat (layout, id::decorrelationLow, "Decorrelation Low Cut", skewed (40.0f, 2000.0f, 300.0f, 1.0f), (float) d.decorrelationLowHz, hz, "Hz");
    addFloat (layout, id::haasMax, "Haas Max Delay", linear (1.0f, 30.0f, 0.1f), (float) d.haasMaxMs, ms, "ms");
    addChoice (layout, id::bands, "Bands", { "1", "2", "3", "4", "6", "8" }, 0);
    for (int k = 1; k < stereo::kMaxBands; ++k)
        addFloat (layout, crossoverId (k), "Crossover " + String (k), skewed (30.0f, 18000.0f, 1000.0f, 1.0f), (float) d.crossoverHz[(std::size_t) (k - 1)], hz, "Hz");
    for (int k = 1; k <= stereo::kMaxBands; ++k)
    {
        addFloat (layout, bandWidthId (k), "Band " + String (k) + " Width", linear (0.0f, 2.0f, 0.001f), 1.0f, pct, "%", 100.0f);
        addFloat (layout, bandMidId (k), "Band " + String (k) + " Mid", linear (-24.0f, 12.0f, 0.1f), 0.0f, dB, "dB");
        addFloat (layout, bandSideId (k), "Band " + String (k) + " Side", linear (-30.0f, 12.0f, 0.1f), 0.0f, dB, "dB");
        addFloat (layout, bandPanId (k), "Band " + String (k) + " Pan", linear (-1.0f, 1.0f, 0.001f), 0.0f, balance, "", 100.0f);
        addBool (layout, bandSoloId (k), "Band " + String (k) + " Solo", false);
        addBool (layout, bandMuteId (k), "Band " + String (k) + " Mute", false);
    }
    addFloat (layout, id::transientCenter, "Transient Center", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::tailWidth, "Tail Width", linear (-1.0f, 1.0f, 0.001f), 0.0f, signedPct, "%", 100.0f);
    addFloat (layout, id::decorrelationGuard, "Transient Guard", linear (0.0f, 1.0f, 0.001f), (float) d.decorrelationGuard, pct, "%", 100.0f);

    // Repair
    addBool (layout, id::repairOn, "Repair On", false);
    addFloat (layout, id::balanceFix, "Balance Correction", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::centerRecovery, "Center Recovery", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::sideReduction, "Side Reduction", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::sideCeiling, "Side Ceiling", linear (-30.0f, 6.0f, 0.1f), (float) d.sideCeilingDb, dB, "dB");
    addChoice (layout, id::polarity, "Polarity", { "Off", "Auto", "Invert Left", "Invert Right" }, 0);
    addBool (layout, id::delayAlign, "Delay Align", false);

    // Shaper
    addBool (layout, id::shaperOn, "Shaper On", false);
    addFloat (layout, id::centerFocus, "Center Focus", linear (-1.0f, 1.0f, 0.001f), 0.0f, signedPct, "%", 100.0f);
    addFloat (layout, id::sideTilt, "Side Tilt", linear (-12.0f, 12.0f, 0.1f), 0.0f, dB, "dB");
    addFloat (layout, id::depth, "Depth", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f);
    addFloat (layout, id::position, "Position", linear (-1.0f, 1.0f, 0.001f), 0.0f, balance, "", 100.0f);

    // Doubler
    addBool (layout, id::doublerOn, "Doubler On", false);
    addInt (layout, id::doublerVoices, "Doubler Voices", 1, stereo::kMaxVoices, d.doublerVoices);
    addFloat (layout, id::doublerMix, "Doubler Mix", linear (0.0f, 1.0f, 0.001f), (float) d.doublerMix, pct, "%", 100.0f);
    addFloat (layout, id::doublerSpread, "Doubler Spread", linear (0.0f, 1.0f, 0.001f), (float) d.doublerSpread, pct, "%", 100.0f);
    addFloat (layout, id::doublerDetune, "Doubler Detune", linear (0.0f, 2.0f, 0.001f), 1.0f, pct, "%", 100.0f);
    addFloat (layout, id::doublerDelay, "Doubler Delay", linear (0.0f, 2.0f, 0.001f), 1.0f, pct, "%", 100.0f);
    addFloat (layout, id::doublerModRate, "Doubler Mod Rate", skewed (0.01f, 10.0f, 0.6f, 0.01f), (float) d.doublerModRateHz, rateHz, "Hz");
    addFloat (layout, id::doublerModDepth, "Doubler Mod Depth", linear (0.0f, 30.0f, 0.1f), (float) d.doublerModCents, cents, "ct");
    addFloat (layout, id::doublerDrift, "Doubler Drift", linear (0.0f, 1.0f, 0.001f), (float) d.doublerDrift, pct, "%", 100.0f);
    addFloat (layout, id::doublerTone, "Doubler Tone", linear (-1.0f, 1.0f, 0.001f), 0.0f, signedPct, "%", 100.0f);
    addFloat (layout, id::doublerHpf, "Doubler HPF", skewed (20.0f, 1000.0f, 150.0f, 1.0f), (float) d.doublerHpfHz, hz, "Hz");
    addFloat (layout, id::doublerAttack, "Doubler Attack Keep", linear (0.0f, 1.0f, 0.001f), (float) d.doublerAttack, pct, "%", 100.0f);
    addInt (layout, id::doublerSeed, "Doubler Seed", 1, 999, 1);
    for (int k = 1; k <= stereo::kMaxVoices; ++k)
    {
        const auto i = (std::size_t) (k - 1);
        addFloat (layout, voiceLevelId (k), "Voice " + String (k) + " Level", linear (-60.0f, 6.0f, 0.1f), (float) d.voiceLevelDb[i], dB, "dB");
        addFloat (layout, voicePanId (k), "Voice " + String (k) + " Pan", linear (-1.0f, 1.0f, 0.001f), (float) d.voicePan[i], balance, "", 100.0f);
        addFloat (layout, voiceDelayId (k), "Voice " + String (k) + " Delay", linear (0.0f, 80.0f, 0.1f), (float) d.voiceDelayMs[i], ms, "ms");
        addFloat (layout, voiceDetuneId (k), "Voice " + String (k) + " Detune", linear (-50.0f, 50.0f, 0.1f), (float) d.voiceDetuneCents[i], cents, "ct");
    }

    // Voice Doubler
    addBool (layout, id::vocalOn, "Voice Doubler On", false);
    StringArray styles;
    for (int s = 0; s < (int) stereo::VoiceStyle::Count; ++s)
        styles.add (stereo::voiceStyleProfile ((stereo::VoiceStyle) s).name);
    addChoice (layout, id::vocalStyle, "Voice Style", styles, (int) d.vocalStyle);
    addInt (layout, id::vocalVoices, "Voice Doubler Voices", 1, stereo::kMaxVoices, d.vocalVoices);
    addFloat (layout, id::vocalMix, "Voice Doubler Mix", linear (0.0f, 1.0f, 0.001f), (float) d.vocalMix, pct, "%", 100.0f);
    addFloat (layout, id::vocalSpread, "Voice Doubler Spread", linear (0.0f, 1.0f, 0.001f), (float) d.vocalSpread, pct, "%", 100.0f);
    addFloat (layout, id::vocalTiming, "Timing Variation", linear (0.0f, 1.0f, 0.001f), (float) d.vocalTiming, pct, "%", 100.0f);
    addFloat (layout, id::vocalPitch, "Pitch Variation", linear (0.0f, 1.0f, 0.001f), (float) d.vocalPitch, pct, "%", 100.0f);
    addFloat (layout, id::vocalTimbre, "Timbre Variation", linear (0.0f, 1.0f, 0.001f), (float) d.vocalTimbre, pct, "%", 100.0f);
    addFloat (layout, id::vocalConsonants, "Consonant Anchoring", linear (0.0f, 1.0f, 0.001f), (float) d.vocalConsonants, pct, "%", 100.0f);
    addFloat (layout, id::vocalBreaths, "Breath Control", linear (0.0f, 1.0f, 0.001f), (float) d.vocalBreaths, pct, "%", 100.0f);
    addBool (layout, id::vocalPhrase, "Phrase Aware", true);
    addFloat (layout, id::vocalHpf, "Voice Doubler HPF", skewed (20.0f, 1000.0f, 150.0f, 1.0f), (float) d.vocalHpfHz, hz, "Hz");
    addFloat (layout, id::vocalTone, "Voice Doubler Tone", linear (-1.0f, 1.0f, 0.001f), 0.0f, signedPct, "%", 100.0f);
    addInt (layout, id::vocalSeed, "Voice Doubler Seed", 1, 999, 1);
    addFloat (layout, id::vocalNotes, "Note Variation", linear (0.0f, 1.0f, 0.001f), (float) d.vocalNotes, pct, "%", 100.0f);

    // Motion
    addBool (layout, id::motionOn, "Motion On", false);
    addChoice (layout, id::motionMode, "Motion Mode", { "Auto-Pan", "Width LFO", "Rotation", "Tremolo" }, 0);
    addFloat (layout, id::motionRate, "Motion Rate", skewed (0.01f, 20.0f, 1.0f, 0.01f), (float) d.motionRateHz, rateHz, "Hz");
    addBool (layout, id::motionSync, "Motion Sync", false);
    addChoice (layout, id::motionDivision, "Motion Division", { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/4 T", "1/8 T", "1/4 D", "1/8 D" }, 4);
    addFloat (layout, id::motionDepth, "Motion Depth", linear (0.0f, 1.0f, 0.001f), (float) d.motionDepth, pct, "%", 100.0f);
    addChoice (layout, id::motionShape, "Motion Shape", { "Sine", "Triangle", "Saw", "Square", "Smooth Random", "Sample & Hold" }, 0);
    addFloat (layout, id::motionPhase, "Motion Phase", linear (0.0f, 360.0f, 1.0f), 0.0f, deg, "deg");

    // Added in 0.2, at the end: the parameters of 0.1 keep their positions.
    addFloat (layout, id::vocalVibrato, "Vibrato Variation", linear (0.0f, 1.0f, 0.001f), (float) d.vocalVibrato, pct, "%", 100.0f, 2);
    addChoice (layout, id::doublingEngine, "Doubling Engine", { "Engine 0.1", "Engine 0.2" }, (int) d.doublingEngine, 2);

    // Added in 0.3.
    addChoice (layout, id::engine, "Engine", { "Engine 0.2", "Engine 0.3" }, (int) d.engine, 3, false);
    addBool (layout, id::linearPhase, "Linear Phase", false, 3, false);
    addBool (layout, id::extractOn, "Center Extraction", false, 3, false);
    addFloat (layout, id::extractCenter, "Extracted Center", skewed (-60.0f, 12.0f, -9.0f, 0.1f), 0.0f, dBOff, "dB", 1.0f, 3);
    addFloat (layout, id::extractSides, "Extracted Sides", skewed (-60.0f, 12.0f, -9.0f, 0.1f), 0.0f, dBOff, "dB", 1.0f, 3);
    addFloat (layout, id::extractFocus, "Extraction Focus", linear (0.0f, 1.0f, 0.001f), (float) d.centreFocus, pct, "%", 100.0f, 3);
    addBool (layout, id::limiterOn, "Limiter", false, 3, false);
    addFloat (layout, id::limiterCeiling, "Limiter Ceiling", linear (-12.0f, 0.0f, 0.1f), (float) d.limiterCeilingDb, dBTP, "dBTP", 1.0f, 3);
    addFloat (layout, id::limiterRelease, "Limiter Release", skewed (20.0f, 1000.0f, 120.0f, 1.0f), (float) d.limiterReleaseMs, ms, "ms", 1.0f, 3);
    addChoice (layout, id::monoSlope, "Bass Mono Slope", { "12 dB/oct", "24 dB/oct", "48 dB/oct" }, (int) d.monoSlope, 3);
    addBool (layout, id::guardPerBand, "Guard Per Band", false, 3);
    addBool (layout, id::phaseAlign, "Phase Align", false, 3);
    addFloat (layout, id::doublerVanish, "Doubler Vanish In Mono", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f, 3);
    addFloat (layout, id::vocalVanish, "Voice Doubler Vanish In Mono", linear (0.0f, 1.0f, 0.001f), 0.0f, pct, "%", 100.0f, 3);
    addChoice (layout, id::speaker, "Speaker", { "Full Range", "Phone", "Club" }, 0, 3);
    addBool (layout, id::matchedBypass, "Matched Bypass", false, 3);
    return layout;
}

//==================================================================================================
ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& state)
{
    auto bind = [&] (const String& pid, void (*apply) (StereoParameters&, float, int), int index = 0) {
        auto* v = state.getRawParameterValue (pid);
        const auto* parameter = state.getParameter (pid);
        jassert (v != nullptr && parameter != nullptr);
        if (v != nullptr && parameter != nullptr)
            bindings.push_back ({ v, apply, index, parameter });
    };
    using P = StereoParameters;
    bind (id::bypass, [] (P& p, float v, int) { p.bypass = v >= 0.5f; });
    bind (id::inputGain, [] (P& p, float v, int) { p.inputGainDb = v; });
    bind (id::outputGain, [] (P& p, float v, int) { p.outputGainDb = v; });
    bind (id::mix, [] (P& p, float v, int) { p.mix = v; });
    bind (id::quality, [] (P& p, float v, int) { p.quality = (stereo::Quality) roundToInt (v); });
    bind (id::routing, [] (P& p, float v, int) { p.routing = (stereo::Routing) roundToInt (v); });
    bind (id::monitor, [] (P& p, float v, int) { p.monitor = (stereo::Monitor) roundToInt (v); });
    bind (id::autoGain, [] (P& p, float v, int) { p.autoGain = v >= 0.5f; });
    bind (id::inputMode, [] (P& p, float v, int) { p.inputMode = (stereo::ChannelMode) jlimit (0, 1, roundToInt (v)); });
    bind (id::outputMode, [] (P& p, float v, int) { p.outputMode = (stereo::ChannelMode) jlimit (0, 1, roundToInt (v)); });
    bind (id::swapChannels, [] (P& p, float v, int) { p.swapChannels = v >= 0.5f; });
    bind (id::ceilingOn, [] (P& p, float v, int) { p.ceilingOn = v >= 0.5f; });
    bind (id::ceiling, [] (P& p, float v, int) { p.ceilingDb = v; });
    bind (id::asceMode, [] (P& p, float v, int) { p.asce = (stereo::AsceMode) jlimit (0, 1, roundToInt (v)); });
    bind (id::integrity, [] (P& p, float v, int) { p.integrity = v; });
    bind (id::correlationFloor, [] (P& p, float v, int) { p.correlationFloor = v; });
    bind (id::monoBelow, [] (P& p, float v, int) { p.monoBelowHz = v < 20.0f ? 0.0 : (double) v; });
    bind (id::monoAmount, [] (P& p, float v, int) { p.monoBelowAmount = v; });
    bind (id::monoMode, [] (P& p, float v, int) { p.monoMode = (stereo::BassMonoMode) jlimit (0, 1, roundToInt (v)); });
    bind (id::imagerOn, [] (P& p, float v, int) { p.imagerOn = v >= 0.5f; });
    bind (id::width, [] (P& p, float v, int) { p.width = v; });
    bind (id::widthMode, [] (P& p, float v, int) { p.widthMode = (stereo::WidthMode) roundToInt (v); });
    bind (id::midGain, [] (P& p, float v, int) { p.midGainDb = v; });
    bind (id::sideGain, [] (P& p, float v, int) { p.sideGainDb = v; });
    bind (id::balance, [] (P& p, float v, int) { p.balance = v; });
    bind (id::rotation, [] (P& p, float v, int) { p.rotationDeg = v; });
    bind (id::decorrelationLow, [] (P& p, float v, int) { p.decorrelationLowHz = v; });
    bind (id::haasMax, [] (P& p, float v, int) { p.haasMaxMs = v; });
    bind (id::bands, [] (P& p, float v, int) { p.bands = kBandChoices[jlimit (0, 5, roundToInt (v))]; });
    for (int k = 1; k < stereo::kMaxBands; ++k)
        bind (crossoverId (k), [] (P& p, float v, int i) { p.crossoverHz[(std::size_t) i] = v; }, k - 1);
    for (int k = 1; k <= stereo::kMaxBands; ++k)
    {
        bind (bandWidthId (k), [] (P& p, float v, int i) { p.bandWidth[(std::size_t) i] = v; }, k - 1);
        bind (bandMidId (k), [] (P& p, float v, int i) { p.bandMidDb[(std::size_t) i] = v; }, k - 1);
        bind (bandSideId (k), [] (P& p, float v, int i) { p.bandSideDb[(std::size_t) i] = v; }, k - 1);
        bind (bandPanId (k), [] (P& p, float v, int i) { p.bandPan[(std::size_t) i] = v; }, k - 1);
        bind (bandSoloId (k), [] (P& p, float v, int i) { p.bandSolo[(std::size_t) i] = v >= 0.5f; }, k - 1);
        bind (bandMuteId (k), [] (P& p, float v, int i) { p.bandMute[(std::size_t) i] = v >= 0.5f; }, k - 1);
    }
    bind (id::transientCenter, [] (P& p, float v, int) { p.transientCenter = v; });
    bind (id::tailWidth, [] (P& p, float v, int) { p.tailWidth = v; });
    bind (id::decorrelationGuard, [] (P& p, float v, int) { p.decorrelationGuard = v; });
    bind (id::repairOn, [] (P& p, float v, int) { p.repairOn = v >= 0.5f; });
    bind (id::balanceFix, [] (P& p, float v, int) { p.balanceCorrection = v; });
    bind (id::centerRecovery, [] (P& p, float v, int) { p.centerRecovery = v; });
    bind (id::sideReduction, [] (P& p, float v, int) { p.sideReduction = v; });
    bind (id::sideCeiling, [] (P& p, float v, int) { p.sideCeilingDb = v; });
    bind (id::polarity, [] (P& p, float v, int) { p.polarity = (stereo::PolarityMode) roundToInt (v); });
    bind (id::delayAlign, [] (P& p, float v, int) { p.delayAlign = v >= 0.5f; });
    bind (id::shaperOn, [] (P& p, float v, int) { p.shaperOn = v >= 0.5f; });
    bind (id::centerFocus, [] (P& p, float v, int) { p.centerFocus = v; });
    bind (id::sideTilt, [] (P& p, float v, int) { p.sideTiltDb = v; });
    bind (id::depth, [] (P& p, float v, int) { p.depth = v; });
    bind (id::position, [] (P& p, float v, int) { p.position = v; });
    bind (id::doublerOn, [] (P& p, float v, int) { p.doublerOn = v >= 0.5f; });
    bind (id::doublerVoices, [] (P& p, float v, int) { p.doublerVoices = roundToInt (v); });
    bind (id::doublerMix, [] (P& p, float v, int) { p.doublerMix = v; });
    bind (id::doublerSpread, [] (P& p, float v, int) { p.doublerSpread = v; });
    bind (id::doublerDetune, [] (P& p, float v, int) { p.doublerDetuneScale = v; });
    bind (id::doublerDelay, [] (P& p, float v, int) { p.doublerDelayScale = v; });
    bind (id::doublerModRate, [] (P& p, float v, int) { p.doublerModRateHz = v; });
    bind (id::doublerModDepth, [] (P& p, float v, int) { p.doublerModCents = v; });
    bind (id::doublerDrift, [] (P& p, float v, int) { p.doublerDrift = v; });
    bind (id::doublerTone, [] (P& p, float v, int) { p.doublerTone = v; });
    bind (id::doublerHpf, [] (P& p, float v, int) { p.doublerHpfHz = v; });
    bind (id::doublerAttack, [] (P& p, float v, int) { p.doublerAttack = v; });
    bind (id::doublerSeed, [] (P& p, float v, int) { p.doublerSeed = (std::uint32_t) roundToInt (v); });
    for (int k = 1; k <= stereo::kMaxVoices; ++k)
    {
        bind (voiceLevelId (k), [] (P& p, float v, int i) { p.voiceLevelDb[(std::size_t) i] = v; }, k - 1);
        bind (voicePanId (k), [] (P& p, float v, int i) { p.voicePan[(std::size_t) i] = v; }, k - 1);
        bind (voiceDelayId (k), [] (P& p, float v, int i) { p.voiceDelayMs[(std::size_t) i] = v; }, k - 1);
        bind (voiceDetuneId (k), [] (P& p, float v, int i) { p.voiceDetuneCents[(std::size_t) i] = v; }, k - 1);
    }
    bind (id::vocalOn, [] (P& p, float v, int) { p.vocalOn = v >= 0.5f; });
    bind (id::vocalStyle, [] (P& p, float v, int) { p.vocalStyle = (stereo::VoiceStyle) jlimit (0, (int) stereo::VoiceStyle::Count - 1, roundToInt (v)); });
    bind (id::vocalVoices, [] (P& p, float v, int) { p.vocalVoices = roundToInt (v); });
    bind (id::vocalMix, [] (P& p, float v, int) { p.vocalMix = v; });
    bind (id::vocalSpread, [] (P& p, float v, int) { p.vocalSpread = v; });
    bind (id::vocalTiming, [] (P& p, float v, int) { p.vocalTiming = v; });
    bind (id::vocalPitch, [] (P& p, float v, int) { p.vocalPitch = v; });
    bind (id::vocalTimbre, [] (P& p, float v, int) { p.vocalTimbre = v; });
    bind (id::vocalConsonants, [] (P& p, float v, int) { p.vocalConsonants = v; });
    bind (id::vocalBreaths, [] (P& p, float v, int) { p.vocalBreaths = v; });
    bind (id::vocalPhrase, [] (P& p, float v, int) { p.vocalPhraseAware = v >= 0.5f; });
    bind (id::vocalHpf, [] (P& p, float v, int) { p.vocalHpfHz = v; });
    bind (id::vocalTone, [] (P& p, float v, int) { p.vocalTone = v; });
    bind (id::vocalSeed, [] (P& p, float v, int) { p.vocalSeed = (std::uint32_t) roundToInt (v); });
    bind (id::vocalNotes, [] (P& p, float v, int) { p.vocalNotes = v; });
    bind (id::vocalVibrato, [] (P& p, float v, int) { p.vocalVibrato = v; });
    bind (id::doublingEngine, [] (P& p, float v, int) { p.doublingEngine = (stereo::DoublingEngine) jlimit (0, 1, roundToInt (v)); });
    bind (id::motionOn, [] (P& p, float v, int) { p.motionOn = v >= 0.5f; });
    bind (id::motionMode, [] (P& p, float v, int) { p.motionMode = (stereo::MotionMode) roundToInt (v); });
    bind (id::motionRate, [] (P& p, float v, int) { p.motionRateHz = v; });
    bind (id::motionSync, [] (P& p, float v, int) { p.motionSync = v >= 0.5f; });
    bind (id::motionDivision, [] (P& p, float v, int) { p.motionBeats = kDivisionBeats[jlimit (0, 10, roundToInt (v))]; });
    bind (id::motionDepth, [] (P& p, float v, int) { p.motionDepth = v; });
    bind (id::motionShape, [] (P& p, float v, int) { p.motionShape = roundToInt (v); });
    bind (id::motionPhase, [] (P& p, float v, int) { p.motionPhaseDeg = v; });
    bind (id::engine, [] (P& p, float v, int) { p.engine = (stereo::EngineVersion) jlimit (0, 1, roundToInt (v)); });
    bind (id::linearPhase, [] (P& p, float v, int) { p.linearPhase = v >= 0.5f; });
    bind (id::extractOn, [] (P& p, float v, int) { p.centreOn = v >= 0.5f; });
    bind (id::extractCenter, [] (P& p, float v, int) { p.centreDb = v; });
    bind (id::extractSides, [] (P& p, float v, int) { p.sidesDb = v; });
    bind (id::extractFocus, [] (P& p, float v, int) { p.centreFocus = v; });
    bind (id::limiterOn, [] (P& p, float v, int) { p.limiterOn = v >= 0.5f; });
    bind (id::limiterCeiling, [] (P& p, float v, int) { p.limiterCeilingDb = v; });
    bind (id::limiterRelease, [] (P& p, float v, int) { p.limiterReleaseMs = v; });
    bind (id::monoSlope, [] (P& p, float v, int) { p.monoSlope = (stereo::BassSlope) jlimit (0, 2, roundToInt (v)); });
    bind (id::guardPerBand, [] (P& p, float v, int) { p.guardPerBand = v >= 0.5f; });
    bind (id::phaseAlign, [] (P& p, float v, int) { p.phaseAlign = v >= 0.5f; });
    bind (id::doublerVanish, [] (P& p, float v, int) { p.doublerVanish = v; });
    bind (id::vocalVanish, [] (P& p, float v, int) { p.vocalVanish = v; });
    bind (id::speaker, [] (P& p, float v, int) { p.speaker = (stereo::Speaker) jlimit (0, 2, roundToInt (v)); });
    bind (id::matchedBypass, [] (P& p, float v, int) { p.matchedBypass = v >= 0.5f; });
}

stereo::StereoParameters ParameterReader::read() const noexcept
{
    StereoParameters p;
    for (const auto& b : bindings)
        b.apply (p, b.value->load (std::memory_order_relaxed), b.index);
    return p;
}

stereo::StereoParameters ParameterReader::asHeld (const stereo::StereoParameters& settings) const
{
    StereoParameters p;
    const auto values = parameterValues (settings);
    for (const auto& b : bindings)
    {
        const auto pid = b.parameter->getParameterID();
        const auto it = std::find_if (values.begin(), values.end(), [&pid] (const ParameterValue& v) { return v.first == pid; });
        jassert (it != values.end());
        // As the host sets it and as the value tree reads it back: twice through the normalised range.
        auto through = [&b] (float x) { return b.parameter->convertFrom0to1 (b.parameter->convertTo0to1 (x)); };
        const auto range = b.parameter->getNormalisableRange().getRange();
        b.apply (p, through (through (range.clipValue (it != values.end() ? it->second : b.parameter->convertFrom0to1 (b.parameter->getDefaultValue())))), b.index);
    }
    return p;
}

std::vector<ParameterValue> parameterValues (const StereoParameters& p)
{
    std::vector<ParameterValue> v;
    v.reserve (200);
    auto put = [&v] (const String& pid, double value) { v.emplace_back (pid, (float) value); };
    auto flag = [&v] (const String& pid, bool on) { v.emplace_back (pid, on ? 1.0f : 0.0f); };
    auto choice = [&v] (const String& pid, auto value) { v.emplace_back (pid, (float) (int) value); };
    flag (id::bypass, p.bypass);
    put (id::inputGain, p.inputGainDb);
    put (id::outputGain, p.outputGainDb);
    put (id::mix, p.mix);
    choice (id::quality, p.quality);
    choice (id::routing, p.routing);
    choice (id::monitor, p.monitor);
    flag (id::autoGain, p.autoGain);
    choice (id::inputMode, p.inputMode);
    choice (id::outputMode, p.outputMode);
    flag (id::swapChannels, p.swapChannels);
    flag (id::ceilingOn, p.ceilingOn);
    put (id::ceiling, p.ceilingDb);
    choice (id::asceMode, p.asce);
    put (id::integrity, p.integrity);
    put (id::correlationFloor, p.correlationFloor);
    put (id::monoBelow, p.monoBelowHz);
    put (id::monoAmount, p.monoBelowAmount);
    choice (id::monoMode, p.monoMode);
    flag (id::imagerOn, p.imagerOn);
    put (id::width, p.width);
    choice (id::widthMode, p.widthMode);
    put (id::midGain, p.midGainDb);
    put (id::sideGain, p.sideGainDb);
    put (id::balance, p.balance);
    put (id::rotation, p.rotationDeg);
    put (id::decorrelationLow, p.decorrelationLowHz);
    put (id::haasMax, p.haasMaxMs);
    {
        int index = 0;
        for (int i = 0; i < numElementsInArray (kBandChoices); ++i)
            if (kBandChoices[i] <= p.bands)
                index = i;
        put (id::bands, index);
    }
    for (int k = 1; k < stereo::kMaxBands; ++k)
        put (crossoverId (k), p.crossoverHz[(std::size_t) (k - 1)]);
    for (int k = 1; k <= stereo::kMaxBands; ++k)
    {
        const auto i = (std::size_t) (k - 1);
        put (bandWidthId (k), p.bandWidth[i]);
        put (bandMidId (k), p.bandMidDb[i]);
        put (bandSideId (k), p.bandSideDb[i]);
        put (bandPanId (k), p.bandPan[i]);
        flag (bandSoloId (k), p.bandSolo[i]);
        flag (bandMuteId (k), p.bandMute[i]);
    }
    put (id::transientCenter, p.transientCenter);
    put (id::tailWidth, p.tailWidth);
    put (id::decorrelationGuard, p.decorrelationGuard);
    flag (id::repairOn, p.repairOn);
    put (id::balanceFix, p.balanceCorrection);
    put (id::centerRecovery, p.centerRecovery);
    put (id::sideReduction, p.sideReduction);
    put (id::sideCeiling, p.sideCeilingDb);
    choice (id::polarity, p.polarity);
    flag (id::delayAlign, p.delayAlign);
    flag (id::shaperOn, p.shaperOn);
    put (id::centerFocus, p.centerFocus);
    put (id::sideTilt, p.sideTiltDb);
    put (id::depth, p.depth);
    put (id::position, p.position);
    flag (id::doublerOn, p.doublerOn);
    put (id::doublerVoices, p.doublerVoices);
    put (id::doublerMix, p.doublerMix);
    put (id::doublerSpread, p.doublerSpread);
    put (id::doublerDetune, p.doublerDetuneScale);
    put (id::doublerDelay, p.doublerDelayScale);
    put (id::doublerModRate, p.doublerModRateHz);
    put (id::doublerModDepth, p.doublerModCents);
    put (id::doublerDrift, p.doublerDrift);
    put (id::doublerTone, p.doublerTone);
    put (id::doublerHpf, p.doublerHpfHz);
    put (id::doublerAttack, p.doublerAttack);
    put (id::doublerSeed, p.doublerSeed);
    for (int k = 1; k <= stereo::kMaxVoices; ++k)
    {
        const auto i = (std::size_t) (k - 1);
        put (voiceLevelId (k), p.voiceLevelDb[i]);
        put (voicePanId (k), p.voicePan[i]);
        put (voiceDelayId (k), p.voiceDelayMs[i]);
        put (voiceDetuneId (k), p.voiceDetuneCents[i]);
    }
    flag (id::vocalOn, p.vocalOn);
    choice (id::vocalStyle, p.vocalStyle);
    put (id::vocalVoices, p.vocalVoices);
    put (id::vocalMix, p.vocalMix);
    put (id::vocalSpread, p.vocalSpread);
    put (id::vocalTiming, p.vocalTiming);
    put (id::vocalPitch, p.vocalPitch);
    put (id::vocalTimbre, p.vocalTimbre);
    put (id::vocalConsonants, p.vocalConsonants);
    put (id::vocalBreaths, p.vocalBreaths);
    flag (id::vocalPhrase, p.vocalPhraseAware);
    put (id::vocalHpf, p.vocalHpfHz);
    put (id::vocalTone, p.vocalTone);
    put (id::vocalSeed, p.vocalSeed);
    put (id::vocalNotes, p.vocalNotes);
    put (id::vocalVibrato, p.vocalVibrato);
    choice (id::doublingEngine, p.doublingEngine);
    flag (id::motionOn, p.motionOn);
    choice (id::motionMode, p.motionMode);
    put (id::motionRate, p.motionRateHz);
    flag (id::motionSync, p.motionSync);
    {
        int index = 4;
        for (int i = 0; i < numElementsInArray (kDivisionBeats); ++i)
            if (std::abs (kDivisionBeats[i] - p.motionBeats) < std::abs (kDivisionBeats[index] - p.motionBeats))
                index = i;
        put (id::motionDivision, index);
    }
    put (id::motionDepth, p.motionDepth);
    put (id::motionShape, p.motionShape);
    put (id::motionPhase, p.motionPhaseDeg);
    choice (id::engine, p.engine);
    flag (id::linearPhase, p.linearPhase);
    flag (id::extractOn, p.centreOn);
    put (id::extractCenter, p.centreDb);
    put (id::extractSides, p.sidesDb);
    put (id::extractFocus, p.centreFocus);
    flag (id::limiterOn, p.limiterOn);
    put (id::limiterCeiling, p.limiterCeilingDb);
    put (id::limiterRelease, p.limiterReleaseMs);
    choice (id::monoSlope, p.monoSlope);
    flag (id::guardPerBand, p.guardPerBand);
    flag (id::phaseAlign, p.phaseAlign);
    put (id::doublerVanish, p.doublerVanish);
    put (id::vocalVanish, p.vocalVanish);
    choice (id::speaker, p.speaker);
    flag (id::matchedBypass, p.matchedBypass);
    return v;
}

} // namespace zygote::params
