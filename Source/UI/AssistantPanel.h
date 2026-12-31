#pragma once

#include "Assistant/AssistantController.h"
#include "UI/Theme.h"

namespace zygote::ui
{
/** The ASSISTANT page: what the sound is and what is wanted, the listening, the three settings to compare with their measured numbers,
    the map with the learned taste, and the watch. It shows the state of the AssistantController and passes the clicks on to it;
    everything it draws can be left and found again, since the controller lives in the processor. */
class AssistantPanel final : public juce::Component, public juce::TooltipClient, public juce::FileDragAndDropTarget
{
public:
    explicit AssistantPanel (AssistantController& controller);
    ~AssistantPanel() override;

    /** Called by the editor at its own rate. monoOutput: the plug-in sits on a mono bus; bypassed: nothing it is set to can be heard. */
    void refresh (bool monoOutput, bool bypassed);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void visibilityChanged() override;
    juce::String getTooltip() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    /** Texts, also for the tests. */
    [[nodiscard]] static juce::StringArray describe (const stereo::StereoParameters& settings);
    [[nodiscard]] juce::String statusText() const;
    [[nodiscard]] juce::String watchText() const;

private:
    void refresh() { refresh (mono, silent); }
    void mainButtonClicked();
    void chooseReference();
    [[nodiscard]] juce::StringArray linesOf (int card) const;
    [[nodiscard]] juce::Point<float> placeOf (stereo::assistant::Point p) const;
    [[nodiscard]] stereo::assistant::Point pointAt (juce::Point<float> position) const;
    void paintCard (juce::Graphics&, int card, juce::Rectangle<float> area);
    void paintMap (juce::Graphics&);
    [[nodiscard]] bool hasMap() const;
    [[nodiscard]] float scale() const noexcept { return (float) getHeight() / 240.0f; }

    AssistantController& assistant;
    juce::ComboBox source, goal;
    juce::TextButton mainButton, cancelButton { "CANCEL" }, referenceButton { "CHOOSE FILE..." };
    std::array<juce::TextButton, 2> keep, refine;
    juce::TextButton forget { "FORGET" }, hearThis { "HEAR THIS TOO" }, fine { "OK" };
    juce::ToggleButton watch { "WATCH" };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<float> listenArea, mapArea, tasteArea, watchArea, progressArea;
    std::array<juce::Rectangle<float>, 3> cardArea;
    int dragging = 0;            // proposal being moved on the map
    bool forgetArmed = false;    // the button asks once more
    juce::uint32 forgetTime = 0;
    bool mono = false, silent = false; // as refresh() was told
    int shownSource = -1, shownGoal = -1; // last written into the two boxes: they are written only when the controller has changed its mind
    juce::String seen;           // what is on the screen, to repaint only when it changes
};

} // namespace zygote::ui
