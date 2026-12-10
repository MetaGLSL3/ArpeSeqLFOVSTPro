#pragma once

#include <cstddef>
#include <vector>

namespace ASL
{
class FractionalDelay
{
public:
    static constexpr int latencySamples = 1;
    static constexpr double maximumDelayMs = 35.0;
    static constexpr double minimumSmoothingMs = 1.0;
    static constexpr double maximumSmoothingMs = 200.0;
    static constexpr double maximumSlewPerSample = 0.5;

    void prepare(double newSampleRate);
    void setSmoothingMs(double milliseconds) noexcept;
    void reset(double delayMs) noexcept;
    float process(float input, double targetDelayMs) noexcept;

private:
    double toSamples(double delayMs) const noexcept;
    double sampleAt(std::size_t delaySamples) const noexcept;
    double interpolate(double totalDelaySamples) const noexcept;
    void updateSmoothingCoefficient() noexcept;

    std::vector<float> buffer;
    std::size_t writeIndex = 0;
    double sampleRate = 0.0;
    double smoothingMs = 10.0;
    double smoothingCoefficient = 1.0;
    double smoothedDelay = 0.0;
    double appliedDelay = 0.0;
};
}
