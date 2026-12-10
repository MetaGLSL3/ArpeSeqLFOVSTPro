#include "Ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>

namespace
{
juce::Component* findById(juce::Component& root, const juce::String& id)
{
    if (root.getComponentID() == id)
        return &root;

    for (auto* child : root.getChildren())
        if (auto* found = findById(*child, id))
            return found;

    return nullptr;
}

bool tempoIsShownFor(juce::AudioProcessor::WrapperType wrapper)
{
    juce::AudioProcessor::setTypeOfNextNewPlugin(wrapper);
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);

    const auto editor = std::make_unique<ASL::PluginEditor>(*processor);
    const auto* tempo = findById(*editor, ASL::ParameterId::tempo);
    return tempo != nullptr && tempo->getParentComponent()->isVisible();
}
}

TEST_CASE("Internal tempo is visible in the standalone application only", "[standalone]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    REQUIRE(tempoIsShownFor(juce::AudioProcessor::wrapperType_Standalone));
    REQUIRE_FALSE(tempoIsShownFor(juce::AudioProcessor::wrapperType_VST3));
}

TEST_CASE("Releasing and preparing again clears the delay line and filter", "[standalone]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto processor = std::make_unique<ASL::PluginProcessor>();
    processor->parameters().getParameter("flt_on")->setValueNotifyingHost(1.0f);
    processor->parameters().getParameter("dly_base")->setValueNotifyingHost(1.0f);

    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;

    for (const auto sampleRate : {48000.0, 96000.0})
    {
        processor->prepareToPlay(sampleRate, buffer.getNumSamples());

        for (int channel = 0; channel < 2; ++channel)
            juce::FloatVectorOperations::fill(buffer.getWritePointer(channel), 0.8f, buffer.getNumSamples());

        processor->processBlock(buffer, midi);
        processor->releaseResources();
        processor->prepareToPlay(sampleRate, buffer.getNumSamples());

        for (int block = 0; block < 8; ++block)
        {
            buffer.clear();
            processor->processBlock(buffer, midi);
            REQUIRE(buffer.getMagnitude(0, buffer.getNumSamples()) == 0.0f);
        }

        processor->releaseResources();
    }
}
