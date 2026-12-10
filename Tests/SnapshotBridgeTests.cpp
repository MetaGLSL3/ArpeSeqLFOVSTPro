#include "Plugin/PluginProcessor.h"
#include "Plugin/SnapshotBridge.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>
#include <thread>

using Catch::Matchers::WithinAbs;

namespace
{
ASL::EngineSnapshot filledWith(int value)
{
    ASL::EngineSnapshot snapshot;

    for (auto& lane : snapshot.lanes)
        lane = {value, static_cast<double>(value), static_cast<double>(value)};

    snapshot.delayMs = value;
    snapshot.cutoffHz = value;
    snapshot.panPosition = value;
    return snapshot;
}

bool isWhole(const ASL::EngineSnapshot& snapshot)
{
    const auto value = snapshot.lanes.front().index;
    const auto expected = static_cast<double>(value);
    bool whole = snapshot.delayMs == expected && snapshot.cutoffHz == expected && snapshot.panPosition == expected;

    for (const auto& lane : snapshot.lanes)
        whole = whole && lane.index == value && lane.phase == expected && lane.value == expected;

    return whole;
}

class FixedPlayHead final : public juce::AudioPlayHead
{
public:
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo position;
        position.setBpm(90.0);
        position.setPpqPosition(ppq);
        position.setIsPlaying(playing);
        return position;
    }

    double ppq = 0.0;
    bool playing = true;
};
}

TEST_CASE("Snapshots are never torn across threads", "[bridge]")
{
    constexpr int writes = 1000000;
    const auto bridge = std::make_unique<ASL::SnapshotBridge>();

    std::thread writer(
        [&]
        {
            for (int value = 1; value <= writes; ++value)
                bridge->publish(filledWith(value));
        });

    int latest = 0;
    bool consistent = true;

    while (latest < writes && consistent)
    {
        const auto snapshot = bridge->latest();
        consistent = isWhole(snapshot) && snapshot.lanes.front().index >= latest;
        latest = snapshot.lanes.front().index;
    }

    writer.join();
    REQUIRE(consistent);
    REQUIRE(latest == writes);
}

TEST_CASE("Processor follows the host and runs its own clock when stopped", "[bridge]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    FixedPlayHead playHead;
    processor->setPlayHead(&playHead);
    processor->prepareToPlay(48000.0, 8000);

    juce::AudioBuffer<float> buffer(2, 8000);
    juce::MidiBuffer midi;
    buffer.clear();

    playHead.ppq = 1.25;
    processor->processBlock(buffer, midi);
    REQUIRE(processor->snapshot().lanes[0].index == 5);
    REQUIRE_THAT(processor->snapshot().delayMs, WithinAbs(5.0, 1.0e-9));

    playHead.playing = false;
    playHead.ppq = 0.0;
    processor->processBlock(buffer, midi);
    REQUIRE(processor->snapshot().lanes[0].index == 6);
    REQUIRE_THAT(processor->snapshot().delayMs, WithinAbs(0.0, 1.0e-9));

    processor->releaseResources();
}
