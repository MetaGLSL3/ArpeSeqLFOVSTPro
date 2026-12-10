#pragma once

#include <array>
#include <cstddef>

namespace ASL
{
inline constexpr std::size_t maximumChannels = 2;

enum class FilterMode
{
    lowPass,
    highPass,
    bandPass
};

class LaneFilter
{
public:
    static constexpr double minimumCutoffHz = 20.0;
    static constexpr double maximumCutoffHz = 20000.0;
    static constexpr double highestCutoffRatio = 0.45;
    static constexpr double minimumResonance = 0.5;
    static constexpr double maximumResonance = 10.0;

    static double modulatedCutoff(double baseHz, double depthOctaves, double curve, double sampleRate) noexcept;

    void prepare(double newSampleRate) noexcept;
    void reset() noexcept;
    void setCoefficients(double cutoffHz, double resonance) noexcept;
    double process(std::size_t channel, double input, FilterMode mode) noexcept;

private:
    struct State
    {
        double first = 0.0;
        double second = 0.0;
    };

    std::array<State, maximumChannels> states{};
    double sampleRate = 48000.0;
    double damping = 1.0;
    double a1 = 0.0;
    double a2 = 0.0;
    double a3 = 0.0;
};
}
