#include "Ui/CurveView.h"

#include "Plugin/Parameters.h"
#include "Ui/MetalTheme.h"

#include <cmath>

namespace ASL
{
namespace
{
constexpr float plotMargin = 6.0f;
constexpr float barGap = 2.0f;
constexpr float curveThickness = 2.0f;
constexpr float keyboardStep = 0.05f;
constexpr float activeBarAlpha = 0.35f;
constexpr float idleBarAlpha = 0.10f;
constexpr float disabledAlpha = 0.35f;
constexpr float percent = 100.0f;
}

CurveView::CurveView(juce::AudioProcessorValueTreeState& state, std::size_t laneIndex,
                     const ModulationTables& curveTables)
    : parameters(state), lane(laneIndex), tables(curveTables), prefix(ParameterId::lanePrefix[laneIndex])
{
    setComponentID(prefix + "steps");
    setTitle("Curve and steps");
    setTooltip("One cycle of the lane. In Steps and Bezier shapes, drag the bars or use the arrow keys.");
    setWantsKeyboardFocus(true);
    setOpaque(true);
}

int CurveView::length() const
{
    return juce::jlimit(minimumLaneLength, maximumLaneLength,
                        juce::roundToInt(parameters.getRawParameterValue(prefix + "length")->load()));
}

CurveShape CurveView::shape() const
{
    return static_cast<CurveShape>(juce::roundToInt(parameters.getRawParameterValue(prefix + "shape")->load()));
}

bool CurveView::stepsAreActive() const
{
    return shape() == CurveShape::steps || shape() == CurveShape::bezier;
}

float CurveView::stepValue(int index) const
{
    return parameters.getRawParameterValue(prefix + "step" + juce::String(index + 1))->load();
}

juce::RangedAudioParameter& CurveView::stepParameter(int index) const
{
    return *parameters.getParameter(prefix + "step" + juce::String(index + 1));
}

juce::Rectangle<float> CurveView::plotArea() const
{
    return getLocalBounds().toFloat().reduced(plotMargin);
}

void CurveView::setPlayhead(double newPhase)
{
    playhead = newPhase;
    repaint();
}

void CurveView::setStep(int index, float value)
{
    auto& parameter = stepParameter(index);
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.convertTo0to1(juce::jlimit(0.0f, 1.0f, value)));
    parameter.endChangeGesture();
    repaint();
}

void CurveView::paint(juce::Graphics& graphics)
{
    graphics.fillAll(Palette::well);
    const auto area = plotArea();
    const auto count = length();
    const auto barWidth = area.getWidth() / static_cast<float>(count);
    const auto enabled = parameters.getRawParameterValue(prefix + "on")->load() >= 0.5f;
    const auto colour = Palette::lanes[lane].withMultipliedAlpha(enabled ? 1.0f : disabledAlpha);

    StepValues steps{};

    for (int index = 0; index < maximumLaneLength; ++index)
        steps[static_cast<std::size_t>(index)] = stepValue(index);

    for (int index = 0; index < count; ++index)
    {
        const auto height = juce::jmax(1.0f, area.getHeight() * static_cast<float>(steps[static_cast<std::size_t>(index)]));
        const juce::Rectangle<float> bar(area.getX() + barWidth * static_cast<float>(index), area.getBottom() - height,
                                         barWidth - barGap, height);
        graphics.setColour(colour.withMultipliedAlpha(stepsAreActive() ? activeBarAlpha : idleBarAlpha));
        graphics.fillRect(bar);

        if (hasKeyboardFocus(false) && index == selectedStep)
        {
            graphics.setColour(Palette::green);
            graphics.drawRect(bar.withTop(area.getY()), 1.0f);
        }
    }

    const CurveSettings settings{shape(), count,
                                 parameters.getRawParameterValue(prefix + "tension")->load() / percent};
    const auto points = juce::jmax(2, juce::roundToInt(area.getWidth()));
    juce::Path curve;

    for (int point = 0; point < points; ++point)
    {
        const auto phase = static_cast<double>(point) / points;
        const auto position = phase * count;
        const auto index = static_cast<int>(position);
        const auto value = evaluateCurve(settings, {index, position - index, phase}, steps, tables);
        const juce::Point<float> next(area.getX() + area.getWidth() * static_cast<float>(phase),
                                      area.getBottom() - area.getHeight() * static_cast<float>(value));

        if (point == 0)
            curve.startNewSubPath(next);
        else
            curve.lineTo(next);
    }

    graphics.setColour(colour);
    graphics.strokePath(curve, juce::PathStrokeType(curveThickness));
    graphics.setColour(Palette::steelLight);
    graphics.fillRect(area.getX() + area.getWidth() * static_cast<float>(playhead), area.getY(), 1.0f,
                      area.getHeight());
    graphics.setColour(hasKeyboardFocus(false) ? Palette::green : Palette::bevelDark);
    graphics.drawRect(getLocalBounds(), 1);
}

void CurveView::editAt(juce::Point<float> position)
{
    if (!stepsAreActive())
        return;

    const auto area = plotArea();
    const auto count = length();
    const auto index = juce::jlimit(
        0, count - 1, static_cast<int>(std::floor((position.x - area.getX()) / area.getWidth() * count)));
    const auto value = juce::jlimit(0.0f, 1.0f, (area.getBottom() - position.y) / area.getHeight());

    if (index != draggedStep)
    {
        endDrag();
        draggedStep = index;
        stepParameter(index).beginChangeGesture();
    }

    selectedStep = index;
    auto& parameter = stepParameter(index);
    parameter.setValueNotifyingHost(parameter.convertTo0to1(value));
    repaint();
}

void CurveView::endDrag()
{
    if (draggedStep >= 0)
        stepParameter(draggedStep).endChangeGesture();

    draggedStep = -1;
}

void CurveView::mouseDown(const juce::MouseEvent& event)
{
    editAt(event.position);
}

void CurveView::mouseDrag(const juce::MouseEvent& event)
{
    editAt(event.position);
}

void CurveView::mouseUp(const juce::MouseEvent&)
{
    endDrag();
}

bool CurveView::keyPressed(const juce::KeyPress& key)
{
    const auto count = length();
    selectedStep = juce::jlimit(0, count - 1, selectedStep);

    if (key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey)
    {
        selectedStep = (selectedStep + (key == juce::KeyPress::rightKey ? 1 : count - 1)) % count;
        repaint();
        return true;
    }

    if (stepsAreActive() && (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey))
    {
        const auto change = key == juce::KeyPress::upKey ? keyboardStep : -keyboardStep;
        setStep(selectedStep, stepValue(selectedStep) + change);
        return true;
    }

    return false;
}

void CurveView::focusGained(FocusChangeType)
{
    repaint();
}

void CurveView::focusLost(FocusChangeType)
{
    repaint();
}
}
