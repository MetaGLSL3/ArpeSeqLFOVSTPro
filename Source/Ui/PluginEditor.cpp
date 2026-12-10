#include "Ui/PluginEditor.h"

namespace ASL
{
namespace
{
constexpr int refreshHz = 60;
constexpr int headerHeight = 80;
constexpr int panelHeight = 240;
}

PluginEditor::PluginEditor(PluginProcessor& owner)
    : juce::AudioProcessorEditor(owner), processor(owner), tables(std::make_unique<ModulationTables>()),
      header(owner, theme), about(theme)
{
    refreshTables();
    content.addAndMakeVisible(header);

    for (std::size_t lane = 0; lane < laneCount; ++lane)
    {
        panels[lane] = std::make_unique<LanePanel>(processor.parameters(), lane, *tables, theme);
        content.addAndMakeVisible(*panels[lane]);
    }

    content.addChildComponent(about);
    addAndMakeVisible(content);
    setLookAndFeel(&theme);

    header.onAbout = [this]
    {
        about.setVisible(true);
        about.toFront(true);
    };

    content.setBounds(0, 0, referenceWidth, referenceHeight);
    header.setBounds(0, 0, referenceWidth, headerHeight);

    for (std::size_t lane = 0; lane < laneCount; ++lane)
        panels[lane]->setBounds(0, headerHeight + static_cast<int>(lane) * panelHeight, referenceWidth, panelHeight);

    about.setBounds(content.getLocalBounds());

    const auto scale = processor.editorScale();
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(referenceWidth * minimumScale), juce::roundToInt(referenceHeight * minimumScale),
                    juce::roundToInt(referenceWidth * maximumScale), juce::roundToInt(referenceHeight * maximumScale));
    getConstrainer()->setFixedAspectRatio(static_cast<double>(referenceWidth) / referenceHeight);
    setSize(juce::roundToInt(referenceWidth * scale), juce::roundToInt(referenceHeight * scale));
    startTimerHz(refreshHz);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(Palette::well);
}

void PluginEditor::resized()
{
    const auto scale = static_cast<double>(getWidth()) / referenceWidth;
    content.setTransform(juce::AffineTransform::scale(static_cast<float>(scale)));
    processor.setEditorScale(scale);
}

void PluginEditor::refreshTables()
{
    const auto seed = juce::roundToInt(processor.parameters().getRawParameterValue(ParameterId::seed)->load());

    if (seed != tableSeed)
    {
        buildModulationTables(seed, *tables);
        tableSeed = seed;
    }
}

void PluginEditor::timerCallback()
{
    refreshTables();
    const auto snapshot = processor.snapshot();

    for (std::size_t lane = 0; lane < laneCount; ++lane)
        panels[lane]->curveView().setPlayhead(snapshot.lanes[lane].phase);
}
}
