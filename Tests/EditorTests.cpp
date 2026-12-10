#include "SnapshotImage.h"
#include "Ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>

using Catch::Matchers::WithinAbs;

namespace
{
juce::Component* findById(juce::Component& root, const juce::String& id)
{
    if (root.getComponentID() == id)
        return &root;

    for (auto* child : root.getChildren())
        if (auto* found = findById(*child, id))
            return found;

    return nullptr;
}

double valueOf(const juce::RangedAudioParameter& parameter)
{
    return parameter.convertFrom0to1(parameter.getValue());
}

struct Fixture
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    std::unique_ptr<ASL::PluginProcessor> processor = std::make_unique<ASL::PluginProcessor>();
    std::unique_ptr<ASL::PluginEditor> editor = std::make_unique<ASL::PluginEditor>(*processor);
};

void requireAccessible(juce::Component& component)
{
    const auto* tooltip = dynamic_cast<juce::SettableTooltipClient*>(&component);
    INFO(component.getComponentID().toStdString() << " " << component.getTitle().toStdString());
    REQUIRE(tooltip != nullptr);
    REQUIRE(const_cast<juce::SettableTooltipClient*>(tooltip)->getTooltip().isNotEmpty());
    REQUIRE(component.getTitle().isNotEmpty());
    REQUIRE(component.getWantsKeyboardFocus());
}

int checkControls(juce::Component& component)
{
    const auto isControl = dynamic_cast<juce::Slider*>(&component) != nullptr
                           || dynamic_cast<juce::ComboBox*>(&component) != nullptr
                           || (dynamic_cast<juce::Button*>(&component) != nullptr && component.getTitle().isNotEmpty());

    if (isControl)
    {
        requireAccessible(component);
        return 1;
    }

    int found = 0;

    for (auto* child : component.getChildren())
        found += checkControls(*child);

    return found;
}
}

TEST_CASE("Every parameter round-trips between its control and the processor", "[editor]")
{
    Fixture fixture;

    for (auto* raw : fixture.processor->getParameters())
    {
        auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(raw);
        REQUIRE(parameter != nullptr);
        const auto id = parameter->getParameterID();
        INFO(id.toStdString());

        if (id.contains("_step"))
        {
            const auto prefix = id.upToFirstOccurrenceOf("_", true, false);
            const auto index = id.fromFirstOccurrenceOf("_step", false, false).getIntValue() - 1;
            auto* view = dynamic_cast<ASL::CurveView*>(findById(*fixture.editor, prefix + "steps"));
            REQUIRE(view != nullptr);
            view->setStep(index, 0.25f);
            REQUIRE_THAT(valueOf(*parameter), WithinAbs(0.25, 0.001));
            continue;
        }

        auto* control = findById(*fixture.editor, id);
        REQUIRE(control != nullptr);

        if (auto* slider = dynamic_cast<juce::Slider*>(control))
        {
            parameter->setValueNotifyingHost(0.7f);
            REQUIRE_THAT(slider->getValue(), WithinAbs(valueOf(*parameter), 0.001));
            slider->setValue(parameter->convertFrom0to1(0.3f), juce::sendNotificationSync);
            REQUIRE_THAT(valueOf(*parameter), WithinAbs(slider->getValue(), 0.001));
        }
        else if (auto* box = dynamic_cast<juce::ComboBox*>(control))
        {
            const auto last = box->getNumItems() - 1;
            parameter->setValueNotifyingHost(1.0f);
            REQUIRE(box->getSelectedItemIndex() == last);
            box->setSelectedItemIndex(1, juce::sendNotificationSync);
            REQUIRE_THAT(valueOf(*parameter), WithinAbs(1.0, 0.001));
        }
        else
        {
            auto* button = dynamic_cast<juce::ToggleButton*>(control);
            REQUIRE(button != nullptr);

            for (const auto state : {true, false})
            {
                parameter->setValueNotifyingHost(state ? 1.0f : 0.0f);
                REQUIRE(button->getToggleState() == state);
                button->setToggleState(!state, juce::sendNotificationSync);
                REQUIRE(parameter->getValue() == (state ? 0.0f : 1.0f));
            }
        }
    }
}

TEST_CASE("Every control has a tooltip, a title and keyboard access", "[editor]")
{
    Fixture fixture;
    REQUIRE(checkControls(*fixture.editor) >= 40);

    for (const auto* prefix : {"dly_", "flt_", "pan_"})
        requireAccessible(*findById(*fixture.editor, juce::String(prefix) + "steps"));
}

TEST_CASE("Editor scales from 75 to 200 percent and keeps its scale", "[editor]")
{
    Fixture fixture;

    for (const auto percentage : {75, 100, 200})
    {
        const auto width = ASL::PluginEditor::referenceWidth * percentage / 100;
        const auto height = ASL::PluginEditor::referenceHeight * percentage / 100;
        fixture.editor->setSize(width, height);
        REQUIRE_THAT(fixture.processor->editorScale(), WithinAbs(percentage / 100.0, 1.0e-9));
        REQUIRE(writeSnapshot(*fixture.editor, "editor_" + juce::String(percentage)));
    }

    juce::MemoryBlock first;
    fixture.processor->getStateInformation(first);
    const auto other = std::make_unique<ASL::PluginProcessor>();
    other->setStateInformation(first.getData(), static_cast<int>(first.getSize()));
    REQUIRE(other->editorScale() == 2.0);

    juce::MemoryBlock second;
    other->getStateInformation(second);
    REQUIRE(second == first);
}

TEST_CASE("About panel shows the owner, license and third-party notices", "[editor]")
{
    Fixture fixture;
    ASL::AboutPanel* about = nullptr;

    for (auto* child : fixture.editor->getChildren())
        for (auto* grandChild : child->getChildren())
            if (auto* panel = dynamic_cast<ASL::AboutPanel*>(grandChild))
                about = panel;

    REQUIRE(about != nullptr);

    for (const auto* expected : {"Patrick JAILLET", "MetaGLSL", "Free Source-Available License", "JUCE", "Catch2"})
        REQUIRE(about->text().contains(expected));

    about->setVisible(true);
    REQUIRE(writeSnapshot(*fixture.editor, "editor_about"));
}
