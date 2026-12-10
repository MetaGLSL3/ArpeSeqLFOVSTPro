#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ASL
{
class PresetManager
{
public:
    static juce::File defaultDirectory();

    PresetManager(juce::AudioProcessor& processorToControl, juce::File presetDirectory);

    juce::Array<juce::File> presets() const;
    bool load(const juce::File& preset);
    bool save(const juce::String& name);

private:
    juce::AudioProcessor& processor;
    juce::File directory;
};
}
