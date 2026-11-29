#pragma once

#include "ui/SdkScoreOverview.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
using SdkCopyTool = std::function<juce::Result(SdkCopyProposal&, juce::String& preview)>;
std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner,
    std::shared_ptr<SdkCopyEdits>, SdkCopyTool);
}
