#pragma once

#include "Plugin/PluginProcessor.h"

#include <memory>
#include <random>

inline void setParameter(ASL::PluginProcessor& processor, const juce::String& id, float value)
{
    auto* parameter = processor.parameters().getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

inline std::unique_ptr<ASL::PluginProcessor> processorWithEveryLane()
{
    auto processor = std::make_unique<ASL::PluginProcessor>();

    for (const auto* id : {"dly_on", "flt_on", "pan_on"})
        setParameter(*processor, id, 1.0f);

    setParameter(*processor, "dly_depth", 35.0f);
    setParameter(*processor, "dly_swing", 66.0f);
    setParameter(*processor, "flt_shape", 7.0f);
    setParameter(*processor, "pan_shape", 6.0f);
    return processor;
}

inline void fillWithNoise(juce::AudioBuffer<float>& buffer, std::minstd_rand& generator)
{
    std::uniform_real_distribution<float> noise(-0.5f, 0.5f);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            buffer.setSample(channel, sample, noise(generator));
}

inline bool isFiniteAndBounded(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const auto value = buffer.getSample(channel, sample);

            if (!(value > -32.0f && value < 32.0f))
                return false;
        }

    return true;
}
