#pragma once

#include <juce_core/juce_core.h>
#include <memory>
#include <vector>

namespace ostfstudio {
struct OstfpPreview;
struct SdkScoreInspection {
    juce::String description;
    std::vector<std::uint8_t> embeddedScore;
};

// The File > Open path can return either an editable project or an SDK inspection.
// Callers that require an editable project keep using the original two-argument readers.
juce::Result readOstfPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
juce::Result readOstfpPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
bool hasSdkPackageOverview(const juce::var& manifest);
SdkScoreInspection inspectSdkPackage(juce::InputStream&);
juce::Result saveInspectedScore(const juce::File& destination, const std::vector<std::uint8_t>& bytes);
juce::String inspectSdkScore(const juce::MemoryBlock&);
}
