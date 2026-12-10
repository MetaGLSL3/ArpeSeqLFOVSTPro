#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

namespace ASL
{
class Knob final : public juce::Component
{
public:
    Knob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
         const juce::String& tooltip, int decimals, const juce::String& unit);

    void resized() override;

private:
    juce::Label label;
    juce::Slider slider{juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow};
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class Choice final : public juce::Component
{
public:
    Choice(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
           const juce::String& tooltip);

    void resized() override;

private:
    juce::Label label;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class Switch final : public juce::Component
{
public:
    Switch(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
           const juce::String& tooltip);

    void resized() override;

private:
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

void describe(juce::Component& control, const juce::String& title, const juce::String& tooltip);
}
