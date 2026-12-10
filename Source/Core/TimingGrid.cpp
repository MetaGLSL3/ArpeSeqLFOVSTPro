#include "Core/TimingGrid.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ASL
{
namespace
{
constexpr std::array<double, subdivisionCount> subdivisionBeats{
    1.0, 1.0 / 2.0, 3.0 / 4.0, 1.0 / 3.0, 1.0 / 4.0, 3.0 / 8.0, 1.0 / 6.0, 1.0 / 5.0, 1.0 / 7.0, 1.0 / 8.0};
constexpr double stepsPerSwingPair = 2.0;

double wrap(double value, double period) noexcept
{
    const auto wrapped = value - period * std::floor(value / period);
    return wrapped < period ? wrapped : 0.0;
}
}

double beatsPerStep(std::size_t subdivisionIndex) noexcept
{
    return subdivisionBeats[std::min(subdivisionIndex, subdivisionCount - 1)];
}

double swungPosition(double straightPosition, double swing) noexcept
{
    const auto pairStart = stepsPerSwingPair * std::floor(straightPosition / stepsPerSwingPair);
    const auto positionInPair = straightPosition - pairStart;
    const auto boundary = stepsPerSwingPair * std::clamp(swing, straightSwing, maximumSwing);
    const auto warped = positionInPair < boundary
                            ? positionInPair / boundary
                            : 1.0 + (positionInPair - boundary) / (stepsPerSwingPair - boundary);
    return pairStart + warped;
}

StepPosition locateStep(double ppq, const LaneTiming& timing) noexcept
{
    const auto length = static_cast<double>(std::clamp(timing.length, minimumLaneLength, maximumLaneLength));
    const auto position = swungPosition(ppq / beatsPerStep(timing.subdivisionIndex), timing.swing);
    const auto positionInCycle = wrap(position, length);
    const auto index = std::floor(positionInCycle);

    return {static_cast<int>(index), positionInCycle - index, wrap(positionInCycle / length + timing.phaseOffset, 1.0)};
}
}
