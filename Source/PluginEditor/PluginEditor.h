#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "UI/AssistantPanel.h"
#include "UI/Controls.h"
#include "UI/PresetBar.h"
#include "UI/Scope.h"
#include "UI/ZygoteLookAndFeel.h"
#include "Utilities/Advisor.h"

namespace zygote
{
class ZygoteStereoProcessor;

/** ZYGOTE STEREO editor (same visual identity as ZYGOTE COMP): header with presets, undo/redo, A/B,
    quality, monitoring and bypass; the field analysis (vectorscope, correlation and balance, L/R/M/S
    levels, width by frequency, history, integrity report, assisted suggestions); the main controls;
    the assistant and one page per module. Reads the engine telemetry lock-free at 30 Hz. */
class ZygoteStereoEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ZygoteStereoEditor (ZygoteStereoProcessor&);
    ~ZygoteStereoEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    enum class Page
    {
        Assistant = 0,
        Imager,
        Bands,
        BandPan,
        Repair,
        Shaper,
        Doubler,
        Voices,
        VoiceDoubler,
        Motion,
        Lookahead,
        Global,
        Count
    };
    void showPage (Page p);
    /** Analysis view in the centre: 0 = width by frequency (bands), 1 = mid/side spectrum,
        2 = left/right spectrum, 3 = pan map. */
    void setAnalysisView (int view);
    /** Pulls the latest telemetry and scope points (the timer calls it; public for the snapshot tool). */
    void refreshFromProcessor();

private:
    void timerCallback() override { refreshFromProcessor(); }
    void refreshHistoryButtons();
    void refreshSuggestions();
    ui::Knob& knob (std::vector<std::unique_ptr<ui::Knob>>& list, const juce::String& pid, const juce::String& name, ui::Role role,
                    const juce::String& tip);

    ZygoteStereoProcessor& processor;
    ui::ZygoteLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips { this, 600 };

    // header
    ui::PresetBar presetBar;
    juce::TextButton undoButton { "UNDO" }, redoButton { "REDO" }, slotA { "A" }, slotB { "B" }, copySlot { "A>B" };
    ui::ChoiceBox quality;
    ui::MonitorBox monitor;
    ui::Toggle bypass;
    int historySeen = -1;

    // analysis
    ui::Vectorscope scope;
    ui::CorrelationMeter correlation;
    ui::FieldLevels levels;
    ui::BandFieldView bandView;
    ui::HistoryView history;
    ui::IntegrityReport report;
    ui::SpectrumView spectrum;
    std::array<juce::TextButton, 4> viewButtons;
    int analysisView = 0;
    std::vector<float> scopeL, scopeR, scopeInL, scopeInR;
    std::vector<float> specL, specR, specInL, specInR;
    int historyTick = 0;

    // assisted suggestions
    juce::Label assistTitle;
    std::array<juce::Label, 3> suggestionText;
    std::array<juce::TextButton, 3> applyButton;
    std::vector<Suggestion> suggestions;
    int suggestionTick = 0;

    // main row
    std::vector<std::unique_ptr<ui::Knob>> mainKnobs;
    ui::ChoiceBox widthMode, routing;
    ui::Toggle autoGain;

    // module pages
    ui::AssistantPanel assistantPanel;
    std::array<std::unique_ptr<ui::ModulePanel>, (size_t) Page::Count> pages; // none for the assistant
    std::array<juce::TextButton, (size_t) Page::Count> tabs;
    std::vector<std::unique_ptr<ui::Knob>> pageKnobs;
    std::vector<std::unique_ptr<ui::ChoiceBox>> pageChoices;
    /** Controls that do nothing with the present settings are dimmed. */
    struct Dependent
    {
        Page page;
        juce::Component* cell;
        std::function<bool()> active;
    };
    std::vector<Dependent> dependents;
    ui::Readout latency { "Latency", "What the look-ahead stages that are on cost. The host is told and lines the tracks up." };
    std::vector<std::unique_ptr<ui::Toggle>> pageToggles;
    std::vector<std::unique_ptr<ui::StackCell>> stackCells;
    juce::TextButton resetLoudness { "RESET LUFS" };
    Page page = Page::Imager;
    int nameTick = 0;

    stereo::EngineTelemetry tele {};
    juce::Rectangle<int> headerArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZygoteStereoEditor)
};

} // namespace zygote
