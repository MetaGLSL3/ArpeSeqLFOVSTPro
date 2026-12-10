#include "SnapshotImage.h"
#include "Ui/MetalTheme.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
juce::Colour averageColour(const juce::Image& image)
{
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;

    for (int x = 0; x < image.getWidth(); ++x)
        for (int y = 0; y < image.getHeight(); ++y)
        {
            const auto pixel = image.getPixelAt(x, y);
            red += pixel.getFloatRed();
            green += pixel.getFloatGreen();
            blue += pixel.getFloatBlue();
        }

    const auto count = static_cast<double>(image.getWidth()) * image.getHeight();
    return juce::Colour::fromFloatRGBA(static_cast<float>(red / count), static_cast<float>(green / count),
                                       static_cast<float>(blue / count), 1.0f);
}

class ControlSheet final : public juce::Component
{
public:
    explicit ControlSheet(const ASL::MetalTheme& metal) : theme(metal)
    {
        setSize(520, 140);
    }

    void paint(juce::Graphics& graphics) override
    {
        theme.drawPanel(graphics, getLocalBounds(), theme.assets().panel);
    }

private:
    const ASL::MetalTheme& theme;
};
}

TEST_CASE("Text colours reach a 4.5 contrast ratio", "[theme]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const ASL::MetalTheme theme;

    REQUIRE(ASL::contrastRatio(juce::Colours::black, juce::Colours::white) > 20.9);

    for (const auto& background : {averageColour(theme.assets().panel), averageColour(theme.assets().header),
                                   ASL::Palette::steelLight, ASL::Palette::steelMid})
        REQUIRE(ASL::contrastRatio(ASL::Palette::ink, background) >= 4.5);

    for (const auto& text : {ASL::Palette::amber, ASL::Palette::cyan, ASL::Palette::magenta, ASL::Palette::green,
                             ASL::Palette::steelLight})
        REQUIRE(ASL::contrastRatio(text, ASL::Palette::well) >= 4.5);
}

TEST_CASE("Styled controls render to snapshots", "[theme]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    ASL::MetalTheme theme;
    ControlSheet sheet(theme);

    juce::Slider knob(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
    juce::ComboBox box;
    juce::ToggleButton toggle("Enable");
    juce::TextButton button("Save");

    knob.setRange(0.0, 100.0, 0.1);
    knob.setValue(65.0);
    box.addItem("Lorenz", 1);
    box.setSelectedId(1);
    toggle.setToggleState(true, juce::dontSendNotification);

    sheet.addAndMakeVisible(knob);
    sheet.addAndMakeVisible(box);
    sheet.addAndMakeVisible(toggle);
    sheet.addAndMakeVisible(button);
    sheet.setLookAndFeel(&theme);

    knob.setBounds(20, 20, 90, 100);
    box.setBounds(130, 56, 140, 28);
    toggle.setBounds(290, 56, 100, 28);
    button.setBounds(410, 56, 90, 28);

    REQUIRE(writeSnapshot(sheet, "controls"));
    sheet.setLookAndFeel(nullptr);
}
