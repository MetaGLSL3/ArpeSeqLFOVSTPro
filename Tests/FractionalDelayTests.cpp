#include "Core/FractionalDelay.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr double sampleRate = 48000.0;

double sine(double frequency, double sample, double rate = sampleRate)
{
    return std::sin(2.0 * std::numbers::pi * frequency * sample / rate);
}

ASL::FractionalDelay preparedDelay(double delayMs, double rate = sampleRate)
{
    ASL::FractionalDelay delay;
    delay.prepare(rate);
    delay.reset(delayMs);
    return delay;
}

void requireImpulseShift(double delayMs, int expectedPosition, double rate = sampleRate)
{
    auto delay = preparedDelay(delayMs, rate);

    for (int sample = 0; sample < expectedPosition + 16; ++sample)
    {
        const auto output = delay.process(sample == 0 ? 1.0f : 0.0f, delayMs);
        REQUIRE(output == (sample == expectedPosition ? 1.0f : 0.0f));
    }
}
}

TEST_CASE("Zero delay shifts the input by the latency only", "[delay]")
{
    auto delay = preparedDelay(0.0);
    float previous = 0.0f;

    for (int sample = 0; sample < 4096; ++sample)
    {
        const auto input = static_cast<float>(sine(997.0, sample));
        REQUIRE(delay.process(input, 0.0) == previous);
        previous = input;
    }
}

TEST_CASE("Integer delays are bit-exact", "[delay]")
{
    requireImpulseShift(1.0, 48 + ASL::FractionalDelay::latencySamples);
    requireImpulseShift(10.0, 480 + ASL::FractionalDelay::latencySamples);
    requireImpulseShift(35.0, 6720 + ASL::FractionalDelay::latencySamples, 192000.0);
}

TEST_CASE("Fractional delay of a sine stays below -60 dB error", "[delay]")
{
    constexpr double delaySamples = 100.5;
    constexpr double delayMs = delaySamples * 1000.0 / sampleRate;
    auto delay = preparedDelay(delayMs);
    double worstError = 0.0;

    for (int sample = 0; sample < 9600; ++sample)
    {
        const auto output = delay.process(static_cast<float>(sine(1000.0, sample)), delayMs);
        const auto expected = sine(1000.0, sample - delaySamples - ASL::FractionalDelay::latencySamples);

        if (sample > 200)
            worstError = std::max(worstError, std::abs(output - expected));
    }

    REQUIRE(20.0 * std::log10(worstError) < -60.0);
}

TEST_CASE("A full-range delay jump does not click", "[delay]")
{
    for (const auto smoothingMs :
         {ASL::FractionalDelay::minimumSmoothingMs, ASL::FractionalDelay::maximumSmoothingMs})
    {
        auto delay = preparedDelay(0.0);
        delay.setSmoothingMs(smoothingMs);
        float previous = 0.0f;
        float largestStep = 0.0f;

        for (int sample = 0; sample < 48000; ++sample)
        {
            const auto target = sample >= 12000 && sample < 30000 ? 35.0 : 0.0;
            const auto output = delay.process(static_cast<float>(0.5 * sine(200.0, sample)), target);
            largestStep = std::max(largestStep, std::abs(output - previous));
            previous = output;
        }

        REQUIRE(largestStep < 0.05f);
    }
}
