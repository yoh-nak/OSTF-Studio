#pragma once

#include "ui/SdkScoreOverview.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner,
    std::shared_ptr<std::vector<SdkVelocityEdit>> velocityEdits);
}
