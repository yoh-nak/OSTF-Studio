#pragma once
#include "ui/SdkExchange.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
void showSdkExchange(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
    juce::MemoryBlock inventory, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened = {});
}
