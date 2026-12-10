#include "Ui/PluginEditor.h"

namespace ASL
{
namespace
{
constexpr int referenceWidth = 1280;
constexpr int referenceHeight = 800;
const juce::Colour wellColour{0xff14161a};
}

PluginEditor::PluginEditor(juce::AudioProcessor& owner) : juce::AudioProcessorEditor(owner)
{
    setSize(referenceWidth, referenceHeight);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(wellColour);
}
}
