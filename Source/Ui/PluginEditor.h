#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ASL
{
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor(juce::AudioProcessor& owner);

    void paint(juce::Graphics& graphics) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
}
