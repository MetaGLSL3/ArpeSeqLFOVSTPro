#include "Plugin/PresetManager.h"

#include "Plugin/StateSerializer.h"

namespace ASL
{
namespace
{
constexpr const char* productFolder = "ArpeSeqLFOVST Pro";
constexpr const char* presetFolder = "Presets";
constexpr const char* presetExtension = ".preset";
}

juce::File PresetManager::defaultDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile(productFolder)
        .getChildFile(presetFolder);
}

PresetManager::PresetManager(juce::AudioProcessor& processorToControl, juce::File presetDirectory)
    : processor(processorToControl), directory(std::move(presetDirectory))
{
}

juce::Array<juce::File> PresetManager::presets() const
{
    JUCE_ASSERT_MESSAGE_THREAD
    auto files = directory.findChildFiles(juce::File::findFiles, false, juce::String("*") + presetExtension);
    files.sort();
    return files;
}

bool PresetManager::load(const juce::File& preset)
{
    JUCE_ASSERT_MESSAGE_THREAD
    const auto xml = juce::parseXML(preset);
    return xml != nullptr && StateSerializer::apply(processor, *xml);
}

bool PresetManager::save(const juce::String& name)
{
    JUCE_ASSERT_MESSAGE_THREAD
    const auto fileName = juce::File::createLegalFileName(name).trim();

    if (fileName.isEmpty() || directory.createDirectory().failed())
        return false;

    return StateSerializer::toXml(processor)->writeTo(directory.getChildFile(fileName + presetExtension));
}
}
