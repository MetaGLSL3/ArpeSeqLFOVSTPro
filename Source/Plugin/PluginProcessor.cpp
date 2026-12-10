#include "Plugin/PluginProcessor.h"

#include "Plugin/StateSerializer.h"
#include "Ui/PluginEditor.h"

#include <cmath>

namespace ASL
{
namespace
{
constexpr int tableRefreshHz = 30;
constexpr double secondsPerMinute = 60.0;
constexpr double millisecondsPerSecond = 1000.0;
constexpr const char* scaleAttribute = "scale";
constexpr int scaleDecimals = 3;
}

PluginProcessor::PluginProcessor()
    : juce::AudioProcessor(BusesProperties()
                               .withInput("Input", juce::AudioChannelSet::stereo(), true)
                               .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "Parameters", createParameterLayout()),
      reader(state),
      presetManager(*this, PresetManager::defaultDirectory()),
      engine(std::make_unique<ModulationEngine>())
{
    setLatencySamples(FractionalDelay::latencySamples);
}

PluginProcessor::~PluginProcessor()
{
    stopTimer();
}

void PluginProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    engine->prepare(sampleRate);
    internalPpq = 0.0;
    refreshTables();
    startTimerHz(tableRefreshHz);
}

void PluginProcessor::releaseResources()
{
    stopTimer();
    engine->reset();
}

void PluginProcessor::reset()
{
    engine->reset();
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();

    if (input == mono)
        return output == mono || output == stereo;

    return input == stereo && output == stereo;
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render(buffer, false);
}

void PluginProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render(buffer, true);
}

juce::AudioProcessorParameter* PluginProcessor::getBypassParameter() const
{
    return state.getParameter(ParameterId::bypass);
}

juce::AudioProcessorValueTreeState& PluginProcessor::parameters() noexcept
{
    return state;
}

PresetManager& PluginProcessor::presets() noexcept
{
    return presetManager;
}

EngineSnapshot PluginProcessor::snapshot() noexcept
{
    return bridge.latest();
}

double PluginProcessor::editorScale() const noexcept
{
    return storedEditorScale.load();
}

void PluginProcessor::setEditorScale(double scale) noexcept
{
    if (std::isfinite(scale))
        storedEditorScale.store(juce::jlimit(PluginEditor::minimumScale, PluginEditor::maximumScale, scale));
}

void PluginProcessor::timerCallback()
{
    refreshTables();
}

void PluginProcessor::refreshTables()
{
    const juce::ScopedLock lock(tableLock);
    const auto seed = reader.seed();

    if (seed != builtSeed)
    {
        engine->rebuildTables(seed);
        builtSeed = seed;
    }
}

void PluginProcessor::render(juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    const juce::ScopedNoDenormals noDenormals;

    if (isNonRealtime())
        refreshTables();

    auto settings = reader.read();
    settings.bypass = settings.bypass || forceBypass;
    const auto samples = buffer.getNumSamples();

    engine->process(buffer.getArrayOfWritePointers(), static_cast<std::size_t>(getTotalNumInputChannels()),
                    static_cast<std::size_t>(getTotalNumOutputChannels()), static_cast<std::size_t>(samples),
                    nextTransport(samples), settings);
    bridge.publish(engine->snapshot());
}

Transport PluginProcessor::nextTransport(int samples)
{
    auto bpm = reader.tempo();

    if (auto* hostPlayHead = getPlayHead())
    {
        if (const auto position = hostPlayHead->getPosition())
        {
            if (const auto hostBpm = position->getBpm(); hostBpm && *hostBpm > 0.0)
                bpm = *hostBpm;

            if (const auto ppq = position->getPpqPosition(); ppq && position->getIsPlaying())
                internalPpq = *ppq;
        }
    }

    const Transport transport{internalPpq, bpm};

    if (currentSampleRate > 0.0)
        internalPpq += samples * bpm / (secondsPerMinute * currentSampleRate);

    return transport;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

bool PluginProcessor::hasEditor() const
{
    return true;
}

const juce::String PluginProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PluginProcessor::acceptsMidi() const
{
    return false;
}

bool PluginProcessor::producesMidi() const
{
    return false;
}

double PluginProcessor::getTailLengthSeconds() const
{
    return FractionalDelay::maximumDelayMs / millisecondsPerSecond;
}

int PluginProcessor::getNumPrograms()
{
    return 1;
}

int PluginProcessor::getCurrentProgram()
{
    return 0;
}

void PluginProcessor::setCurrentProgram(int)
{
}

const juce::String PluginProcessor::getProgramName(int)
{
    return "Default";
}

void PluginProcessor::changeProgramName(int, const juce::String&)
{
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const auto xml = StateSerializer::toXml(*this);
    xml->setAttribute(scaleAttribute, juce::String(editorScale(), scaleDecimals));
    copyXmlToBinary(*xml, destination);
}

void PluginProcessor::setStateInformation(const void* data, int size)
{
    if (const auto xml = getXmlFromBinary(data, size))
    {
        if (StateSerializer::apply(*this, *xml))
        {
            setEditorScale(xml->getDoubleAttribute(scaleAttribute, 1.0));
            refreshTables();
        }
    }
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ASL::PluginProcessor();
}
