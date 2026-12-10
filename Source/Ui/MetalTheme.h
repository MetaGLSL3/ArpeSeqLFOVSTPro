#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

namespace ASL
{
namespace Palette
{
inline const juce::Colour ink{0xff1c1e22};
inline const juce::Colour steelLight{0xffd9dde2};
inline const juce::Colour steelMid{0xff8d939b};
inline const juce::Colour well{0xff14161a};
inline const juce::Colour amber{0xffffb347};
inline const juce::Colour cyan{0xff38d9ff};
inline const juce::Colour magenta{0xffff4fa3};
inline const juce::Colour green{0xff7cffb2};
inline const juce::Colour bevelLight{0xfff2f4f7};
inline const juce::Colour bevelDark{0xff3a3e45};
inline const std::array<juce::Colour, 3> lanes{amber, cyan, magenta};
}

double contrastRatio(juce::Colour first, juce::Colour second);

struct ThemeAssets
{
    ThemeAssets();

    juce::Image panel;
    juce::Image dark;
    juce::Image header;
    std::unique_ptr<juce::Drawable> knobCap;
    std::unique_ptr<juce::Drawable> screw;
    std::unique_ptr<juce::Drawable> logo;
    std::unique_ptr<juce::Drawable> info;
};

class MetalTheme final : public juce::LookAndFeel_V4
{
public:
    MetalTheme();

    const ThemeAssets& assets() const noexcept;

    void drawPanel(juce::Graphics& graphics, juce::Rectangle<int> area, const juce::Image& texture) const;
    static void drawWell(juce::Graphics& graphics, juce::Rectangle<float> area);

    void drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height, float position,
                          float startAngle, float endAngle, juce::Slider& slider) override;
    void drawComboBox(juce::Graphics& graphics, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                      int buttonWidth, int buttonHeight, juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
    void drawButtonBackground(juce::Graphics& graphics, juce::Button& button, const juce::Colour& background,
                              bool highlighted, bool down) override;
    void drawButtonText(juce::Graphics& graphics, juce::TextButton& button, bool highlighted, bool down) override;
    void drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button, bool highlighted, bool down) override;

private:
    juce::SharedResourcePointer<ThemeAssets> shared;
};
}
