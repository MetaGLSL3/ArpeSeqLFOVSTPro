#pragma once

#include "Core/ModulationEngine.h"
#include "Plugin/Parameters.h"
#include "Plugin/PresetManager.h"
#include "Plugin/SnapshotBridge.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>

namespace ASL
{
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorValueTreeState& parameters() noexcept;
    PresetManager& presets() noexcept;
    EngineSnapshot snapshot() noexcept;
    double editorScale() const noexcept;
    void setEditorScale(double scale) noexcept;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int size) override;

private:
    void timerCallback() override;
    void refreshTables();
    void render(juce::AudioBuffer<float>& buffer, bool forceBypass);
    Transport nextTransport(int samples);

    juce::AudioProcessorValueTreeState state;
    ParameterReader reader;
    PresetManager presetManager;
    std::unique_ptr<ModulationEngine> engine;
    SnapshotBridge bridge;
    juce::CriticalSection tableLock;
    int builtSeed = -1;
    double internalPpq = 0.0;
    double currentSampleRate = 0.0;
    std::atomic<double> storedEditorScale{1.0};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};
}
