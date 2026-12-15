#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <memory>
#include "ui/SdkExchange.h"

namespace juce { class Component; }
namespace ostfstudio {
struct SdkScoreInspection;
juce::Result sdkPcmEvidence(const SdkScoreInspection&, const juce::File& python, const juce::var& parameters,
                            const juce::Array<juce::File>& inputs, juce::var& result);
juce::Result saveSdkPcmAudit(const juce::var& audit, const juce::File& destination, const juce::Array<juce::File>& inputs);
void showSdkPcmEvidence(juce::Component&, std::shared_ptr<const SdkScoreInspection>, juce::File python, juce::File source,
                        std::function<void(std::function<void()>)> schedule);
juce::Result sdkPerformanceCatalog(const SdkScoreInspection&, const juce::File& python, juce::var& catalog, bool equalityOnly = false);
juce::Result compareSdkFallbackWave(const SdkScoreInspection&, const juce::File& python, const juce::String& id,
                                    const juce::File& other, juce::var& report);
juce::Result saveSdkFallbackWave(const SdkScoreInspection&, const juce::File& python, const juce::String& id,
                                 const juce::File& source, const juce::File& destination);
juce::Result checkSdkExternalAsset(const SdkScoreInspection&, const juce::File& python, const juce::String& id,
                                   const juce::File& supplied, juce::var& report);
juce::Result reviewSdkExpressionVelocity(const SdkScoreInspection&, const juce::File& python, const juce::String& plan,
    juce::var& review, std::shared_ptr<const SdkScoreInspection>* clipSource = nullptr);
juce::Result saveSdkEqualityReport(const SdkScoreInspection&, const juce::File& python, const juce::String& claim,
                                  const juce::File& source, const juce::File& destination, juce::var& receipt);
juce::Result sampleSdkExpression(const SdkScoreInspection&, const juce::File& python, const juce::String& lane,
                                 const juce::String& tick, juce::var& sample);
struct SdkDspSidechain { juce::String portId; juce::File wave; };
juce::Result renderSdkDspWave(const SdkScoreInspection&, const juce::File& python, const juce::String& graph,
                              const juce::File& project, const juce::File& wave, const juce::File& destination, bool tail,
                              const SdkDspSidechain& sidechain = {});
void showSdkPerformanceTools(juce::Component&, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                             juce::File source, std::function<void(std::function<void()>)> schedule, bool equalityOnly = false,
                             SdkClipDestination destination = {}, std::function<void()> ready = {});
}
