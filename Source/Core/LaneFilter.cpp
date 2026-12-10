#include "Core/LaneFilter.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ASL
{
namespace
{
double boundedCutoff(double cutoffHz, double sampleRate) noexcept
{
    const auto highest = std::min(LaneFilter::maximumCutoffHz, LaneFilter::highestCutoffRatio * sampleRate);
    return std::clamp(cutoffHz, LaneFilter::minimumCutoffHz, highest);
}
}

double LaneFilter::modulatedCutoff(double baseHz, double depthOctaves, double curve, double sampleRate) noexcept
{
    return boundedCutoff(baseHz * std::exp2(depthOctaves * (2.0 * curve - 1.0)), sampleRate);
}

void LaneFilter::prepare(double newSampleRate) noexcept
{
    sampleRate = newSampleRate;
    reset();
}

void LaneFilter::reset() noexcept
{
    states = {};
}

void LaneFilter::setCoefficients(double cutoffHz, double resonance) noexcept
{
    const auto g = std::tan(std::numbers::pi * boundedCutoff(cutoffHz, sampleRate) / sampleRate);
    damping = 1.0 / std::clamp(resonance, minimumResonance, maximumResonance);
    a1 = 1.0 / (1.0 + g * (g + damping));
    a2 = g * a1;
    a3 = g * a2;
}

double LaneFilter::process(std::size_t channel, double input, FilterMode mode) noexcept
{
    auto& state = states[std::min(channel, maximumChannels - 1)];
    const auto difference = input - state.second;
    const auto band = a1 * state.first + a2 * difference;
    const auto low = state.second + a2 * state.first + a3 * difference;
    state.first = 2.0 * band - state.first;
    state.second = 2.0 * low - state.second;

    switch (mode)
    {
        case FilterMode::lowPass:
            return low;
        case FilterMode::highPass:
            return input - damping * band - low;
        case FilterMode::bandPass:
            return band;
    }

    return input;
}
}
