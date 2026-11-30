#pragma once
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SdkScoreInspection;
struct SdkClipDestination {
    juce::StringArray tracks;
    int selected = 0;
    std::function<std::pair<juce::int64, juce::int64>()> playheadAndEnd;
    std::function<juce::Result(const SdkScoreInspection&, size_t, size_t, int, juce::int64)> place;
};
struct SdkProviderCatalogue {
    juce::MemoryBlock query, reply;
    juce::var report;
};
juce::Result discoverSdkProvider(const juce::File& python, const juce::String& endpoint,
    const juce::Array<juce::File>& savedMessages, SdkProviderCatalogue&);
juce::Result compareSdkProviderOffer(const juce::File& python, const SdkProviderCatalogue&,
    const juce::File& project, const juce::File& submit, const juce::String& member, juce::var& result);
struct SdkGenerationJob {
    juce::File project, submit;
    juce::String member, endpoint;
    juce::File editedProject;
    juce::var parameterResolution;
};
struct SdkExchangeFile {
    juce::MemoryBlock bytes;
    juce::var report;
    juce::MemoryBlock statusReplyBytes() const {
        const auto text = report["statusReply"].toString();
        return {text.toRawUTF8(), text.getNumBytesAsUTF8()};
    }
};
juce::Result checkReviewedGenerationOutput(const SdkExchangeFile&, const SdkGenerationJob&);
juce::Result runSdkGenerationJob(const juce::File& python, const juce::File& directory, const SdkGenerationJob&,
    const juce::String& action, const juce::File& envelope, const juce::File& candidate, juce::var& result,
    SdkExchangeFile* reviewedOutput = nullptr);
juce::Result saveSdkGenerationOutput(const SdkExchangeFile&, const juce::File& destination,
    const SdkGenerationJob&, const juce::File& envelope, const juce::File& candidate);
juce::Result prepareSdkExchange(const SdkScoreInspection* project, const juce::MemoryBlock& inventory,
    const juce::File& python, juce::String action, juce::String member, int offset, int length,
    const juce::Array<juce::File>& messages, SdkExchangeFile&, bool musicalSnapshot = false,
    const juce::File& reviewDatabase = {});
juce::Result saveSdkExchange(const SdkExchangeFile&, const juce::File& destination,
    const juce::File& source, const juce::Array<juce::File>& messages);
}
