#include "Ui/Controls.h"

namespace ASL
{
namespace
{
constexpr int captionHeight = 14;
constexpr int valueWidth = 68;
constexpr int valueHeight = 16;
constexpr float captionSize = 13.0f;

void prepareCaption(juce::Label& label, const juce::String& text, juce::Justification justification)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(captionSize, juce::Font::bold));
    label.setJustificationType(justification);
    label.setBorderSize({});
    label.setInterceptsMouseClicks(false, false);
}
}

void describe(juce::Component& control, const juce::String& title, const juce::String& tooltip)
{
    control.setTitle(title);
    control.setWantsKeyboardFocus(true);

    if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&control))
        client->setTooltip(tooltip);
}

Knob::Knob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
           const juce::String& tooltip, int decimals, const juce::String& unit)
{
    prepareCaption(label, caption, juce::Justification::centred);
    slider.setComponentID(id);
    describe(slider, state.getParameter(id)->getName(64), tooltip);
    addAndMakeVisible(label);
    addAndMakeVisible(slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, id, slider);
    slider.textFromValueFunction = [decimals, unit](double value)
    {
        const auto number = decimals > 0 ? juce::String(value, decimals) : juce::String(juce::roundToInt(value));
        return unit.isEmpty() ? number : number + " " + unit;
    };
    slider.updateText();
}

void Knob::resized()
{
    auto area = getLocalBounds();
    label.setBounds(area.removeFromTop(captionHeight));
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmin(valueWidth, getWidth()), valueHeight);
    slider.setBounds(area);
}

Choice::Choice(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
               const juce::String& tooltip)
{
    prepareCaption(label, caption, juce::Justification::centredLeft);
    box.setComponentID(id);
    describe(box, state.getParameter(id)->getName(64), tooltip);

    if (const auto* parameter = dynamic_cast<juce::AudioParameterChoice*>(state.getParameter(id)))
        box.addItemList(parameter->choices, 1);

    addAndMakeVisible(label);
    addAndMakeVisible(box);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, id, box);
}

void Choice::resized()
{
    auto area = getLocalBounds();
    label.setBounds(area.removeFromTop(captionHeight));
    box.setBounds(area);
}

Switch::Switch(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
               const juce::String& tooltip)
{
    button.setButtonText(caption);
    button.setComponentID(id);
    describe(button, state.getParameter(id)->getName(64), tooltip);
    addAndMakeVisible(button);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, id, button);
}

void Switch::resized()
{
    button.setBounds(getLocalBounds());
}
}
