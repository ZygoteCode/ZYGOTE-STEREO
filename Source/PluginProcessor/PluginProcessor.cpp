#include "PluginProcessor/PluginProcessor.h"

#include "PluginEditor/PluginEditor.h"

namespace zygote
{
ZygoteStereoProcessor::ZygoteStereoProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "ZYGOTE_STEREO_STATE", params::createParameterLayout()),
      history (*this, [] (const juce::String& pid) { return params::isMonitoringParameter (pid); },
               [] (const juce::String& pid) { return params::isExcludedFromPresets (pid); }),
      reader (state),
      assistant (state, reader, history)
{
    bypassParameter = dynamic_cast<juce::AudioParameterBool*> (state.getParameter (params::id::bypass));
    engine.setAnalysisWanted (false); // until an editor opens
    jassert (bypassParameter != nullptr);
    history.getContext = [this] { return getPresetManager().getCurrentName(); };
    history.setContext = [this] (const juce::String& name) { getPresetManager().setCurrentName (name); };
    scopeL.assign ((std::size_t) kScopeCapacity, 0.0f);
    scopeR.assign ((std::size_t) kScopeCapacity, 0.0f);
    scopeInL.assign ((std::size_t) kScopeCapacity, 0.0f);
    scopeInR.assign ((std::size_t) kScopeCapacity, 0.0f);
    for (auto* v : { &specL, &specR, &specInL, &specInR })
        v->assign ((std::size_t) kSpectrumCapacity, 0.0f);
    startTimerHz (20);
}

ZygoteStereoProcessor::~ZygoteStereoProcessor()
{
    stopTimer();
}

bool ZygoteStereoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    if (out == stereo)
        return in == stereo || in == mono;
    return out == mono && in == mono;
}

void ZygoteStereoProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    const int block = juce::jmax (1, maximumExpectedSamplesPerBlock);
    scratch.setSize (2, block, false, false, true);
    inputCopy.setSize (2, block, false, false, true);
    {
        const juce::ScopedLock lock (preparing);
        engine.setParameters (reader.read());
        engine.prepare (sampleRate, block);
    }
    assistant.setSampleRate (sampleRate);
    scopeDecimation = juce::jmax (1, juce::roundToInt (sampleRate / 24000.0));
    scopeFifo.reset();
    spectrumFifo.reset();
    reportLatency();
}

void ZygoteStereoProcessor::reportLatency()
{
    int samples = 0;
    {
        const juce::ScopedLock lock (preparing);
        samples = engine.latencyFor (reader.read());
    }
    setLatencySamples (samples); // tells the host only if it has changed
}

void ZygoteStereoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getMainBusNumInputChannels(), numOut = getMainBusNumOutputChannels();
    if (n <= 0 || numIn <= 0)
        return;
    if (scratch.getNumSamples() < n)
    {
        // A host that exceeds its announced block size: process in pieces of the prepared size.
        const int step = scratch.getNumSamples();
        for (int offset = 0; offset < n; offset += step)
        {
            juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), offset, juce::jmin (step, n - offset));
            juce::MidiBuffer none;
            processBlock (view, none);
        }
        return;
    }

    double songSeconds = -1.0;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            engine.setTransport (pos->getBpm().orFallback (0.0), pos->getPpqPosition().orFallback (0.0), pos->getIsPlaying());
            songSeconds = pos->getTimeInSeconds().orFallback (-1.0);
        }
    engine.setParameters (reader.read());

    float* l = buffer.getWritePointer (0);
    float* r = nullptr;
    if (numIn >= 2 && numOut >= 2)
        r = buffer.getWritePointer (1);
    else if (numOut >= 2) // mono -> stereo: the source on both channels
    {
        buffer.copyFrom (1, 0, buffer, 0, 0, n);
        r = buffer.getWritePointer (1);
    }
    else // mono -> mono: a stereo pair processed internally, folded down at the output
    {
        scratch.copyFrom (0, 0, buffer, 0, 0, n);
        r = scratch.getWritePointer (0);
    }
    inputCopy.copyFrom (0, 0, l, n);
    inputCopy.copyFrom (1, 0, r, n);
    assistant.beforeBlock (engine.foldWatch(), l, r, n, songSeconds);

    engine.process (l, r, n);
    assistant.afterBlock (engine.foldWatch());

    if (numOut == 1)
        for (int i = 0; i < n; ++i)
            l[i] = 0.5f * (l[i] + r[i]);

    pushScope (l, r, inputCopy.getReadPointer (0), inputCopy.getReadPointer (1), n);
    pushSpectrum (l, r, inputCopy.getReadPointer (0), inputCopy.getReadPointer (1), n);
    telemetry.back() = engine.telemetry();
    telemetry.publish();
}

void ZygoteStereoProcessor::pushScope (const float* l, const float* r, const float* il, const float* ir, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        if (++scopePhase < scopeDecimation)
            continue;
        scopePhase = 0;
        int s1, n1, s2, n2;
        scopeFifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 + n2 < 1)
            return; // the editor is not reading: drop
        const int at = n1 > 0 ? s1 : s2;
        scopeL[(std::size_t) at] = l[i];
        scopeR[(std::size_t) at] = r[i];
        scopeInL[(std::size_t) at] = il[i];
        scopeInR[(std::size_t) at] = ir[i];
        scopeFifo.finishedWrite (1);
    }
}

void ZygoteStereoProcessor::pushSpectrum (const float* l, const float* r, const float* il, const float* ir, int n) noexcept
{
    int s1, n1, s2, n2;
    spectrumFifo.prepareToWrite (n, s1, n1, s2, n2);
    auto copy = [&] (int start, int count, int offset) {
        for (int i = 0; i < count; ++i)
        {
            const auto k = (std::size_t) (start + i);
            specL[k] = l[offset + i];
            specR[k] = r[offset + i];
            specInL[k] = il[offset + i];
            specInR[k] = ir[offset + i];
        }
    };
    copy (s1, n1, 0);
    copy (s2, n2, n1);
    spectrumFifo.finishedWrite (n1 + n2); // a full FIFO (editor closed) drops the rest of the block
}

int ZygoteStereoProcessor::readSpectrum (float* left, float* right, float* inLeft, float* inRight, int maxFrames) noexcept
{
    int s1, n1, s2, n2;
    spectrumFifo.prepareToRead (maxFrames, s1, n1, s2, n2);
    auto copy = [&] (int start, int count, int offset) {
        for (int i = 0; i < count; ++i)
        {
            const auto k = (std::size_t) (start + i);
            left[offset + i] = specL[k];
            right[offset + i] = specR[k];
            inLeft[offset + i] = specInL[k];
            inRight[offset + i] = specInR[k];
        }
    };
    copy (s1, n1, 0);
    copy (s2, n2, n1);
    spectrumFifo.finishedRead (n1 + n2);
    return n1 + n2;
}

int ZygoteStereoProcessor::readScope (float* left, float* right, float* inLeft, float* inRight, int maxPoints) noexcept
{
    int s1, n1, s2, n2;
    scopeFifo.prepareToRead (maxPoints, s1, n1, s2, n2);
    auto copy = [&] (int start, int count, int offset) {
        for (int i = 0; i < count; ++i)
        {
            const auto k = (std::size_t) (start + i);
            left[offset + i] = scopeL[k];
            right[offset + i] = scopeR[k];
            inLeft[offset + i] = scopeInL[k];
            inRight[offset + i] = scopeInR[k];
        }
    };
    copy (s1, n1, 0);
    copy (s2, n2, n1);
    scopeFifo.finishedRead (n1 + n2);
    return n1 + n2;
}

presets::PresetManager& ZygoteStereoProcessor::getPresetManager()
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (presetManager == nullptr)
        presetManager = std::make_unique<presets::PresetManager> (state);
    return *presetManager;
}

void ZygoteStereoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty ("stateVersion", params::kStateVersion, nullptr);
    tree.removeChild (tree.getChildWithName (EditHistory::kCompareType), nullptr);
    tree.appendChild (history.saveCompareState(), nullptr);
    tree.removeChild (tree.getChildWithName (AssistantController::kStateType), nullptr);
    tree.appendChild (assistant.saveState(), nullptr);
    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void ZygoteStereoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    const auto compare = tree.getChildWithName (EditHistory::kCompareType);
    tree.removeChild (compare, nullptr);
    const auto assisted = tree.getChildWithName (AssistantController::kStateType);
    tree.removeChild (assisted, nullptr);
    const int version = tree.getProperty ("stateVersion", 1);

    juce::StringArray present;
    for (const auto& child : tree)
        present.add (child.getProperty ("id").toString());
    {
        const juce::ScopedLock lock (restoring);
        state.replaceState (tree);
    }
    // Parameters a session does not contain: it was saved by an older version.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! present.contains (ranged->getParameterID()))
                ranged->setValueNotifyingHost (params::valueForOlderFile (*ranged, version));
    history.restoreCompareState (compare);
    assistant.restoreState (assisted);
    reportLatency();
}

juce::AudioProcessorEditor* ZygoteStereoProcessor::createEditor()
{
    return new ZygoteStereoEditor (*this);
}

} // namespace zygote

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new zygote::ZygoteStereoProcessor();
}
