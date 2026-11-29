#pragma once
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SdkScoreInspection;
struct SdkExchangeFile {
    juce::MemoryBlock bytes;
    juce::var report;
    juce::MemoryBlock statusReplyBytes() const {
        const auto text = report["statusReply"].toString();
        return {text.toRawUTF8(), text.getNumBytesAsUTF8()};
    }
};
juce::Result prepareSdkExchange(const SdkScoreInspection* project, const juce::MemoryBlock& inventory,
    const juce::File& python, juce::String action, juce::String member, int offset, int length,
    const juce::Array<juce::File>& messages, SdkExchangeFile&, bool musicalSnapshot = false,
    const juce::File& reviewDatabase = {});
juce::Result saveSdkExchange(const SdkExchangeFile&, const juce::File& destination,
    const juce::File& source, const juce::Array<juce::File>& messages);
}
