#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <filesystem>

inline bool writeSnapshot(juce::Component& component, const juce::String& name)
{
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path() / "build" / "snapshots";
    const juce::File directory(juce::String(root.wstring().c_str()));

    if (directory.createDirectory().failed())
        return false;

    const auto file = directory.getChildFile(name + ".png");
    file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat png;

    return stream.openedOk()
           && png.writeImageToStream(component.createComponentSnapshot(component.getLocalBounds()), stream);
}
