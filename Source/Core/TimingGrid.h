#pragma once

#include <cstddef>

namespace ASL
{
inline constexpr std::size_t subdivisionCount = 10;
inline constexpr int minimumLaneLength = 1;
inline constexpr int maximumLaneLength = 32;
inline constexpr double straightSwing = 0.50;
inline constexpr double maximumSwing = 0.75;

struct LaneTiming
{
    std::size_t subdivisionIndex = 0;
    int length = maximumLaneLength;
    double swing = straightSwing;
    double phaseOffset = 0.0;
};

struct StepPosition
{
    int index = 0;
    double fraction = 0.0;
    double phase = 0.0;
};

double beatsPerStep(std::size_t subdivisionIndex) noexcept;

double swungPosition(double straightPosition, double swing) noexcept;

StepPosition locateStep(double ppq, const LaneTiming& timing) noexcept;
}
