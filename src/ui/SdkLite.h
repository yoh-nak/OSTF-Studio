#pragma once
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SdkScoreInspection;
struct SdkLiteCopy {
    juce::String summary;
    juce::MemoryBlock bytes;
    juce::String lossReport;
};

bool supportsSdkLiteCopy(const SdkScoreInspection&);
juce::Result readSdkLiteScore(juce::InputStream&, const juce::File& python, SdkScoreInspection&);
juce::Result reviewSdkLiteCopy(const SdkScoreInspection&, const juce::File& python, bool omitWrapperId,
                              const juce::StringArray& omitSongFields, SdkLiteCopy&);
juce::Result saveSdkLiteCopy(const juce::File& destination, const juce::File& source, const SdkLiteCopy&);
}
