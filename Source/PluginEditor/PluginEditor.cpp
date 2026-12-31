#include "PluginEditor/PluginEditor.h"

#include "PluginProcessor/PluginProcessor.h"

namespace zygote
{
namespace
{
    using namespace params;
    using ui::Role;
    namespace c = ui::colours;

    const char* kPageNames[] = { "ASSISTANT", "IMAGER", "BANDS", "PAN / SOLO", "REPAIR", "SHAPER", "DOUBLER", "VOICES", "VOICE DOUBLER", "MOTION", "LOOKAHEAD", "GLOBAL" };
    const char* kViewNames[] = { "BANDS", "M/S", "L/R", "PAN MAP" };
} // namespace

ui::Knob& ZygoteStereoEditor::knob (std::vector<std::unique_ptr<ui::Knob>>& list, const juce::String& pid, const juce::String& name,
                                    ui::Role role, const juce::String& tip)
{
    list.push_back (std::make_unique<ui::Knob> (processor.getValueTreeState(), pid.toRawUTF8(), name, role, tip));
    return *list.back();
}

ZygoteStereoEditor::ZygoteStereoEditor (ZygoteStereoProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      presetBar (p.getPresetManager(), p.getValueTreeState(),
                 [this] {
                     for (auto* prm : processor.getParameters())
                         if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
                             if (! isExcludedFromPresets (r->getParameterID()))
                                 r->setValueNotifyingHost (r->getDefaultValue());
                 }),
      quality (p.getValueTreeState(), id::quality, "Quality",
               "Interpolation of the modulated delays and decorrelator sections (more sections: less colouration "
               "of each channel when widening). Eco: Hermite, 12. Low Latency and Balanced: Hermite, 20. High: "
               "Lagrange 6-point, 28. Ultra: Lagrange 8-point, 32 (engine 0.3: 8 sections, 12 from Balanced up). No mode "
               "adds latency; the CPU cost of each is in the manual."),
      monitor (p.getValueTreeState(), id::monitor, id::speaker,
               "Listen to the stereo output, its mono fold-down, the side only, one channel, or the delta (what the "
               "plug-in adds or removes). Phone: mono, no bass, a small loudspeaker. Club: one subwoofer signal below "
               "100 Hz, stereo above. Not saved in presets."),
      bypass (p.getValueTreeState(), id::bypass, "BYPASS", "Click-free bypass (20 ms crossfade). At equal loudness with MATCHED BYPASS (GLOBAL page)."),
      widthMode (p.getValueTreeState(), id::widthMode, "Width Mode",
                 "Classic: side gain. Decorrelate: adds a decorrelated copy of the mid to the side (widens mono sources, "
                 "mono fold-down unchanged). Spectral: the same, only above 300 Hz and stronger in the treble. Haas: "
                 "interchannel delay, the widest and the only one that changes the mono fold-down."),
      routing (p.getValueTreeState(), id::routing, "Routing",
               "Order of the modules. Doubles can be generated after the imaging, before it (so they are imaged too), "
               "first of all, or in parallel from the dry input."),
      autoGain (p.getValueTreeState(), id::autoGain, "AUTO GAIN",
                "Keeps the output as loud as the input: K-weighted loudness of both channels over 3 s, as in LUFS meters "
                "(engine 0.2: power of the mono fold-down). Compare at equal level."),
      assistantPanel (p.getAssistant())
{
    auto& s = p.getValueTreeState();

    // Header controls.
    presetBar.onEditBegin = [this] { processor.getEditHistory().beginAction(); };
    presetBar.onEditEnd = [this] { processor.getEditHistory().endAction(); };
    undoButton.setTooltip ("Undo (Ctrl+Z). A preset, an A/B switch or a suggestion applied is one step.");
    redoButton.setTooltip ("Redo (Ctrl+Shift+Z or Ctrl+Y).");
    undoButton.onClick = [this] { processor.getEditHistory().undo(); refreshHistoryButtons(); };
    redoButton.onClick = [this] { processor.getEditHistory().redo(); refreshHistoryButtons(); };
    for (auto* b : { &slotA, &slotB })
    {
        b->setTooltip ("A/B compare: two complete settings; quality and monitoring are shared. Saved with the session.");
        b->setColour (juce::TextButton::buttonOnColourId, c::accent.withAlpha (0.55f));
    }
    slotA.onClick = [this] { processor.getEditHistory().selectSlot (0); refreshHistoryButtons(); };
    slotB.onClick = [this] { processor.getEditHistory().selectSlot (1); refreshHistoryButtons(); };
    copySlot.onClick = [this] { processor.getEditHistory().copyToOtherSlot(); refreshHistoryButtons(); };
    for (juce::Component* comp : std::initializer_list<juce::Component*> { &presetBar, &undoButton, &redoButton, &slotA, &slotB, &copySlot,
                                                                           &quality, &monitor, &bypass })
        addAndMakeVisible (comp);

    // Analysis.
    for (juce::Component* comp : std::initializer_list<juce::Component*> { &scope, &correlation, &levels, &bandView, &history, &report })
        addAndMakeVisible (comp);
    addChildComponent (spectrum);
    for (int i = 0; i < 4; ++i)
    {
        auto& v = viewButtons[(size_t) i];
        v.setButtonText (kViewNames[i]);
        v.setClickingTogglesState (true);
        v.setRadioGroupId (0x5f1e);
        v.setColour (juce::TextButton::buttonOnColourId, c::accent.withAlpha (0.55f));
        v.setTooltip (i == 0 ? "Width, correlation and mono change of six analysis bands."
                      : i == 1 ? "Spectra of mid and side, output and input (grey)."
                      : i == 2 ? "Spectra of left and right, output and input (grey)."
                               : "Where each frequency sits (L-C-R), how decorrelated it is (blob width) and whether it is lost in "
                                 "mono (red). Grey rings: the input.");
        v.onClick = [this, i] { if (viewButtons[(size_t) i].getToggleState()) setAnalysisView (i); };
        addAndMakeVisible (v);
    }
    scopeL.resize (4096);
    scopeR.resize (4096);
    scopeInL.resize (4096);
    scopeInR.resize (4096);
    for (auto* v : { &specL, &specR, &specInL, &specInR })
        v->resize ((size_t) ZygoteStereoProcessor::kSpectrumCapacity);

    assistTitle.setText ("ASSIST", juce::dontSendNotification);
    assistTitle.setColour (juce::Label::textColourId, c::textMuted);
    assistTitle.setFont (ui::font (11.0f, true));
    addAndMakeVisible (assistTitle);
    addChildComponent (assistantPanel);
    for (int i = 0; i < 3; ++i)
    {
        suggestionText[(size_t) i].setColour (juce::Label::textColourId, c::textSecondary);
        suggestionText[(size_t) i].setFont (ui::font (12.0f));
        suggestionText[(size_t) i].setMinimumHorizontalScale (0.7f);
        applyButton[(size_t) i].setButtonText ("APPLY");
        applyButton[(size_t) i].setTooltip ("Applies this suggestion (one undoable step).");
        applyButton[(size_t) i].onClick = [this, i] {
            if (i >= (int) suggestions.size())
                return;
            const EditHistory::ScopedAction edit (&processor.getEditHistory());
            for (const auto& [pid, v] : suggestions[(size_t) i].changes)
                if (auto* prm = processor.getValueTreeState().getParameter (pid))
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            suggestionTick = 1000; // refresh at once
        };
        addAndMakeVisible (suggestionText[(size_t) i]);
        addAndMakeVisible (applyButton[(size_t) i]);
    }

    // Main row.
    knob (mainKnobs, id::width, "Width", Role::Imager, "Stereo width: 0 % mono, 100 % unchanged, 200 % twice the side (or the strategy's maximum).");
    knob (mainKnobs, id::midGain, "Center", Role::Imager, "Mid (centre) gain.");
    knob (mainKnobs, id::sideGain, "Side", Role::Imager, "Side gain.");
    knob (mainKnobs, id::integrity, "Integrity", Role::Integrity,
          "Mono Integrity Guardian: how far the side is limited so that the output correlation stays above the floor "
          "(per band with GUARD PER BAND, GLOBAL page).");
    knob (mainKnobs, id::correlationFloor, "Corr Floor", Role::Integrity, "Lowest output correlation the guard allows (with Integrity at 100 %).");
    knob (mainKnobs, id::monoBelow, "Mono Below", Role::Integrity, "Below this frequency the side is removed (bass mono). Off at the minimum.");
    knob (mainKnobs, id::monoAmount, "Mono Amt", Role::Integrity, "How much of the side below the Mono Below frequency is removed.");
    knob (mainKnobs, id::mix, "Mix", Role::Neutral, "Dry / processed balance of the whole plug-in.");
    knob (mainKnobs, id::outputGain, "Output", Role::Neutral, "Output gain.");
    knob (mainKnobs, id::inputGain, "Input", Role::Neutral, "Input gain.");
    for (auto& k : mainKnobs)
        addAndMakeVisible (*k);
    addAndMakeVisible (widthMode);
    addAndMakeVisible (routing);
    addAndMakeVisible (autoGain);

    // Pages.
    auto on = [&s] (const char* pid) { return s.getRawParameterValue (pid)->load() > 0.5f; };
    auto makePage = [&] (Page pg, const char* enableId, const juce::String& title, Role role, const juce::String& tip, int columns) {
        auto panel = std::make_unique<ui::ModulePanel> (s, enableId, title, role, tip);
        panel->setColumns (columns);
        addChildComponent (*panel);
        pages[(size_t) pg] = std::move (panel);
    };
    auto cell = [&] (Page pg, juce::Component& comp) { pages[(size_t) pg]->addCell (comp); };
    auto addKnob = [&] (Page pg, const juce::String& pid, const juce::String& name, Role role, const juce::String& tip) {
        cell (pg, knob (pageKnobs, pid, name, role, tip));
    };
    auto addChoice = [&] (Page pg, const char* pid, const juce::String& name, const juce::String& tip) {
        pageChoices.push_back (std::make_unique<ui::ChoiceBox> (s, pid, name, tip));
        cell (pg, *pageChoices.back());
    };
    auto addToggle = [&] (Page pg, const char* pid, const juce::String& name, const juce::String& tip) {
        pageToggles.push_back (std::make_unique<ui::Toggle> (s, pid, name, tip));
        cell (pg, *pageToggles.back());
    };

    makePage (Page::Imager, id::imagerOn, "IMAGER", Role::Imager, "Width, mid/side, balance, rotation, dynamic width.", 8);
    addKnob (Page::Imager, id::balance, "Balance", Role::Imager, "Left/right balance (unity at centre).");
    addKnob (Page::Imager, id::rotation, "Rotation", Role::Imager, "Rotates the image (L/R rotation): moves it without narrowing it.");
    addKnob (Page::Imager, id::transientCenter, "Attack Ctr", Role::Imager, "Keeps attacks centred: the side is lowered during transients of the mid.");
    addKnob (Page::Imager, id::tailWidth, "Tail Width", Role::Imager, "Widens (+) or narrows (-) the side while the sound decays.");
    addKnob (Page::Imager, id::decorrelationLow, "Decor Low", Role::Imager, "Decorrelate mode: the decorrelated widening starts above this frequency.");
    addKnob (Page::Imager, id::haasMax, "Haas Max", Role::Imager, "Haas mode: interchannel delay at 200 % width.");
    addKnob (Page::Imager, id::decorrelationGuard, "Trans Guard", Role::Imager,
             "Decorrelate and Spectral: the decorrelated widening is lowered on attacks (the decorrelator would smear "
             "them), so the width goes to the sustained sound.");
    addChoice (Page::Imager, id::bands, "Bands", "Number of bands of the multiband imager (BANDS page).");

    makePage (Page::Bands, id::imagerOn, "BANDS", Role::Imager, "Per-band width, mid and side (Linkwitz-Riley crossovers, phase-compensated).", 16);
    addChoice (Page::Bands, id::bands, "Bands", "Number of bands.");
    for (int k = 1; k < stereo::kMaxBands; ++k)
        addKnob (Page::Bands, crossoverId (k), "X" + juce::String (k), Role::Imager, "Crossover " + juce::String (k) + " (used when Bands > " + juce::String (k) + ").");
    for (int k = 1; k <= stereo::kMaxBands; ++k)
        addKnob (Page::Bands, bandWidthId (k), "W" + juce::String (k), Role::Imager, "Width of band " + juce::String (k) + ".");
    for (int k = 1; k <= stereo::kMaxBands; ++k)
        addKnob (Page::Bands, bandMidId (k), "M" + juce::String (k), Role::Imager, "Mid gain of band " + juce::String (k) + ".");
    for (int k = 1; k <= stereo::kMaxBands; ++k)
        addKnob (Page::Bands, bandSideId (k), "S" + juce::String (k), Role::Imager, "Side gain of band " + juce::String (k) + ".");

    makePage (Page::BandPan, id::imagerOn, "PAN / SOLO", Role::Imager,
              "Position of each band (frequency-dependent placement) and band solo / mute.", stereo::kMaxBands);
    for (int k = 1; k <= stereo::kMaxBands; ++k)
    {
        auto& pan = knob (pageKnobs, bandPanId (k), "Pan " + juce::String (k), Role::Imager,
                          "Balance of band " + juce::String (k) + ": moves that frequency range left or right.");
        pageToggles.push_back (std::make_unique<ui::Toggle> (s, bandSoloId (k).toRawUTF8(), "SOLO", "Listen to band " + juce::String (k) + " only."));
        auto& solo = *pageToggles.back();
        pageToggles.push_back (std::make_unique<ui::Toggle> (s, bandMuteId (k).toRawUTF8(), "MUTE", "Silence band " + juce::String (k) + "."));
        auto& mute = *pageToggles.back();
        stackCells.push_back (std::make_unique<ui::StackCell> (solo, mute));
        auto& toggles = *stackCells.back();
        stackCells.push_back (std::make_unique<ui::StackCell> (pan, toggles, 0.62f));
        cell (Page::BandPan, *stackCells.back());
    }

    makePage (Page::Repair, id::repairOn, "REPAIR", Role::Repair, "Stereo repair and rebalance.", 6);
    addKnob (Page::Repair, id::balanceFix, "Rebalance", Role::Repair, "Brings the coherent image back to the centre, per band (evenly spread ambience does not move it).");
    addKnob (Page::Repair, id::centerRecovery, "Center Rec", Role::Repair, "Moves the side content that is coherent with the mid back to the centre; ambience is kept.");
    addKnob (Page::Repair, id::sideReduction, "Side Reduce", Role::Repair, "Side compression above the ceiling (ratio up to 4:1).");
    addKnob (Page::Repair, id::sideCeiling, "Side Ceiling", Role::Repair, "Side-to-mid ratio above which the side is reduced.");
    addChoice (Page::Repair, id::polarity, "Polarity", "Invert one channel, or Auto: inverts the right channel while the input correlation stays below -0.5.");
    pageToggles.push_back (std::make_unique<ui::Toggle> (s, id::delayAlign, "DELAY ALIGN", "Estimates the delay between the channels (up to 5 ms, GCC-PHAT) and removes it."));
    auto& delayAlign = *pageToggles.back();
    pageToggles.push_back (std::make_unique<ui::Toggle> (s, id::phaseAlign, "PHASE ALIGN",
                                                         "Finds what separates the phase of the channels (delay, polarity, and up to four all-pass "
                                                         "rotations, as between two microphones or a DI and an amplifier) and gives each channel the "
                                                         "other's part of it. The spectrum of each channel does not change. Replaces DELAY ALIGN."));
    stackCells.push_back (std::make_unique<ui::StackCell> (delayAlign, *pageToggles.back()));
    cell (Page::Repair, *stackCells.back());

    makePage (Page::Shaper, id::shaperOn, "SHAPER", Role::Shaper, "Conventional stereo-field shaping (no 3D claim).", 4);
    addKnob (Page::Shaper, id::centerFocus, "Focus", Role::Shaper, "+: mid up and side down in the presence region (a focused lead). -: the reverse.");
    addKnob (Page::Shaper, id::sideTilt, "Side Tilt", Role::Shaper, "Tilts the side around 1 kHz: brighter, airier side (+) or darker (-).");
    addKnob (Page::Shaper, id::depth, "Depth", Role::Shaper, "An early decorrelated pattern in the side: an impression of depth, mono-safe.");
    addKnob (Page::Shaper, id::position, "Position", Role::Shaper, "Moves the centre left or right while keeping the width around it.");

    makePage (Page::Doubler, id::doublerOn, "DOUBLER  (ZVDA)", Role::Doubler, "Multi-voice doubler for instruments and voices.", 13);
    addKnob (Page::Doubler, id::doublerVoices, "Voices", Role::Doubler, "Number of secondary voices (VOICES page for each one).");
    addKnob (Page::Doubler, id::doublerMix, "Mix", Role::Doubler, "Level of the doubles (the original is unchanged).");
    addKnob (Page::Doubler, id::doublerSpread, "Spread", Role::Doubler, "Scales the voices' pan positions.");
    addKnob (Page::Doubler, id::doublerDetune, "Detune", Role::Doubler, "Scales the voices' static detune.");
    addKnob (Page::Doubler, id::doublerDelay, "Delay", Role::Doubler, "Scales the voices' delays.");
    addKnob (Page::Doubler, id::doublerModRate, "Mod Rate", Role::Doubler, "Vibrato rate (each voice has its own, 0.8-1.25 x).");
    addKnob (Page::Doubler, id::doublerModDepth, "Mod Depth", Role::Doubler, "Vibrato depth in cents.");
    addKnob (Page::Doubler, id::doublerDrift, "Drift", Role::Doubler, "Natural variation: seeded random timing, micro-pitch and level per voice.");
    addKnob (Page::Doubler, id::doublerTone, "Tone", Role::Doubler, "Darker (-) or brighter (+) doubles.");
    addKnob (Page::Doubler, id::doublerHpf, "HPF", Role::Doubler, "High-pass of the doubles: the bass stays with the original.");
    addKnob (Page::Doubler, id::doublerAttack, "Attack Keep", Role::Doubler, "Ducks the doubles during attacks so the original leads (no doubled attacks).");
    addKnob (Page::Doubler, id::doublerVanish, "Vanish", Role::Doubler,
             "How far the doubles leave the mono fold-down. At 100 % each voice plays in opposite polarity left and right: in "
             "mono only the original is left, without any comb filtering. They then sit at the sides whatever their pan.");
    addKnob (Page::Doubler, id::doublerSeed, "Seed", Role::Doubler, "Variation seed: the same seed renders the same doubles.");

    makePage (Page::Voices, id::doublerOn, "VOICES", Role::Doubler, "Level, pan, delay and detune of each doubler voice.", 16);
    for (int k = 1; k <= stereo::kMaxVoices; ++k)
    {
        addKnob (Page::Voices, voiceLevelId (k), "Lvl " + juce::String (k), Role::Doubler, "Level of voice " + juce::String (k) + ".");
        addKnob (Page::Voices, voicePanId (k), "Pan " + juce::String (k), Role::Doubler, "Pan of voice " + juce::String (k) + ".");
    }
    for (int k = 1; k <= stereo::kMaxVoices; ++k)
    {
        addKnob (Page::Voices, voiceDelayId (k), "Dly " + juce::String (k), Role::Doubler, "Delay of voice " + juce::String (k) + ".");
        addKnob (Page::Voices, voiceDetuneId (k), "Det " + juce::String (k), Role::Doubler, "Static detune of voice " + juce::String (k) + ".");
    }

    makePage (Page::VoiceDoubler, id::vocalOn, "VOICE DOUBLER  (ZVPI)", Role::Voice,
              "Secondary vocal performances: every note gets its own pitch, attack, timing and vibrato; consonants and "
              "breaths stay with the lead.", 16);
    // Style (names of up to 26 letters) and the phrase switch share one double cell.
    pageChoices.push_back (std::make_unique<ui::ChoiceBox> (s, id::vocalStyle, "Style", "Profile of timing, pitch, level, vibrato and timbre variation (see the manual)."));
    pageToggles.push_back (std::make_unique<ui::Toggle> (s, id::vocalPhrase, "PHRASE AWARE", "New variation for every phrase, changed in the pauses (inaudible)."));
    stackCells.push_back (std::make_unique<ui::StackCell> (*pageChoices.back(), *pageToggles.back(), 0.6f));
    pages[(size_t) Page::VoiceDoubler]->addCell (*stackCells.back(), 2);
    addKnob (Page::VoiceDoubler, id::vocalVoices, "Voices", Role::Voice, "Number of secondary performances.");
    addKnob (Page::VoiceDoubler, id::vocalMix, "Mix", Role::Voice, "Level of the doubles.");
    addKnob (Page::VoiceDoubler, id::vocalSpread, "Spread", Role::Voice, "Stereo spread of the doubles (100 % = the style's own width).");
    addKnob (Page::VoiceDoubler, id::vocalTiming, "Timing", Role::Voice, "Timing variation (50 % = the style's amount).");
    addKnob (Page::VoiceDoubler, id::vocalPitch, "Pitch", Role::Voice, "Pitch variation per phrase and drift on sustained vowels (50 % = the style).");
    addKnob (Page::VoiceDoubler, id::vocalNotes, "Notes", Role::Voice,
             "What changes from one sung note to the next: pitch, attack, timing and level (a double-tracker misses each "
             "note differently). 50 % = the style.");
    addKnob (Page::VoiceDoubler, id::vocalVibrato, "Vibrato", Role::Voice,
             "How far each double's vibrato is its own (depth, phase, rate): 0 % copies the lead's, 50 % = the style. "
             "Not with doubling engine 0.1 (GLOBAL page).");
    dependents.push_back ({ Page::VoiceDoubler, pageKnobs.back().get(), [on] { return on (id::engine) || on (id::doublingEngine); } });
    addKnob (Page::VoiceDoubler, id::vocalTimbre, "Timbre", Role::Voice, "Per-voice spectral tilt variation.");
    addKnob (Page::VoiceDoubler, id::vocalConsonants, "Consonants", Role::Voice, "Doubled consonants tamed (up to -18 dB above 3 kHz): no flamming S and T.");
    addKnob (Page::VoiceDoubler, id::vocalBreaths, "Breaths", Role::Voice, "Breaths kept out of the doubles (up to -20 dB).");
    addKnob (Page::VoiceDoubler, id::vocalHpf, "HPF", Role::Voice, "High-pass of the doubles.");
    addKnob (Page::VoiceDoubler, id::vocalTone, "Tone", Role::Voice, "Darker (-) or brighter (+) doubles, on top of the style.");
    addKnob (Page::VoiceDoubler, id::vocalVanish, "Vanish", Role::Voice,
             "How far the doubles leave the mono fold-down. At 100 % only the lead is left in mono, without any comb filtering; "
             "in stereo the doubles sit at the sides.");
    addKnob (Page::VoiceDoubler, id::vocalSeed, "Seed", Role::Voice, "Variation seed: the same seed renders the same doubles.");

    makePage (Page::Motion, id::motionOn, "MOTION", Role::Motion, "Spatial modulation: auto-pan, width LFO, rotation, stereo tremolo.", 7);
    addChoice (Page::Motion, id::motionMode, "Mode", "What the LFO moves.");
    addKnob (Page::Motion, id::motionRate, "Rate", Role::Motion, "LFO rate (free running).");
    addToggle (Page::Motion, id::motionSync, "SYNC", "Lock the LFO to the host tempo and position.");
    addChoice (Page::Motion, id::motionDivision, "Division", "Cycle length when synced.");
    addKnob (Page::Motion, id::motionDepth, "Depth", Role::Motion, "Depth of the movement.");
    addChoice (Page::Motion, id::motionShape, "Shape", "LFO shape (corners softened: no clicks).");
    addKnob (Page::Motion, id::motionPhase, "Phase", Role::Motion, "LFO phase offset; for Tremolo, the offset of the right channel.");

    makePage (Page::Lookahead, nullptr, "LOOKAHEAD", Role::Integrity,
              "Stages that need to see what comes next. They are the only ones that add latency, and only while they are on.", 9);
    addToggle (Page::Lookahead, id::linearPhase, "LINEAR PHASE",
               "Crossovers of the bands and of the bass mono without any phase rotation: at neutral settings the output is the "
               "input. 48 ms each. Without it: zero latency, and an all-pass phase shared by all the bands. Not saved in presets.");
    addToggle (Page::Lookahead, id::extractOn, "CENTER EXTRACT",
               "Separates what both channels have in common from the rest, at every frequency, and sets the level of each. "
               "21 ms (11 ms in Eco and Low Latency).");
    addKnob (Page::Lookahead, id::extractCenter, "Center", Role::Imager, "Level of the extracted centre: 0 dB unchanged, Off removes the voice of a mix (what is panned to the centre with it goes too).");
    dependents.push_back ({ Page::Lookahead, pageKnobs.back().get(), [on] { return on (id::extractOn); } });
    addKnob (Page::Lookahead, id::extractSides, "Sides", Role::Imager, "Level of everything else: Off leaves the centre alone.");
    dependents.push_back ({ Page::Lookahead, pageKnobs.back().get(), [on] { return on (id::extractOn); } });
    addKnob (Page::Lookahead, id::extractFocus, "Focus", Role::Imager, "How strict the separation is: high removes more of the rest and sounds more processed. 50 % measured best.");
    dependents.push_back ({ Page::Lookahead, pageKnobs.back().get(), [on] { return on (id::extractOn); } });
    addToggle (Page::Lookahead, id::limiterOn, "LIMITER",
               "True-peak limiter at the output: holds the peaks between the samples under the ceiling, one gain for both "
               "channels. 2 ms. Not saved in presets.");
    addKnob (Page::Lookahead, id::limiterCeiling, "Ceiling", Role::Integrity, "Highest true peak of the output.");
    dependents.push_back ({ Page::Lookahead, pageKnobs.back().get(), [on] { return on (id::limiterOn); } });
    addKnob (Page::Lookahead, id::limiterRelease, "Release", Role::Integrity, "How fast the limiter lets go.");
    dependents.push_back ({ Page::Lookahead, pageKnobs.back().get(), [on] { return on (id::limiterOn); } });
    cell (Page::Lookahead, latency);

    makePage (Page::Global, nullptr, "GLOBAL", Role::Integrity, "Input / output format, bass mono, guard, output safety, ASCE, engine version.", 8);
    auto newChoice = [&] (const char* pid, const juce::String& name, const juce::String& tip) -> ui::ChoiceBox& {
        pageChoices.push_back (std::make_unique<ui::ChoiceBox> (s, pid, name, tip));
        return *pageChoices.back();
    };
    auto newToggle = [&] (const char* pid, const juce::String& name, const juce::String& tip) -> ui::Toggle& {
        pageToggles.push_back (std::make_unique<ui::Toggle> (s, pid, name, tip));
        return *pageToggles.back();
    };
    auto stack = [&] (Page pg, juce::Component& top, juce::Component& bottom) {
        stackCells.push_back (std::make_unique<ui::StackCell> (top, bottom));
        cell (pg, *stackCells.back());
    };
    {
        auto& in = newChoice (id::inputMode, "Input", "L/R, or M/S: the left channel carries M, the right S (M/S microphones). "
                                                      "Decoded with L = (M+S)/sqrt2, R = (M-S)/sqrt2. Not saved in presets.");
        stack (Page::Global, in, newChoice (id::outputMode, "Output", "L/R, or M/S encoded (M on the left channel, S on the right). Not saved in presets."));
    }
    {
        auto& swap = newToggle (id::swapChannels, "SWAP L/R", "Exchanges left and right at the input. Not saved in presets.");
        stack (Page::Global, swap, newToggle (id::matchedBypass, "MATCHED BYPASS", "The bypassed signal plays as loud as the processed one (LUFS over 3 s, up to 12 dB): "
                                                                                   "what you compare is the sound, not the level. Not saved in presets."));
    }
    {
        auto& mode = newChoice (id::monoMode, "Bass Mono", "Cut: the side below Mono Below is removed (mono fold-down unchanged). "
                                                           "Fold: the low band is folded into the centre keeping its energy; an "
                                                           "out-of-phase bass, which Cut would delete, comes back.");
        stack (Page::Global, mode, newChoice (id::monoSlope, "Slope", "Steepness of the bass mono crossover."));
    }
    {
        auto& bands = newToggle (id::guardPerBand, "GUARD PER BAND", "The integrity guard works in six bands: a loss of mono in one range lowers the side there "
                                                                     "and nowhere else. The mono fold-down never changes.");
        stack (Page::Global, bands, newToggle (id::ceilingOn, "SAFETY CLIP", "Soft clip towards the ceiling (zero latency). For true peaks: LIMITER, LOOKAHEAD page. Not saved in presets."));
    }
    addKnob (Page::Global, id::ceiling, "Clip Ceiling", Role::Integrity, "Highest output sample level of the safety clip.");
    dependents.push_back ({ Page::Global, pageKnobs.back().get(), [on] { return on (id::ceilingOn); } });
    addChoice (Page::Global, id::asceMode, "ASCE", "Assist: suggestions you apply. Auto: the detected defects are corrected by "
                                                  "themselves while they last (bass mono, guard, polarity, rebalance, side ceiling).");
    {
        auto& version = newChoice (id::engine, "Engine", "Which version of the processing plays. What was saved with version 0.1 or 0.2 opens with "
                                                         "engine 0.2 and sounds as it did; switch to 0.3 for its crossovers, decorrelation, doubles and shaper.");
        auto& doubling = newChoice (id::doublingEngine, "Doubling", "Engine 0.2 only: the sound of its two doublers. Engine 0.2: splices in phase; voice doubles "
                                                                    "with their own notes and vibrato. Engine 0.1: for what was saved with version 0.1.");
        stack (Page::Global, version, doubling);
        dependents.push_back ({ Page::Global, &doubling, [on] { return ! on (id::engine); } });
    }
    resetLoudness.setTooltip ("Restarts the integrated loudness (input and output).");
    resetLoudness.onClick = [this] { processor.resetLoudness(); };
    cell (Page::Global, resetLoudness);

    for (int i = 0; i < (int) Page::Count; ++i)
    {
        auto& t = tabs[(size_t) i];
        t.setButtonText (kPageNames[i]);
        t.setClickingTogglesState (true);
        t.setRadioGroupId (0x57e0);
        t.setColour (juce::TextButton::buttonOnColourId, c::panelRaised.brighter (0.25f));
        t.setColour (juce::TextButton::textColourOnId, c::textPrimary); // dark text is for the accent colour
        if ((Page) i == Page::Assistant)
        {
            t.setColour (juce::TextButton::textColourOffId, c::accent);
            t.setTooltip ("Listens to 10-30 s, tries settings with the real engine and proposes two, with their numbers.");
        }
        t.onClick = [this, i] { if (tabs[(size_t) i].getToggleState()) showPage ((Page) i); };
        addAndMakeVisible (t);
    }

    setLookAndFeel (&lookAndFeel);
    setWantsKeyboardFocus (true);
    showPage (Page::Imager);
    setAnalysisView (0);
    refreshHistoryButtons();
    setResizable (true, true);
    setResizeLimits (1000, 680, 2000, 1360);
    setSize (1240, 800);
    processor.setAnalysisWanted (true);
    startTimerHz (30);
}

ZygoteStereoEditor::~ZygoteStereoEditor()
{
    stopTimer();
    processor.setAnalysisWanted (false);
    processor.getAssistant().editorClosed();
    processor.getEditHistory().commitOpenActions();
    setLookAndFeel (nullptr);
}

void ZygoteStereoEditor::showPage (Page pg)
{
    page = pg;
    for (int i = 0; i < (int) Page::Count; ++i)
    {
        tabs[(size_t) i].setToggleState (i == (int) pg, juce::dontSendNotification);
        if (pages[(size_t) i] != nullptr)
            pages[(size_t) i]->setVisible (i == (int) pg);
    }
    assistantPanel.setVisible (pg == Page::Assistant);
    resized();
}

bool ZygoteStereoEditor::keyPressed (const juce::KeyPress& key)
{
    using juce::KeyPress;
    using juce::ModifierKeys;
    if (key == KeyPress ('z', ModifierKeys::commandModifier, 0))
    {
        processor.getEditHistory().undo();
        refreshHistoryButtons();
        return true;
    }
    if (key == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0) || key == KeyPress ('y', ModifierKeys::commandModifier, 0))
    {
        processor.getEditHistory().redo();
        refreshHistoryButtons();
        return true;
    }
    return false;
}

void ZygoteStereoEditor::setAnalysisView (int view)
{
    analysisView = juce::jlimit (0, 3, view);
    for (int i = 0; i < 4; ++i)
        viewButtons[(size_t) i].setToggleState (i == analysisView, juce::dontSendNotification);
    bandView.setVisible (analysisView == 0);
    spectrum.setVisible (analysisView > 0);
    if (analysisView > 0)
        spectrum.setMode ((ui::SpectrumView::Mode) (analysisView - 1));
}

void ZygoteStereoEditor::refreshHistoryButtons()
{
    auto& h = processor.getEditHistory();
    historySeen = h.getChangeCount();
    undoButton.setEnabled (h.canUndo());
    redoButton.setEnabled (h.canRedo());
    const int slot = h.getActiveSlot();
    slotA.setToggleState (slot == 0, juce::dontSendNotification);
    slotB.setToggleState (slot == 1, juce::dontSendNotification);
    copySlot.setButtonText (slot == 0 ? "A>B" : "B>A");
    copySlot.setTooltip (slot == 0 ? "Copy the current settings (A) to slot B." : "Copy the current settings (B) to slot A.");
}

void ZygoteStereoEditor::refreshSuggestions()
{
    if (tele.asceAuto)
    {
        // ASCE Auto corrects by itself: the area lists what it is doing instead of suggestions.
        suggestions.clear();
        static const char* what[] = { "Re-centring the coherent image (rebalance)", "Bass mono, folded: side energy in the bass",
                                      "Integrity guard: negative correlation", "Polarity: a channel looks inverted",
                                      "Side ceiling: side louder than mid", "Integrity guard: the processing lost mono",
                                      "", "Integrity guard: artificial width" };
        juce::StringArray lines;
        for (int i = 0; i < stereo::kNumDefects; ++i)
            if (const float a = tele.autoAmount[(size_t) i]; a > 0.02f && what[i][0] != 0)
                lines.add (juce::String ("AUTO ") + juce::String (juce::roundToInt (a * 100.0f)) + " %: " + what[i]);
        for (int i = 0; i < 3; ++i)
        {
            suggestionText[(size_t) i].setText (i < lines.size() ? lines[i] : (i == 0 ? juce::String ("AUTO: nothing to correct.") : juce::String()),
                                                juce::dontSendNotification);
            applyButton[(size_t) i].setVisible (false);
        }
        return;
    }
    suggestions = advise (tele, processor.getValueTreeState());
    for (int i = 0; i < 3; ++i)
    {
        const bool has = i < (int) suggestions.size();
        suggestionText[(size_t) i].setText (has ? suggestions[(size_t) i].text : (i == 0 ? juce::String ("No suggestion: nothing measured needs attention.") : juce::String()),
                                            juce::dontSendNotification);
        applyButton[(size_t) i].setVisible (has);
    }
}

void ZygoteStereoEditor::refreshFromProcessor()
{
    for (const auto& d : dependents)
        pages[(size_t) d.page]->setCellActive (*d.cell, d.active());
    {
        const int samples = processor.getLatencySamples();
        latency.set (samples > 0 ? juce::String (1000.0 * samples / juce::jmax (1.0, processor.getEngineSampleRate()), 1) + " ms" : juce::String ("0"),
                     samples > 0 ? juce::String (samples) + " samples" : juce::String ("no stage on"), samples > 0);
    }
    if (processor.getEditHistory().getChangeCount() != historySeen)
        refreshHistoryButtons();
    if (++nameTick >= 8) // undo, A/B, the assistant and the host change the preset's name too, and any control makes it "modified"
    {
        nameTick = 0;
        const juce::ScopedTryLock lock (processor.getRestoreLock());
        if (lock.isLocked())
            presetBar.update();
    }
    if (page == Page::Assistant)
        assistantPanel.refresh (processor.getMainBusNumOutputChannels() == 1, processor.getValueTreeState().getRawParameterValue (id::bypass)->load() > 0.5f);
    const int n = processor.readScope (scopeL.data(), scopeR.data(), scopeInL.data(), scopeInR.data(), (int) scopeL.size());
    if (n > 0)
    {
        scope.pushPoints (scopeL.data(), scopeR.data(), scopeInL.data(), scopeInR.data(), n);
        scope.repaint();
    }
    spectrum.setSampleRate (processor.getEngineSampleRate());
    const int frames = processor.readSpectrum (specL.data(), specR.data(), specInL.data(), specInR.data(), (int) specL.size());
    if (frames > 0)
        spectrum.push (specL.data(), specR.data(), specInL.data(), specInR.data(), frames);
    if (processor.readTelemetry (tele))
    {
        correlation.set (tele.output.correlation, tele.output.slowCorrelation, tele.output.balanceDb, tele.output.monoRatioDb);
        levels.set (tele);
        bandView.set (tele.input, tele.output);
        report.set (tele, processor.getEngineSampleRate());
        if (++historyTick >= 3)
        {
            historyTick = 0;
            history.push (tele.input, tele.output);
        }
    }
    if (++suggestionTick >= 15)
    {
        suggestionTick = 0;
        refreshSuggestions();
    }
}

void ZygoteStereoEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
    juce::ColourGradient vignette (juce::Colour (0xff1b1e23), (float) getWidth() * 0.5f, 0.0f, c::background, (float) getWidth() * 0.5f,
                                   (float) getHeight(), false);
    g.setGradientFill (vignette);
    g.fillRect (getLocalBounds());
    auto h = headerArea.toFloat();
    const float room = (float) presetBar.getX() - 30.0f;
    float size = h.getHeight() * 0.46f;
    float w = juce::GlyphArrangement::getStringWidth (ui::displayFont (size), "ZYGOTE STEREO");
    if (w > room && w > 0.0f)
    {
        size *= juce::jmax (0.6f, room / w);
        w = juce::GlyphArrangement::getStringWidth (ui::displayFont (size), "ZYGOTE STEREO");
    }
    g.setColour (c::textPrimary);
    g.setFont (ui::displayFont (size));
    g.drawText ("ZYGOTE STEREO", h.withTrimmedLeft (18.0f), juce::Justification::centredLeft);
    const juce::String subtitle (juce::CharPointer_UTF8 ("SPATIAL INTELLIGENCE  \xc2\xb7  ZSIA"));
    const auto sf = ui::font (h.getHeight() * 0.22f, true);
    if (30.0f + w + juce::GlyphArrangement::getStringWidth (sf, subtitle) + 12.0f <= (float) presetBar.getX())
    {
        g.setColour (c::textMuted);
        g.setFont (sf);
        g.drawText (subtitle, h.withTrimmedLeft (30.0f + w), juce::Justification::centredLeft);
    }
    g.setColour (c::panelEdge);
    g.drawHorizontalLine (headerArea.getBottom(), 0.0f, (float) getWidth());
}

void ZygoteStereoEditor::resized()
{
    auto r = getLocalBounds();
    const float sy = (float) getHeight() / 800.0f;
    auto px = [sy] (float v) { return juce::roundToInt (v * sy); };

    headerArea = r.removeFromTop (px (56.0f));
    {
        auto h = headerArea.reduced (px (14.0f), px (12.0f));
        bypass.setBounds (h.removeFromRight (px (100.0f)));
        h.removeFromRight (px (8.0f));
        monitor.setBounds (h.removeFromRight (px (150.0f)).withTrimmedTop (-px (6.0f)));
        h.removeFromRight (px (6.0f));
        quality.setBounds (h.removeFromRight (px (130.0f)).withTrimmedTop (-px (6.0f)));
        h.removeFromRight (px (12.0f));
        copySlot.setBounds (h.removeFromRight (px (46.0f)));
        h.removeFromRight (px (3.0f));
        slotB.setBounds (h.removeFromRight (px (28.0f)));
        h.removeFromRight (px (3.0f));
        slotA.setBounds (h.removeFromRight (px (28.0f)));
        h.removeFromRight (px (10.0f));
        redoButton.setBounds (h.removeFromRight (px (52.0f)));
        h.removeFromRight (px (3.0f));
        undoButton.setBounds (h.removeFromRight (px (52.0f)));
        h.removeFromRight (px (12.0f));
        presetBar.setBounds (h.removeFromRight (juce::jmin (px (430.0f), h.getWidth() - px (180.0f))).reduced (0, px (1.0f)));
    }

    r.reduce (px (12.0f), px (8.0f));
    // Module page and tabs at the bottom.
    auto pageArea = r.removeFromBottom (px (page == Page::Assistant ? 240.0f : 150.0f)); // the assistant has more to show
    r.removeFromBottom (px (4.0f));
    auto tabRow = r.removeFromBottom (px (26.0f));
    const int tabW = tabRow.getWidth() / (int) Page::Count;
    for (int i = 0; i < (int) Page::Count; ++i)
        tabs[(size_t) i].setBounds (tabRow.removeFromLeft (tabW).reduced (px (2.0f), 0));
    for (auto& pg : pages)
        if (pg != nullptr)
            pg->setBounds (pageArea);
    if (page == Page::Assistant)
        assistantPanel.setBounds (pageArea);
    r.removeFromBottom (px (6.0f));

    // Main row.
    auto mainRow = r.removeFromBottom (px (112.0f));
    {
        auto right = mainRow.removeFromRight (px (190.0f));
        widthMode.setBounds (right.removeFromTop (right.getHeight() / 3));
        routing.setBounds (right.removeFromTop (right.getHeight() / 2));
        autoGain.setBounds (right.reduced (px (6.0f), px (6.0f)));
        const int kw = mainRow.getWidth() / (int) mainKnobs.size();
        for (auto& k : mainKnobs)
            k->setBounds (mainRow.removeFromLeft (kw));
    }
    r.removeFromBottom (px (6.0f));

    // Analysis area.
    auto left = r.removeFromLeft (px (300.0f));
    scope.setBounds (left.removeFromTop (juce::jmin (left.getWidth(), left.getHeight() - px (70.0f))));
    left.removeFromTop (px (6.0f));
    correlation.setBounds (left);
    r.removeFromLeft (px (8.0f));
    auto reportArea = r.removeFromRight (px (330.0f));
    auto assist = reportArea.removeFromBottom (px (120.0f));
    report.setBounds (reportArea.withTrimmedBottom (px (6.0f)));
    {
        assistTitle.setBounds (assist.removeFromTop (px (18.0f)));
        const int rowH = assist.getHeight() / 3;
        for (int i = 0; i < 3; ++i)
        {
            auto row = assist.removeFromTop (rowH);
            applyButton[(size_t) i].setBounds (row.removeFromRight (px (60.0f)).reduced (0, px (4.0f)));
            suggestionText[(size_t) i].setBounds (row);
        }
    }
    r.removeFromRight (px (8.0f));
    levels.setBounds (r.removeFromRight (px (110.0f)));
    r.removeFromRight (px (8.0f));
    history.setBounds (r.removeFromBottom (r.getHeight() * 2 / 5));
    r.removeFromBottom (px (6.0f));
    bandView.setBounds (r);
    spectrum.setBounds (r);
    {
        // View selector in the title strip of the centre panel, at its right.
        auto strip = r.withHeight (px (18.0f)).translated (0, px (2.0f)).withTrimmedRight (px (8.0f));
        const int bw = px (52.0f);
        for (int i = 3; i >= 0; --i)
        {
            viewButtons[(size_t) i].setBounds (strip.removeFromRight (bw));
            strip.removeFromRight (px (2.0f));
        }
    }
}

} // namespace zygote
