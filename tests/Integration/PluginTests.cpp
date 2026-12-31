// Plugin integration: bus layouts, parameters, state, bypass, A/B, factory presets.
#include "PluginEditor/PluginEditor.h"
#include "PluginProcessor/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <thread>

namespace
{
juce::AudioBuffer<float> noiseBuffer (int channels, int samples, int seed)
{
    juce::AudioBuffer<float> b (channels, samples);
    juce::Random r (seed);
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < samples; ++i)
            b.setSample (c, i, 0.3f * (r.nextFloat() * 2.0f - 1.0f));
    return b;
}

void setParam (zygote::ZygoteStereoProcessor& p, const juce::String& id, float value)
{
    auto* prm = p.getValueTreeState().getParameter (id);
    REQUIRE (prm != nullptr);
    prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}
} // namespace

TEST_CASE ("Bus layouts: stereo, mono to stereo, mono; nothing else", "[plugin]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    auto layout = [] (juce::AudioChannelSet in, juce::AudioChannelSet out) {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (in);
        l.outputBuses.add (out);
        return l;
    };
    using S = juce::AudioChannelSet;
    REQUIRE (p.checkBusesLayoutSupported (layout (S::stereo(), S::stereo())));
    REQUIRE (p.checkBusesLayoutSupported (layout (S::mono(), S::stereo())));
    REQUIRE (p.checkBusesLayoutSupported (layout (S::mono(), S::mono())));
    REQUIRE_FALSE (p.checkBusesLayoutSupported (layout (S::stereo(), S::mono())));
    REQUIRE_FALSE (p.checkBusesLayoutSupported (layout (S::create5point1(), S::create5point1())));
}

TEST_CASE ("Default settings pass audio through exactly (stereo)", "[plugin]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto in = noiseBuffer (2, 512, 1);
    auto io = in;
    juce::MidiBuffer midi;
    p.processBlock (io, midi);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 512; ++i)
            REQUIRE (io.getSample (c, i) == in.getSample (c, i));
}

TEST_CASE ("Mono to stereo widening produces a stereo output", "[plugin]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (juce::AudioChannelSet::mono());
    l.outputBuses.add (juce::AudioChannelSet::stereo());
    REQUIRE (p.setBusesLayout (l));
    setParam (p, zygote::params::id::width, 2.0f);
    setParam (p, zygote::params::id::widthMode, 1.0f); // Decorrelate
    p.prepareToPlay (48000.0, 512);
    juce::MidiBuffer midi;
    double diff = 0.0;
    for (int b = 0; b < 40; ++b)
    {
        auto io = noiseBuffer (2, 512, b + 10);
        io.clear (1, 0, 512); // the host's second channel is not an input
        p.processBlock (io, midi);
        if (b > 20)
            for (int i = 0; i < 512; ++i)
                diff += std::abs (io.getSample (0, i) - io.getSample (1, i));
    }
    REQUIRE (diff > 1.0);
}

TEST_CASE ("State round trip restores every parameter and the A/B slots", "[plugin][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    juce::MemoryBlock saved;
    {
        zygote::ZygoteStereoProcessor p;
        setParam (p, zygote::params::id::width, 1.5f);
        p.getEditHistory().selectSlot (1);
        setParam (p, zygote::params::id::width, 0.4f);
        setParam (p, zygote::params::voiceDetuneId (3), 12.0f);
        p.getStateInformation (saved);
    }
    zygote::ZygoteStereoProcessor q;
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    auto value = [&q] (const juce::String& id) { return q.getValueTreeState().getRawParameterValue (id)->load(); };
    REQUIRE_THAT (value (zygote::params::id::width), Catch::Matchers::WithinAbs (0.4, 1e-3));
    REQUIRE_THAT (value (zygote::params::voiceDetuneId (3)), Catch::Matchers::WithinAbs (12.0, 1e-3));
    REQUIRE (q.getEditHistory().getActiveSlot() == 1);
    q.getEditHistory().selectSlot (0);
    REQUIRE_THAT (value (zygote::params::id::width), Catch::Matchers::WithinAbs (1.5, 1e-3));
}

TEST_CASE ("Parameter IDs are unique and the factory presets load", "[plugin][presets]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    juce::StringArray ids;
    for (auto* prm : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            REQUIRE_FALSE (ids.contains (r->getParameterID()));
            ids.add (r->getParameterID());
        }
    REQUIRE (ids.size() == p.getParameters().size());
    auto& pm = p.getPresetManager();
    int factory = 0;
    for (int i = 0; i < (int) pm.getPresets().size(); ++i)
        if (pm.getPresets()[(size_t) i].factory)
        {
            ++factory;
            REQUIRE (pm.load (i));
        }
    INFO (factory << " factory presets");
    REQUIRE (factory >= 0);
}

namespace
{
/** The state an earlier plug-in would have saved: none of the parameters added since, its state version. */
juce::MemoryBlock asSavedByVersion (int version, zygote::ZygoteStereoProcessor& p)
{
    namespace id = zygote::params::id;
    juce::StringArray added { id::engine,    id::linearPhase,  id::extractOn,  id::extractCenter, id::extractSides, id::extractFocus, id::limiterOn, id::limiterCeiling, id::limiterRelease,
                              id::monoSlope, id::guardPerBand, id::phaseAlign, id::doublerVanish, id::vocalVanish,  id::speaker,      id::matchedBypass };
    REQUIRE (added.size() == 16);
    if (version == 1)
        added.addArray ({ id::doublingEngine, id::vocalVibrato });
    juce::MemoryBlock data, old;
    p.getStateInformation (data);
    auto xml = juce::AudioProcessor::getXmlFromBinary (data.getData(), (int) data.getSize());
    REQUIRE (xml != nullptr);
    xml->setAttribute ("stateVersion", version);
    int removed = 0;
    for (auto* e = xml->getFirstChildElement(); e != nullptr;)
    {
        auto* next = e->getNextElement();
        if (added.contains (e->getStringAttribute ("id")))
        {
            xml->removeChildElement (e, true);
            ++removed;
        }
        e = next;
    }
    REQUIRE (removed == added.size());
    // The A/B slot as well.
    for (auto* e : xml->getChildIterator())
        for (auto* slot : e->getChildIterator())
            for (const auto& name : added)
                slot->removeAttribute (name);
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    return old;
}

/** 1: doubling engine 0.1, 2: engine 0.2 throughout, 3: engine 0.3. */
int engineOf (zygote::ZygoteStereoProcessor& p)
{
    auto value = [&p] (const char* id) { return juce::roundToInt (p.getValueTreeState().getRawParameterValue (id)->load()); };
    return value (zygote::params::id::engine) == 1 ? 3 : 1 + value (zygote::params::id::doublingEngine);
}
} // namespace

TEST_CASE ("A session opens with the engine of the version that saved it; a new instance has the latest", "[plugin][state][compat]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    for (int version : { 1, 2 })
    {
        juce::MemoryBlock old;
        {
            zygote::ZygoteStereoProcessor p;
            REQUIRE (engineOf (p) == 3);
            setParam (p, zygote::params::id::vocalOn, 1.0f);
            setParam (p, zygote::params::id::vocalMix, 0.7f);
            p.getEditHistory().selectSlot (1);
            setParam (p, zygote::params::id::doublerOn, 1.0f);
            old = asSavedByVersion (version, p);
        }
        zygote::ZygoteStereoProcessor q;
        q.setStateInformation (old.getData(), (int) old.getSize());
        INFO ("saved by version 0." << version);
        REQUIRE (engineOf (q) == version);
        REQUIRE (q.getValueTreeState().getRawParameterValue (zygote::params::id::doublerOn)->load() > 0.5f);
        q.getEditHistory().selectSlot (0); // the other slot was made with that version too
        REQUIRE (engineOf (q) == version);
        REQUIRE_THAT (q.getValueTreeState().getRawParameterValue (zygote::params::id::vocalMix)->load(), Catch::Matchers::WithinAbs (0.7, 1e-3));

        // Saved again by this version, the choice stays, whichever it is.
        for (int chosen : { 1, 2, 3 })
        {
            juce::MemoryBlock again;
            setParam (q, zygote::params::id::engine, chosen == 3 ? 1.0f : 0.0f);
            setParam (q, zygote::params::id::doublingEngine, chosen == 1 ? 0.0f : 1.0f);
            q.getStateInformation (again);
            zygote::ZygoteStereoProcessor r;
            r.setStateInformation (again.getData(), (int) again.getSize());
            REQUIRE (engineOf (r) == chosen);
        }
    }
}

TEST_CASE ("Presets: those of earlier versions keep their engine, new ones say theirs", "[plugin][presets][compat]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    auto& pm = p.getPresetManager();
    auto preset = [] (int schema, const juce::String& extra) {
        return "{\"schema\":\"zygote-stereo-preset\",\"schemaVersion\":" + juce::String (schema) + ",\"name\":\"Test\",\"parameters\":{\"vocalOn\":true" + extra + "}}";
    };
    REQUIRE (pm.applyJson (preset (1, {}), {}).wasOk());
    REQUIRE (engineOf (p) == 1);
    REQUIRE (pm.applyJson (preset (2, {}), {}).wasOk());
    REQUIRE (engineOf (p) == 2);
    REQUIRE (pm.applyJson (preset (2, ",\"doublingEngine\":\"Engine 0.1\""), {}).wasOk());
    REQUIRE (engineOf (p) == 1);
    REQUIRE (pm.applyJson (pm.captureCurrent ("Copy", "User", {}), {}).wasOk()); // saved and loaded again: unchanged
    REQUIRE (engineOf (p) == 1);
    REQUIRE (pm.applyJson (preset (3, {}), {}).wasOk());
    REQUIRE (engineOf (p) == 3);
    REQUIRE (pm.applyJson (preset (3, ",\"engine\":\"Engine 0.2\""), {}).wasOk());
    REQUIRE (engineOf (p) == 2);
    REQUIRE (pm.applyJson (pm.captureCurrent ("Copy", "User", {}), {}).wasOk());
    REQUIRE (engineOf (p) == 2);
    REQUIRE (pm.applyJson (preset (4, {}), {}).failed()); // a later version's file is refused, not misread

    int factory = 0;
    for (int i = 0; i < (int) pm.getPresets().size(); ++i)
        if (pm.getPresets()[(size_t) i].factory)
        {
            REQUIRE (pm.load (i));
            ++factory;
            INFO (pm.getPresets()[(size_t) i].name);
            REQUIRE (engineOf (p) == 3);
        }
    REQUIRE (factory > 200);
}

TEST_CASE ("The latency told to the host is the one the audio has", "[plugin][latency]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    REQUIRE (p.getLatencySamples() == 0);
    using namespace zygote::params;
    // Set before playback, or loaded with a session: known at once.
    setParam (p, id::extractOn, 1.0f);
    setParam (p, id::limiterOn, 1.0f);
    setParam (p, id::limiterCeiling, 0.0f);
    p.prepareToPlay (48000.0, 512);
    const int late = p.getLatencySamples();
    REQUIRE (late > 1000);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> in (2, 512 * 20), out (2, 512 * 20);
    in = noiseBuffer (2, in.getNumSamples(), 4);
    for (int b = 0; b < 20; ++b)
    {
        juce::AudioBuffer<float> io (2, 512);
        for (int c = 0; c < 2; ++c)
            io.copyFrom (c, 0, in, c, b * 512, 512);
        p.processBlock (io, midi);
        for (int c = 0; c < 2; ++c)
            out.copyFrom (c, b * 512, io, c, 0, 512);
    }
    for (int c = 0; c < 2; ++c)
        for (int i = 100; i + late < out.getNumSamples(); ++i)
            REQUIRE_THAT (out.getSample (c, i + late), Catch::Matchers::WithinAbs (in.getSample (c, i), 1.0e-6));
    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    zygote::ZygoteStereoProcessor q;
    q.setPlayConfigDetails (2, 2, 48000.0, 512);
    q.prepareToPlay (48000.0, 512);
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    REQUIRE (q.getLatencySamples() == late);
}

TEST_CASE ("The parameters of earlier versions keep their positions, new ones follow", "[plugin][compat]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p;
    const auto& all = p.getParameters();
    auto idAt = [&all] (int i) { return dynamic_cast<juce::RangedAudioParameter*> (all[i])->getParameterID(); };
    const int added = 16, version2 = all.size() - added;
    REQUIRE (idAt (0) == zygote::params::id::bypass);
    REQUIRE (idAt (version2 - 3) == zygote::params::id::motionPhase); // the last one of 0.1
    REQUIRE (idAt (version2 - 2) == zygote::params::id::vocalVibrato);
    REQUIRE (idAt (version2 - 1) == zygote::params::id::doublingEngine); // the last one of 0.2
    REQUIRE (idAt (version2) == zygote::params::id::engine);
    REQUIRE (idAt (all.size() - 1) == zygote::params::id::matchedBypass);
    // What changes the latency or the engine is not for automation.
    for (const char* pid : { zygote::params::id::engine, zygote::params::id::linearPhase, zygote::params::id::extractOn, zygote::params::id::limiterOn })
        REQUIRE_FALSE (p.getValueTreeState().getParameter (pid)->isAutomatable());
}

//==================================================================================================
// The assistant inside the plug-in.
namespace
{
using namespace zygote::stereo::assistant;

/** The user's folder is not touched: a temporary one instead. */
struct TemporaryFolder
{
    TemporaryFolder() : folder (juce::File::createTempFile ("zystereo_tests")) { zygote::presets::PresetManager::setRootDirectoryOverride (folder); }
    ~TemporaryFolder()
    {
        zygote::presets::PresetManager::setRootDirectoryOverride ({});
        folder.deleteRecursively();
    }
    juce::File folder;
};

/** A sung line on both channels, sample t of an endless song; wide: with ambience around it. */
float sung (juce::int64 t, int channel, double wide)
{
    const double fs = 48000.0, x = (double) t / fs, note = std::floor (x / 0.55), in = x - 0.55 * note;
    const double hz = 220.0 * std::pow (2.0, (double) (((int) note * 5) % 12) / 12.0);
    const double level = juce::jmin (1.0, in / 0.03) * juce::jmin (1.0, juce::jmax (0.0, 0.52 - in) / 0.05);
    double y = 0.0;
    for (int k = 1; k <= 12; ++k)
        y += std::sin (juce::MathConstants<double>::twoPi * std::fmod (k * hz * in, 1.0)) / k;
    double z = 0.0;
    if (wide > 0.0)
        for (int k = 0; k < 12; ++k)
            z += std::sin (juce::MathConstants<double>::twoPi * std::fmod ((211.0 + 173.7 * k + 31.3 * channel * (k + 1)) * x, 1.0));
    return (float) (0.2 * level * y + wide * 0.08 * z);
}

struct Song
{
    explicit Song (zygote::ZygoteStereoProcessor& p, double w = 0.0) : processor (p), wide (w)
    {
        processor.setPlayConfigDetails (2, 2, 48000.0, 480);
        processor.prepareToPlay (48000.0, 480);
    }
    juce::AudioBuffer<float> play (double seconds)
    {
        const int blocks = juce::roundToInt (seconds * 100.0);
        juce::AudioBuffer<float> all (2, blocks * 480);
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> io (2, 480);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 480; ++i)
                    io.setSample (c, i, (c == 1 ? right : 1.0f) * sung (at + i, c, wide));
            juce::MidiBuffer midi;
            processor.processBlock (io, midi);
            for (int c = 0; c < 2; ++c)
                all.copyFrom (c, b * 480, io, c, 0, 480);
            at += 480;
        }
        return all;
    }
    /** Plays for a time on the clock: the assistant counts what the user has really heard. */
    void listenTo (double seconds)
    {
        const auto until = juce::Time::getMillisecondCounter() + (juce::uint32) (seconds * 1000.0);
        while (juce::Time::getMillisecondCounter() < until)
        {
            (void) play (0.02);
            processor.getAssistant().tick();
            juce::Thread::sleep (10);
        }
    }
    zygote::ZygoteStereoProcessor& processor;
    double wide;
    float right = 1.0f; // gain of the right channel
    juce::int64 at = 0;
};

/** Listens to eleven seconds and has the proposals made. */
void letItSearch (Song& song)
{
    auto& a = song.processor.getAssistant();
    a.listen();
    (void) song.play (11.0);
    a.tick();
    REQUIRE (a.canPropose());
    a.propose();
    REQUIRE (a.getStage() == zygote::AssistantController::Stage::Searching);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == zygote::AssistantController::Stage::Ready);
}

std::vector<float> positions (zygote::ZygoteStereoProcessor& p)
{
    std::vector<float> v;
    for (auto* prm : p.getParameters())
        v.push_back (prm->getValue());
    return v;
}
} // namespace

TEST_CASE ("Engine settings and host parameters translate both ways", "[plugin][assistant]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    zygote::ZygoteStereoProcessor p, q;
    const zygote::params::ParameterReader readP (p.getValueTreeState()), readQ (q.getValueTreeState());
    juce::Random r (3);
    for (int round = 0; round < 25; ++round)
    {
        for (auto* prm : p.getParameters())
            prm->setValueNotifyingHost (round == 0 ? prm->getDefaultValue() : (r.nextInt (4) == 0 ? (float) r.nextInt (2) : r.nextFloat()));
        const auto settings = readP.read();
        const auto values = zygote::params::parameterValues (settings);
        REQUIRE ((int) values.size() == p.getParameters().size()); // none forgotten
        for (const auto& [pid, value] : values)
            setParam (q, pid, value);
        const auto &a = p.getParameters(), &b = q.getParameters();
        for (int i = 0; i < a.size(); ++i)
        {
            INFO (a[i]->getName (64));
            // Mono Below under 20 Hz is Off whatever its position.
            auto meant = [] (juce::AudioProcessorParameter* prm) { // a switch holds whatever number a host sends
                auto* r2 = dynamic_cast<juce::RangedAudioParameter*> (prm);
                return r2->convertTo0to1 (r2->convertFrom0to1 (r2->getValue()));
            };
            if (dynamic_cast<juce::RangedAudioParameter*> (a[i])->getParameterID() != zygote::params::id::monoBelow || settings.monoBelowHz > 0.0)
                REQUIRE_THAT (meant (b[i]), Catch::Matchers::WithinAbs (meant (a[i]), 1.0e-5));
        }
        // What the assistant tries is what a host would hold.
        const auto held = zygote::params::parameterValues (readP.asHeld (settings)), there = zygote::params::parameterValues (readQ.read());
        for (std::size_t i = 0; i < held.size(); ++i)
        {
            INFO (held[i].first);
            REQUIRE_THAT (held[i].second, Catch::Matchers::WithinRel (there[i].second, 1.0e-5f) || Catch::Matchers::WithinAbs (there[i].second, 1.0e-6));
        }
    }
}

TEST_CASE ("The assistant listens, proposes two settings, lets them be heard and undone as one step", "[plugin][assistant]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    zygote::ZygoteStereoProcessor p;
    setParam (p, zygote::params::id::width, 1.3f);
    setParam (p, zygote::params::id::outputGain, -2.0f);
    setParam (p, zygote::params::id::monitor, 1.0f); // listening to mono: not part of a proposal
    p.getEditHistory().clear();
    auto& a = p.getAssistant();
    a.listen(); // before the host has prepared anything
    REQUIRE (a.getStage() == zygote::AssistantController::Stage::Idle);
    REQUIRE (a.getProblem().isNotEmpty());

    Song song (p);
    const auto before = positions (p);
    letItSearch (song);
    REQUIRE (positions (p) == before); // nothing changes until the user chooses
    REQUIRE (a.getPlaying() == 0);
    REQUIRE (a.getFindings().source != Source::Auto);
    REQUIRE (a.getFindings().facts.narrow);
    for (int i = 0; i < 3; ++i)
        REQUIRE (a.getCard (i).measured);
    REQUIRE (a.getCard (2).reading.widthDeg > a.getCard (1).reading.widthDeg + 1.0);
    for (int i : { 1, 2 })
        REQUIRE_THAT (a.getCard (i).reading.loudness, Catch::Matchers::WithinAbs (a.getCard (0).reading.loudness, 0.08));

    // Back and forth: what the engine gets is what was measured, and the wiring stays.
    const zygote::params::ParameterReader reader (p.getValueTreeState());
    for (int which : { 1, 2, 1, 2 })
    {
        a.play (which);
        REQUIRE (a.getPlaying() == which);
        const auto now = zygote::params::parameterValues (reader.read()), wanted = zygote::params::parameterValues (a.getCard (which).settings);
        for (std::size_t i = 0; i < now.size(); ++i)
            if (! zygote::params::isExcludedFromPresets (now[i].first))
            {
                INFO (now[i].first);
                REQUIRE_THAT (now[i].second, Catch::Matchers::WithinRel (wanted[i].second, 1.0e-5f) || Catch::Matchers::WithinAbs (wanted[i].second, 1.0e-6));
            }
        REQUIRE (p.getValueTreeState().getRawParameterValue (zygote::params::id::monitor)->load() == 1.0f);
    }
    REQUIRE (p.getPresetManager().getCurrentName() == "Assistant 2");
    REQUIRE (p.getEditHistory().getNumUndoSteps() == 1);
    p.getEditHistory().undo();
    REQUIRE (positions (p) == before);
    a.tick();
    REQUIRE (a.getPlaying() == 0);
    p.getEditHistory().redo();
    a.tick();
    REQUIRE (a.getPlaying() == 2);
    a.play (0); // back by hand: nothing left to undo
    REQUIRE (positions (p) == before);
    REQUIRE (p.getEditHistory().getNumUndoSteps() == 0);
    // Somebody turns something: none of the three any more, and a new search starts from there.
    setParam (p, zygote::params::id::mix, 0.9f);
    a.tick();
    REQUIRE (a.getPlaying() == -1);
}

TEST_CASE ("Choices are remembered only when both have been heard; the watch starts with KEEP and is saved", "[plugin][assistant][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    const auto file = folder.folder.getChildFile ("Assistant taste.json");
    juce::MemoryBlock saved;
    float limit = 0.0f, widest = 0.0f;
    {
        zygote::ZygoteStereoProcessor p;
        Song song (p);
        auto& a = p.getAssistant();
        letItSearch (song);
        a.play (1);
        REQUIRE_FALSE (a.canRefine());
        song.listenTo (1.15);
        a.play (2);
        REQUIRE_FALSE (a.canRefine());
        song.listenTo (1.15);
        REQUIRE (a.canRefine());
        const auto champion = a.getCard (2).settings;
        const auto challenged = a.getCard (1).point;
        a.refine();
        REQUIRE (a.waitForWorker (60000));
        REQUIRE (file.existsAsFile());
        REQUIRE (a.getNumChoices() == 1);
        REQUIRE (a.getCard (2).settings == champion);
        REQUIRE ((a.getCard (1).point.amount != challenged.amount || a.getCard (1).point.character != challenged.character));
        REQUIRE (a.getPlaying() == 2);
        REQUIRE_FALSE (a.canRefine()); // the new one has not been heard yet
        // Moved on the map: on paper at once, measured when it is let go, and played if it was playing.
        a.moveTo (2, { 0.9, 0.1 }, false);
        REQUIRE_FALSE (a.getCard (2).measured);
        REQUIRE (a.getPlaying() == 2);
        const double said = a.getCard (2).reading.widthDeg;
        a.moveTo (2, { 0.9, 0.1 }, true);
        REQUIRE (a.waitForWorker (60000));
        REQUIRE (a.getCard (2).measured);
        REQUIRE_THAT (a.getCard (2).reading.widthDeg, Catch::Matchers::WithinAbs (said, 0.5));
        REQUIRE_FALSE (a.getPromise().on);
        a.keep(); // 1 has not been heard: nothing to learn
        REQUIRE (a.isKept());
        REQUIRE (a.getNumChoices() == 1);
        REQUIRE (a.getPromise().on);
        limit = a.getPromise().limitDb;
        widest = a.getPromise().widestDb;
        (void) song.play (5.0);
        a.tick();
        REQUIRE (a.getWatch().on);
        REQUIRE (a.getWatch().ready);
        REQUIRE (a.getWatch().passages == 0);
        p.getStateInformation (saved);
    }
    REQUIRE_FALSE (file.loadFileAsString().contains (juce::SystemStats::getFullUserName())); // places on a map and nothing else
    zygote::ZygoteStereoProcessor q;
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    REQUIRE (q.getAssistant().getPromise().on);
    REQUIRE_THAT (q.getAssistant().getPromise().limitDb, Catch::Matchers::WithinAbs (limit, 1.0e-4));
    REQUIRE_THAT (q.getAssistant().getPromise().widestDb, Catch::Matchers::WithinAbs (widest, 1.0e-4));
    // With the editor closed it goes on: a part that is much wider is noticed.
    Song chorus (q, 1.0);
    setParam (q, zygote::params::id::integrity, 0.0f);
    setParam (q, zygote::params::id::widthMode, 0.0f);
    setParam (q, zygote::params::id::width, 2.0f);
    (void) chorus.play (7.0);
    q.getAssistant().tick();
    REQUIRE (q.getAssistant().getWatch().passages >= 1);
    REQUIRE (q.getAssistant().getWatch().worstDb > limit);
    q.getAssistant().acknowledgeWatch();
    (void) chorus.play (0.1);
    q.getAssistant().tick();
    REQUIRE (q.getAssistant().getWatch().passages == 0);
    q.getAssistant().forgetTaste();
    REQUIRE (q.getAssistant().getNumChoices() == 0);
}

TEST_CASE ("The sound does not change while the assistant listens, searches or watches", "[plugin][assistant]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    zygote::ZygoteStereoProcessor plain, assisted;
    for (auto* p : { &plain, &assisted })
    {
        setParam (*p, zygote::params::id::width, 1.4f);
        setParam (*p, zygote::params::id::widthMode, 1.0f);
        setParam (*p, zygote::params::id::vocalOn, 1.0f);
    }
    Song a (plain, 0.3), b (assisted, 0.3);
    assisted.getAssistant().setWatching (true);
    assisted.getAssistant().listen();
    auto same = [&] (double seconds) {
        const auto x = a.play (seconds), y = b.play (seconds);
        for (int c = 0; c < 2; ++c)
            REQUIRE (std::memcmp (x.getReadPointer (c), y.getReadPointer (c), (size_t) x.getNumSamples() * sizeof (float)) == 0);
    };
    same (11.0);
    assisted.getAssistant().propose();
    same (2.0);
    REQUIRE (assisted.getAssistant().waitForWorker (60000));
    same (1.0);
}

TEST_CASE ("The assistant can be interrupted at any moment", "[plugin][assistant]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    using Stage = zygote::AssistantController::Stage;
    {
        zygote::ZygoteStereoProcessor p;
        Song song (p);
        p.getAssistant().listen();
        (void) song.play (2.0); // destroyed while it listens
    }
    for (int wait : { 0, 5, 60 })
    {
        zygote::ZygoteStereoProcessor p;
        Song song (p);
        p.getAssistant().listen();
        (void) song.play (11.0);
        p.getAssistant().propose();
        juce::Thread::sleep (wait); // destroyed while it searches
    }
    zygote::ZygoteStereoProcessor p;
    Song song (p);
    auto& a = p.getAssistant();
    a.listen();
    (void) song.play (3.0);
    REQUIRE_FALSE (a.canPropose());
    a.propose(); // too early: goes on listening
    REQUIRE (a.getStage() == Stage::Listening);
    a.cancel();
    REQUIRE (a.getStage() == Stage::Idle);
    a.listen();
    (void) song.play (11.0);
    a.propose();
    a.cancel();
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == Stage::Idle);
    REQUIRE_FALSE (a.getCard (1).valid);
    // Another goal in the middle of a search: only the last question is answered.
    a.listen();
    (void) song.play (11.0);
    a.propose();
    a.setGoal (Goal::Solid);
    a.setGoal (Goal::Wider);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == Stage::Ready);
    REQUIRE (a.getFindings().goal == Goal::Wider);
    REQUIRE_FALSE (a.getFindings().nothingToDo);
    a.setGoal (Goal::Solid); // the same recording, no need to listen again
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getFindings().nothingToDo); // a mono voice
    // Thirty seconds: it goes on by itself.
    a.setGoal (Goal::Wider);
    REQUIRE (a.waitForWorker (60000));
    a.listen();
    (void) song.play (31.0);
    a.tick();
    REQUIRE (a.getStage() == Stage::Searching);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE_THAT (a.getHeardSeconds(), Catch::Matchers::WithinAbs (30.0, 0.05));
    // A passage added to what was heard: three seconds are enough, and both count.
    a.listen (true);
    (void) song.play (4.0);
    REQUIRE (a.canPropose());
    a.propose();
    REQUIRE (a.waitForWorker (60000));
    REQUIRE_THAT (a.getFindings().facts.seconds, Catch::Matchers::WithinAbs (34.0, 0.1));
    // The host changes the sample rate while it listens.
    a.listen();
    (void) song.play (1.0);
    p.prepareToPlay (96000.0, 480);
    a.tick();
    REQUIRE (a.getStage() == Stage::Ready);
    REQUIRE (a.getProblem().isNotEmpty());
}

TEST_CASE ("A search given up leaves the proposals that were there", "[plugin][assistant]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    using Stage = zygote::AssistantController::Stage;
    zygote::ZygoteStereoProcessor p;
    Song song (p);
    auto& a = p.getAssistant();
    letItSearch (song);
    a.play (2);
    a.keep();
    const auto one = a.getCard (1).settings, two = a.getCard (2).settings;
    auto stillThere = [&] {
        REQUIRE (a.getStage() == Stage::Ready);
        REQUIRE (a.getCard (1).valid);
        REQUIRE (a.getCard (1).settings == one);
        REQUIRE (a.getCard (2).settings == two);
        REQUIRE (a.getPlaying() == 2);
        REQUIRE (a.isKept());
        REQUIRE_THAT (a.getHeardSeconds(), Catch::Matchers::WithinAbs (a.getFindings().facts.seconds, 0.01));
        REQUIRE (a.getFindings().goal == Goal::Wider);
    };
    stillThere();
    a.listen(); // given up while it listens
    (void) song.play (4.0);
    a.cancel();
    stillThere();
    a.listen(); // while it searches
    (void) song.play (12.0);
    a.propose();
    juce::Thread::sleep (30);
    a.cancel();
    REQUIRE (a.waitForWorker (60000));
    stillThere();
    a.listen(); // before the search has begun
    (void) song.play (12.0);
    a.propose();
    a.cancel();
    REQUIRE (a.waitForWorker (60000));
    stillThere();
    a.setGoal (Goal::Reference); // no recording to follow: a question, not a loss
    REQUIRE (a.getProblem().isNotEmpty());
    stillThere();
    a.loadReference (folder.folder.getChildFile ("nothing.wav"));
    REQUIRE (a.waitForWorker (60000));
    stillThere();
    a.setGoal (Goal::Wider);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == Stage::Ready);
    REQUIRE_FALSE (a.isKept()); // a new comparison, from what was kept
    REQUIRE (a.getPlaying() == 0);
    // Too quiet to search: said, and nothing lost.
    a.play (1);
    a.listen();
    juce::AudioBuffer<float> faint (2, 480);
    for (int b = 0; b < 1200; ++b)
    {
        for (int i = 0; i < 480; ++i)
            faint.setSample (0, i, i == 0 ? 0.0025f : 0.0f); // a tick now and then: recorded, but nothing to work on
        faint.copyFrom (1, 0, faint, 0, 0, 480);
        juce::MidiBuffer midi;
        p.processBlock (faint, midi);
    }
    REQUIRE (a.canPropose());
    a.propose();
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getProblem().isNotEmpty());
    REQUIRE (a.getStage() == Stage::Ready);
    REQUIRE (a.getPlaying() == 1);
}

TEST_CASE ("Only what is wrong: a channel upside down has one cure, and it can be kept", "[plugin][assistant][editor]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    zygote::ZygoteStereoProcessor p;
    Song song (p, 0.3);
    song.right = -1.0f;
    auto& a = p.getAssistant();
    a.setGoal (Goal::Repair);
    letItSearch (song);
    REQUIRE_FALSE (a.getFindings().nothingToDo);
    REQUIRE (a.getCard (1).valid);
    REQUIRE_FALSE (a.getCard (2).valid);
    REQUIRE (a.getCard (1).within);
    REQUIRE (a.getCard (1).repaired.size() == 1);
    REQUIRE (a.getCard (1).repaired[0].after > a.getCard (1).repaired[0].before + 3.0);
    a.play (2); // there is none
    REQUIRE (a.getPlaying() == 0);
    a.play (1);
    REQUIRE (a.getPlaying() == 1);
    REQUIRE (a.getCard (1).repaired[0].fault == Fault::Polarity);
    REQUIRE (p.getValueTreeState().getRawParameterValue (zygote::params::id::polarity)->load() == 3.0f); // Invert Right
    REQUIRE_FALSE (a.canRefine());
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
    dynamic_cast<zygote::ZygoteStereoEditor&> (*editor).showPage (zygote::ZygoteStereoEditor::Page::Assistant);
    for (int i = 0; i < 10; ++i)
        dynamic_cast<zygote::ZygoteStereoEditor&> (*editor).refreshFromProcessor();
    REQUIRE (editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f).isValid());
    p.editorBeingDeleted (editor.get());
    editor.reset();
    a.keep();
    REQUIRE (a.isKept());
    REQUIRE (a.getNumChoices() == 0); // nothing to like or dislike
    REQUIRE (a.getPromise().on);
}

TEST_CASE ("A session restored from another thread arrives whole", "[plugin][assistant][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    juce::MemoryBlock saved, again;
    auto fresh = [] { return std::make_unique<zygote::ZygoteStereoProcessor>(); }; // three of them are too much for a stack
    {
        const auto p = fresh();
        p->getAssistant().setGoal (Goal::Solid);
        p->getAssistant().setSource (Source::Mix);
        p->getAssistant().setWatching (true);
        p->getStateInformation (saved);
    }
    const auto q = fresh();
    std::thread host ([&] {
        q->setStateInformation (saved.getData(), (int) saved.getSize());
        q->getStateInformation (again); // and saved again before anybody has looked
    });
    host.join();
    q->getAssistant().tick();
    REQUIRE (q->getAssistant().getGoal() == Goal::Solid);
    REQUIRE (q->getAssistant().getSource() == Source::Mix);
    REQUIRE (q->getAssistant().getPromise().on);
    const auto r = fresh();
    r->setStateInformation (again.getData(), (int) again.getSize());
    REQUIRE (r->getAssistant().getGoal() == Goal::Solid);
    REQUIRE (r->getAssistant().getPromise().on);
}

TEST_CASE ("Like another track: the file is read once and its width is saved with the session", "[plugin][assistant][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    folder.folder.createDirectory();
    const auto file = folder.folder.getChildFile ("Wide song.wav");
    {
        juce::AudioBuffer<float> x (2, 48000 * 12);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < x.getNumSamples(); ++i)
                x.setSample (c, i, sung (i, c, 0.5));
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        const auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (24));
        REQUIRE (writer != nullptr);
        writer->writeFromAudioSampleBuffer (x, 0, x.getNumSamples());
    }
    juce::MemoryBlock saved;
    {
        zygote::ZygoteStereoProcessor p;
        Song song (p);
        auto& a = p.getAssistant();
        a.setGoal (Goal::Reference);
        a.listen();
        (void) song.play (11.0);
        a.propose();
        REQUIRE (a.getProblem().isNotEmpty()); // which recording?
        a.loadReference (folder.folder.getChildFile ("nothing.wav"));
        REQUIRE (a.waitForWorker (60000));
        REQUIRE (a.getProblem().isNotEmpty());
        a.loadReference (file); // the search follows by itself
        REQUIRE (a.waitForWorker (60000));
        REQUIRE (a.hasReference());
        REQUIRE (a.waitForWorker (60000));
        REQUIRE (a.getStage() == zygote::AssistantController::Stage::Ready);
        REQUIRE (a.getCard (2).reading.widthDeg > a.getCard (0).reading.widthDeg + 2.0);
        p.getStateInformation (saved);
    }
    file.deleteFile();
    zygote::ZygoteStereoProcessor q;
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    REQUIRE (q.getAssistant().getGoal() == Goal::Reference);
    REQUIRE (q.getAssistant().getReferenceName() == "Wide song");
    Song song (q);
    letItSearch (song);
    REQUIRE (q.getAssistant().getCard (2).valid);
}

TEST_CASE ("Like another track, by hand: a file of any kind, named in ZYSTEREO_REFERENCE_FILE", "[.byhand]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    const juce::File file (juce::SystemStats::getEnvironmentVariable ("ZYSTEREO_REFERENCE_FILE", {}));
    REQUIRE (file.existsAsFile());
    zygote::ZygoteStereoProcessor p;
    p.getAssistant().loadReference (file);
    REQUIRE (p.getAssistant().waitForWorker (60000));
    INFO (p.getAssistant().getProblem());
    REQUIRE (p.getAssistant().hasReference());
    WARN (p.getAssistant().getReferenceName() << ": " << (double) p.getAssistant().saveState().getProperty ("referenceWidth") << " degrees");
}

TEST_CASE ("Sessions without an assistant open as before, and those with one do not disturb the parameters", "[plugin][assistant][state][compat]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    juce::MemoryBlock saved, old;
    std::vector<float> before;
    {
        zygote::ZygoteStereoProcessor p;
        juce::Random r (9);
        for (auto* prm : p.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (prm);
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (ranged->convertFrom0to1 (r.nextFloat())));
        }
        p.getAssistant().setGoal (Goal::Repair);
        p.getAssistant().setSource (Source::Drums);
        p.getStateInformation (saved);
        before = positions (p);
    }
    zygote::ZygoteStereoProcessor q;
    q.setStateInformation (saved.getData(), (int) saved.getSize());
    const auto after = positions (q);
    for (std::size_t i = 0; i < after.size(); ++i)
        REQUIRE_THAT (after[i], Catch::Matchers::WithinAbs (before[i], 1.0e-3));
    REQUIRE (q.getAssistant().getGoal() == Goal::Repair);
    REQUIRE (q.getAssistant().getSource() == Source::Drums);
    // As version 0.3 saved it.
    auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    auto* child = xml->getChildByName (zygote::AssistantController::kStateType.toString());
    REQUIRE (child != nullptr);
    xml->removeChildElement (child, true);
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    q.setStateInformation (old.getData(), (int) old.getSize());
    REQUIRE (q.getAssistant().getGoal() == Goal::Wider);
    REQUIRE (q.getAssistant().getSource() == Source::Auto);
    REQUIRE_FALSE (q.getAssistant().getPromise().on);
    const auto again = positions (q);
    for (std::size_t i = 0; i < again.size(); ++i)
        REQUIRE_THAT (again[i], Catch::Matchers::WithinAbs (before[i], 1.0e-3));
}

TEST_CASE ("The assistant page shows every state, and closing the editor leaves nothing running", "[plugin][assistant][editor]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    zygote::ZygoteStereoProcessor p;
    Song song (p);
    auto& a = p.getAssistant();
    auto open = [&p] {
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditorAndMakeActive());
        dynamic_cast<zygote::ZygoteStereoEditor*> (e.get())->showPage (zygote::ZygoteStereoEditor::Page::Assistant);
        return e;
    };
    auto look = [] (juce::AudioProcessorEditor& e) {
        for (int i = 0; i < 10; ++i)
            dynamic_cast<zygote::ZygoteStereoEditor&> (e).refreshFromProcessor();
        const auto image = e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f);
        REQUIRE (image.getWidth() == e.getWidth());
    };
    auto close = [&p] (std::unique_ptr<juce::AudioProcessorEditor>& e) {
        p.editorBeingDeleted (e.get()); // as a plug-in wrapper does
        e.reset();
    };
    auto editor = open();
    look (*editor);
    a.listen();
    (void) song.play (1.0);
    look (*editor);
    close (editor); // while it listens: it stops listening
    REQUIRE (a.getStage() == zygote::AssistantController::Stage::Idle);
    editor = open();
    letItSearch (song);
    look (*editor);
    close (editor);
    editor = open(); // closed and opened again: the proposals are still there
    look (*editor);
    REQUIRE (a.getCard (1).valid);
    a.play (2);
    a.keep();
    look (*editor);
    close (editor); // kept: the recording stays as long as the watch may want to add to it
    REQUIRE (a.getStage() == zygote::AssistantController::Stage::Idle);
    REQUIRE (a.hasRecording());
    REQUIRE (a.getPromise().on);
    editor = open();
    look (*editor);
    a.listen (true); // a passage added afterwards: three seconds are enough, and both count
    (void) song.play (4.0);
    REQUIRE (a.canPropose());
    a.propose();
    REQUIRE (a.waitForWorker (60000));
    REQUIRE_THAT (a.getFindings().facts.seconds, Catch::Matchers::WithinAbs (15.0, 0.1));
    look (*editor);
    a.play (1);
    a.keep();
    close (editor);
    a.setWatching (false);
    REQUIRE_FALSE (a.hasRecording());

    // A choice in the two boxes reaches the controller a moment later: the page must not write the old one over it.
    editor = open();
    look (*editor);
    std::function<juce::ComboBox*(juce::Component&, const juce::String&)> find = [&find] (juce::Component& c, const juce::String& title) -> juce::ComboBox* {
        if (auto* box = dynamic_cast<juce::ComboBox*> (&c); box != nullptr && box->getTitle() == title)
            return box;
        for (auto* child : c.getChildren())
            if (auto* box = find (*child, title))
                return box;
        return nullptr;
    };
    auto* goal = find (*editor, "What you want");
    REQUIRE (goal != nullptr);
    REQUIRE (goal->getSelectedId() == 1);
    goal->setSelectedId (2, juce::sendNotificationAsync);
    look (*editor);
    REQUIRE (goal->getSelectedId() == 2);
    a.setGoal (Goal::Repair); // changed elsewhere: shown
    look (*editor);
    REQUIRE (goal->getSelectedId() == 3);
    close (editor);
}

TEST_CASE ("Proposals: what is not heard does not count, what is being measured is not kept, a new session clears the table", "[plugin][assistant][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    using Stage = zygote::AssistantController::Stage;
    zygote::ZygoteStereoProcessor p;
    Song song (p);
    auto& a = p.getAssistant();
    juce::MemoryBlock same, other;
    p.getStateInformation (same);
    letItSearch (song);
    // With BYPASS on neither of the two is heard.
    setParam (p, zygote::params::id::bypass, 1.0f);
    for (int which : { 1, 2 })
    {
        a.play (which);
        song.listenTo (1.15);
        REQUIRE (a.getCard (which).heard == 0.0);
    }
    setParam (p, zygote::params::id::bypass, 0.0f);
    // Let go on the map and kept at once: not before it has been measured.
    a.play (2);
    a.moveTo (2, { 0.8, 0.2 }, true);
    REQUIRE (a.isTrying());
    a.keep();
    REQUIRE_FALSE (a.isKept());
    // Undone while it was being measured: the answer does not bring it back.
    p.getEditHistory().undo();
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getCard (2).measured);
    REQUIRE (a.getPlaying() == 0);
    // The same session again (some hosts do it): the proposals are still good. Another one: they are not.
    p.setStateInformation (same.getData(), (int) same.getSize());
    REQUIRE (a.getStage() == Stage::Ready);
    REQUIRE (a.getCard (1).valid);
    {
        const auto q = std::make_unique<zygote::ZygoteStereoProcessor>();
        setParam (*q, zygote::params::id::width, 0.7f);
        q->getStateInformation (other);
    }
    p.setStateInformation (other.getData(), (int) other.getSize());
    REQUIRE (a.getStage() == Stage::Idle);
    REQUIRE_FALSE (a.getCard (0).valid);
    REQUIRE_FALSE (a.getCard (1).valid);
    REQUIRE_FALSE (a.hasRecording());
    REQUIRE_THAT (p.getValueTreeState().getRawParameterValue (zygote::params::id::width)->load(), Catch::Matchers::WithinAbs (0.7, 1.0e-5));
    // In the middle of a search too.
    a.listen();
    (void) song.play (11.0);
    a.propose();
    REQUIRE (a.getStage() == Stage::Searching);
    p.setStateInformation (same.getData(), (int) same.getSize());
    REQUIRE (a.getStage() == Stage::Idle);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == Stage::Idle);
    // A recording that waits for a file to follow is not lost if the user thinks better of it.
    a.setGoal (Goal::Reference);
    a.listen();
    (void) song.play (11.0);
    a.propose();
    REQUIRE (a.getProblem().isNotEmpty());
    REQUIRE (a.getStage() == Stage::Idle);
    a.setGoal (Goal::Wider);
    REQUIRE (a.getStage() == Stage::Searching);
    REQUIRE (a.waitForWorker (60000));
    REQUIRE (a.getStage() == Stage::Ready);
}

TEST_CASE ("The file of the choices: read when the page opens, never lost, never believed blindly", "[plugin][assistant][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    const TemporaryFolder folder;
    folder.folder.createDirectory();
    const auto file = folder.folder.getChildFile ("Assistant taste.json"), aside = folder.folder.getChildFile ("Assistant taste (not readable).json");
    const juce::String good = R"({"schema":"zygote-stereo-taste","schemaVersion":1,"choices":[)"
                              R"({"goal":0,"source":1,"mono":true,"preferred":[0.7,0.6],"other":[0.3,0.2]},)"
                              R"({"goal":0,"source":1,"mono":true,"preferred":["nan",0.6],"other":[0.3,"inf"]},)"
                              R"({"goal":99,"source":-4,"mono":true,"preferred":[7e300,-3],"other":[0.3,0.2]},)"
                              R"({"goal":0,"preferred":0.5}]})";
    REQUIRE (file.replaceWithText (good));
    zygote::ZygoteStereoProcessor p;
    auto& a = p.getAssistant();
    REQUIRE (a.getNumChoices() == 0);
    a.pageOpened();
    REQUIRE (a.getNumChoices() == 2); // the first, and the third with its numbers brought back where they can be
    const auto b = a.getBelief();
    for (double x : { b.mean[0], b.mean[1], b.vAmount, b.vCharacter, b.cov })
        REQUIRE (std::isfinite (x));

    // Damaged while we were working: what is known stays, the damaged file is set aside, the new choice is written.
    const juce::String damaged = "{ \"schema\": \"zygote-ste";
    REQUIRE (file.replaceWithText (damaged));
    Song song (p);
    letItSearch (song);
    a.play (1);
    song.listenTo (1.15);
    a.play (2);
    song.listenTo (1.15);
    a.keep();
    REQUIRE (a.getNumChoices() == 3);
    REQUIRE (aside.loadFileAsString() == damaged);
    zygote::ZygoteStereoProcessor q;
    q.getAssistant().pageOpened();
    REQUIRE (q.getAssistant().getNumChoices() == 3);
    q.getAssistant().forgetTaste();
    REQUIRE_FALSE (aside.existsAsFile());
    REQUIRE (q.getAssistant().getNumChoices() == 0);
}
