#include "UI/Controls.h"

#include <algorithm>

namespace zygote::ui
{
Knob::Knob (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& name,
            Role r, const juce::String& tooltip)
    : role (r)
{
    label.setText (name.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setColour (juce::Slider::rotarySliderFillColourId, colourOf (role));
    slider.setTooltip (tooltip);
    slider.setTitle (name);
    slider.setDescription (tooltip);
    slider.setWantsKeyboardFocus (true);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityModeParameters (0.8, 1, 0.05, true, juce::ModifierKeys::shiftModifier);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, parameterId, slider);
    if (auto* p = state.getParameter (parameterId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (juce::jlimit (14, 20, r.getHeight() / 7)));
    slider.setBounds (r);
}

//==================================================================================================
Toggle::Toggle (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& text,
                const juce::String& tooltip)
{
    button.setButtonText (text);
    button.setTooltip (tooltip);
    button.setTitle (text);
    button.setDescription (tooltip);
    addAndMakeVisible (button);
    if (parameterId != nullptr)
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, parameterId, button);
    else
    {
        // A panel without an on/off switch: the title is shown as a permanently lit label.
        button.setToggleState (true, juce::dontSendNotification);
        button.setInterceptsMouseClicks (false, false);
    }
}

//==================================================================================================
ChoiceBox::ChoiceBox (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::String& name,
                      const juce::String& tooltip)
{
    label.setText (name.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (parameterId)))
        box.addItemList (choice->choices, 1);
    box.setTooltip (tooltip);
    box.setTitle (name);
    box.setDescription (tooltip);
    addAndMakeVisible (box);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, parameterId, box);
}

void ChoiceBox::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (juce::jlimit (14, 20, r.getHeight() / 4)));
    box.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 4, 130), juce::jmin (r.getHeight(), 26)));
}

//==================================================================================================
MonitorBox::MonitorBox (juce::AudioProcessorValueTreeState& state, const char* monitorId, const char* speakerId, const juce::String& tooltip)
{
    label.setText ("MONITOR", juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
    signals = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (monitorId))->choices;
    loudspeakers = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (speakerId))->choices;
    box.addItemList (signals, 1);
    box.addSeparator();
    for (int i = 1; i < loudspeakers.size(); ++i)
        box.addItem (loudspeakers[i], kSpeakerItems + i);
    box.setTooltip (tooltip);
    box.setTitle ("Monitor");
    box.setDescription (tooltip);
    addAndMakeVisible (box);
    monitor = std::make_unique<juce::ParameterAttachment> (*state.getParameter (monitorId), [this] (float v) { signal = juce::roundToInt (v); refresh(); });
    speaker = std::make_unique<juce::ParameterAttachment> (*state.getParameter (speakerId), [this] (float v) { loudspeaker = juce::roundToInt (v); refresh(); });
    monitor->sendInitialUpdate();
    speaker->sendInitialUpdate();
    box.onChange = [this] {
        const int id = box.getSelectedId();
        if (id <= 0)
            return;
        monitor->setValueAsCompleteGesture (id > kSpeakerItems ? 0.0f : (float) (id - 1));
        speaker->setValueAsCompleteGesture (id > kSpeakerItems ? (float) (id - kSpeakerItems) : 0.0f);
    };
}

void MonitorBox::refresh()
{
    box.setSelectedId (loudspeaker > 0 ? kSpeakerItems + loudspeaker : signal + 1, juce::dontSendNotification);
    if (loudspeaker > 0 && signal > 0) // set apart, by automation or by a session
        box.setText (loudspeakers[loudspeaker] + ": " + signals[signal], juce::dontSendNotification);
}

void MonitorBox::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (juce::jlimit (14, 20, r.getHeight() / 4)));
    box.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 4, 130), juce::jmin (r.getHeight(), 26)));
}

//==================================================================================================
Readout::Readout (const juce::String& name, const juce::String& tooltip) : title (name.toUpperCase())
{
    setTooltip (tooltip);
    setTitle (name);
}

void Readout::set (const juce::String& value, const juce::String& note, bool highlighted)
{
    if (value == text && note == detail && highlighted == lit)
        return;
    text = value;
    detail = note;
    lit = highlighted;
    setDescription (value + " " + note);
    repaint();
}

void Readout::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (colours::textSecondary);
    g.setFont (font (11.0f, true));
    g.drawText (title, r.removeFromTop (18.0f), juce::Justification::centred);
    g.setColour (lit ? colours::accent : colours::textPrimary);
    g.setFont (font (20.0f, true));
    g.drawText (text, r.removeFromTop (r.getHeight() * 0.5f), juce::Justification::centredBottom);
    g.setColour (colours::textMuted);
    g.setFont (font (11.0f));
    g.drawText (detail, r.withTrimmedTop (3.0f), juce::Justification::centredTop);
}

//==================================================================================================
ModulePanel::ModulePanel (juce::AudioProcessorValueTreeState& state, const char* enableParameterId, const juce::String& t,
                          Role r, const juce::String& tooltip)
    : enable (state, enableParameterId, t.toUpperCase(), tooltip), title (t), role (r), switchable (enableParameterId != nullptr)
{
    setTitle (t + " module");
    addAndMakeVisible (enable);
    enable.setVisible (switchable); // a panel without an on/off parameter shows its title only
    if (! switchable)
        setTooltip (tooltip);
    enable.button.addListener (this);
}

ModulePanel::~ModulePanel()
{
    enable.button.removeListener (this);
}

void ModulePanel::addCell (juce::Component& c, int span)
{
    cells.push_back (&c);
    spans.push_back (juce::jlimit (1, columns, span));
    addAndMakeVisible (c);
    refreshDim();
}

void ModulePanel::setCellActive (juce::Component& c, bool isActive)
{
    if (std::find (cells.begin(), cells.end(), &c) == cells.end())
    {
        c.setAlpha (isActive ? 1.0f : 0.45f); // one of the two controls of a StackCell
        return;
    }
    const auto it = std::find (inactive.begin(), inactive.end(), &c);
    if (isActive == (it == inactive.end()))
        return;
    if (isActive)
        inactive.erase (it);
    else
        inactive.push_back (&c);
    refreshDim();
}

void ModulePanel::refreshDim()
{
    const bool on = enable.button.getToggleState();
    for (auto* c : cells)
        c->setAlpha (on && std::find (inactive.begin(), inactive.end(), c) == inactive.end() ? 1.0f : 0.45f);
    repaint();
}

void ModulePanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawPanel (g, r, 8.0f);
    const bool on = enable.button.getToggleState();
    auto bar = r.removeFromTop (30.0f).reduced (1.0f, 1.0f);
    g.setColour ((on ? colourOf (role) : colours::textMuted).withAlpha (on ? 0.85f : 0.4f));
    g.fillRoundedRectangle (bar.removeFromLeft (4.0f).withTrimmedTop (6.0f).withTrimmedBottom (6.0f).translated (6.0f, 0.0f), 2.0f);
    if (! switchable)
    {
        g.setColour (colours::textPrimary);
        g.setFont (font (13.0f, true));
        g.drawText (title.toUpperCase(), bar.withTrimmedLeft (14.0f), juce::Justification::centredLeft);
    }
}

void ModulePanel::resized()
{
    auto r = getLocalBounds().reduced (8, 4);
    auto bar = r.removeFromTop (26);
    enable.setBounds (bar.withTrimmedLeft (12).withWidth (juce::jmin (180, bar.getWidth() - 12)));
    r.removeFromTop (4);
    const int n = (int) cells.size();
    if (n == 0)
        return;
    std::vector<juce::Point<int>> places; // column and row of each cell
    int column = 0, row = 0;
    for (int span : spans)
    {
        if (column + span > columns)
        {
            column = 0;
            ++row;
        }
        places.push_back ({ column, row });
        column += span;
    }
    const int cw = r.getWidth() / columns, rh = r.getHeight() / (row + 1);
    for (std::size_t i = 0; i < cells.size(); ++i)
        cells[i]->setBounds (r.getX() + places[i].x * cw, r.getY() + places[i].y * rh, cw * spans[i], rh);
}

//==================================================================================================
ModeSelector::ModeSelector (juce::AudioProcessorValueTreeState& s, const char* parameterId,
                            std::function<void (int)> onLoadRecommended)
    : state (s), loadRecommended (std::move (onLoadRecommended))
{
    parameter = state.getParameter (parameterId);
    jassert (parameter != nullptr);
    setTitle ("Operating mode");

    const auto names = dynamic_cast<juce::AudioParameterChoice*> (parameter)->choices;
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->setTooltip ("Click: switch to " + names[i] + " and load its recommended settings.\n"
                       "Ctrl+click: switch the processing strategy only, keeping your settings.");
        b->setTitle (names[i] + " mode");
        b->setWantsKeyboardFocus (true);
        b->onClick = [this, i] {
            const auto mods = juce::ModifierKeys::getCurrentModifiers();
            select (i, ! (mods.isCommandDown() || mods.isCtrlDown()));
        };
        addAndMakeVisible (b);
    }

    attachment = std::make_unique<juce::ParameterAttachment> (*parameter, [this] (float v) { refresh (juce::roundToInt (v)); });
    attachment->sendInitialUpdate();
}

void ModeSelector::select (int index, bool load)
{
    attachment->setValueAsCompleteGesture ((float) index);
    if (load && loadRecommended)
        loadRecommended (index);
}

void ModeSelector::refresh (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void ModeSelector::resized()
{
    auto r = getLocalBounds();
    const int n = buttons.size();
    const int gap = 6;
    const int w = (r.getWidth() - gap * (n - 1)) / juce::jmax (1, n);
    for (int i = 0; i < n; ++i)
        buttons[i]->setBounds (r.getX() + i * (w + gap), r.getY(), i == n - 1 ? r.getRight() - (r.getX() + i * (w + gap)) : w, r.getHeight());
}

} // namespace zygote::ui
