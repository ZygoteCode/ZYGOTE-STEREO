// Plugin integration: bus layouts, parameters, state, bypass, A/B, factory presets.
#include "PluginProcessor/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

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
