#include "Core/FractionalDelay.h"

#include <algorithm>
#include <cmath>

namespace ASL
{
namespace
{
constexpr std::size_t guardSamples = 4;
constexpr double millisecondsPerSecond = 1000.0;
}

void FractionalDelay::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    const auto longest = static_cast<std::size_t>(std::ceil(toSamples(maximumDelayMs)));
    buffer.assign(longest + guardSamples, 0.0f);
    updateSmoothingCoefficient();
    reset(0.0);
}

void FractionalDelay::setSmoothingMs(double milliseconds) noexcept
{
    smoothingMs = std::clamp(milliseconds, minimumSmoothingMs, maximumSmoothingMs);
    updateSmoothingCoefficient();
}

void FractionalDelay::reset(double delayMs) noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIndex = 0;
    smoothedDelay = toSamples(std::clamp(delayMs, 0.0, maximumDelayMs));
    appliedDelay = smoothedDelay;
}

float FractionalDelay::process(float input, double targetDelayMs) noexcept
{
    if (buffer.empty())
        return input;

    buffer[writeIndex] = input;

    const auto target = toSamples(std::clamp(targetDelayMs, 0.0, maximumDelayMs));
    smoothedDelay += smoothingCoefficient * (target - smoothedDelay);
    appliedDelay += std::clamp(smoothedDelay - appliedDelay, -maximumSlewPerSample, maximumSlewPerSample);

    const auto output = interpolate(latencySamples + appliedDelay);
    writeIndex = (writeIndex + 1) % buffer.size();

    return static_cast<float>(output);
}

double FractionalDelay::toSamples(double delayMs) const noexcept
{
    return delayMs * sampleRate / millisecondsPerSecond;
}

double FractionalDelay::sampleAt(std::size_t delaySamples) const noexcept
{
    return buffer[(writeIndex + buffer.size() - delaySamples) % buffer.size()];
}

double FractionalDelay::interpolate(double totalDelaySamples) const noexcept
{
    const auto whole = static_cast<std::size_t>(totalDelaySamples);
    const auto d = totalDelaySamples - static_cast<double>(whole);

    const auto newest = -d * (d - 1.0) * (d - 2.0) / 6.0;
    const auto near = (d + 1.0) * (d - 1.0) * (d - 2.0) / 2.0;
    const auto far = -(d + 1.0) * d * (d - 2.0) / 2.0;
    const auto oldest = (d + 1.0) * d * (d - 1.0) / 6.0;

    return newest * sampleAt(whole - 1) + near * sampleAt(whole) + far * sampleAt(whole + 1)
           + oldest * sampleAt(whole + 2);
}

void FractionalDelay::updateSmoothingCoefficient() noexcept
{
    if (sampleRate > 0.0)
        smoothingCoefficient = 1.0 - std::exp(-millisecondsPerSecond / (smoothingMs * sampleRate));
}
}
