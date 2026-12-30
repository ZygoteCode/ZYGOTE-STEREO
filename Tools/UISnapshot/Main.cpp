// zystereo_ui_snapshot - renders the editor off-screen to a PNG after processing a synthetic stereo
// programme (a centred voice-like tone, a panned instrument, decorrelated ambience), so the interface
// can be reviewed without a host.
//
//   zystereo_ui_snapshot <out.png> [width height [page [view [parameter=value ...]]]]
//     stage=idle|listening|ready|kept|warning  (page assistant): how far the assistant has got;  goal=0..3
//     audio=file.wav: plays this (from the start, round and round) instead of the synthetic programme
//     page: assistant|imager|bands|pan|repair|shaper|doubler|voices|voice|motion|lookahead|global   view: bands|ms|lr|panmap

#include "PluginEditor/PluginEditor.h"
#include "PluginProcessor/PluginProcessor.h"

#include <cmath>

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf ("usage: zystereo_ui_snapshot <out.png> [width height [page]]\n");
        return 2;
    }
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
    const int width = argc >= 4 ? std::atoi (argv[2]) : 1240;
    const int height = argc >= 4 ? std::atoi (argv[3]) : 800;
    const juce::String pageName = argc >= 5 ? juce::String (argv[4]) : juce::String ("imager");
    const juce::String viewName = argc >= 6 ? juce::String (argv[5]) : juce::String ("bands");

    juce::ScopedJuceInitialiser_GUI juceInit;
    zygote::presets::PresetManager::setRootDirectoryOverride (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("zystereo_snapshot")); // not the user's folder
    zygote::ZygoteStereoProcessor processor;
    auto set = [&processor] (const char* id, float v) {
        if (auto* prm = processor.getValueTreeState().getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set (zygote::params::id::width, 1.5f);
    set (zygote::params::id::widthMode, 1.0f);
    set (zygote::params::id::integrity, 0.5f);
    set (zygote::params::id::monoBelow, 120.0f);
    set (pageName == "voice" ? zygote::params::id::vocalOn : zygote::params::id::doublerOn, 1.0f);
    juce::String stage ("ready");
    juce::AudioBuffer<float> music;
    double fs = 48000.0;
    for (int a = 6; a < argc; ++a)
    {
        const juce::String setting (argv[a]);
        if (setting.startsWith ("stage="))
            stage = setting.fromFirstOccurrenceOf ("=", false, false);
        if (setting.startsWith ("audio="))
        {
            const juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (setting.fromFirstOccurrenceOf ("=", false, false)));
            juce::WavAudioFormat wav;
            const std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (file.createInputStream().release(), true));
            if (reader == nullptr)
                return 1;
            music.setSize (2, (int) reader->lengthInSamples);
            reader->read (&music, 0, music.getNumSamples(), 0, true, true);
            fs = reader->sampleRate;
            continue;
        }
        if (setting.startsWith ("goal="))
            processor.getAssistant().setGoal ((zygote::stereo::assistant::Goal) setting.fromFirstOccurrenceOf ("=", false, false).getIntValue());
        set (setting.upToFirstOccurrenceOf ("=", false, false).toRawUTF8(), setting.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }
    const int block = 480;
    processor.setPlayConfigDetails (2, 2, fs, block);
    processor.prepareToPlay (fs, block);

    std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditorAndMakeActive());
    auto* editor = dynamic_cast<zygote::ZygoteStereoEditor*> (base.get());
    if (editor == nullptr)
        return 1;
    editor->setSize (width, height);
    const char* names[] = { "assistant", "imager", "bands", "pan", "repair", "shaper", "doubler", "voices", "voice", "motion", "lookahead", "global" };
    for (int i = 0; i < (int) zygote::ZygoteStereoEditor::Page::Count; ++i)
        if (pageName == names[i])
            editor->showPage ((zygote::ZygoteStereoEditor::Page) i);
    const char* views[] = { "bands", "ms", "lr", "panmap" };
    for (int i = 0; i < 4; ++i)
        if (viewName == views[i])
            editor->setAnalysisView (i);

    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    juce::Random rng (7);
    double phase = 0.0, phase2 = 0.0;
    auto& assistant = processor.getAssistant();
    const bool assisted = pageName == "assistant";
    if (assisted && stage != "idle")
        assistant.listen();
    const int blocks = assisted ? (stage == "listening" ? 1460 : 2600) : 400;
    double ambience = 0.03;
    for (int b = 0; b < blocks; ++b)
    {
        if (assisted && stage != "idle" && stage != "listening" && b == 1460)
        {
            assistant.propose();
            if (! assistant.waitForWorker (60000))
                return 1;
            assistant.play (1);
        }
        if (assisted && b >= 1460 && b % 10 == 0)
        {
            juce::Thread::sleep (60); // the assistant counts the seconds that were heard on the clock
            assistant.tick();
            if (b == 1660)
                assistant.play (2);
            if (b == 1960 && (stage == "kept" || stage == "warning"))
                assistant.keep();
            if (b == 1960 && stage == "warning")
                ambience = 0.35; // a part that is much wider than what was heard
        }
        for (int i = 0; i < block; ++i)
        {
            const double t = (b * block + i) / fs;
            phase += 2.0 * juce::MathConstants<double>::pi * 196.0 / fs;
            phase2 += 2.0 * juce::MathConstants<double>::pi * 330.0 / fs;
            double voice = 0.25 * (std::sin (phase) + 0.4 * std::sin (2 * phase) + 0.2 * std::sin (3 * phase)) * (0.6 + 0.4 * std::sin (2.0 * t));
            const double inst = 0.12 * std::sin (phase2);
            const double amb1 = ambience * (rng.nextFloat() * 2.0f - 1.0f), amb2 = ambience * (rng.nextFloat() * 2.0f - 1.0f);
            if (assisted) // a fuller sound: more partials, and a centre up to the top
            {
                for (int k = 4; k < 40; ++k)
                    voice += 0.09 * std::sin (k * phase) / k * (0.6 + 0.4 * std::sin (2.0 * t + 0.3 * k));
                voice += 0.03 * (rng.nextFloat() * 2.0f - 1.0f);
            }
            buffer.setSample (0, i, (float) (voice + 0.8 * inst + amb1));
            buffer.setSample (1, i, (float) (voice + 0.3 * inst + amb2));
            if (music.getNumSamples() > 0)
                for (int c = 0; c < 2; ++c)
                    buffer.setSample (c, i, music.getSample (c, (b * block + i) % music.getNumSamples()));
        }
        processor.processBlock (buffer, midi);
        if (b % 3 == 0)
            editor->refreshFromProcessor();
    }
    for (int k = 0; k < 30; ++k)
        editor->refreshFromProcessor();
    juce::Image img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    if (! stream.openedOk() || ! png.writeImageToStream (img, stream))
        return 1;
    std::printf ("wrote %s\n", out.getFullPathName().toRawUTF8());
    return 0;
}
