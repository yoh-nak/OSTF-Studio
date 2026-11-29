#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <memory>

namespace juce { class Component; }
namespace ostfstudio {
struct SdkScoreInspection;
juce::Result sdkPerformanceCatalog(const SdkScoreInspection&, const juce::File& python, juce::var& catalog, bool equalityOnly = false);
juce::Result reviewSdkExpressionVelocity(const SdkScoreInspection&, const juce::File& python, const juce::String& plan, juce::var& review);
juce::Result saveSdkEqualityReport(const SdkScoreInspection&, const juce::File& python, const juce::String& claim,
                                  const juce::File& source, const juce::File& destination, juce::var& receipt);
juce::Result sampleSdkExpression(const SdkScoreInspection&, const juce::File& python, const juce::String& lane,
                                 const juce::String& tick, juce::var& sample);
juce::Result renderSdkDspWave(const SdkScoreInspection&, const juce::File& python, const juce::String& graph,
                              const juce::File& project, const juce::File& wave, const juce::File& destination, bool tail);
void showSdkPerformanceTools(juce::Component&, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                             juce::File source, std::function<void(std::function<void()>)> schedule, bool equalityOnly = false);
}
