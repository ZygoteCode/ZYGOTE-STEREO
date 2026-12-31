#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Assistant/AssistantController.h"
#include "DSP/Engine/StereoEngine.h"
#include "Parameters/ParameterLayout.h"
#include "Presets/PresetManager.h"
#include "Utilities/EditHistory.h"
#include "Utilities/TelemetryExchange.h"

namespace zygote
{
/** ZYGOTE STEREO audio processor (JUCE side). All signal processing lives in the JUCE-independent
    zygote_stereo_dsp library; this class adapts host callbacks, buses, parameters, state, presets
    and the data the editor displays.

    Layouts: stereo -> stereo, mono -> stereo (a mono source widened or doubled) and mono -> mono
    (processed as a stereo pair and folded down: what the source would give on a mono bus).

    Latency: zero, unless a look-ahead stage is on. The host is told when playback is prepared, when a session is loaded, and
    within 50 ms of a change (from the message thread: the audio thread never calls the host). */
class ZygoteStereoProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    ZygoteStereoProcessor();
    ~ZygoteStereoProcessor() override;

    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    const juce::String getName() const override { return "ZYGOTE STEREO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.25 + getLatencySamples() / juce::jmax (8000.0, getSampleRate()); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return state; }
    presets::PresetManager& getPresetManager();
    EditHistory& getEditHistory() noexcept { return history; }
    AssistantController& getAssistant() noexcept { return assistant; }
    /** Held while a session is being restored, by whatever thread the host does it on: the state is not to be read meanwhile. */
    const juce::CriticalSection& getRestoreLock() const noexcept { return restoring; }

    /** Message thread: latest engine telemetry (returns false if nothing new). */
    bool readTelemetry (stereo::EngineTelemetry& out) noexcept { return telemetry.read (out); }

    /** Scope samples, output and input of the same frames, decimated to about 24 kHz: single
        producer (audio thread), single consumer (editor). Returns the number of points read. */
    static constexpr int kScopeCapacity = 16384;
    int readScope (float* left, float* right, float* inLeft, float* inRight, int maxPoints) noexcept;

    /** Full-rate output and input samples for the spectrum and pan-map views (same single-producer,
        single-consumer scheme). Returns the number of frames read. */
    static constexpr int kSpectrumCapacity = 32768;
    int readSpectrum (float* left, float* right, float* inLeft, float* inRight, int maxFrames) noexcept;

    /** Restarts the integrated loudness meters (any thread). */
    void resetLoudness() noexcept { engine.requestLoudnessReset(); }
    /** The editor calls this when it opens and closes: without a reader the field analysis is idle. */
    void setAnalysisWanted (bool wanted) noexcept { engine.setAnalysisWanted (wanted); }
    [[nodiscard]] double getEngineSampleRate() const noexcept { return engine.sampleRate(); }

protected:
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

private:
    void timerCallback() override
    {
        reportLatency();
        assistant.tick();
    }
    void reportLatency();
    void pushScope (const float* l, const float* r, const float* il, const float* ir, int n) noexcept;
    void pushSpectrum (const float* l, const float* r, const float* il, const float* ir, int n) noexcept;

    juce::AudioProcessorValueTreeState state;
    EditHistory history;
    params::ParameterReader reader;
    stereo::StereoEngine engine;
    juce::CriticalSection preparing; // prepareToPlay() against reportLatency(); never taken by the audio thread
    juce::AudioParameterBool* bypassParameter = nullptr;
    std::unique_ptr<presets::PresetManager> presetManager;
    TripleBuffer<stereo::EngineTelemetry> telemetry;

    juce::CriticalSection restoring;
    AssistantController assistant; // after what it refers to: it goes first

    juce::AudioBuffer<float> scratch, inputCopy;
    juce::AbstractFifo scopeFifo { kScopeCapacity };
    std::vector<float> scopeL, scopeR, scopeInL, scopeInR;
    int scopeDecimation = 1, scopePhase = 0;
    juce::AbstractFifo spectrumFifo { kSpectrumCapacity };
    std::vector<float> specL, specR, specInL, specInR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZygoteStereoProcessor)
};

} // namespace zygote
