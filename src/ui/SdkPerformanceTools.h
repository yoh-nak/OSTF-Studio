#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <memory>

namespace juce { class Component; }
namespace ostfstudio {
struct SdkScoreInspection;
juce::Result sdkPerformanceCatalog(const SdkScoreInspection&, const juce::File& python, juce::var& catalog);
juce::Result sampleSdkExpression(const SdkScoreInspection&, const juce::File& python, const juce::String& lane,
                                 const juce::String& tick, juce::var& sample);
juce::Result renderSdkDspWave(const SdkScoreInspection&, const juce::File& python, const juce::String& graph,
                              const juce::File& project, const juce::File& wave, const juce::File& destination, bool tail);
void showSdkPerformanceTools(juce::Component&, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                             juce::File source, std::function<void(std::function<void()>)> schedule);
}
