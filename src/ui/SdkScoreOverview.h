#pragma once

#include <juce_core/juce_core.h>
#include <memory>

namespace ostfstudio {
struct OstfpPreview;

// The File > Open path can return either an editable project or an SDK inspection.
// Callers that require an editable project keep using the original two-argument readers.
juce::Result readOstfPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, juce::String* overview);
juce::Result readOstfpPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, juce::String* overview);
bool hasSdkPackageOverview(const juce::var& manifest);
juce::String inspectSdkPackage(juce::InputStream&);
juce::String inspectSdkScore(const juce::MemoryBlock&);
}
