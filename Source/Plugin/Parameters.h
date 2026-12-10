#pragma once

#include "Core/ModulationEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

namespace ASL
{
namespace ParameterId
{
inline constexpr const char* mix = "mix";
inline constexpr const char* output = "output";
inline constexpr const char* bypass = "bypass";
inline constexpr const char* seed = "seed";
inline constexpr const char* tempo = "tempo";
inline constexpr const char* delayBase = "dly_base";
inline constexpr const char* delayDepth = "dly_depth";
inline constexpr const char* filterType = "flt_type";
inline constexpr const char* filterCutoff = "flt_cutoff";
inline constexpr const char* filterResonance = "flt_reso";
inline constexpr const char* filterDepth = "flt_depth";
inline constexpr const char* panCentre = "pan_centre";
inline constexpr const char* panDepth = "pan_depth";
inline constexpr std::array<const char*, laneCount> lanePrefix{"dly_", "flt_", "pan_"};
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

class ParameterReader
{
public:
    explicit ParameterReader(juce::AudioProcessorValueTreeState& state);

    EngineSettings read() const noexcept;
    int seed() const noexcept;
    double tempo() const noexcept;

private:
    using Value = const std::atomic<float>*;

    struct LaneValues
    {
        Value on;
        Value shape;
        Value length;
        Value division;
        Value swing;
        Value phase;
        Value tension;
        Value smooth;
        std::array<Value, static_cast<std::size_t>(maximumLaneLength)> steps;
    };

    std::array<LaneValues, laneCount> lanes{};
    Value mixValue;
    Value outputValue;
    Value bypassValue;
    Value seedValue;
    Value tempoValue;
    Value delayBaseValue;
    Value delayDepthValue;
    Value filterTypeValue;
    Value cutoffValue;
    Value resonanceValue;
    Value filterDepthValue;
    Value panCentreValue;
    Value panDepthValue;
};
}
