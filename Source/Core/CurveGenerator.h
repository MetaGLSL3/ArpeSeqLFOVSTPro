#pragma once

#include "Core/TimingGrid.h"

#include <array>
#include <cstddef>

namespace ASL
{
inline constexpr std::size_t lorenzTableSize = 4096;
inline constexpr int minimumSeed = 0;
inline constexpr int maximumSeed = 999;

enum class CurveShape
{
    sine,
    triangle,
    saw,
    square,
    steps,
    bezier,
    logistic,
    lorenz
};

using StepValues = std::array<double, static_cast<std::size_t>(maximumLaneLength)>;

struct ModulationTables
{
    std::array<double, static_cast<std::size_t>(maximumLaneLength)> logistic{};
    std::array<double, lorenzTableSize> lorenz{};
};

struct CurveSettings
{
    CurveShape shape = CurveShape::sine;
    int length = maximumLaneLength;
    double tension = 0.0;
};

void buildModulationTables(int seed, ModulationTables& tables) noexcept;

double evaluateCurve(const CurveSettings& settings, const StepPosition& position, const StepValues& steps,
                     const ModulationTables& tables) noexcept;
}
