#include "Ui/HeaderBar.h"

namespace ASL
{
namespace
{
constexpr float nameSize = 22.0f;
constexpr int knobWidth = 76;
constexpr int knobHeight = 74;
constexpr int knobTop = 3;
constexpr int rowTop = 26;
constexpr int rowHeight = 30;
constexpr const char* nameField = "name";
const juce::Rectangle<float> logoArea{22.0f, 12.0f, 56.0f, 56.0f};
const juce::Rectangle<int> nameArea{86, 0, 250, 80};
}

HeaderBar::HeaderBar(PluginProcessor& owner, const MetalTheme& metal)
    : processor(owner), theme(metal),
      tempo(owner.parameters(), ParameterId::tempo, "Tempo", "Internal tempo of the standalone application", 1, "BPM"),
      mix(owner.parameters(), ParameterId::mix, "Mix", "Balance between dry and processed audio", 0, "%"),
      output(owner.parameters(), ParameterId::output, "Output", "Output level", 1, "dB"),
      seed(owner.parameters(), ParameterId::seed, "Seed", "Variation of the Logistic and Lorenz shapes", 0, {}),
      bypass(owner.parameters(), ParameterId::bypass, "Bypass", "Passes the input through unchanged")
{
    describe(presetBox, "Preset", "Loads a preset");
    describe(saveButton, "Save preset", "Saves the current settings as a preset");
    describe(aboutButton, "About", "Version, license and notices");
    presetBox.setTextWhenNothingSelected("Presets");
    presetBox.setTextWhenNoChoicesAvailable("No preset found");
    aboutButton.setImages(theme.assets().info.get());

    presetBox.onChange = [this] { loadSelectedPreset(); };
    saveButton.onClick = [this] { askPresetName(); };
    aboutButton.onClick = [this]
    {
        if (onAbout)
            onAbout();
    };

    for (auto* child : std::initializer_list<juce::Component*>{&presetBox, &saveButton, &mix, &output, &seed, &bypass,
                                                               &aboutButton})
        addAndMakeVisible(child);

    addChildComponent(tempo);
    tempo.setVisible(processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone);
    refreshPresets();
}

void HeaderBar::refreshPresets()
{
    presetBox.clear(juce::dontSendNotification);
    int id = 1;

    for (const auto& file : processor.presets().presets())
        presetBox.addItem(file.getFileNameWithoutExtension(), id++);
}

void HeaderBar::loadSelectedPreset()
{
    const auto files = processor.presets().presets();
    const auto index = presetBox.getSelectedId() - 1;

    if (juce::isPositiveAndBelow(index, files.size()))
        processor.presets().load(files[index]);
}

void HeaderBar::askPresetName()
{
    nameWindow = std::make_unique<juce::AlertWindow>("Save preset", "Preset name",
                                                     juce::MessageBoxIconType::NoIcon, this);
    nameWindow->setLookAndFeel(&getLookAndFeel());
    nameWindow->addTextEditor(nameField, "My preset");
    nameWindow->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    nameWindow->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    nameWindow->enterModalState(true,
                                juce::ModalCallbackFunction::create(
                                    [safe = juce::Component::SafePointer<HeaderBar>(this)](int result)
                                    {
                                        if (safe != nullptr)
                                            safe->savePreset(result);
                                    }));
}

void HeaderBar::savePreset(int result)
{
    if (nameWindow == nullptr)
        return;

    const auto name = nameWindow->getTextEditorContents(nameField);
    nameWindow->setVisible(false);
    nameWindow.reset();

    if (result == 1 && processor.presets().save(name))
        refreshPresets();
}

void HeaderBar::paint(juce::Graphics& graphics)
{
    theme.drawPanel(graphics, getLocalBounds(), theme.assets().header);
    theme.assets().logo->drawWithin(graphics, logoArea.expanded(2.0f), juce::RectanglePlacement::centred, 1.0f);
    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(nameSize, juce::Font::bold));
    graphics.drawText("ArpeSeqLFOVST Pro", nameArea, juce::Justification::centredLeft);
}

void HeaderBar::resized()
{
    presetBox.setBounds(344, rowTop, 260, rowHeight);
    saveButton.setBounds(614, rowTop, 74, rowHeight);
    tempo.setBounds(716, knobTop, knobWidth, knobHeight);
    mix.setBounds(800, knobTop, knobWidth, knobHeight);
    output.setBounds(884, knobTop, knobWidth, knobHeight);
    seed.setBounds(968, knobTop, knobWidth, knobHeight);
    bypass.setBounds(1070, rowTop, 110, rowHeight);
    aboutButton.setBounds(1204, rowTop - 4, 42, rowHeight + 8);
}
}
