#include "Core/CurveGenerator.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ASL
{
namespace
{
constexpr double logisticRate = 3.9;
constexpr double logisticStartMinimum = 0.1;
constexpr double logisticStartSpan = 0.8;
constexpr double logisticSeedScale = 1000.0;

constexpr double lorenzSigma = 10.0;
constexpr double lorenzRho = 28.0;
constexpr double lorenzBeta = 8.0 / 3.0;
constexpr double lorenzTimeStep = 0.005;
constexpr double lorenzSeedScale = 0.001;
constexpr int lorenzDiscardedPoints = 2000;
constexpr std::size_t lorenzCrossfadePoints = 256;

struct Point
{
    double x;
    double y;
    double z;
};

Point derivative(const Point& point) noexcept
{
    return {lorenzSigma * (point.y - point.x), point.x * (lorenzRho - point.z) - point.y,
            point.x * point.y - lorenzBeta * point.z};
}

Point advanced(const Point& point, const Point& slope, double time) noexcept
{
    return {point.x + slope.x * time, point.y + slope.y * time, point.z + slope.z * time};
}

Point rungeKuttaStep(const Point& point) noexcept
{
    const auto first = derivative(point);
    const auto second = derivative(advanced(point, first, lorenzTimeStep / 2.0));
    const auto third = derivative(advanced(point, second, lorenzTimeStep / 2.0));
    const auto fourth = derivative(advanced(point, third, lorenzTimeStep));
    const Point slope{(first.x + 2.0 * second.x + 2.0 * third.x + fourth.x) / 6.0,
                      (first.y + 2.0 * second.y + 2.0 * third.y + fourth.y) / 6.0,
                      (first.z + 2.0 * second.z + 2.0 * third.z + fourth.z) / 6.0};
    return advanced(point, slope, lorenzTimeStep);
}

void buildLogisticTable(int seed, ModulationTables& tables) noexcept
{
    auto value = logisticStartMinimum + logisticStartSpan * seed / logisticSeedScale;

    for (auto& entry : tables.logistic)
    {
        entry = value;
        value = logisticRate * value * (1.0 - value);
    }
}

void normalise(std::array<double, lorenzTableSize>& table) noexcept
{
    const auto [lowest, highest] = std::minmax_element(table.begin(), table.end());
    const auto minimum = *lowest;
    const auto range = *highest - minimum;

    for (auto& entry : table)
        entry = std::clamp((entry - minimum) / range, 0.0, 1.0);
}

void closeLoop(std::array<double, lorenzTableSize>& table) noexcept
{
    const auto fadeStart = lorenzTableSize - lorenzCrossfadePoints;

    for (std::size_t offset = 0; offset < lorenzCrossfadePoints; ++offset)
    {
        const auto weight = static_cast<double>(offset + 1) / static_cast<double>(lorenzCrossfadePoints);
        auto& entry = table[fadeStart + offset];
        entry += (table.front() - entry) * weight;
    }
}

void buildLorenzTable(int seed, ModulationTables& tables) noexcept
{
    Point point{1.0 + lorenzSeedScale * seed, 1.0, 1.0};

    for (int discarded = 0; discarded < lorenzDiscardedPoints; ++discarded)
        point = rungeKuttaStep(point);

    for (auto& entry : tables.lorenz)
    {
        entry = point.x;
        point = rungeKuttaStep(point);
    }

    normalise(tables.lorenz);
    closeLoop(tables.lorenz);
}

double bezierValue(double start, double end, double tension, double fraction) noexcept
{
    const auto handle = (1.0 - std::clamp(tension, 0.0, 1.0)) * (end - start) / 3.0;
    const auto firstControl = start + handle;
    const auto secondControl = end - handle;
    const auto remaining = 1.0 - fraction;

    return remaining * remaining * remaining * start + 3.0 * remaining * remaining * fraction * firstControl
           + 3.0 * remaining * fraction * fraction * secondControl + fraction * fraction * fraction * end;
}

double lorenzValue(const ModulationTables& tables, double phase) noexcept
{
    const auto scaled = phase * static_cast<double>(lorenzTableSize);
    const auto whole = std::floor(scaled);
    const auto index = static_cast<std::size_t>(whole) % lorenzTableSize;
    const auto next = (index + 1) % lorenzTableSize;

    return tables.lorenz[index] + (tables.lorenz[next] - tables.lorenz[index]) * (scaled - whole);
}
}

void buildModulationTables(int seed, ModulationTables& tables) noexcept
{
    const auto boundedSeed = std::clamp(seed, minimumSeed, maximumSeed);
    buildLogisticTable(boundedSeed, tables);
    buildLorenzTable(boundedSeed, tables);
}

double evaluateCurve(const CurveSettings& settings, const StepPosition& position, const StepValues& steps,
                     const ModulationTables& tables) noexcept
{
    const auto length = std::clamp(settings.length, minimumLaneLength, maximumLaneLength);
    const auto index = static_cast<std::size_t>(std::clamp(position.index, 0, length - 1));
    const auto next = (index + 1) % static_cast<std::size_t>(length);

    switch (settings.shape)
    {
        case CurveShape::sine:
            return 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * position.phase);
        case CurveShape::triangle:
            return 1.0 - std::abs(2.0 * position.phase - 1.0);
        case CurveShape::saw:
            return position.phase;
        case CurveShape::square:
            return position.phase < 0.5 ? 1.0 : 0.0;
        case CurveShape::steps:
            return steps[index];
        case CurveShape::bezier:
            return bezierValue(steps[index], steps[next], settings.tension, position.fraction);
        case CurveShape::logistic:
            return tables.logistic[index];
        case CurveShape::lorenz:
            return lorenzValue(tables, position.phase);
    }

    return 0.0;
}
}
