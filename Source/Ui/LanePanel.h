#pragma once

#include "Ui/Controls.h"
#include "Ui/CurveView.h"
#include "Ui/MetalTheme.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>
#include <vector>

namespace ASL
{
class LanePanel final : public juce::Component
{
public:
    LanePanel(juce::AudioProcessorValueTreeState& state, std::size_t laneIndex, const ModulationTables& tables,
              const MetalTheme& metal);

    CurveView& curveView() noexcept;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    void addKnob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
                 const juce::String& tooltip, int decimals, const juce::String& unit);

    const MetalTheme& theme;
    std::size_t lane;
    Switch enable;
    Choice shape;
    Choice subdivision;
    std::unique_ptr<Choice> filterType;
    std::vector<std::unique_ptr<Knob>> knobs;
    CurveView curve;
};
}
