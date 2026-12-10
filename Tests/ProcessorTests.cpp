#include "Plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Stereo audio passes through unchanged", "[processor]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    ASL::PluginProcessor processor;
    constexpr int blockSize = 64;
    processor.prepareToPlay(48000.0, blockSize);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < blockSize; ++sample)
            buffer.setSample(channel, sample, static_cast<float>(sample + channel) / blockSize);

    const juce::AudioBuffer<float> expected(buffer);
    processor.processBlock(buffer, midi);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < blockSize; ++sample)
            REQUIRE(buffer.getSample(channel, sample) == expected.getSample(channel, sample));
}
