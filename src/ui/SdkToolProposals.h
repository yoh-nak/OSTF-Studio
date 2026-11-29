#pragma once
#include <juce_core/juce_core.h>
#include <initializer_list>

namespace ostfstudio::tools { struct SplitPlan; }

namespace ostfstudio {
juce::Result readSdkNoteSplits(const juce::String& proposal, const juce::Array<juce::var>& selectedNotes,
                               tools::SplitPlan& output);
}

namespace ostfstudio::sdktool {
bool negotiate(const std::string&, const juce::String& operation, const char* target,
               std::initializer_list<const char*> features);
juce::var readVelocityChanges(const std::string&);
juce::var readScaleAdditions(const std::string&, juce::Range<juce::int64>);
}
