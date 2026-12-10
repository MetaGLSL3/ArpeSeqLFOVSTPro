#pragma once

#include "Plugin/PluginProcessor.h"
#include "Ui/Controls.h"
#include "Ui/MetalTheme.h"

#include <functional>
#include <memory>

namespace ASL
{
class HeaderBar final : public juce::Component
{
public:
    HeaderBar(PluginProcessor& owner, const MetalTheme& metal);

    std::function<void()> onAbout;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    void refreshPresets();
    void loadSelectedPreset();
    void askPresetName();
    void savePreset(int result);

    PluginProcessor& processor;
    const MetalTheme& theme;
    juce::ComboBox presetBox;
    juce::TextButton saveButton{"Save"};
    juce::DrawableButton aboutButton{"About", juce::DrawableButton::ImageOnButtonBackground};
    Knob tempo;
    Knob mix;
    Knob output;
    Knob seed;
    Switch bypass;
    std::unique_ptr<juce::AlertWindow> nameWindow;
};
}
