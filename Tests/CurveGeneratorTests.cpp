#include "Core/CurveGenerator.h"
#include "Core/TripleBuffer.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>
#include <cmath>
#include <memory>
#include <thread>

using Catch::Matchers::WithinAbs;

namespace
{
constexpr double tolerance = 1.0e-9;

std::unique_ptr<ASL::ModulationTables> tablesFor(int seed)
{
    auto tables = std::make_unique<ASL::ModulationTables>();
    ASL::buildModulationTables(seed, *tables);
    return tables;
}
}

TEST_CASE("Periodic shapes match their exact values", "[curves]")
{
    const auto tables = tablesFor(500);
    const ASL::StepValues steps{};
    constexpr std::array<double, 4> phases{0.0, 0.25, 0.5, 0.75};

    const auto check = [&](ASL::CurveShape shape, const std::array<double, 4>& expected)
    {
        for (std::size_t point = 0; point < phases.size(); ++point)
        {
            const auto value = ASL::evaluateCurve({shape}, {0, 0.0, phases[point]}, steps, *tables);
            REQUIRE_THAT(value, WithinAbs(expected[point], tolerance));
        }
    };

    check(ASL::CurveShape::sine, {0.0, 0.5, 1.0, 0.5});
    check(ASL::CurveShape::triangle, {0.0, 0.5, 1.0, 0.5});
    check(ASL::CurveShape::saw, {0.0, 0.25, 0.5, 0.75});
    check(ASL::CurveShape::square, {1.0, 1.0, 0.0, 0.0});
}

TEST_CASE("Steps and Bezier read the step values", "[curves]")
{
    const auto tables = tablesFor(500);
    ASL::StepValues steps{};
    steps[1] = 1.0;

    const auto valueAt = [&](ASL::CurveShape shape, double tension, int index, double fraction)
    { return ASL::evaluateCurve({shape, 3, tension}, {index, fraction, 0.0}, steps, *tables); };

    REQUIRE(valueAt(ASL::CurveShape::steps, 0.0, 1, 0.9) == 1.0);
    REQUIRE_THAT(valueAt(ASL::CurveShape::bezier, 0.0, 0, 0.25), WithinAbs(0.25, tolerance));
    REQUIRE_THAT(valueAt(ASL::CurveShape::bezier, 1.0, 0, 0.25), WithinAbs(0.15625, tolerance));

    steps[0] = 0.8;
    steps[2] = 0.2;
    REQUIRE_THAT(valueAt(ASL::CurveShape::bezier, 0.0, 2, 0.5), WithinAbs(0.5, tolerance));
}

TEST_CASE("Logistic map follows its recurrence", "[curves]")
{
    const auto tables = tablesFor(500);
    REQUIRE_THAT(tables->logistic[0], WithinAbs(0.5, tolerance));
    REQUIRE_THAT(tables->logistic[1], WithinAbs(0.975, tolerance));
    REQUIRE_THAT(tables->logistic[2], WithinAbs(0.0950625, tolerance));
}

TEST_CASE("Lorenz table is deterministic, bounded and seamless", "[curves]")
{
    for (const int seed : {0, 1, 500, 999})
    {
        const auto tables = tablesFor(seed);
        REQUIRE(tables->lorenz == tablesFor(seed)->lorenz);
        REQUIRE(std::abs(tables->lorenz.back() - tables->lorenz.front()) < 0.02);

        for (std::size_t index = 0; index < tables->lorenz.size(); ++index)
        {
            const auto value = tables->lorenz[index];
            const auto next = tables->lorenz[(index + 1) % tables->lorenz.size()];
            REQUIRE(value >= 0.0);
            REQUIRE(value <= 1.0);
            REQUIRE(std::abs(next - value) < 0.05);
        }
    }

    REQUIRE(tablesFor(0)->lorenz != tablesFor(999)->lorenz);
}

TEST_CASE("Triple buffer hands over whole values between threads", "[curves]")
{
    using Block = std::array<int, 256>;
    constexpr int publications = 100000;
    const auto buffer = std::make_unique<ASL::TripleBuffer<Block>>();

    std::thread writer(
        [&]
        {
            for (int value = 1; value <= publications; ++value)
            {
                buffer->writeSlot().fill(value);
                buffer->publish();
            }
        });

    int latest = 0;
    bool consistent = true;

    while (latest < publications && consistent)
    {
        const auto& block = buffer->read();
        const auto first = block.front();
        consistent = first >= latest;

        for (const auto value : block)
            consistent = consistent && value == first;

        latest = first;
    }

    writer.join();
    REQUIRE(consistent);
    REQUIRE(latest == publications);
}
