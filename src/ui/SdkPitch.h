#pragma once
#include <juce_audio_formats/juce_audio_formats.h>

namespace ostfstudio {
// Operates on a snapshot of an isolated, unwarped source note. Never used in processBlock.
struct SdkPitchCopy {
    juce::MemoryBlock wav;
    double medianHz = 0;
    int windows = 0;
};
juce::Result makeSdkPitchCopy(std::unique_ptr<juce::InputStream>, juce::int64 first, juce::int64 count,
                              int cents, SdkPitchCopy&);
juce::Result saveSdkPitchCopy(const juce::File&, const SdkPitchCopy&);
}
