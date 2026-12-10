#include "Core/LaneFilter.h"
#include "Core/LanePanner.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

using Catch::Matchers::WithinAbs;

namespace
{
constexpr double sampleRate = 48000.0;

double lowPassGainDb(double frequency)
{
    ASL::LaneFilter filter;
    filter.prepare(sampleRate);
    filter.setCoefficients(1000.0, 0.707);
    double peak = 0.0;

    for (int sample = 0; sample < 48000; ++sample)
    {
        const auto input = std::sin(2.0 * std::numbers::pi * frequency * sample / sampleRate);
        const auto output = filter.process(0, input, ASL::FilterMode::lowPass);

        if (sample > 24000)
            peak = std::max(peak, std::abs(output));
    }

    return 20.0 * std::log10(peak);
}
}

TEST_CASE("Low-pass response matches its cutoff", "[filter]")
{
    REQUIRE_THAT(lowPassGainDb(1000.0), WithinAbs(-3.0, 0.5));
    REQUIRE(lowPassGainDb(8000.0) < -20.0);
}

TEST_CASE("Modulated cutoff follows octaves and stays in range", "[filter]")
{
    REQUIRE_THAT(ASL::LaneFilter::modulatedCutoff(1000.0, 1.0, 1.0, sampleRate), WithinAbs(2000.0, 1.0e-9));
    REQUIRE_THAT(ASL::LaneFilter::modulatedCutoff(1000.0, 1.0, 0.0, sampleRate), WithinAbs(500.0, 1.0e-9));
    REQUIRE(ASL::LaneFilter::modulatedCutoff(20.0, 4.0, 0.0, sampleRate) == 20.0);
    REQUIRE(ASL::LaneFilter::modulatedCutoff(20000.0, 4.0, 1.0, sampleRate) == 20000.0);
    REQUIRE(ASL::LaneFilter::modulatedCutoff(20000.0, 4.0, 1.0, 32000.0) == 14400.0);
}

TEST_CASE("Fully modulated resonant filter stays finite on noise", "[filter]")
{
    for (const auto mode : {ASL::FilterMode::lowPass, ASL::FilterMode::highPass, ASL::FilterMode::bandPass})
    {
        ASL::LaneFilter filter;
        filter.prepare(sampleRate);
        std::minstd_rand generator(1);
        std::uniform_real_distribution<double> noise(-1.0, 1.0);
        bool finite = true;

        for (int sample = 0; sample < 480000; ++sample)
        {
            const auto curve = sample % 2 == 0 ? 0.0 : 1.0;
            filter.setCoefficients(ASL::LaneFilter::modulatedCutoff(1000.0, 4.0, curve, sampleRate), 10.0);
            const auto output = filter.process(0, noise(generator), mode);
            finite = finite && std::isfinite(output) && std::abs(output) < 1000.0;
        }

        REQUIRE(finite);
    }
}

TEST_CASE("Pan law is unity at the centre", "[pan]")
{
    const auto centre = ASL::panGains(0.0);
    REQUIRE_THAT(centre.left, WithinAbs(1.0, 1.0e-12));
    REQUIRE_THAT(centre.right, WithinAbs(1.0, 1.0e-12));

    const auto hardLeft = ASL::panGains(-1.0);
    REQUIRE_THAT(hardLeft.left, WithinAbs(1.414214, 1.0e-6));
    REQUIRE_THAT(hardLeft.right, WithinAbs(0.0, 1.0e-12));

    REQUIRE(ASL::modulatedPanPosition(0.8, 1.0, 1.0) == 1.0);
    REQUIRE(ASL::modulatedPanPosition(0.0, 0.5, 0.0) == -0.5);
}
