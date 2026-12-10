#include "Core/ModulationEngine.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr std::size_t totalSamples = 48000;
constexpr double tempo = 137.0;

struct Stereo
{
    std::vector<float> left;
    std::vector<float> right;
};

Stereo sineInput()
{
    Stereo signal{std::vector<float>(totalSamples), std::vector<float>(totalSamples)};

    for (std::size_t sample = 0; sample < totalSamples; ++sample)
    {
        const auto value = 0.5 * std::sin(2.0 * std::numbers::pi * 200.0 * static_cast<double>(sample) / sampleRate);
        signal.left[sample] = static_cast<float>(value);
        signal.right[sample] = static_cast<float>(-value);
    }

    return signal;
}

ASL::EngineSettings allLanes()
{
    ASL::EngineSettings settings;

    for (auto& lane : settings.lanes)
    {
        lane.enabled = true;
        lane.timing = {4, 16, 0.62, 0.1};

        for (std::size_t step = 0; step < lane.steps.size(); ++step)
            lane.steps[step] = step % 2 == 0 ? 0.0 : 1.0;
    }

    settings.lanes[0].shape = ASL::CurveShape::steps;
    settings.lanes[1].shape = ASL::CurveShape::lorenz;
    settings.lanes[1].timing.length = 12;
    settings.lanes[2].shape = ASL::CurveShape::bezier;
    settings.lanes[2].timing.length = 7;
    settings.delayDepthMs = 35.0;
    return settings;
}

std::unique_ptr<ASL::ModulationEngine> preparedEngine()
{
    auto engine = std::make_unique<ASL::ModulationEngine>();
    engine->prepare(sampleRate);
    engine->rebuildTables(500);
    return engine;
}

template <typename PpqAt, typename SettingsAt>
Stereo render(std::size_t blockSize, PpqAt ppqAt, SettingsAt settingsAt)
{
    const auto engine = preparedEngine();
    auto signal = sineInput();

    for (std::size_t start = 0; start < totalSamples; start += blockSize)
    {
        float* channels[]{signal.left.data() + start, signal.right.data() + start};
        engine->process(channels, 2, 2, std::min(blockSize, totalSamples - start), {ppqAt(start), tempo},
                        settingsAt(start));
    }

    return signal;
}

double steadyPpq(std::size_t start)
{
    return static_cast<double>(start) * tempo / (60.0 * sampleRate);
}

float largestStep(const std::vector<float>& signal)
{
    float largest = 0.0f;

    for (std::size_t sample = 1; sample < signal.size(); ++sample)
        largest = std::max(largest, std::abs(signal[sample] - signal[sample - 1]));

    return largest;
}

bool allFinite(const std::vector<float>& signal)
{
    return std::all_of(signal.begin(), signal.end(), [](float value) { return std::isfinite(value); });
}
}

TEST_CASE("Disabled lanes only add the latency", "[engine]")
{
    const auto input = sineInput();
    const auto output = render(256, steadyPpq, [](std::size_t) { return ASL::EngineSettings{}; });

    REQUIRE(output.left[0] == 0.0f);

    for (std::size_t sample = 1; sample < totalSamples; ++sample)
    {
        REQUIRE(output.left[sample] == input.left[sample - 1]);
        REQUIRE(output.right[sample] == input.right[sample - 1]);
    }
}

TEST_CASE("Output does not depend on the block size", "[engine]")
{
    const auto settings = [](std::size_t) { return allLanes(); };
    const auto reference = render(1, steadyPpq, settings);

    for (const std::size_t blockSize : {32u, 127u, 512u, 2048u})
    {
        const auto output = render(blockSize, steadyPpq, settings);
        float worst = 0.0f;

        for (std::size_t sample = 0; sample < totalSamples; ++sample)
        {
            worst = std::max(worst, std::abs(output.left[sample] - reference.left[sample]));
            worst = std::max(worst, std::abs(output.right[sample] - reference.right[sample]));
        }

        REQUIRE(worst < 1.0e-6f);
    }
}

TEST_CASE("Transport jumps stay click free and finite", "[engine]")
{
    const auto jumping = [](std::size_t start) { return steadyPpq(start) + 3.37 * static_cast<double>(start / 4096); };
    const auto output = render(512, jumping, [](std::size_t) { return allLanes(); });

    REQUIRE(allFinite(output.left));
    REQUIRE(allFinite(output.right));
    REQUIRE(largestStep(output.left) < 0.1f);
    REQUIRE(largestStep(output.right) < 0.1f);
}

TEST_CASE("Switching lanes and bypass does not click", "[engine]")
{
    const auto toggled = [](std::size_t start)
    {
        auto settings = allLanes();
        const auto section = start / 6000;

        for (auto& lane : settings.lanes)
            lane.enabled = section % 2 == 0;

        settings.bypass = section % 3 == 2;
        return settings;
    };
    const auto output = render(500, steadyPpq, toggled);

    REQUIRE(largestStep(output.left) < 0.1f);
    REQUIRE(largestStep(output.right) < 0.1f);
}

TEST_CASE("Mono input feeds both outputs and mono output ignores pan", "[engine]")
{
    ASL::EngineSettings settings;
    settings.lanes[2].enabled = true;
    settings.panCentre = -1.0;
    settings.panDepth = 0.0;

    auto widened = sineInput();
    const auto input = widened;
    float* channels[]{widened.left.data(), widened.right.data()};
    preparedEngine()->process(channels, 1, 2, totalSamples, {}, settings);
    REQUIRE(widened.right[100] == 0.0f);
    REQUIRE(widened.left[100] != 0.0f);

    auto mono = sineInput();
    float* single[]{mono.left.data()};
    preparedEngine()->process(single, 1, 1, totalSamples, {}, settings);
    REQUIRE(mono.left[100] == input.left[99]);
}
