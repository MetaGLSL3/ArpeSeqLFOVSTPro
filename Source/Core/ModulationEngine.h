#pragma once

#include "Core/CurveGenerator.h"
#include "Core/FractionalDelay.h"
#include "Core/LaneFilter.h"
#include "Core/LanePanner.h"
#include "Core/TripleBuffer.h"

#include <array>
#include <cstddef>

namespace ASL
{
enum class Lane
{
    delay,
    filter,
    pan
};

inline constexpr std::size_t laneCount = 3;

struct LaneSettings
{
    bool enabled = false;
    CurveShape shape = CurveShape::sine;
    LaneTiming timing{};
    double tension = 0.5;
    double smoothingMs = 10.0;
    StepValues steps{};
};

struct EngineSettings
{
    std::array<LaneSettings, laneCount> lanes{};
    double delayBaseMs = 0.0;
    double delayDepthMs = 10.0;
    FilterMode filterMode = FilterMode::lowPass;
    double cutoffHz = 2000.0;
    double resonance = 0.707;
    double filterDepthOctaves = 1.0;
    double panCentre = 0.0;
    double panDepth = 0.5;
    double mix = 1.0;
    double outputGainDb = 0.0;
    bool bypass = false;
};

struct Transport
{
    double ppq = 0.0;
    double bpm = 120.0;
};

struct LaneSnapshot
{
    int index = 0;
    double phase = 0.0;
    double value = 0.0;
};

struct EngineSnapshot
{
    std::array<LaneSnapshot, laneCount> lanes{};
    double delayMs = 0.0;
    double cutoffHz = 0.0;
    double panPosition = 0.0;
};

class ModulationEngine
{
public:
    static constexpr double switchTimeMs = 20.0;

    void prepare(double newSampleRate);
    void reset() noexcept;
    void rebuildTables(int seed) noexcept;
    void process(float* const* channels, std::size_t inputChannels, std::size_t outputChannels, std::size_t samples,
                 const Transport& transport, const EngineSettings& settings) noexcept;
    const EngineSnapshot& snapshot() const noexcept;

private:
    struct Smoother
    {
        double value = 0.0;

        double advance(double target, double coefficient) noexcept
        {
            value += coefficient * (target - value);
            return value;
        }
    };

    double coefficientFor(double milliseconds) const noexcept;
    void snapTo(const EngineSettings& settings, const Transport& transport, const ModulationTables& tables) noexcept;

    TripleBuffer<ModulationTables> tableExchange;
    std::array<FractionalDelay, maximumChannels> delays;
    std::array<float, maximumChannels> previousInput{};
    LaneFilter filter;
    std::array<double, laneCount> laneAmount{};
    double bypassAmount = 0.0;
    Smoother filterOffset;
    Smoother panPosition;
    Smoother cutoffOctave;
    Smoother resonance;
    Smoother mix;
    Smoother gain;
    EngineSnapshot latest;
    double sampleRate = 48000.0;
    bool needsSnap = true;
};
}
