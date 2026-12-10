#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

namespace ASL::StateSerializer
{
std::unique_ptr<juce::XmlElement> toXml(const juce::AudioProcessor& processor);

bool apply(juce::AudioProcessor& processor, const juce::XmlElement& xml);
}
