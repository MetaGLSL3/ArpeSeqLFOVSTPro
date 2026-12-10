#include "Core/TimingGrid.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>

using Catch::Matchers::WithinAbs;

namespace
{
constexpr std::size_t sixteenthIndex = 4;
constexpr double sixteenthBeats = 0.25;
constexpr double tolerance = 1.0e-12;
}

TEST_CASE("Subdivision table gives the step length in quarter notes", "[timing]")
{
    constexpr std::array<double, ASL::subdivisionCount> expected{
        1.0, 0.5, 0.75, 1.0 / 3.0, 0.25, 0.375, 1.0 / 6.0, 0.2, 1.0 / 7.0, 0.125};

    for (std::size_t index = 0; index < expected.size(); ++index)
        REQUIRE_THAT(ASL::beatsPerStep(index), WithinAbs(expected[index], tolerance));
}

TEST_CASE("Straight swing leaves the position unchanged", "[timing]")
{
    for (int tick = -4000; tick <= 4000; ++tick)
    {
        const auto position = tick * 0.0137;
        REQUIRE_THAT(ASL::swungPosition(position, 0.50), WithinAbs(position, tolerance));
    }
}

TEST_CASE("Swing moves the off-beat boundary", "[timing]")
{
    REQUIRE_THAT(ASL::swungPosition(1.5, 0.75), WithinAbs(1.0, tolerance));
    REQUIRE_THAT(ASL::swungPosition(1.0, 0.66), WithinAbs(0.757576, 1.0e-6));
    REQUIRE_THAT(ASL::swungPosition(3.5, 0.75), WithinAbs(3.0, tolerance));
}

TEST_CASE("Lanes of length 16, 12 and 7 realign after 336 steps", "[timing]")
{
    constexpr std::array<int, 3> lengths{16, 12, 7};
    constexpr int commonCycle = 336;
    static_assert(commonCycle * sixteenthBeats == 84.0);

    for (int step = 1; step <= commonCycle; ++step)
    {
        bool aligned = true;

        for (const auto length : lengths)
        {
            const auto position = ASL::locateStep(step * sixteenthBeats, {sixteenthIndex, length});
            aligned = aligned && position.index == 0 && position.fraction == 0.0;
        }

        REQUIRE(aligned == (step == commonCycle));
    }
}

TEST_CASE("Negative positions stay inside the lane", "[timing]")
{
    constexpr int length = 7;

    for (int tick = 1; tick <= 2000; ++tick)
    {
        const auto position = ASL::locateStep(-tick * 0.0371, {sixteenthIndex, length, 0.66, 0.3});
        REQUIRE(position.index >= 0);
        REQUIRE(position.index < length);
        REQUIRE(position.fraction >= 0.0);
        REQUIRE(position.fraction < 1.0);
        REQUIRE(position.phase >= 0.0);
        REQUIRE(position.phase < 1.0);
    }

    const auto previousStep = ASL::locateStep(-sixteenthBeats, {sixteenthIndex, length});
    REQUIRE(previousStep.index == length - 1);
}

TEST_CASE("Phase offset shifts the reading position inside the lane", "[timing]")
{
    const auto position = ASL::locateStep(3.0 * sixteenthBeats, {sixteenthIndex, 4, 0.50, 0.5});
    REQUIRE(position.index == 1);
    REQUIRE_THAT(position.phase, WithinAbs(0.25, tolerance));

    const auto quarterTurn = ASL::locateStep(0.0, {sixteenthIndex, 16, 0.50, 0.25});
    REQUIRE(quarterTurn.index == 4);
}
