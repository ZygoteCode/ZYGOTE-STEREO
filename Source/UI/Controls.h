#pragma once

#include "UI/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <functional>

namespace zygote::ui
{
/** Rotary control bound to a parameter: name label, value read-out, tooltip, keyboard focus,
    double-click to reset to the parameter's default. */
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& name,
          Role role, const juce::String& tooltip);

    void resized() override;
    /** Re-reads the accent colour of the role (after a palette switch). */
    void refreshAccent() { slider.setColour (juce::Slider::rotarySliderFillColourId, colourOf (role)); }
    void setLabelText (const juce::String& text) { label.setText (text.toUpperCase(), juce::dontSendNotification); }

    juce::Slider slider;

private:
    Role role;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Toggle bound to a boolean parameter. */
class Toggle final : public juce::Component
{
public:
    Toggle (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& text,
            const juce::String& tooltip);
    void resized() override { button.setBounds (getLocalBounds()); }

    juce::ToggleButton button;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Label + combo box bound to a choice parameter. */
class ChoiceBox final : public juce::Component
{
public:
    ChoiceBox (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& name,
               const juce::String& tooltip);
    void resized() override;

    juce::ComboBox box;

private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

/** The monitor selector of the header: the eight signals, then the loudspeakers. Two parameters behind one list: a
    loudspeaker is chosen with the stereo signal, a signal at full range. */
class MonitorBox final : public juce::Component
{
public:
    MonitorBox (juce::AudioProcessorValueTreeState& state, const char* monitorId, const char* speakerId, const juce::String& tooltip);
    void resized() override;

    juce::ComboBox box;

private:
    void refresh();

    static constexpr int kSpeakerItems = 100; // item ID of loudspeaker 0
    juce::Label label;
    int signal = 0, loudspeaker = 0;
    juce::StringArray signals, loudspeakers;
    std::unique_ptr<juce::ParameterAttachment> monitor, speaker;
};

/** A value to read, under its name (e.g. the latency). */
class Readout final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Readout (const juce::String& name, const juce::String& tooltip);
    void set (const juce::String& value, const juce::String& note, bool highlighted);
    void paint (juce::Graphics&) override;

private:
    juce::String title, text, detail;
    bool lit = false;
};

/** Titled module panel (IMAGER / REPAIR / DOUBLER ...) with its enable switch in the title bar and
    a grid of child controls. Children are dimmed while the module is switched off. */
class ModulePanel final : public juce::Component, public juce::SettableTooltipClient, private juce::Button::Listener
{
public:
    ModulePanel (juce::AudioProcessorValueTreeState& state, const char* enableParameterId, const juce::String& title,
                 Role role, const juce::String& tooltip);
    ~ModulePanel() override;

    /** Adds a child placed in the grid (row-major, `columns` per row), `span` columns wide. */
    void addCell (juce::Component& c, int span = 1);
    /** Dims a cell, or one control of a StackCell, that has no effect with the present settings (it stays usable). */
    void setCellActive (juce::Component& c, bool isActive);
    void setColumns (int n) { columns = juce::jmax (1, n); }

    void paint (juce::Graphics&) override;
    void resized() override;

    Toggle enable;

private:
    void buttonClicked (juce::Button*) override { refreshDim(); }
    void buttonStateChanged (juce::Button*) override { refreshDim(); }
    void refreshDim();

    juce::String title;
    Role role;
    bool switchable = true;
    std::vector<juce::Component*> cells, inactive;
    std::vector<int> spans;
    int columns = 4;
};

/** Two controls stacked in one grid cell (e.g. two choice boxes, or a choice box and a toggle). */
class StackCell final : public juce::Component
{
public:
    StackCell (juce::Component& top, juce::Component& bottom, float topShare = 0.5f)
        : first (top), second (bottom), share (topShare)
    {
        addAndMakeVisible (first);
        addAndMakeVisible (second);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        first.setBounds (r.removeFromTop (juce::roundToInt ((float) r.getHeight() * share)));
        second.setBounds (r);
    }

private:
    juce::Component& first;
    juce::Component& second;
    float share;
};

/** Segmented selector for the operating mode. Click: switch mode and load its recommended
    settings. Ctrl/Cmd-click: switch the DSP strategy only. */
class ModeSelector final : public juce::Component
{
public:
    ModeSelector (juce::AudioProcessorValueTreeState& state, const char* parameterId,
                  std::function<void (int)> onLoadRecommended);
    void resized() override;

private:
    void select (int index, bool loadRecommended);
    void refresh (int index);

    juce::AudioProcessorValueTreeState& state;
    juce::RangedAudioParameter* parameter = nullptr;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::OwnedArray<juce::TextButton> buttons;
    std::function<void (int)> loadRecommended;
};

} // namespace zygote::ui
