#include "Ui/LanePanel.h"

#include "Plugin/Parameters.h"

#include <array>

namespace ASL
{
namespace
{
constexpr std::array<const char*, laneCount> titles{"DELAY", "FILTER", "PAN"};
constexpr float titleSize = 18.0f;
constexpr int knobsPerRow = 4;
constexpr int knobWidth = 78;
constexpr int knobHeight = 108;
constexpr int knobLeft = 228;
constexpr int knobTop = 10;
constexpr int knobRowSpacing = 112;
constexpr int columnLeft = 24;
constexpr int columnWidth = 188;
constexpr int choiceHeight = 42;
constexpr int curveLeft = 552;
constexpr int curveRightMargin = 22;
constexpr int curveTopMargin = 12;
const juce::Rectangle<int> titleArea{columnLeft, 14, columnWidth, 30};

juce::String laneId(std::size_t lane, const char* suffix)
{
    return juce::String(ParameterId::lanePrefix[lane]) + suffix;
}
}

LanePanel::LanePanel(juce::AudioProcessorValueTreeState& state, std::size_t laneIndex, const ModulationTables& tables,
                     const MetalTheme& metal)
    : theme(metal), lane(laneIndex), enable(state, laneId(laneIndex, "on"), "Enable", "Turns this lane on or off"),
      shape(state, laneId(laneIndex, "shape"), "Shape", "Modulation curve"),
      subdivision(state, laneId(laneIndex, "div"), "Subdivision", "Length of one step"),
      curve(state, laneIndex, tables)
{
    addAndMakeVisible(enable);
    addAndMakeVisible(shape);
    addAndMakeVisible(subdivision);

    if (static_cast<Lane>(lane) == Lane::filter)
    {
        filterType = std::make_unique<Choice>(state, ParameterId::filterType, "Filter type", "Filter response");
        addAndMakeVisible(*filterType);
    }

    addKnob(state, laneId(lane, "length"), "Length", "Number of steps in the cycle", 0, {});
    addKnob(state, laneId(lane, "swing"), "Swing", "Delays the off-beat steps", 1, "%");
    addKnob(state, laneId(lane, "phase"), "Phase", "Shifts the reading position in the cycle", 1, "%");
    addKnob(state, laneId(lane, "tension"), "Tension", "Roundness of the Bezier shape", 1, "%");
    addKnob(state, laneId(lane, "smooth"), "Smooth", "Smoothing time of the modulation", 1, "ms");

    switch (static_cast<Lane>(lane))
    {
        case Lane::delay:
            addKnob(state, ParameterId::delayBase, "Base", "Fixed part of the delay", 2, "ms");
            addKnob(state, ParameterId::delayDepth, "Depth", "Delay added by the curve", 2, "ms");
            break;
        case Lane::filter:
            addKnob(state, ParameterId::filterCutoff, "Cutoff", "Centre frequency of the filter", 0, "Hz");
            addKnob(state, ParameterId::filterResonance, "Resonance", "Filter resonance", 2, {});
            addKnob(state, ParameterId::filterDepth, "Depth", "Octaves swept by the curve", 2, "oct");
            break;
        case Lane::pan:
            addKnob(state, ParameterId::panCentre, "Centre", "Resting pan position", 2, {});
            addKnob(state, ParameterId::panDepth, "Depth", "Width of the pan movement", 2, {});
            break;
    }

    addAndMakeVisible(curve);
}

void LanePanel::addKnob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& caption,
                        const juce::String& tooltip, int decimals, const juce::String& unit)
{
    knobs.push_back(std::make_unique<Knob>(state, id, caption, tooltip, decimals, unit));
    addAndMakeVisible(*knobs.back());
}

CurveView& LanePanel::curveView() noexcept
{
    return curve;
}

void LanePanel::paint(juce::Graphics& graphics)
{
    theme.drawPanel(graphics, getLocalBounds(), theme.assets().panel);
    MetalTheme::drawWell(graphics, titleArea.toFloat());
    graphics.setColour(Palette::lanes[lane]);
    graphics.setFont(juce::FontOptions(titleSize, juce::Font::bold));
    graphics.drawText(titles[lane], titleArea, juce::Justification::centred);
}

void LanePanel::resized()
{
    enable.setBounds(columnLeft, 52, columnWidth, 28);
    shape.setBounds(columnLeft, 86, columnWidth, choiceHeight);
    subdivision.setBounds(columnLeft, 134, columnWidth, choiceHeight);

    if (filterType != nullptr)
        filterType->setBounds(columnLeft, 182, columnWidth, choiceHeight);

    for (std::size_t index = 0; index < knobs.size(); ++index)
    {
        const auto column = static_cast<int>(index) % knobsPerRow;
        const auto row = static_cast<int>(index) / knobsPerRow;
        knobs[index]->setBounds(knobLeft + column * knobWidth, knobTop + row * knobRowSpacing, knobWidth, knobHeight);
    }

    curve.setBounds(curveLeft, curveTopMargin, getWidth() - curveLeft - curveRightMargin,
                    getHeight() - 2 * curveTopMargin);
}
}
