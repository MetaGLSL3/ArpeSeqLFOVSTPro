#include "QualityFixture.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

TEST_CASE("Eight instances run side by side without an editor", "[host]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    std::vector<std::unique_ptr<ASL::PluginProcessor>> instances;

    for (int index = 0; index < 8; ++index)
    {
        instances.push_back(processorWithEveryLane());
        instances.back()->prepareToPlay(48000.0, 256);
    }

    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    std::minstd_rand generator(8);

    for (int block = 0; block < 200; ++block)
        for (auto& instance : instances)
        {
            fillWithNoise(buffer, generator);
            instance->processBlock(buffer, midi);
            REQUIRE(isFiniteAndBounded(buffer));
            REQUIRE(instance->getActiveEditor() == nullptr);
        }
}

TEST_CASE("Repeated preparation across sample rates stays healthy", "[host]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = processorWithEveryLane();
    juce::MidiBuffer midi;
    std::minstd_rand generator(9);

    for (int cycle = 0; cycle < 20; ++cycle)
        for (const auto rate : {44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0})
        {
            processor->prepareToPlay(rate, 512);

            for (const auto size : {0, 1, 17, 512})
            {
                juce::AudioBuffer<float> buffer(2, size);
                fillWithNoise(buffer, generator);
                processor->processBlock(buffer, midi);
                REQUIRE(isFiniteAndBounded(buffer));
            }

            processor->releaseResources();
        }
}

TEST_CASE("Mono and mono-to-stereo layouts process", "[host]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();

    for (const auto& output : {mono, stereo})
    {
        const auto processor = processorWithEveryLane();
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(mono);
        layout.outputBuses.add(output);
        REQUIRE(processor->setBusesLayout(layout));
        processor->prepareToPlay(48000.0, 4096);

        juce::AudioBuffer<float> buffer(output.size(), 4096);
        juce::MidiBuffer midi;
        std::minstd_rand generator(10);
        fillWithNoise(buffer, generator);
        processor->processBlock(buffer, midi);
        REQUIRE(isFiniteAndBounded(buffer));
        REQUIRE(buffer.getMagnitude(output.size() - 1, 0, 4096) > 0.1f);
    }

    juce::AudioProcessor::BusesLayout narrowing;
    narrowing.inputBuses.add(stereo);
    narrowing.outputBuses.add(mono);
    REQUIRE_FALSE(processorWithEveryLane()->checkBusesLayoutSupported(narrowing));
}

TEST_CASE("Offline and realtime rendering are identical", "[host]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto realtime = processorWithEveryLane();
    const auto offline = processorWithEveryLane();
    offline->setNonRealtime(true);
    realtime->prepareToPlay(48000.0, 480);
    offline->prepareToPlay(48000.0, 480);

    juce::AudioBuffer<float> first(2, 480);
    juce::AudioBuffer<float> second(2, 480);
    juce::MidiBuffer midi;
    std::minstd_rand generator(12);

    for (int block = 0; block < 500; ++block)
    {
        fillWithNoise(first, generator);
        second.makeCopyOf(first);
        realtime->processBlock(first, midi);
        offline->processBlock(second, midi);

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < 480; ++sample)
                REQUIRE(first.getSample(channel, sample) == second.getSample(channel, sample));
    }
}
