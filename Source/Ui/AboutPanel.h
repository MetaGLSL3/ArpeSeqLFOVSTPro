#pragma once

#include "Ui/MetalTheme.h"

namespace ASL
{
class AboutPanel final : public juce::Component
{
public:
    explicit AboutPanel(const MetalTheme& metal);

    juce::String text() const;

    void paint(juce::Graphics& graphics) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    const MetalTheme& theme;
    juce::TextEditor notices;
    juce::TextButton closeButton{"Close"};
};
}
