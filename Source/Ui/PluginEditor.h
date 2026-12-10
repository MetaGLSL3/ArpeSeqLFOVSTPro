#pragma once

#include "Plugin/PluginProcessor.h"
#include "Ui/AboutPanel.h"
#include "Ui/HeaderBar.h"
#include "Ui/LanePanel.h"
#include "Ui/MetalTheme.h"

#include <array>
#include <memory>

namespace ASL
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int referenceWidth = 1280;
    static constexpr int referenceHeight = 800;
    static constexpr double minimumScale = 0.75;
    static constexpr double maximumScale = 2.0;

    explicit PluginEditor(PluginProcessor& owner);
    ~PluginEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshTables();

    PluginProcessor& processor;
    MetalTheme theme;
    std::unique_ptr<ModulationTables> tables;
    int tableSeed = -1;
    juce::Component content;
    HeaderBar header;
    std::array<std::unique_ptr<LanePanel>, laneCount> panels;
    AboutPanel about;
    juce::TooltipWindow tooltips{this};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
}
