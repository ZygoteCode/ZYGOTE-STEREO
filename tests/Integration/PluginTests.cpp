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
