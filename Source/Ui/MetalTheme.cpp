#include "Ui/MetalTheme.h"

#include <BinaryData.h>

#include <cmath>

namespace ASL
{
namespace
{
constexpr float cornerSize = 4.0f;
constexpr float arcThickness = 3.0f;
constexpr float pointerThickness = 3.0f;
constexpr float screwSize = 12.0f;
constexpr float screwInset = 5.0f;
constexpr float ledSize = 10.0f;
constexpr int chevronSpace = 22;
constexpr float focusThickness = 2.0f;

std::unique_ptr<juce::Drawable> vector(const char* data, int size)
{
    return juce::Drawable::createFromImageData(data, static_cast<std::size_t>(size));
}

double channelLuminance(float channel)
{
    return channel <= 0.04045f ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4);
}

double luminance(juce::Colour colour)
{
    return 0.2126 * channelLuminance(colour.getFloatRed()) + 0.7152 * channelLuminance(colour.getFloatGreen())
           + 0.0722 * channelLuminance(colour.getFloatBlue());
}

void drawPlate(juce::Graphics& graphics, juce::Rectangle<float> area, bool highlighted, bool down)
{
    const auto top = highlighted ? Palette::bevelLight : Palette::steelLight;
    graphics.setGradientFill({down ? Palette::steelMid : top, 0.0f, area.getY(), down ? top : Palette::steelMid, 0.0f,
                              area.getBottom(), false});
    graphics.fillRoundedRectangle(area, cornerSize);
    graphics.setColour(Palette::bevelDark);
    graphics.drawRoundedRectangle(area, cornerSize, 1.0f);
}

void drawFocus(juce::Graphics& graphics, juce::Rectangle<float> area, const juce::Component& component)
{
    if (component.hasKeyboardFocus(true))
    {
        graphics.setColour(Palette::green);
        graphics.drawRoundedRectangle(area, cornerSize, focusThickness);
    }
}
}

double contrastRatio(juce::Colour first, juce::Colour second)
{
    const auto a = luminance(first);
    const auto b = luminance(second);
    return (juce::jmax(a, b) + 0.05) / (juce::jmin(a, b) + 0.05);
}

ThemeAssets::ThemeAssets()
    : panel(juce::ImageCache::getFromMemory(ASLAssets::metal_panel_png, ASLAssets::metal_panel_pngSize)),
      dark(juce::ImageCache::getFromMemory(ASLAssets::metal_dark_png, ASLAssets::metal_dark_pngSize)),
      header(juce::ImageCache::getFromMemory(ASLAssets::metal_header_png, ASLAssets::metal_header_pngSize)),
      knobCap(vector(ASLAssets::knob_cap_svg, ASLAssets::knob_cap_svgSize)),
      screw(vector(ASLAssets::screw_svg, ASLAssets::screw_svgSize)),
      logo(vector(ASLAssets::logo_svg, ASLAssets::logo_svgSize)),
      info(vector(ASLAssets::info_svg, ASLAssets::info_svgSize))
{
}

MetalTheme::MetalTheme()
{
    setColour(juce::Label::textColourId, Palette::ink);
    setColour(juce::Slider::textBoxTextColourId, Palette::amber);
    setColour(juce::Slider::textBoxBackgroundColourId, Palette::well);
    setColour(juce::Slider::textBoxOutlineColourId, Palette::bevelDark);
    setColour(juce::ComboBox::textColourId, Palette::amber);
    setColour(juce::PopupMenu::backgroundColourId, Palette::well);
    setColour(juce::PopupMenu::textColourId, Palette::steelLight);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::amber);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::ink);
    setColour(juce::TooltipWindow::backgroundColourId, Palette::well);
    setColour(juce::TooltipWindow::textColourId, Palette::steelLight);
    setColour(juce::TextEditor::backgroundColourId, Palette::well);
    setColour(juce::TextEditor::textColourId, Palette::steelLight);
    setColour(juce::AlertWindow::backgroundColourId, Palette::steelLight);
    setColour(juce::AlertWindow::textColourId, Palette::ink);
}

const ThemeAssets& MetalTheme::assets() const noexcept
{
    return *shared;
}

void MetalTheme::drawPanel(juce::Graphics& graphics, juce::Rectangle<int> area, const juce::Image& texture) const
{
    graphics.setTiledImageFill(texture, area.getX(), area.getY(), 1.0f);
    graphics.fillRect(area);
    graphics.setColour(Palette::bevelLight);
    graphics.fillRect(area.withHeight(1));
    graphics.fillRect(area.withWidth(1));
    graphics.setColour(Palette::bevelDark);
    graphics.fillRect(area.withTop(area.getBottom() - 1));
    graphics.fillRect(area.withLeft(area.getRight() - 1));

    const auto inner = area.toFloat().reduced(screwInset);

    for (const auto x : {inner.getX(), inner.getRight() - screwSize})
        for (const auto y : {inner.getY(), inner.getBottom() - screwSize})
            shared->screw->drawWithin(graphics, {x, y, screwSize, screwSize}, juce::RectanglePlacement::centred, 1.0f);
}

void MetalTheme::drawWell(juce::Graphics& graphics, juce::Rectangle<float> area)
{
    graphics.setColour(Palette::well);
    graphics.fillRoundedRectangle(area, cornerSize);
    graphics.setColour(Palette::bevelDark);
    graphics.drawRoundedRectangle(area, cornerSize, 1.0f);
    graphics.setColour(Palette::bevelLight.withAlpha(0.6f));
    graphics.fillRect(area.getX() + cornerSize, area.getBottom(), area.getWidth() - 2.0f * cornerSize, 1.0f);
}

void MetalTheme::drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height, float position,
                                  float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
    const auto square = bounds.withSizeKeepingCentre(diameter, diameter);
    const auto centre = square.getCentre();
    const auto radius = diameter / 2.0f - arcThickness;
    const auto angle = startAngle + position * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    graphics.setColour(Palette::well);
    graphics.strokePath(track, juce::PathStrokeType(arcThickness + 1.0f));

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
    graphics.setColour(Palette::amber);
    graphics.strokePath(value, juce::PathStrokeType(arcThickness));

    const auto cap = square.reduced(arcThickness * 2.0f);
    shared->knobCap->drawWithin(graphics, cap, juce::RectanglePlacement::centred, 1.0f);

    const juce::Line<float> pointer(centre.getPointOnCircumference(cap.getWidth() * 0.12f, angle),
                                    centre.getPointOnCircumference(cap.getWidth() * 0.42f, angle));
    graphics.setColour(Palette::ink);
    graphics.drawLine(pointer, pointerThickness);
    drawFocus(graphics, square, slider);
}

void MetalTheme::drawComboBox(juce::Graphics& graphics, int width, int height, bool, int, int, int, int,
                              juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int>(width, height).toFloat().reduced(0.5f);
    drawWell(graphics, bounds);

    juce::Path chevron;
    const auto centre = bounds.getRight() - chevronSpace / 2.0f;
    const auto middle = bounds.getCentreY();
    chevron.startNewSubPath(centre - 5.0f, middle - 2.0f);
    chevron.lineTo(centre, middle + 3.0f);
    chevron.lineTo(centre + 5.0f, middle - 2.0f);
    graphics.setColour(Palette::steelLight);
    graphics.strokePath(chevron, juce::PathStrokeType(2.0f));
    drawFocus(graphics, bounds, box);
}

void MetalTheme::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(2, 1, box.getWidth() - chevronSpace - 2, box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
}

void MetalTheme::drawButtonBackground(juce::Graphics& graphics, juce::Button& button, const juce::Colour&,
                                      bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    drawPlate(graphics, bounds, highlighted, down);
    drawFocus(graphics, bounds, button);
}

void MetalTheme::drawButtonText(juce::Graphics& graphics, juce::TextButton& button, bool, bool down)
{
    graphics.setColour(Palette::ink);
    graphics.setFont(getTextButtonFont(button, button.getHeight()));
    graphics.drawText(button.getButtonText(), button.getLocalBounds().translated(0, down ? 1 : 0),
                      juce::Justification::centred);
}

void MetalTheme::drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button, bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const auto pressed = down || button.getToggleState();
    drawPlate(graphics, bounds, highlighted, pressed);

    auto content = bounds.reduced(8.0f, 0.0f).translated(0.0f, pressed ? 1.0f : 0.0f);
    const auto led = content.removeFromLeft(ledSize).withSizeKeepingCentre(ledSize, ledSize);
    graphics.setColour(button.getToggleState() ? Palette::green : Palette::well);
    graphics.fillEllipse(led);
    graphics.setColour(Palette::bevelDark);
    graphics.drawEllipse(led, 1.0f);

    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    graphics.drawText(button.getButtonText(), content.withTrimmedLeft(6.0f), juce::Justification::centredLeft);
    drawFocus(graphics, bounds, button);
}
}
