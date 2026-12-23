#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/Engine/StereoEngine.h"
#include "Parameters/ParameterLayout.h"

#include <vector>

namespace zygote
{
/** Adaptive Spatial Control Engine, assisted mode (ASCE, docs/architecture/ZSIA.md section 4).
    Reads the detections and the field statistics, and proposes changes with the reason for each;
    nothing is applied until the user presses APPLY (one undoable step). The rules are explicit and
    few: every suggestion names the measurement that triggered it. */
struct Suggestion
{
    juce::String text;                                  // what was measured and what is proposed
    std::vector<std::pair<juce::String, float>> changes; // parameter id -> value in natural units
};

inline std::vector<Suggestion> advise (const stereo::EngineTelemetry& t, juce::AudioProcessorValueTreeState& s)
{
    using stereo::DefectType;
    std::vector<Suggestion> out;
    auto value = [&s] (const char* pid) { return s.getRawParameterValue (pid)->load(); };
    auto active = [&t] (DefectType d) { return t.defects[(std::size_t) d].active; };

    if (active (DefectType::PolarityInverted) && value (params::id::polarity) < 0.5f)
        out.push_back ({ "Correlation " + juce::String (t.input.slowCorrelation, 2) + ": one channel looks inverted. Repair polarity: Auto.",
                         { { params::id::repairOn, 1.0f }, { params::id::polarity, 1.0f } } });
    else if (active (DefectType::PhaseProblem) && value (params::id::delayAlign) < 0.5f && value (params::id::phaseAlign) < 0.5f)
        out.push_back ({ "Negative correlation (" + juce::String (t.input.slowCorrelation, 2) + "): align the phase of the channels and keep a correlation floor.",
                         { { params::id::repairOn, 1.0f }, { params::id::phaseAlign, 1.0f }, { params::id::integrity, 0.5f }, { params::id::correlationFloor, 0.0f } } });
    if (active (DefectType::LowFrequencySide) && value (params::id::monoBelow) < 20.0f)
    {
        // An out-of-phase bass (negative low-band correlation) would be deleted by a plain cut: fold it.
        const bool outOfPhase = t.input.slowBands[0].correlation < -0.2f;
        out.push_back ({ "Side energy in the bass (S/M " + juce::String (t.input.slowBands[0].widthDb, 1) + " dB below 150 Hz"
                             + (outOfPhase ? juce::String (", correlation ") + juce::String (t.input.slowBands[0].correlation, 2) + "): bass mono 120 Hz, Fold (keeps the energy)."
                                           : juce::String ("): mono below 120 Hz.")),
                         { { params::id::monoBelow, 120.0f }, { params::id::monoAmount, 1.0f }, { params::id::monoMode, outOfPhase ? 1.0f : 0.0f } } });
    }
    if (active (DefectType::Imbalance) && value (params::id::balanceFix) < 0.05f)
        out.push_back ({ "Coherent image off centre by " + juce::String (std::abs (t.input.slowBalanceDb), 1) + " dB: balance correction 60 %.",
                         { { params::id::repairOn, 1.0f }, { params::id::balanceFix, 0.6f } } });
    if (active (DefectType::ExcessiveSide) && value (params::id::integrity) < 0.05f)
        out.push_back ({ "Side louder than mid (" + juce::String (t.input.slowWidthDb, 1) + " dB): integrity guard 50 %, floor 0.",
                         { { params::id::integrity, 0.5f }, { params::id::correlationFloor, 0.0f } } });
    if (active (DefectType::MonoCancellation))
    {
        if (juce::roundToInt (value (params::id::widthMode)) == (int) stereo::WidthMode::Haas)
            out.push_back ({ "The Haas width loses mono fold-down: switch to Decorrelate (mono-safe).", { { params::id::widthMode, 1.0f } } });
        else
            out.push_back ({ "The processing loses mono fold-down: integrity guard 60 %, per band.", { { params::id::integrity, 0.6f }, { params::id::guardPerBand, 1.0f } } });
    }
    if (t.input.slowWidthDb < -30.0f && t.input.slowLevelDb > -60.0f && value (params::id::width) > 1.05f
        && juce::roundToInt (value (params::id::widthMode)) == (int) stereo::WidthMode::Classic)
        out.push_back ({ "Mono source: Classic width has no side to widen. Use Decorrelate (keeps the mono fold-down).", { { params::id::widthMode, 1.0f } } });
    // Mono loudness gap made by the processing (BS.1770 does not see it: stereo and mono fold-down compared).
    {
        const float gapIn = t.loudnessIn.monoShortTerm - t.loudnessIn.shortTerm, gapOut = t.loudnessOut.monoShortTerm - t.loudnessOut.shortTerm;
        if (t.loudnessOut.shortTerm > -60.0f && gapOut < gapIn - 2.0f && value (params::id::integrity) < 0.05f && ! active (DefectType::MonoCancellation))
            out.push_back ({ "The mono fold-down is " + juce::String (gapIn - gapOut, 1) + " dB quieter (vs stereo) than at the input: integrity guard 50 %, floor 0.1.",
                             { { params::id::integrity, 0.5f }, { params::id::correlationFloor, 0.1f } } });
    }
    if (t.truePeakOutDb > 0.0f && value (params::id::limiterOn) < 0.5f && value (params::id::ceilingOn) < 0.5f)
        out.push_back ({ "True peak " + juce::String (t.truePeakOutDb, 1) + " dBTP at the output: limiter at -1 dBTP (adds 2 ms of latency).",
                         { { params::id::limiterOn, 1.0f }, { params::id::limiterCeiling, -1.0f } } });
    if (active (DefectType::OverDecorrelated))
        out.push_back ({ "Output correlation near 0 with side ~ mid: the width may read artificial. Width -20 %.",
                         { { params::id::width, juce::jmax (1.0f, value (params::id::width) - 0.2f) } } });
    return out;
}

} // namespace zygote
