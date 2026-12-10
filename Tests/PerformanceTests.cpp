#include "QualityFixture.h"

#include <catch2/catch_test_macros.hpp>

#include <windows.h>

#include <psapi.h>

#include <chrono>
#include <cstdio>

namespace
{
constexpr double sampleRate = 48000.0;

double processingSeconds(ASL::PluginProcessor& processor, int blockSize, long long totalSamples, bool& healthy)
{
    juce::AudioBuffer<float> source(2, blockSize);
    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;
    std::minstd_rand generator(4);
    fillWithNoise(source, generator);
    const auto start = std::chrono::steady_clock::now();

    for (long long done = 0; done < totalSamples; done += blockSize)
    {
        buffer.makeCopyOf(source, true);
        processor.processBlock(buffer, midi);
        healthy = healthy && isFiniteAndBounded(buffer);
    }

    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

std::size_t privateBytes()
{
    PROCESS_MEMORY_COUNTERS_EX counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                         sizeof(counters));
    return counters.PrivateUsage;
}
}

TEST_CASE("Processing stays below three percent of real time", "[benchmark]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = processorWithEveryLane();
    constexpr int blockSize = 128;
    constexpr double seconds = 20.0;
    processor->prepareToPlay(sampleRate, blockSize);

    bool healthy = true;
    const auto elapsed =
        processingSeconds(*processor, blockSize, static_cast<long long>(seconds * sampleRate), healthy);
    const auto load = elapsed / seconds;
    std::printf("Processing load at 48 kHz / 128 samples: %.3f %%\n", load * 100.0);

    REQUIRE(healthy);
    REQUIRE(load < 0.03);
}

TEST_CASE("Eight simulated hours stay finite without memory growth", "[soak]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = processorWithEveryLane();
    constexpr int blockSize = 4096;
    constexpr auto samplesPerHour = static_cast<long long>(3600.0 * sampleRate);
    constexpr std::size_t allowedGrowth = 4 * 1024 * 1024;
    processor->prepareToPlay(sampleRate, blockSize);

    bool healthy = true;
    processingSeconds(*processor, blockSize, samplesPerHour / 60, healthy);
    const auto baseline = privateBytes();

    for (int hour = 0; hour < 8; ++hour)
        processingSeconds(*processor, blockSize, samplesPerHour, healthy);

    REQUIRE(healthy);
    REQUIRE(privateBytes() < baseline + allowedGrowth);
}
