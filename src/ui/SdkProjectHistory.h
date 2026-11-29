#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <optional>

namespace juce { class Component; class AlertWindow; }

namespace ostfstudio {
struct SdkScoreInspection;
juce::Result inspectSdkProjectHistory(const SdkScoreInspection&, const juce::File& python, juce::var& report);
// A selected index restores from the immutable inspected archive. No index creates a checkpoint copy.
juce::Result saveSdkHistoryCopy(const juce::File& destination, const juce::File& source,
    const SdkScoreInspection&, const juce::File& python, std::optional<int> index, bool reissueEvidence);
using SdkHistorySave = std::function<void(std::optional<int>, bool, juce::AlertWindow&)>;
void showSdkProjectHistory(juce::Component& owner, const juce::Result&, const juce::var& report, SdkHistorySave);
}
