#include "Plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

TEST_CASE("Default processor reports one sample of latency and stays finite", "[processor]")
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

    processor.processBlock(buffer, midi);

    REQUIRE(processor.getLatencySamples() == 1);
    REQUIRE(processor.getTailLengthSeconds() == 0.035);
    REQUIRE(processor.getProgramName(0) == "Default");
    REQUIRE(buffer.getSample(0, 0) == 0.0f);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        REQUIRE(std::isfinite(buffer.getMagnitude(channel, 0, blockSize)));
}
