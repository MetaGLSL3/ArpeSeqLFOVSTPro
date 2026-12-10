#include "Plugin/PluginProcessor.h"
#include "Plugin/StateSerializer.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstring>
#include <filesystem>
#include <memory>
#include <random>

namespace
{
constexpr int expectedParameterCount = 133;

juce::File repositoryPresets()
{
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path() / "Presets";
    return juce::File(juce::String(root.wstring().c_str()));
}

void randomise(ASL::PluginProcessor& processor, unsigned seed)
{
    std::minstd_rand generator(seed);
    std::uniform_real_distribution<float> value(0.0f, 1.0f);

    for (auto* parameter : processor.getParameters())
        parameter->setValueNotifyingHost(value(generator));
}

juce::MemoryBlock stateOf(ASL::PluginProcessor& processor)
{
    juce::MemoryBlock block;
    processor.getStateInformation(block);
    return block;
}

float valueOf(ASL::PluginProcessor& processor, const juce::String& id)
{
    auto* parameter = processor.parameters().getParameter(id);
    return parameter->convertFrom0to1(parameter->getValue());
}
}

TEST_CASE("State survives save, load and save byte for byte", "[state]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto source = std::make_unique<ASL::PluginProcessor>();
    const auto target = std::make_unique<ASL::PluginProcessor>();
    REQUIRE(source->getParameters().size() == expectedParameterCount);

    for (unsigned round = 1; round <= 50; ++round)
    {
        randomise(*source, round);
        const auto first = stateOf(*source);
        target->setStateInformation(first.getData(), static_cast<int>(first.getSize()));
        REQUIRE(stateOf(*target) == first);
    }
}

TEST_CASE("Random data never breaks state loading", "[state]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    const auto valid = stateOf(*processor);
    std::minstd_rand generator(7);

    for (int round = 0; round < 1000; ++round)
    {
        juce::MemoryBlock blob(generator() % 2048 + 1);
        auto* bytes = static_cast<char*>(blob.getData());

        for (std::size_t index = 0; index < blob.getSize(); ++index)
            bytes[index] = static_cast<char>(generator() % 256);

        if (round % 2 == 0 && blob.getSize() > 8)
            std::memcpy(bytes, valid.getData(), 8);

        processor->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    }

    REQUIRE(stateOf(*processor).getSize() > 0);
}

TEST_CASE("Missing parameters load with their defaults", "[state]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    randomise(*processor, 3);

    const auto partial = juce::parseXML(
        R"(<ArpeSeqLFOVSTProState version="1"><param id="mix" value="40"/></ArpeSeqLFOVSTProState>)");
    REQUIRE(ASL::StateSerializer::apply(*processor, *partial));
    REQUIRE(valueOf(*processor, "mix") == 40.0f);
    REQUIRE(valueOf(*processor, "dly_depth") == 10.0f);
    REQUIRE(valueOf(*processor, "seed") == 500.0f);

    const auto foreign = juce::parseXML(R"(<Other version="1"/>)");
    REQUIRE_FALSE(ASL::StateSerializer::apply(*processor, *foreign));
}

TEST_CASE("Every factory preset loads, matches its file and changes the audio", "[presets]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    ASL::PresetManager manager(*processor, repositoryPresets());
    const auto files = manager.presets();
    REQUIRE(files.size() == 16);

    for (const auto& file : files)
    {
        INFO(file.getFileName().toStdString());
        REQUIRE(manager.load(file));
        const auto xml = juce::parseXML(file);
        REQUIRE(xml->getNumChildElements() == expectedParameterCount);

        for (const auto* element : xml->getChildIterator())
        {
            const auto expected = static_cast<float>(element->getDoubleAttribute("value"));
            REQUIRE_THAT(valueOf(*processor, element->getStringAttribute("id")),
                         Catch::Matchers::WithinAbs(expected, 0.002));
        }

        constexpr int samples = 48000;
        processor->setNonRealtime(true);
        processor->prepareToPlay(48000.0, samples);
        juce::AudioBuffer<float> buffer(2, samples);
        juce::MidiBuffer midi;
        std::minstd_rand generator(11);
        std::uniform_real_distribution<float> noise(-0.5f, 0.5f);

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < samples; ++sample)
                buffer.setSample(channel, sample, noise(generator));

        const juce::AudioBuffer<float> input(buffer);
        processor->processBlock(buffer, midi);
        float difference = 0.0f;

        for (int sample = 1; sample < samples; ++sample)
            difference = std::max(difference, std::abs(buffer.getSample(0, sample) - input.getSample(0, sample - 1)));

        REQUIRE(difference > 0.01f);
        processor->releaseResources();
    }
}

TEST_CASE("A saved preset can be loaded again", "[presets]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    const juce::TemporaryFile folder;
    ASL::PresetManager manager(*processor, folder.getFile());

    randomise(*processor, 5);
    const auto saved = stateOf(*processor);
    REQUIRE(manager.save("Round trip"));
    REQUIRE_FALSE(manager.save("   "));
    randomise(*processor, 9);
    REQUIRE(manager.presets().size() == 1);
    REQUIRE(manager.load(manager.presets().getFirst()));
    REQUIRE(stateOf(*processor) == saved);
    REQUIRE(folder.getFile().deleteRecursively());
}
