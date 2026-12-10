#include "Plugin/StateSerializer.h"

#include <cmath>

namespace ASL::StateSerializer
{
namespace
{
constexpr const char* rootTag = "ArpeSeqLFOVSTProState";
constexpr const char* parameterTag = "param";
constexpr const char* versionAttribute = "version";
constexpr const char* idAttribute = "id";
constexpr const char* valueAttribute = "value";
constexpr int stateVersion = 1;
constexpr int decimalPlaces = 3;

float storedValue(const juce::XmlElement& xml, const juce::RangedAudioParameter& parameter)
{
    const auto& range = parameter.getNormalisableRange();
    const auto defaultValue = parameter.convertFrom0to1(parameter.getDefaultValue());
    const auto* element = xml.getChildByAttribute(idAttribute, parameter.getParameterID());

    if (element == nullptr || !element->hasAttribute(valueAttribute))
        return defaultValue;

    const auto value = static_cast<float>(element->getDoubleAttribute(valueAttribute));
    return std::isfinite(value) ? juce::jlimit(range.start, range.end, value) : defaultValue;
}
}

std::unique_ptr<juce::XmlElement> toXml(const juce::AudioProcessor& processor)
{
    auto xml = std::make_unique<juce::XmlElement>(rootTag);
    xml->setAttribute(versionAttribute, stateVersion);

    for (const auto* parameter : processor.getParameters())
    {
        if (const auto* ranged = dynamic_cast<const juce::RangedAudioParameter*>(parameter))
        {
            auto* element = xml->createNewChildElement(parameterTag);
            element->setAttribute(idAttribute, ranged->getParameterID());
            element->setAttribute(valueAttribute,
                                  juce::String(ranged->convertFrom0to1(ranged->getValue()), decimalPlaces));
        }
    }

    return xml;
}

bool apply(juce::AudioProcessor& processor, const juce::XmlElement& xml)
{
    if (!xml.hasTagName(rootTag) || xml.getIntAttribute(versionAttribute) < stateVersion)
        return false;

    for (auto* parameter : processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter))
            ranged->setValueNotifyingHost(ranged->convertTo0to1(storedValue(xml, *ranged)));

    return true;
}
}
