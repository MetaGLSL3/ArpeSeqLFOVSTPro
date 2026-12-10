#pragma once

#include "Core/CurveGenerator.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace ASL
{
class CurveView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    CurveView(juce::AudioProcessorValueTreeState& state, std::size_t laneIndex, const ModulationTables& curveTables);

    void setPlayhead(double newPhase);
    void setStep(int index, float value);

    void paint(juce::Graphics& graphics) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;

private:
    int length() const;
    CurveShape shape() const;
    bool stepsAreActive() const;
    float stepValue(int index) const;
    juce::RangedAudioParameter& stepParameter(int index) const;
    juce::Rectangle<float> plotArea() const;
    void editAt(juce::Point<float> position);
    void endDrag();

    juce::AudioProcessorValueTreeState& parameters;
    std::size_t lane;
    const ModulationTables& tables;
    juce::String prefix;
    double playhead = 0.0;
    int draggedStep = -1;
    int selectedStep = 0;
};
}
