#include "Core/ModulationEngine.h"

#include <algorithm>
#include <cmath>

namespace ASL
{
namespace
{
constexpr double millisecondsPerSecond = 1000.0;
constexpr double secondsPerMinute = 60.0;
constexpr double decibelsPerDecade = 20.0;
constexpr auto delayLane = static_cast<std::size_t>(Lane::delay);
constexpr auto filterLane = static_cast<std::size_t>(Lane::filter);
constexpr auto panLane = static_cast<std::size_t>(Lane::pan);

double approach(double value, double target, double step) noexcept
{
    return value + std::clamp(target - value, -step, step);
}

double blend(double from, double to, double amount) noexcept
{
    return from + amount * (to - from);
}

LaneSnapshot evaluateLane(const LaneSettings& lane, double ppq, const ModulationTables& tables) noexcept
{
    const auto position = locateStep(ppq, lane.timing);
    const CurveSettings curve{lane.shape, lane.timing.length, lane.tension};
    return {position.index, position.phase, evaluateCurve(curve, position, lane.steps, tables)};
}

double filterOffsetFor(const EngineSettings& settings, double curve) noexcept
{
    return settings.filterDepthOctaves * (2.0 * curve - 1.0);
}

double delayFor(const EngineSettings& settings, double curve) noexcept
{
    return std::clamp(settings.delayBaseMs + settings.delayDepthMs * curve, 0.0, FractionalDelay::maximumDelayMs);
}

double linearGain(double decibels) noexcept
{
    return std::pow(10.0, decibels / decibelsPerDecade);
}
}

void ModulationEngine::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;

    for (auto& delay : delays)
        delay.prepare(sampleRate);

    filter.prepare(sampleRate);
    reset();
}

void ModulationEngine::reset() noexcept
{
    for (auto& delay : delays)
        delay.reset(0.0);

    filter.reset();
    previousInput = {};
    latest = {};
    needsSnap = true;
}

void ModulationEngine::rebuildTables(int seed) noexcept
{
    buildModulationTables(seed, tableExchange.writeSlot());
    tableExchange.publish();
}

const EngineSnapshot& ModulationEngine::snapshot() const noexcept
{
    return latest;
}

double ModulationEngine::coefficientFor(double milliseconds) const noexcept
{
    return 1.0 - std::exp(-millisecondsPerSecond / (std::max(milliseconds, 1.0) * sampleRate));
}

void ModulationEngine::snapTo(const EngineSettings& settings, const Transport& transport,
                              const ModulationTables& tables) noexcept
{
    for (std::size_t lane = 0; lane < laneCount; ++lane)
        laneAmount[lane] = settings.lanes[lane].enabled ? 1.0 : 0.0;

    const auto delayCurve = evaluateLane(settings.lanes[delayLane], transport.ppq, tables).value;
    const auto filterCurve = evaluateLane(settings.lanes[filterLane], transport.ppq, tables).value;
    const auto panCurve = evaluateLane(settings.lanes[panLane], transport.ppq, tables).value;

    for (auto& delay : delays)
        delay.reset(delayFor(settings, delayCurve));

    filterOffset.value = filterOffsetFor(settings, filterCurve);
    panPosition.value = modulatedPanPosition(settings.panCentre, settings.panDepth, panCurve);
    cutoffOctave.value = std::log2(settings.cutoffHz);
    resonance.value = settings.resonance;
    mix.value = settings.mix;
    gain.value = linearGain(settings.outputGainDb);
    bypassAmount = settings.bypass ? 1.0 : 0.0;
    needsSnap = false;
}

void ModulationEngine::process(float* const* channels, std::size_t inputChannels, std::size_t outputChannels,
                               std::size_t samples, const Transport& transport,
                               const EngineSettings& settings) noexcept
{
    const auto outputs = std::min(outputChannels, maximumChannels);
    const auto inputs = std::min(inputChannels, outputs);

    if (outputs == 0 || inputs == 0)
        return;

    const auto& tables = tableExchange.read();

    if (needsSnap)
        snapTo(settings, transport, tables);

    for (auto& delay : delays)
        delay.setSmoothingMs(settings.lanes[delayLane].smoothingMs);

    const auto filterCoefficient = coefficientFor(settings.lanes[filterLane].smoothingMs);
    const auto panCoefficient = coefficientFor(settings.lanes[panLane].smoothingMs);
    const auto controlCoefficient = coefficientFor(switchTimeMs);
    const auto switchStep = millisecondsPerSecond / (switchTimeMs * sampleRate);
    const auto beatsPerSample = transport.bpm / (secondsPerMinute * sampleRate);
    const auto targetCutoffOctave = std::log2(settings.cutoffHz);
    const auto targetGain = linearGain(settings.outputGainDb);

    for (std::size_t sample = 0; sample < samples; ++sample)
    {
        const auto ppq = transport.ppq + static_cast<double>(sample) * beatsPerSample;

        for (std::size_t lane = 0; lane < laneCount; ++lane)
        {
            latest.lanes[lane] = evaluateLane(settings.lanes[lane], ppq, tables);
            laneAmount[lane] = approach(laneAmount[lane], settings.lanes[lane].enabled ? 1.0 : 0.0, switchStep);
        }

        bypassAmount = approach(bypassAmount, settings.bypass ? 1.0 : 0.0, switchStep);
        latest.delayMs = delayFor(settings, latest.lanes[delayLane].value);

        const auto offset = filterOffset.advance(filterOffsetFor(settings, latest.lanes[filterLane].value),
                                                 filterCoefficient);
        const auto octave = cutoffOctave.advance(targetCutoffOctave, controlCoefficient);
        latest.cutoffHz = std::clamp(std::exp2(octave + offset), LaneFilter::minimumCutoffHz,
                                     LaneFilter::maximumCutoffHz);
        filter.setCoefficients(latest.cutoffHz, resonance.advance(settings.resonance, controlCoefficient));

        latest.panPosition = panPosition.advance(
            modulatedPanPosition(settings.panCentre, settings.panDepth, latest.lanes[panLane].value), panCoefficient);
        const auto gains = panGains(latest.panPosition);
        const std::array<double, maximumChannels> channelGain{gains.left, gains.right};

        const auto wetShare = mix.advance(settings.mix, controlCoefficient);
        const auto outputGain = gain.advance(targetGain, controlCoefficient);
        std::array<float, maximumChannels> input{};

        for (std::size_t channel = 0; channel < outputs; ++channel)
            input[channel] = channels[std::min(channel, inputs - 1)][sample];

        for (std::size_t channel = 0; channel < outputs; ++channel)
        {
            const double dry = previousInput[channel];
            previousInput[channel] = input[channel];

            const double delayed = delays[channel].process(input[channel], latest.delayMs);
            auto wet = blend(dry, delayed, laneAmount[delayLane]);
            wet = blend(wet, filter.process(channel, wet, settings.filterMode), laneAmount[filterLane]);

            if (outputs == maximumChannels)
                wet *= blend(1.0, channelGain[channel], laneAmount[panLane]);

            const auto processed = blend(dry, wet, wetShare) * outputGain;
            channels[channel][sample] = static_cast<float>(blend(processed, dry, bypassAmount));
        }
    }
}
}
