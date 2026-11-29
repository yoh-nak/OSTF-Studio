#pragma once
#include <juce_core/juce_core.h>
#include <initializer_list>

namespace ostfstudio::tools { struct SplitPlan; }

namespace ostfstudio {
juce::Array<juce::var> sdkSplitIntervals(const juce::Array<juce::var>& selectedNotes);
juce::Result readSdkNoteSplits(const std::string& proposal, const juce::Array<juce::var>& selectedNotes,
                               tools::SplitPlan& output);
}

namespace ostfstudio::sdktool {
juce::Result encodeRequest(const std::string& description, const char* operation, const char* target,
                           const std::string& input, std::string& request);
juce::var decodeRequest(const std::string& request);
juce::Result stageSplitIds(const std::string& bytes, const juce::Array<juce::var>& selectedNotes,
                           juce::int64 expectedRevision, juce::int64 currentRevision,
                           const juce::Array<juce::var>& occupied, const juce::Array<juce::var>& fresh,
                           juce::StringArray& duplicateIds);
juce::var readSplitSelection(const std::string& bytes);
bool negotiate(const std::string&, const juce::String& operation, const char* target,
               std::initializer_list<const char*> features);
juce::var readVelocityChanges(const std::string&);
juce::var stageScaleAdditions(const std::string&, juce::Range<juce::int64>, const juce::var& existing,
                             juce::int64 expectedRevision, juce::int64 currentRevision);
}
