#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <memory>

namespace juce { class Component; }

namespace ostfstudio {
struct SdkScoreInspection;
struct SdkLiteCopy {
    juce::String summary;
    juce::MemoryBlock bytes;
    juce::String lossReport;
};

bool supportsSdkLiteCopy(const SdkScoreInspection&);
juce::Result readSdkLiteScore(juce::InputStream&, const juce::File& python, SdkScoreInspection&);
juce::Result readSdkLiteNoteWindow(const SdkScoreInspection&, const juce::File& python, const juce::String& start,
                                  const juce::String& end, juce::var& result);
void showSdkLiteNotes(juce::Component& owner, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                      std::function<void(std::function<void()>)> schedule);
juce::Result reviewSdkLiteCopy(const SdkScoreInspection&, const juce::File& python, bool omitWrapperId,
                              const juce::StringArray& omitSongFields, SdkLiteCopy&);
juce::Result saveSdkLiteCopy(const juce::File& destination, const juce::File& source, const SdkLiteCopy&);
}
