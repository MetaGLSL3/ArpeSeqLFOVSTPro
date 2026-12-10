#include "Plugin/Parameters.h"

#include <cmath>

namespace ASL
{
namespace
{
constexpr int versionHint = 1;
constexpr int defaultSeed = 500;
constexpr int sixteenthDivision = 4;
constexpr float percent = 100.0f;
constexpr float cutoffStepsPerHertz = 10.0f;
constexpr std::array<const char*, laneCount> laneNames{"Delay", "Filter", "Pan"};
constexpr std::array<bool, laneCount> defaultEnabled{true, false, false};
constexpr std::array<CurveShape, laneCount> defaultShape{CurveShape::steps, CurveShape::sine, CurveShape::triangle};
constexpr std::array<int, laneCount> defaultLength{16, 12, 7};

using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

void addFloat(Layout& layout, const juce::String& id, const juce::String& name, juce::NormalisableRange<float> range,
              float defaultValue, const juce::String& unit = {})
{
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{id, versionHint}, name, range, defaultValue,
        juce::AudioParameterFloatAttributes().withLabel(unit)));
}

void addBool(Layout& layout, const juce::String& id, const juce::String& name, bool defaultValue)
{
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, versionHint}, name, defaultValue));
}

void addInt(Layout& layout, const juce::String& id, const juce::String& name, int minimum, int maximum,
            int defaultValue)
{
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{id, versionHint}, name, minimum, maximum,
                                                         defaultValue));
}

void addChoice(Layout& layout, const juce::String& id, const juce::String& name, const juce::StringArray& choices,
               int defaultIndex)
{
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, versionHint}, name, choices,
                                                            defaultIndex));
}

juce::NormalisableRange<float> cutoffRange()
{
    return {static_cast<float>(LaneFilter::minimumCutoffHz), static_cast<float>(LaneFilter::maximumCutoffHz),
            [](float start, float end, float proportion) { return start * std::pow(end / start, proportion); },
            [](float start, float end, float value) { return std::log(value / start) / std::log(end / start); },
            [](float start, float end, float value)
            {
                return juce::jlimit(start, end, std::round(value * cutoffStepsPerHertz) / cutoffStepsPerHertz);
            }};
}

void addLane(Layout& layout, std::size_t lane)
{
    const juce::String prefix(ParameterId::lanePrefix[lane]);
    const juce::String title = juce::String(laneNames[lane]) + " ";
    const juce::StringArray shapes{"Sine", "Triangle", "Saw", "Square", "Steps", "Bezier", "Logistic", "Lorenz"};
    const juce::StringArray divisions{"1/4",          "1/8",
                                      "1/8 dotted",   "1/8 triplet",
                                      "1/16",         "1/16 dotted",
                                      "1/16 triplet", "1/16 quintuplet",
                                      "1/16 septuplet", "1/32"};

    addBool(layout, prefix + "on", title + "Enable", defaultEnabled[lane]);
    addChoice(layout, prefix + "shape", title + "Shape", shapes, static_cast<int>(defaultShape[lane]));
    addInt(layout, prefix + "length", title + "Length", minimumLaneLength, maximumLaneLength, defaultLength[lane]);
    addChoice(layout, prefix + "div", title + "Subdivision", divisions, sixteenthDivision);
    addFloat(layout, prefix + "swing", title + "Swing", {50.0f, 75.0f, 0.1f}, 50.0f, "%");
    addFloat(layout, prefix + "phase", title + "Phase", {0.0f, percent, 0.1f}, 0.0f, "%");
    addFloat(layout, prefix + "tension", title + "Tension", {0.0f, percent, 0.1f}, 50.0f, "%");
    addFloat(layout, prefix + "smooth", title + "Smooth", {1.0f, 200.0f, 0.1f}, 10.0f, "ms");

    for (int step = 1; step <= maximumLaneLength; ++step)
        addFloat(layout, prefix + "step" + juce::String(step), title + "Step " + juce::String(step),
                 {0.0f, 1.0f, 0.001f}, step % 2 == 0 ? 0.5f : 0.0f);
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    Layout layout;
    addFloat(layout, ParameterId::mix, "Mix", {0.0f, percent, 0.1f}, percent, "%");
    addFloat(layout, ParameterId::output, "Output", {-24.0f, 12.0f, 0.1f}, 0.0f, "dB");
    addBool(layout, ParameterId::bypass, "Bypass", false);
    addInt(layout, ParameterId::seed, "Seed", minimumSeed, maximumSeed, defaultSeed);
    addFloat(layout, ParameterId::tempo, "Internal Tempo", {20.0f, 300.0f, 0.1f}, 120.0f, "BPM");

    for (std::size_t lane = 0; lane < laneCount; ++lane)
        addLane(layout, lane);

    addFloat(layout, ParameterId::delayBase, "Base Delay", {0.0f, 35.0f, 0.01f}, 0.0f, "ms");
    addFloat(layout, ParameterId::delayDepth, "Delay Depth", {0.0f, 35.0f, 0.01f}, 10.0f, "ms");
    addChoice(layout, ParameterId::filterType, "Filter Type", {"Low-pass", "High-pass", "Band-pass"}, 0);
    addFloat(layout, ParameterId::filterCutoff, "Cutoff", cutoffRange(), 2000.0f, "Hz");
    addFloat(layout, ParameterId::filterResonance, "Resonance", {0.5f, 10.0f, 0.001f}, 0.707f);
    addFloat(layout, ParameterId::filterDepth, "Filter Depth", {0.0f, 4.0f, 0.01f}, 1.0f, "oct");
    addFloat(layout, ParameterId::panCentre, "Pan Centre", {-1.0f, 1.0f, 0.001f}, 0.0f);
    addFloat(layout, ParameterId::panDepth, "Pan Depth", {0.0f, 1.0f, 0.001f}, 0.5f);
    return layout;
}

ParameterReader::ParameterReader(juce::AudioProcessorValueTreeState& state)
    : mixValue(state.getRawParameterValue(ParameterId::mix)),
      outputValue(state.getRawParameterValue(ParameterId::output)),
      bypassValue(state.getRawParameterValue(ParameterId::bypass)),
      seedValue(state.getRawParameterValue(ParameterId::seed)),
      tempoValue(state.getRawParameterValue(ParameterId::tempo)),
      delayBaseValue(state.getRawParameterValue(ParameterId::delayBase)),
      delayDepthValue(state.getRawParameterValue(ParameterId::delayDepth)),
      filterTypeValue(state.getRawParameterValue(ParameterId::filterType)),
      cutoffValue(state.getRawParameterValue(ParameterId::filterCutoff)),
      resonanceValue(state.getRawParameterValue(ParameterId::filterResonance)),
      filterDepthValue(state.getRawParameterValue(ParameterId::filterDepth)),
      panCentreValue(state.getRawParameterValue(ParameterId::panCentre)),
      panDepthValue(state.getRawParameterValue(ParameterId::panDepth))
{
    for (std::size_t lane = 0; lane < laneCount; ++lane)
    {
        const juce::String prefix(ParameterId::lanePrefix[lane]);
        auto& values = lanes[lane];
        values.on = state.getRawParameterValue(prefix + "on");
        values.shape = state.getRawParameterValue(prefix + "shape");
        values.length = state.getRawParameterValue(prefix + "length");
        values.division = state.getRawParameterValue(prefix + "div");
        values.swing = state.getRawParameterValue(prefix + "swing");
        values.phase = state.getRawParameterValue(prefix + "phase");
        values.tension = state.getRawParameterValue(prefix + "tension");
        values.smooth = state.getRawParameterValue(prefix + "smooth");

        for (std::size_t step = 0; step < values.steps.size(); ++step)
            values.steps[step] = state.getRawParameterValue(prefix + "step" + juce::String(step + 1));
    }
}

EngineSettings ParameterReader::read() const noexcept
{
    EngineSettings settings;

    for (std::size_t lane = 0; lane < laneCount; ++lane)
    {
        const auto& source = lanes[lane];
        auto& target = settings.lanes[lane];
        target.enabled = source.on->load() >= 0.5f;
        target.shape = static_cast<CurveShape>(juce::roundToInt(source.shape->load()));
        target.timing.subdivisionIndex = static_cast<std::size_t>(juce::roundToInt(source.division->load()));
        target.timing.length = juce::roundToInt(source.length->load());
        target.timing.swing = source.swing->load() / percent;
        target.timing.phaseOffset = source.phase->load() / percent;
        target.tension = source.tension->load() / percent;
        target.smoothingMs = source.smooth->load();

        for (std::size_t step = 0; step < target.steps.size(); ++step)
            target.steps[step] = source.steps[step]->load();
    }

    settings.delayBaseMs = delayBaseValue->load();
    settings.delayDepthMs = delayDepthValue->load();
    settings.filterMode = static_cast<FilterMode>(juce::roundToInt(filterTypeValue->load()));
    settings.cutoffHz = cutoffValue->load();
    settings.resonance = resonanceValue->load();
    settings.filterDepthOctaves = filterDepthValue->load();
    settings.panCentre = panCentreValue->load();
    settings.panDepth = panDepthValue->load();
    settings.mix = mixValue->load() / percent;
    settings.outputGainDb = outputValue->load();
    settings.bypass = bypassValue->load() >= 0.5f;
    return settings;
}

int ParameterReader::seed() const noexcept
{
    return juce::roundToInt(seedValue->load());
}

double ParameterReader::tempo() const noexcept
{
    return tempoValue->load();
}
}
