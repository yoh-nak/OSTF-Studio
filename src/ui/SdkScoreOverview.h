#pragma once

#include <juce_core/juce_core.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ostf { struct OstfScoreOverview; struct OstfpStoredZipInspection; }
namespace ostfstudio {
struct OstfpPreview;
struct SdkWaveAsset {
    juce::String label;
    std::function<std::vector<std::uint8_t>()> readVerifiedBytes;
};
struct SdkScoreInspection {
    juce::String description;
    std::vector<std::uint8_t> scoreBytes;
    std::vector<SdkWaveAsset> waveAssets{};
    std::shared_ptr<const ostf::OstfScoreOverview> score;
    std::shared_ptr<const ostf::OstfpStoredZipInspection> package;
    bool scoreUsesPackageAssets = false;
    juce::var harmonyContext, takeGroups, voices;
    juce::StringArray resourceIds;
    struct Detail { juce::String title, text; };
    std::vector<Detail> details;
    struct Companion { juce::String role, path; };
    std::vector<Companion> companions;
    struct Original { juce::String id, mediaType, sha256, extension; };
    std::vector<Original> originals;
};
juce::Result saveSdkOriginalCopy(const juce::File& destination, const juce::File& source,
    const SdkScoreInspection&, const juce::File& python, const juce::String& sourceId);
juce::Result saveSdkCompanionCopy(const juce::File& destination, const juce::File& source,
    const SdkScoreInspection&, const juce::File& python, const juce::String& path);
juce::String sdkEffectiveScale(const ostf::OstfScoreOverview&, std::uint64_t tick);
struct SdkRangeQuery {
    juce::String kind, track, clip, voice, plan, region;
    juce::int64 start = 0, end = 0, frame = 0;
    int rate = 48000;
    bool isFramePoint() const { return kind == "planFrame" || kind == "sourceFrame"; }
};
juce::Result inspectSdkRange(const SdkScoreInspection&, const juce::File& python, const SdkRangeQuery&, juce::String& report);
juce::Result checkSdkResource(const SdkScoreInspection&, const juce::String& id, const juce::File& selected,
                              juce::String& report);
juce::Result inspectSdkMidiTakes(const SdkScoreInspection&, const juce::File& python, juce::String& report);
juce::Result inspectSdkAudioModel(const SdkScoreInspection&, const juce::File& python, juce::String& report,
                                 juce::Array<juce::var>* groups = nullptr, juce::Array<juce::var>* regions = nullptr);
juce::Result inspectSdkAudioComp(const SdkScoreInspection&, const juce::File& python,
                                const juce::String& group, const juce::var& comp, juce::var& review);
juce::Result inspectSdkAudioVisit(const SdkScoreInspection&, const juce::File& python,
                                 const juce::String& plan, const juce::String& visit, juce::var& result,
                                 const juce::String& tick = {});

struct SdkVelocityEdit {
    std::string trackId, clipId, noteId;
    std::optional<int> before;
    int after;
    juce::String group, take, comp;
    juce::String rangeKind, rangeId;
};
struct SdkCopyProposal {
    enum Kind { split, scales } kind;
    juce::String track, clip, note, wire;
    juce::int64 start = 0, end = 0;
    juce::StringArray newNoteIds;
};
struct SdkCopyEdits {
    std::vector<SdkVelocityEdit> velocities;
    std::vector<SdkCopyProposal> proposals;
    juce::Array<juce::var> audioComps;
    bool hasScoreEdits() const { return !velocities.empty() || !proposals.empty(); }
    bool empty() const { return !hasScoreEdits() && audioComps.isEmpty(); }
};
enum class SdkScoreCopyFormat { original = 1, editable52, baseline54 };
juce::Result saveSdkEditedCopy(const juce::File& destination, const juce::File& original,
    const SdkScoreInspection&, const juce::String& title, const std::vector<SdkVelocityEdit>&,
    bool savePackage, const juce::File& python, const std::vector<SdkCopyProposal>& proposals = {},
    const juce::Array<juce::var>& audioComps = {}, SdkScoreCopyFormat format = SdkScoreCopyFormat::original);

// The File > Open path can return either an editable project or an SDK inspection.
// Callers that require an editable project keep using the original two-argument readers.
juce::Result readOstfPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
juce::Result readOstfpPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
bool hasSdkPackageOverview(const juce::var& manifest);
SdkScoreInspection inspectSdkPackage(juce::InputStream&);
juce::Result saveInspectedScore(const juce::File& destination, const std::vector<std::uint8_t>& bytes);
juce::Result checkSdkCopyDestination(const juce::File& destination, const juce::File& source);
bool canCopySdkClip(const ostf::OstfScoreOverview&, size_t track, size_t clip);
juce::Result saveSdkClipCopy(const juce::File& destination, const juce::File& source,
                            const SdkScoreInspection&, size_t track, size_t clip);
juce::Result saveRetitledScore(const juce::File& destination, const juce::File& sourceFile,
                              const SdkScoreInspection&, const juce::String& title);
juce::Result saveInspectedWave(const juce::File& destination, const SdkWaveAsset& asset);
SdkScoreInspection inspectSdkScore(const juce::MemoryBlock&);
juce::String sdkScoreTitle(const SdkScoreInspection&);
bool isSdkCandidateScore(const SdkScoreInspection&);
juce::String sdkFramePosition(const ostf::OstfScoreOverview&, std::uint64_t tick, std::uint32_t sampleRate);
}
