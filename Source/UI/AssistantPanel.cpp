#include "UI/AssistantPanel.h"

namespace zygote::ui
{
using namespace stereo::assistant;
using Stage = AssistantController::Stage;

namespace
{
    const char* kSources[] = { "Auto", "Voice", "Instrument", "Drums", "Full mix" };
    const char* kSourceNames[] = { "a sound", "a voice", "an instrument", "drums", "a full mix" };
    const char* kGoals[] = { "Wider", "More solid", "Only what is wrong", "Like another track" };
    const char* kBands[] = { "BASS", "L-MID", "MID", "PRES", "BRILL", "AIR" };

    std::pair<const char*, const char*> endsOf (Character c)
    {
        switch (c)
        {
            case Character::CleanToDoubled: return { "CLEAN", "DOUBLED" };
            case Character::EvenToAiry: return { "EVEN", "AIRY" };
            case Character::TightToRoomy: return { "TIGHT", "ROOMY" };
            case Character::AiryToFull: return { "AIRY", "FULL" };
            case Character::WhereNeededToEverywhere: return { "WHERE NEEDED", "EVERYWHERE" };
            case Character::WholeToByBand: return { "WHOLE", "BY BAND" };
            case Character::EssentialToThorough: return { "ESSENTIAL", "THOROUGH" };
        }
        return { "", "" };
    }

    juce::Colour colourOfCard (int card) { return card == 0 ? colours::metalLight : (card == 1 ? colours::imager : colours::doubler); }

    /** With one decimal or more, and never "-0.0". */
    juce::String number (double v, int places = 1) { return juce::String (std::abs (v) < 0.5 * std::pow (10.0, -places) ? 0.0 : v, places); }
    juce::String degrees (double v) { return number (v) + juce::String (juce::CharPointer_UTF8 ("\xc2\xb0")); }
    juce::String decibels (double v, int places = 1) { return (v > 0.0 ? "+" : "") + number (v, places) + " dB"; }
    juce::String percent (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }
    juce::String clock (double seconds)
    {
        const int s = juce::jmax (0, juce::roundToInt (seconds));
        return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2);
    }

    const char* reasonOf (Bound b)
    {
        switch (b)
        {
            case Bound::Fold: return "the mono fold-down";
            case Bound::Side: return "a side that would get too loud";
            case Bound::Correlation: return "the correlation of one band";
            case Bound::Bass: return "the bass, which stays as narrow as it was";
            case Bound::Attack: return "the attacks, which stay in the centre";
            case Bound::Colour: return "the colour of the channels";
            case Bound::FoldColour: return "the colour of the mono fold-down";
            case Bound::Range: return "the end of the controls";
            case Bound::None:
            case Bound::Count: break;
        }
        return "";
    }

    juce::String describeFault (const Finding& f)
    {
        auto side = [] (double db) { return std::abs (db) < 0.05 ? juce::String ("in the middle") : number (std::abs (db)) + (db > 0.0 ? " dB left" : " dB right"); };
        const juce::String inMono = " (in mono " + number (f.before) + " > " + number (f.after) + " dB)";
        switch (f.fault)
        {
            case Fault::Polarity: return "One channel upside down: turned" + inMono;
            case Fault::Phase: return "Channels out of phase: aligned" + inMono;
            case Fault::Balance: return "Centre " + side (f.before) + " > " + side (f.after);
            case Fault::BassSide: return "Side in the bass " + juce::String (juce::roundToInt (f.before)) + " > " + juce::String (juce::roundToInt (f.after)) + " dB";
            case Fault::Unstable: return "Correlation of one band " + number (f.before, 2) + " > " + number (f.after, 2);
        }
        return {};
    }
} // namespace

//==================================================================================================
AssistantPanel::AssistantPanel (AssistantController& c) : assistant (c)
{
    setTitle ("Assistant");
    for (int i = 0; i < 5; ++i)
        source.addItem (kSources[i], i + 1);
    for (int i = 0; i < kNumGoals; ++i)
        goal.addItem (kGoals[i], i + 1);
    source.setTooltip ("What is playing. Auto decides from what it hears and says what it took it for; the limits and the means depend on it.");
    goal.setTooltip ("Wider: as far as the limits allow. More solid: holds in mono, firm centre. Only what is wrong: corrects what can be measured as a "
                     "fault and nothing else. Like another track: the width of a recording of yours, band by band.");
    source.setTitle ("What it is");
    goal.setTitle ("What you want");
    source.onChange = [this] { assistant.setSource ((Source) (source.getSelectedId() - 1)); refresh(); };
    goal.onChange = [this] {
        assistant.setGoal ((Goal) (goal.getSelectedId() - 1));
        refresh();
    };
    mainButton.onClick = [this] { mainButtonClicked(); };
    cancelButton.onClick = [this] { assistant.cancel(); refresh(); };
    cancelButton.setTooltip ("Stops. Nothing has been changed.");
    referenceButton.onClick = [this] { chooseReference(); };
    referenceButton.setTooltip ("The recording whose width is to be followed: WAV, AIFF, FLAC, Ogg, MP3 or WMA. You can also drop it on this page. It is only read, "
                                "on this computer.");
    for (int i = 0; i < 2; ++i)
    {
        keep[(size_t) i].setButtonText ("KEEP");
        keep[(size_t) i].setTooltip ("These settings stay. If you have listened to both proposals, the assistant remembers which one you preferred.");
        keep[(size_t) i].onClick = [this, i] {
            if (assistant.getPlaying() != i + 1)
                assistant.play (i + 1);
            assistant.keep();
            refresh();
        };
        refine[(size_t) i].setButtonText ("BETTER: NEXT");
        refine[(size_t) i].setTooltip ("This one is the better of the two: it stays, and a new one takes the place of the other. Listen to both first. Up to ten rounds; "
                                       "every answer teaches the assistant your taste.");
        refine[(size_t) i].onClick = [this, i] {
            if (assistant.getPlaying() != i + 1)
                assistant.play (i + 1);
            assistant.refine();
            refresh();
        };
    }
    forget.setTooltip ("Forgets every choice you have made (a small file in Documents\\ZYGOTE STEREO; it never leaves this computer). Asks once more.");
    forget.onClick = [this] {
        if (forgetArmed)
            assistant.forgetTaste();
        forgetArmed = ! forgetArmed;
        forgetTime = juce::Time::getMillisecondCounter();
        refresh();
    };
    watch.setTooltip ("Goes on checking the mono fold-down while the song plays, also with this window closed, against what was promised on the part that was heard.");
    watch.onClick = [this] { assistant.setWatching (watch.getToggleState()); refresh(); };
    hearThis.onClick = [this] { assistant.listen (true); refresh(); };
    fine.setTooltip ("Understood: starts counting again.");
    fine.onClick = [this] { assistant.acknowledgeWatch(); refresh(); };
    for (juce::Component* comp : std::initializer_list<juce::Component*> { &source, &goal, &mainButton, &cancelButton, &referenceButton, &keep[0], &keep[1], &refine[0],
                                                                           &refine[1], &forget, &watch, &hearThis, &fine })
        addAndMakeVisible (comp);
    refresh();
}

AssistantPanel::~AssistantPanel() = default;

//==================================================================================================
void AssistantPanel::mainButtonClicked()
{
    switch (assistant.getStage())
    {
        case Stage::Idle:
        case Stage::Ready: assistant.listen(); break;
        case Stage::Listening: assistant.propose(); break;
        case Stage::Searching: break;
    }
    refresh();
}

void AssistantPanel::chooseReference()
{
    chooser = std::make_unique<juce::FileChooser> ("The recording to follow", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.wma");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<AssistantPanel> (this)] (const juce::FileChooser& fc) {
        if (safe != nullptr && fc.getResult().existsAsFile())
            safe->assistant.loadReference (fc.getResult());
    });
}

bool AssistantPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1 && juce::File (files[0]).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;wma");
}

void AssistantPanel::filesDropped (const juce::StringArray& files, int, int)
{
    assistant.setGoal (Goal::Reference);
    assistant.loadReference (juce::File (files[0]));
    refresh();
}

void AssistantPanel::visibilityChanged()
{
    if (isVisible())
        assistant.pageOpened();
}

//==================================================================================================
void AssistantPanel::refresh (bool monoOutput, bool bypassed)
{
    mono = monoOutput;
    silent = bypassed;
    const auto stage = assistant.getStage();
    const bool ready = stage == Stage::Ready, listening = stage == Stage::Listening, searching = stage == Stage::Searching;
    // Only when it has changed: a choice just made by the user reaches the controller a moment later, and must not be written over.
    if (shownSource != (int) assistant.getSource())
    {
        shownSource = (int) assistant.getSource();
        source.setSelectedId (shownSource + 1, juce::dontSendNotification);
    }
    if (shownGoal != (int) assistant.getGoal())
    {
        shownGoal = (int) assistant.getGoal();
        goal.setSelectedId (shownGoal + 1, juce::dontSendNotification);
    }
    const double heard = assistant.getHeardSeconds();
    if (listening)
        mainButton.setButtonText (assistant.canPropose() ? "PROPOSE NOW" : "LISTENING...");
    else
        mainButton.setButtonText (searching ? "SEARCHING..." : (ready ? "LISTEN AGAIN" : "LISTEN"));
    mainButton.setEnabled (! searching && (! listening || assistant.canPropose()));
    mainButton.setToggleState (stage == Stage::Idle || (listening && assistant.canPropose()), juce::dontSendNotification);
    mainButton.setTooltip (listening ? "Enough: search now. At 30 s it goes on by itself."
                                     : "Listens to 10 to 30 s of what comes in (pauses are left out), then searches. Play the widest and loudest part: the chorus.");
    cancelButton.setVisible (listening || searching);
    referenceButton.setVisible (assistant.getGoal() == Goal::Reference && ! listening && ! searching);
    for (int i = 0; i < 2; ++i)
    {
        const bool offered = ready && ! assistant.getFindings().nothingToDo && assistant.getCard (i + 1).valid;
        const bool here = offered && assistant.getPlaying() == i + 1;
        keep[(size_t) i].setVisible (offered);
        keep[(size_t) i].setEnabled (! (assistant.isKept() && here) && ! assistant.isTrying());
        keep[(size_t) i].setButtonText (assistant.isKept() && here ? "KEPT" : "KEEP");
        refine[(size_t) i].setVisible (offered && assistant.getFindings().goal != Goal::Repair);
        refine[(size_t) i].setEnabled (here && assistant.canRefine());
    }
    if (forgetArmed && juce::Time::getMillisecondCounter() - forgetTime > 4000)
        forgetArmed = false;
    forget.setButtonText (forgetArmed ? "SURE?" : "FORGET");
    forget.setVisible (assistant.getNumChoices() > 0);
    const auto& report = assistant.getWatch();
    const bool watching = assistant.getPromise().on;
    watch.setToggleState (watching, juce::dontSendNotification);
    const bool news = watching && (report.passages > 0 || std::abs (report.unheardDb) > 3.0f);
    hearThis.setVisible (news && ! listening && ! searching);
    const bool more = assistant.hasRecording();
    hearThis.setButtonText (more ? "HEAR THIS TOO" : "HEAR THIS");
    hearThis.setTooltip (more ? "Play that part and press: it is added to what was heard, and the search starts again on both."
                              : "Play that part and press: the search starts on it. What was heard before was not kept with the session.");
    fine.setVisible (watching && report.passages > 0);

    // Everything that is drawn, in one string: nothing new, no repaint.
    juce::String now;
    now << (int) stage << "|" << juce::roundToInt (heard * 10.0) << "|" << juce::roundToInt (assistant.getProgress() * 100.0f) << "|" << assistant.getPlaying() << "|"
        << (int) assistant.isKept() << (int) assistant.isTrying() << (int) assistant.isHearing() << (int) mono << "|" << statusText() << "|" << watchText() << "|"
        << assistant.getNumChoices() << "|" << (int) assistant.getGoal();
    for (int i = 0; i < 3; ++i)
        now << "|" << assistant.getCard (i).point.amount << "," << assistant.getCard (i).point.character << linesOf (i).joinIntoString (";") << (int) assistant.getCard (i).measured
            << (int) (assistant.getCard (i).heard >= 1.0) << (int) assistant.getCard (i).within << (int) assistant.getCard (i).repaired.size();
    if (now != seen)
    {
        seen = now;
        repaint();
    }
}

//==================================================================================================
juce::StringArray AssistantPanel::describe (const stereo::StereoParameters& p)
{
    using namespace stereo;
    const StereoParameters d;
    juce::StringArray s;
    if (p.repairOn && p.polarity != PolarityMode::Off)
        s.add (p.polarity == PolarityMode::InvertRight ? "Polarity: right inverted" : "Polarity");
    if (p.repairOn && p.phaseAlign)
        s.add ("Phase Align");
    if (std::abs (p.balance) > 0.0005)
        s.add ("Balance " + juce::String (juce::roundToInt (std::abs (p.balance) * 100.0)) + (p.balance < 0.0 ? " L" : " R"));
    if (p.width != 1.0)
        s.add ("Width " + percent (p.width) + (p.widthMode == WidthMode::Spectral ? " Spectral" : (p.widthMode == WidthMode::Decorrelate ? " Decorrelate" : (p.widthMode == WidthMode::Haas ? " Haas" : ""))));
    if (std::abs (p.sideGainDb) > 0.04)
        s.add ("Side " + decibels (p.sideGainDb));
    if (p.bands > 1)
    {
        juce::StringArray w;
        for (int b = 0; b < p.bands; ++b)
            w.add (juce::String (juce::roundToInt (p.bandWidth[(size_t) b] * 100.0)));
        s.add (juce::String (p.bands) + " bands " + w.joinIntoString ("/") + " %");
    }
    if (p.shaperOn && p.depth > 0.0)
        s.add ("Depth " + percent (p.depth));
    if (p.vocalOn)
        s.add ("Voice Doubler " + percent (p.vocalMix) + (p.vocalStyle == VoiceStyle::TightDouble ? " Tight" : (p.vocalStyle == VoiceStyle::NaturalDouble ? " Natural" : "")));
    if (p.doublerOn)
        s.add ("Doubler " + percent (p.doublerMix));
    if (p.motionOn)
        s.add ("Motion");
    if (p.monoBelowHz > 0.0)
        s.add ("Mono Below " + juce::String (juce::roundToInt (p.monoBelowHz)) + " Hz" + (p.monoBelowAmount < 0.999 ? " " + percent (p.monoBelowAmount) : juce::String())
               + (p.monoMode == BassMonoMode::Fold ? " Fold" : ""));
    if (p.integrity > 0.0)
        s.add ("Guard " + juce::String (p.correlationFloor, 2));
    if (std::abs (p.outputGainDb) > 0.04)
        s.add ("Output " + decibels (p.outputGainDb));
    if (s.isEmpty())
        s.add ("Everything at rest");
    return s;
}

juce::StringArray AssistantPanel::linesOf (int card) const
{
    const auto& c = assistant.getCard (card);
    const auto& f = assistant.getFindings();
    juce::StringArray lines;
    if (! c.valid || (card == 0 && ! c.measured))
        return lines;
    const auto& r = c.reading;
    const char* to = " > ";
    lines.add ("Width\t" + degrees (f.original.widthDeg) + to + degrees (r.widthDeg));
    const double loss = r.foldLossDb;
    const bool sameInMono = r.foldColourDb < 0.02;
    lines.add ("In mono\t" + (std::abs (loss) < 0.05 ? juce::String (sameInMono ? "nothing lost" : "0.0 dB") : (loss > 0.0 ? "-" : "+") + number (std::abs (loss)) + " dB")
               + (card > 0 && (f.goal == Goal::Wider || f.goal == Goal::Reference) ? "  (limit " + number (f.limits.foldLossDb) + ")" : juce::String()));
    lines.add ("Mono tone\t" + (sameInMono ? juce::String ("identical") : number (r.foldColourDb) + " dB of colour"));
    lines.add ("Colour\t" + number (r.colourDb) + " dB");
    if (f.facts.onsetsPerSecond > 0.5 && r.attackDb > -59.0)
        lines.add ("Attacks, side\t" + juce::String (juce::roundToInt (r.attackDb)) + " dB");
    if (c.measured) // paper knows nothing about peaks
        lines.add ("Peak\t" + number (r.truePeakDb) + " dBTP");
    return lines;
}

juce::String AssistantPanel::statusText() const
{
    if (mono)
        return "This instance has a mono output: width cannot be heard. Load the plug-in as mono to stereo.";
    if (assistant.getProblem().isNotEmpty())
        return assistant.getProblem();
    const auto& f = assistant.getFindings();
    switch (assistant.getStage())
    {
        case Stage::Idle:
            return assistant.isKept() ? "Kept. LISTEN starts again on something else." : "Play the widest, loudest part (the chorus) and press LISTEN. Nothing changes until you choose.";
        case Stage::Listening:
            if (! assistant.isHearing())
                return assistant.getHeardSeconds() > 0.05 ? "Listening. It waits while nothing sounds." : "Waiting for sound: start the playback.";
            return assistant.canPropose() ? "Listening. This is enough to go on; at 30 s it goes by itself." : "Listening: at least 10 s, up to 30.";
        case Stage::Searching: return "Trying settings with the real engine on what it has heard. Nothing has changed.";
        case Stage::Ready: break;
    }
    if (f.nothingToDo)
    {
        if (f.goal == Goal::Repair)
            return "Nothing measured as wrong: no correction needed.";
        if (f.goal == Goal::Solid)
            return "This sound is mono: it is as solid as it can be.";
        return "This sound is already as wide as the limits allow.";
    }
    if (assistant.isTrying())
        return "Trying this one with the real engine...";
    if (assistant.isKept())
        return "Kept. Undo (Ctrl+Z) brings back what was there before.";
    if (f.alike)
        return "The two are now too alike to tell apart: keep either.";
    if (silent)
        return "BYPASS is on: switch it off to hear the proposals.";
    juce::String s;
    s << "Heard " << juce::roundToInt (f.facts.seconds) << " s: " << (assistant.getSource() == Source::Auto ? "it takes it for " : "") << kSourceNames[(int) f.source]
      << (f.facts.narrow ? ", mono. " : ", stereo. ");
    if (f.weighed > 0)
        s << f.weighed << " settings weighed, ";
    s << f.played << " played by the engine, in " << juce::String (f.seconds, 1) << " s. Click " << (assistant.getCard (2).valid ? "1 and 2" : "1") << " to listen: same loudness.";
    return s;
}

juce::String AssistantPanel::watchText() const
{
    const auto& r = assistant.getWatch();
    const auto& p = assistant.getPromise();
    if (! p.on)
        return "Off: after KEEP it goes on checking the mono fold-down while the song plays.";
    const char* word = p.heard ? "promised " : "limit ";
    if (r.passages > 0)
    {
        juce::String s;
        if (r.worstAt >= 0.0)
            s << "At " << clock (r.worstAt) << " a part loses ";
        else
            s << "A part lost ";
        s << number (r.worstDb) << " dB in mono (" << word << number (p.limitDb) << ")";
        if (r.passages > 1)
            s << ", " << r.passages << " times so far"; // a passage played again counts again
        s << ".";
        return s;
    }
    if (std::abs (r.unheardDb) > 3.0f)
        return "This part is " + juce::String (juce::roundToInt (std::abs (r.unheardDb))) + (r.unheardDb > 0.0f ? " dB wider" : " dB narrower") + " than what was heard.";
    if (! r.ready)
        return r.watched > 1.0 ? "Watching. " + clock (r.watched) + " checked, all within " + (p.heard ? "the promise." : "the limit.") : juce::String ("Watching: waits for sound.");
    return "Now " + number (juce::jmax (0.0f, r.lossDb)) + " dB lost in mono, " + word + number (p.limitDb) + ". " + clock (r.watched) + " checked.";
}

//==================================================================================================
bool AssistantPanel::hasMap() const
{
    const bool proposals = assistant.getStage() == Stage::Ready && assistant.getCard (1).valid;
    return (proposals ? assistant.getFindings().goal : assistant.getGoal()) != Goal::Repair;
}

juce::Point<float> AssistantPanel::placeOf (Point p) const
{
    return { mapArea.getX() + mapArea.getWidth() * (float) p.amount, mapArea.getBottom() - mapArea.getHeight() * (float) p.character };
}

Point AssistantPanel::pointAt (juce::Point<float> position) const
{
    return { juce::jlimit (0.0, 1.0, (double) ((position.x - mapArea.getX()) / juce::jmax (1.0f, mapArea.getWidth()))),
             juce::jlimit (0.0, 1.0, (double) ((mapArea.getBottom() - position.y) / juce::jmax (1.0f, mapArea.getHeight()))) };
}

void AssistantPanel::mouseDown (const juce::MouseEvent& e)
{
    const bool proposals = assistant.getStage() == Stage::Ready && assistant.getCard (1).valid && ! assistant.getFindings().nothingToDo;
    dragging = 0;
    for (int i = 0; i < 3; ++i)
        if (cardArea[(size_t) i].contains (e.position) && assistant.getStage() == Stage::Ready && assistant.getCard (i).valid && (i == 0 || proposals))
        {
            assistant.play (i);
            refresh();
            return;
        }
    if (proposals && hasMap() && mapArea.expanded (8.0f).contains (e.position))
    {
        // The nearer of the two; away from both, the one that is playing comes here.
        const float a = placeOf (assistant.getCard (1).point).getDistanceFrom (e.position), b = placeOf (assistant.getCard (2).point).getDistanceFrom (e.position);
        dragging = juce::jmin (a, b) < 14.0f * scale() || assistant.getPlaying() < 1 ? (a <= b ? 1 : 2) : assistant.getPlaying();
        if (assistant.getPlaying() != dragging)
            assistant.play (dragging);
        refresh();
    }
}

void AssistantPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging > 0 && e.mouseWasDraggedSinceMouseDown())
    {
        assistant.moveTo (dragging, pointAt (e.position), false);
        refresh();
    }
}

void AssistantPanel::mouseUp (const juce::MouseEvent& e)
{
    if (dragging > 0)
    {
        const auto& c = assistant.getCard (dragging);
        const bool onIt = placeOf (c.point).getDistanceFrom (e.position) < 14.0f * scale();
        if (e.mouseWasDraggedSinceMouseDown() || ! onIt)
            assistant.moveTo (dragging, pointAt (e.position), true);
        refresh();
    }
    dragging = 0;
}

juce::String AssistantPanel::getTooltip()
{
    const auto p = getMouseXYRelative().toFloat();
    if (cardArea[0].contains (p) && assistant.getStage() == Stage::Ready)
        return "The settings that were there before, measured on the same recording. Click to go back to them.";
    for (int i = 1; i < 3; ++i)
        if (cardArea[(size_t) i].contains (p) && assistant.getCard (i).valid && assistant.getStage() == Stage::Ready)
        {
            const auto& c = assistant.getCard (i);
            juce::String s ("Click to listen: as loud as the settings that were there before. ");
            s << describe (c.settings).joinIntoString (", ") << ".";
            if (! c.within && assistant.getFindings().goal == Goal::Repair)
                s << " Better on the whole, but some passage loses more in mono than it did before: listen for it.";
            else if (! c.within && (c.settings.ceilingOn || c.settings.limiterOn))
                s << " Your clip or limiter takes it over one of the limits: give it more room and listen again.";
            else if (! c.within)
                s << " It goes over one of the limits.";
            if (assistant.getFindings().goal == Goal::Wider && juce::String (reasonOf (c.heldBy)).isNotEmpty())
                s << " What decides how far this can go: " << reasonOf (c.heldBy) << ".";
            return s;
        }
    if (hasMap() && mapArea.expanded (6.0f).contains (p))
        return "Left: as it was. Right: as far as the limits allow. Every place on the map is a setting that keeps the limits, at the same loudness: drag 1 or 2, or "
               "click where the playing one should go. The cloud is where your choices so far say you will like it best.";
    if (watchArea.contains (p))
        return "What is lost in mono: how much quieter the mono fold-down gets against the stereo, beyond what the input already loses, over three seconds.";
    return {};
}

//==================================================================================================
void AssistantPanel::resized()
{
    const float k = scale();
    auto px = [k] (float v) { return juce::roundToInt (v * k); };
    auto r = getLocalBounds().reduced (px (10.0f), px (6.0f));
    r.removeFromTop (px (24.0f)); // title and status

    auto left = r.removeFromLeft (px (206.0f));
    listenArea = left.toFloat();
    {
        auto row = left.removeFromTop (px (24.0f));
        source.setBounds (row.withTrimmedLeft (px (74.0f)));
        left.removeFromTop (px (6.0f));
        row = left.removeFromTop (px (24.0f));
        goal.setBounds (row.withTrimmedLeft (px (74.0f)));
        left.removeFromTop (px (10.0f));
        mainButton.setBounds (left.removeFromTop (px (44.0f)));
        left.removeFromTop (px (8.0f));
        progressArea = left.removeFromTop (px (22.0f)).toFloat();
        left.removeFromTop (px (6.0f));
        const auto small = left.removeFromTop (px (24.0f));
        cancelButton.setBounds (small);
        referenceButton.setBounds (small);
    }
    r.removeFromLeft (px (12.0f));

    auto right = r.removeFromRight (px (286.0f));
    r.removeFromRight (px (12.0f));
    {
        auto bottom = right.removeFromBottom (px (62.0f));
        watchArea = bottom.toFloat();
        auto inner = bottom.reduced (px (8.0f), px (5.0f));
        auto top = inner.removeFromTop (px (20.0f));
        watch.setBounds (top.removeFromLeft (px (92.0f)));
        fine.setBounds (top.removeFromRight (px (34.0f)));
        top.removeFromRight (px (4.0f));
        hearThis.setBounds (top.removeFromRight (px (112.0f)));
        right.removeFromBottom (px (6.0f));
        auto map = right.removeFromLeft (px (150.0f)).toFloat();
        mapArea = map.withTrimmedBottom (14.0f * k).withTrimmedLeft (14.0f * k).withTrimmedTop (2.0f * k);
        right.removeFromLeft (px (10.0f));
        tasteArea = right.toFloat();
        forget.setBounds (right.removeFromBottom (px (22.0f)).withTrimmedRight (px (30.0f)));
    }

    const int gap = px (8.0f), w = (r.getWidth() - 2 * gap) / 3;
    for (int i = 0; i < 3; ++i)
    {
        auto card = r.removeFromLeft (w);
        r.removeFromLeft (gap);
        cardArea[(size_t) i] = card.toFloat();
        if (i > 0)
        {
            auto buttons = card.reduced (px (8.0f), px (7.0f)).removeFromBottom (px (22.0f));
            keep[(size_t) (i - 1)].setBounds (buttons.removeFromLeft (px (58.0f)));
            buttons.removeFromLeft (px (6.0f));
            refine[(size_t) (i - 1)].setBounds (buttons.removeFromLeft (juce::jmin (px (112.0f), buttons.getWidth())));
        }
    }
}

void AssistantPanel::paint (juce::Graphics& g)
{
    const float k = scale();
    drawPanel (g, getLocalBounds().toFloat(), 8.0f);
    auto area = getLocalBounds().toFloat().reduced (10.0f * k, 6.0f * k);
    auto bar = area.removeFromTop (20.0f * k);
    g.setColour (colours::accent.withAlpha (0.85f));
    g.fillRoundedRectangle (bar.withWidth (4.0f).reduced (0.0f, 3.0f * k), 2.0f);
    g.setColour (colours::textPrimary);
    g.setFont (font (13.0f * k, true));
    g.drawText ("ASSISTANT", bar.withTrimmedLeft (12.0f), juce::Justification::centredLeft);
    g.setColour (assistant.getProblem().isNotEmpty() || mono ? colours::meterMid : colours::textSecondary);
    g.setFont (font (12.5f * k));
    g.drawFittedText (statusText(), bar.withTrimmedLeft (100.0f * k).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);

    // Labels of the two questions, progress.
    g.setColour (colours::textMuted);
    g.setFont (font (10.5f * k, true));
    auto label = [&] (const juce::Component& c, const char* text) {
        g.drawText (text, c.getBounds().toFloat().withX (listenArea.getX()).withWidth (74.0f * k), juce::Justification::centredLeft);
    };
    label (source, "IT IS");
    label (goal, "I WANT IT");
    const auto stage = assistant.getStage();
    {
        const auto track = progressArea.withHeight (6.0f * k);
        g.setColour (colours::panelRaised.brighter (0.05f));
        g.fillRoundedRectangle (track, 3.0f);
        const double seconds = assistant.getHeardSeconds();
        const double most = juce::jmax (AssistantController::kMostSeconds, seconds);
        float share = 0.0f;
        juce::String text;
        if (stage == Stage::Searching)
        {
            share = assistant.getProgress();
            text = juce::String (juce::roundToInt (share * 100.0f)) + " %";
        }
        else if (seconds > 0.0)
        {
            share = (float) (seconds / most);
            text = juce::String (seconds, 1) + " s heard";
        }
        else if (assistant.getGoal() == Goal::Reference && assistant.hasReference())
        {
            text = "Follows: " + assistant.getReferenceName();
        }
        g.setColour (colours::accent.withAlpha (0.9f));
        g.fillRoundedRectangle (track.withWidth (track.getWidth() * juce::jlimit (0.0f, 1.0f, share)), 3.0f);
        if (stage != Stage::Searching)
        {
            g.setColour (colours::textMuted);
            const float x = track.getX() + track.getWidth() * (float) (AssistantController::kLeastSeconds / most);
            g.fillRect (x - 0.5f, track.getY() - 2.0f, 1.0f, track.getHeight() + 4.0f);
        }
        g.setColour (colours::textSecondary);
        g.setFont (font (11.0f * k));
        g.drawFittedText (text, progressArea.withTrimmedTop (7.0f * k).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    }

    for (int i = 0; i < 3; ++i)
        paintCard (g, i, cardArea[(size_t) i]);
    paintMap (g);

    // Taste.
    {
        auto t = tasteArea;
        g.setColour (colours::textMuted);
        g.setFont (font (10.5f * k, true));
        g.drawText ("YOUR TASTE", t.removeFromTop (14.0f * k), juce::Justification::centredLeft);
        g.setColour (colours::textSecondary);
        g.setFont (font (11.0f * k));
        const int choices = assistant.getNumChoices();
        juce::String s = choices == 0 ? juce::String ("No choices yet. Listen to 1 and 2, then KEEP the one you prefer.")
                                      : juce::String (choices) + (choices == 1 ? " choice" : " choices") + " so far. The next proposals start from the cloud on the map.";
        if (! hasMap())
        {
            const auto &one = assistant.getCard (1), &two = assistant.getCard (2);
            s = "Here there is nothing to like or dislike";
            if (assistant.getStage() == Stage::Ready && one.valid)
                s << (! two.valid ? ": there is one way to correct this." : (two.repaired.size() > 1 ? ": 1 corrects the worst fault, 2 all of them." : ": 1 goes a good half of the way, 2 all of it."));
            else
                s << ": what is wrong is measured.";
        }
        g.drawFittedText (s, t.withTrimmedBottom (24.0f * k).toNearestInt(), juce::Justification::topLeft, 6, 0.8f);
    }

    // Watch.
    {
        const auto& r = assistant.getWatch();
        const bool alarm = assistant.getPromise().on && r.passages > 0;
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (watchArea, 6.0f);
        g.setColour (alarm ? colours::warning : (assistant.getPromise().on ? colours::repair.withAlpha (0.6f) : colours::panelEdge));
        g.drawRoundedRectangle (watchArea.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (alarm ? colours::textPrimary : colours::textSecondary);
        g.setFont (font (11.0f * k));
        g.drawFittedText (watchText(), watchArea.reduced (8.0f * k, 5.0f * k).withTrimmedTop (22.0f * k).toNearestInt(), juce::Justification::topLeft, 2, 0.85f);
    }
}

void AssistantPanel::paintCard (juce::Graphics& g, int card, juce::Rectangle<float> area)
{
    const float k = scale();
    const auto& c = assistant.getCard (card);
    const auto& f = assistant.getFindings();
    const auto stage = assistant.getStage();
    const bool shown = c.valid && (c.measured || card > 0) && stage != Stage::Searching && ! (card > 0 && f.nothingToDo);
    const bool playing = shown && assistant.getPlaying() == card && stage == Stage::Ready;
    const auto colour = colourOfCard (card);
    g.setColour (playing ? colours::panelRaised.brighter (0.06f) : colours::panelRaised.withMultipliedAlpha (0.75f));
    g.fillRoundedRectangle (area, 7.0f);
    g.setColour (playing ? colour : colours::panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), 7.0f, playing ? 1.6f : 1.0f);

    auto r = area.reduced (9.0f * k, 7.0f * k);
    auto head = r.removeFromTop (20.0f * k);
    g.setColour (shown ? colour : colours::textMuted);
    g.setFont (font (card == 0 ? 13.0f * k : 18.0f * k, true));
    const juce::String name = card == 0 ? juce::String ("BEFORE") : juce::String (card);
    g.drawText (name, head, juce::Justification::centredLeft);
    if (! shown)
    {
        g.setColour (colours::textMuted);
        g.setFont (font (11.5f * k));
        g.drawFittedText (card == 0 ? "What is there now, measured on what was heard." : (card == 1 ? "First proposal" : (stage == Stage::Ready && assistant.getCard (1).valid && ! f.nothingToDo ? "There is one way to correct this." : "Second proposal")), r.toNearestInt(), juce::Justification::centred, 3, 0.8f);
        return;
    }
    {
        juce::String state = playing ? "PLAYING" : (stage == Stage::Ready ? "CLICK TO LISTEN" : "");
        const bool over = card > 0 && c.measured && ! c.within;
        if (assistant.isTrying() && ! c.measured && card > 0)
            state = "MEASURING...";
        else if (! c.measured && card > 0)
            state = "ON PAPER";
        else if (over)
            state = playing ? "PLAYING, OVER A LIMIT" : "OVER A LIMIT";
        g.setColour (over ? colours::meterMid : (playing ? colour : colours::textMuted));
        g.setFont (font (10.0f * k, true));
        g.drawText (state, head, juce::Justification::centredRight);
        if (card > 0 && c.heard >= 1.0 && ! assistant.isKept())
        {
            // heard: a small tick after the number
            juce::Path tick;
            const float x = head.getX() + 17.0f * k, y = head.getCentreY() + 1.0f * k, s = 4.0f * k;
            tick.startNewSubPath (x, y);
            tick.lineTo (x + s * 0.8f, y + s * 0.8f);
            tick.lineTo (x + s * 2.2f, y - s);
            g.setColour (colours::repair);
            g.strokePath (tick, juce::PathStrokeType (1.6f * k));
        }
    }

    // Numbers on the left, width by band on the right, what is turned underneath.
    auto foot = r.removeFromBottom ((card == 0 ? 34.0f : 56.0f) * k).withTrimmedTop (2.0f * k);
    if (card > 0)
        foot.removeFromBottom (26.0f * k);
    const float lineH = 15.4f * k;
    auto bars = r.removeFromRight (juce::jmin (84.0f * k, r.getWidth() * 0.40f)).withTrimmedTop (3.0f * k);
    r.removeFromRight (6.0f * k);
    const bool repairing = card > 0 && f.goal == Goal::Repair;
    if (repairing)
    {
        g.setFont (font (11.0f * k));
        g.setColour (colours::textPrimary);
        juce::StringArray what;
        for (const auto& x : c.repaired)
            what.add (describeFault (x));
        g.drawFittedText (what.joinIntoString ("\n"), r.toNearestInt(), juce::Justification::topLeft, 7, 0.75f);
    }
    else
    {
        const auto lines = linesOf (card);
        for (const auto& line : lines)
        {
            if (r.getHeight() < lineH * 0.9f)
                break;
            auto row = r.removeFromTop (lineH);
            g.setFont (font (11.6f * k));
            g.setColour (colours::textMuted);
            g.drawFittedText (line.upToFirstOccurrenceOf ("\t", false, false), row.removeFromLeft (r.getWidth() * 0.44f).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
            const bool costly = (line.startsWith ("Peak") && c.reading.truePeakDb > -0.05 && c.reading.truePeakDb > f.original.truePeakDb + 0.3)
                                || (line.startsWith ("In mono") && line.contains ("limit") && c.reading.foldLossDb > f.limits.foldLossDb + 0.1);
            g.setColour (costly ? colours::meterMid : (c.measured ? colours::textPrimary : colours::textSecondary));
            g.drawFittedText (line.fromFirstOccurrenceOf ("\t", false, false), row.toNearestInt(), juce::Justification::centredRight, 1, 0.7f);
        }
    }

    {
        auto names = bars.removeFromBottom (9.0f * k);
        const float w = bars.getWidth() / 6.0f;
        auto height = [&bars] (double db) { return bars.getHeight() * juce::jlimit (0.0f, 1.0f, ((float) db + 40.0f) / 43.0f); };
        g.setColour (colours::panelEdge);
        g.drawHorizontalLine (juce::roundToInt (bars.getBottom() - height (0.0)), bars.getX(), bars.getRight());
        for (int b = 0; b < 6; ++b)
        {
            auto col = juce::Rectangle<float> (bars.getX() + w * (float) b, bars.getY(), w, bars.getHeight()).reduced (w * 0.14f, 0.0f);
            g.setColour (colour.withAlpha (c.measured ? 0.85f : 0.45f));
            g.fillRoundedRectangle (col.withTop (col.getBottom() - height (c.reading.sideDb[(size_t) b])), 1.5f);
            const float was = col.getBottom() - height (f.original.sideDb[(size_t) b]);
            g.setColour (colours::textPrimary.withAlpha (0.7f));
            g.fillRect (col.getX() - 1.0f, was - 0.75f, col.getWidth() + 2.0f, 1.5f);
        }
        g.setColour (colours::textMuted);
        g.setFont (font (7.5f * k));
        g.drawText (kBands[0], names.withWidth (w * 2.0f), juce::Justification::centredLeft);
        g.drawText (kBands[5], names, juce::Justification::centredRight);
    }

    g.setColour (colours::textSecondary);
    g.setFont (font (10.6f * k));
    g.drawFittedText (describe (c.settings).joinIntoString (", "), foot.toNearestInt(), juce::Justification::topLeft, 2, 0.75f);
}

void AssistantPanel::paintMap (juce::Graphics& g)
{
    const float k = scale();
    g.setColour (colours::panelRaised);
    g.fillRoundedRectangle (mapArea, 4.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (mapArea, 4.0f, 1.0f);
    for (float t : { 0.25f, 0.5f, 0.75f })
    {
        g.drawVerticalLine (juce::roundToInt (mapArea.getX() + mapArea.getWidth() * t), mapArea.getY(), mapArea.getBottom());
        g.drawHorizontalLine (juce::roundToInt (mapArea.getY() + mapArea.getHeight() * t), mapArea.getX(), mapArea.getRight());
    }
    if (! hasMap())
        return;
    const auto& f = assistant.getFindings();
    const bool ready = assistant.getStage() == Stage::Ready && assistant.getCard (1).valid && ! f.nothingToDo;

    // The belief: the area of one standard deviation around the place this user is likely to like best.
    const auto b = assistant.getBelief();
    {
        juce::Path cloud;
        const double a = std::sqrt (juce::jmax (1.0e-6, b.vAmount)), c = b.cov / a, d = std::sqrt (juce::jmax (1.0e-6, b.vCharacter - c * c));
        for (int i = 0; i < 48; ++i)
        {
            const double t = i * juce::MathConstants<double>::twoPi / 48.0, x = std::cos (t), y = std::sin (t);
            const auto p = placeOf ({ b.mean[0] + a * x, b.mean[1] + c * x + d * y });
            if (i == 0)
                cloud.startNewSubPath (p);
            else
                cloud.lineTo (p);
        }
        cloud.closeSubPath();
        const juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (mapArea.toNearestInt());
        g.setColour (colours::shaper.withAlpha (0.16f));
        g.fillPath (cloud);
        g.setColour (colours::shaper.withAlpha (0.45f));
        g.strokePath (cloud, juce::PathStrokeType (1.0f));
    }

    const auto ends = endsOf (f.character);
    g.setColour (colours::textMuted);
    g.setFont (font (8.5f * k, true));
    auto below = juce::Rectangle<float> (mapArea.getX(), mapArea.getBottom() + 1.0f, mapArea.getWidth(), 13.0f * k);
    g.drawText ("AS IT WAS", below, juce::Justification::centredLeft);
    g.drawText (f.goal == Goal::Reference ? "AS THE OTHER" : (f.goal == Goal::Solid ? "FIRM" : "TO THE LIMITS"), below, juce::Justification::centredRight);
    if (ready)
    {
        const juce::Graphics::ScopedSaveState turned (g);
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, mapArea.getX() - 7.0f * k, mapArea.getCentreY()));
        const auto beside = juce::Rectangle<float> (mapArea.getHeight(), 13.0f * k).withCentre ({ mapArea.getX() - 7.0f * k, mapArea.getCentreY() });
        g.drawText (ends.first, beside, juce::Justification::centredLeft);
        g.drawText (ends.second, beside, juce::Justification::centredRight);
    }
    if (! ready)
        return;
    for (int i : { assistant.getPlaying() == 1 ? 2 : 1, assistant.getPlaying() == 1 ? 1 : 2 })
    {
        const auto p = placeOf (assistant.getCard (i).point);
        const float radius = 9.0f * k;
        const auto dot = juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (p);
        g.setColour (colourOfCard (i));
        g.fillEllipse (dot);
        if (assistant.getPlaying() == i)
        {
            g.setColour (colours::textPrimary);
            g.drawEllipse (dot.expanded (2.0f), 1.5f);
        }
        g.setColour (colours::background);
        g.setFont (font (12.0f * k, true));
        g.drawText (juce::String (i), dot, juce::Justification::centred);
    }
}

} // namespace zygote::ui
