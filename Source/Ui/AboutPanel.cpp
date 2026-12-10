#include "Ui/AboutPanel.h"

#include "Ui/Controls.h"

#include <BinaryData.h>

namespace ASL
{
namespace
{
constexpr int boxWidth = 760;
constexpr int boxHeight = 560;
constexpr int margin = 24;
constexpr int titleHeight = 56;
constexpr int buttonHeight = 32;
constexpr int buttonWidth = 120;
constexpr float titleSize = 22.0f;
constexpr float shade = 0.7f;

juce::String embedded(const char* data, int size)
{
    return juce::String::fromUTF8(data, size);
}
}

AboutPanel::AboutPanel(const MetalTheme& metal) : theme(metal)
{
    notices.setMultiLine(true);
    notices.setReadOnly(true);
    notices.setScrollbarsShown(true);
    notices.setText(embedded(ASLAssets::NOTICE, ASLAssets::NOTICESize) + "\n"
                    + embedded(ASLAssets::LICENSE, ASLAssets::LICENSESize));
    describe(notices, "License and notices", "License and third-party notices");
    describe(closeButton, "Close", "Closes this panel");
    closeButton.onClick = [this] { setVisible(false); };
    addAndMakeVisible(notices);
    addAndMakeVisible(closeButton);
    setTitle("About");
    setWantsKeyboardFocus(true);
}

juce::String AboutPanel::text() const
{
    return notices.getText();
}

void AboutPanel::paint(juce::Graphics& graphics)
{
    graphics.fillAll(Palette::well.withAlpha(shade));
    const auto box = getLocalBounds().withSizeKeepingCentre(boxWidth, boxHeight);
    theme.drawPanel(graphics, box, theme.assets().header);
    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(titleSize, juce::Font::bold));
    graphics.drawText(juce::String("ArpeSeqLFOVST Pro ") + JucePlugin_VersionString,
                      box.reduced(margin, 8).removeFromTop(titleHeight / 2 + 4), juce::Justification::centred);
    graphics.setFont(juce::FontOptions(titleSize * 0.65f));
    graphics.drawText("Copyright (c) 2026 Patrick JAILLET - MetaGLSL",
                      box.reduced(margin, 8).withTrimmedTop(titleHeight / 2 + 4).removeFromTop(titleHeight / 2),
                      juce::Justification::centred);
}

void AboutPanel::resized()
{
    auto box = getLocalBounds().withSizeKeepingCentre(boxWidth, boxHeight).reduced(margin);
    box.removeFromTop(titleHeight);
    closeButton.setBounds(box.removeFromBottom(buttonHeight).withSizeKeepingCentre(buttonWidth, buttonHeight));
    box.removeFromBottom(margin / 2);
    notices.setBounds(box);
}

bool AboutPanel::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey)
        return false;

    setVisible(false);
    return true;
}
}
