#pragma once

#include "ui/SdkScoreOverview.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
using SdkCopyTool = std::function<juce::Result(SdkCopyProposal&, juce::String& preview)>;
using SdkCompReviewCallback = std::function<void(juce::Result, juce::var)>;
enum class SdkAudioQuery { savedComp, visit };
using SdkAudioInspector = std::function<void(SdkAudioQuery, juce::String, juce::var, SdkCompReviewCallback)>;
void showSdkAudioReport(juce::AlertWindow& owner, const juce::String& report,
                       const SdkScoreInspection&, juce::Array<juce::var> groups, std::shared_ptr<SdkCopyEdits>, SdkAudioInspector);
std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner,
    std::shared_ptr<SdkCopyEdits>, SdkCopyTool);
}
