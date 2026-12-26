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
    juce::MemoryBlock originalLite;
    std::vector<SdkWaveAsset> waveAssets{};
    juce::StringArray productionPcmIds;
    std::shared_ptr<const ostf::OstfScoreOverview> score;
    std::shared_ptr<const ostf::OstfpStoredZipInspection> package;
    std::shared_ptr<const ostf::OstfpStoredZipInspection> rejectedPackage;
    bool scoreUsesPackageAssets = false;
    bool scoreHasNoResources = false;
    bool hasExternalAssets = false;
    struct AudioNoteTarget { juce::String track, clip; juce::int64 start; };
    std::vector<AudioNoteTarget> audioNoteTargets;
    struct ExternalAsset { juce::String id, purpose, sha256; };
    std::vector<ExternalAsset> externalAssets;
    struct PreparedVisit { juce::String planId, visitId; };
    std::optional<PreparedVisit> preparedVisit;
    juce::var harmonyContext, takeGroups, voices;
    juce::StringArray resourceIds;

    juce::String subtitle;
    juce::StringArray liteSongFields;
    struct Detail { juce::String title, text; };
    std::vector<Detail> details;
    struct Companion { juce::String role, path; };
    std::vector<Companion> companions;
    struct Original { juce::String id, mediaType, sha256, extension; };
    std::vector<Original> originals;
    struct InterchangeOriginal { juce::String id, mediaType; };
    std::vector<InterchangeOriginal> interchangeOriginals;
};
juce::Result saveSdkInterchangeOriginal(const juce::File& destination, const juce::File& source,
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
juce::Result readSdkSessionParts(const SdkScoreInspection&, const juce::File& python, juce::var& report);
juce::Result inspectSdkAudioModel(const SdkScoreInspection&, const juce::File& python, juce::String& report,
                                 juce::Array<juce::var>* groups = nullptr, juce::Array<juce::var>* regions = nullptr);
using SdkReadinessFiles = std::vector<std::pair<juce::String, juce::File>>;
juce::Result inspectSdkPackageReadiness(const SdkScoreInspection&, const juce::File& python, juce::var& report,
                                       const SdkReadinessFiles& supplied = {});
juce::Result saveSdkReviewedFallbackWave(const SdkScoreInspection&, const juce::File& python, const juce::String& id,
    const juce::File& source, const juce::File& destination, const SdkReadinessFiles& supplied);
juce::String formatSdkPackageReadiness(const juce::var& report);
juce::Result inspectRejectedSdkPackage(const SdkScoreInspection&, const juce::File& python, juce::var& report);
juce::Result assessSdkNativeRestore(const SdkScoreInspection&, const juce::File& python,
    const SdkReadinessFiles& supplied, const juce::var& assessment, juce::var& report);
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
enum class SdkScoreCopyFormat { original = 1, editable52, baseline54, core60 };
bool supportsSdkCore60Copy(const SdkScoreInspection&);

struct SdkStagedScoreCopy {
    juce::MemoryBlock bytes;
    juce::String summary;
    bool packaged = false;
    juce::String details;
};
bool supportsSdkMusicXmlCopy(const SdkScoreInspection&, bool repeat);
bool supportsSdkPhraseCopy(const SdkScoreInspection&);
juce::Result prepareSdkPhraseCopy(const SdkScoreInspection&, const juce::File& python, const juce::File& request, SdkStagedScoreCopy&);
struct SdkAudioNotePlacement { juce::String track, clip, origin, grid; };
juce::Result prepareSdkAudioNoteCopy(const SdkScoreInspection&, const juce::File& python, const juce::File& analysis,
                                    const SdkAudioNotePlacement&, SdkStagedScoreCopy&);
juce::Result prepareSdkMusicXmlCopy(const SdkScoreInspection&, const juce::File& python, const juce::File& musicXml,
                                  const juce::File& mapping, SdkStagedScoreCopy&);
juce::Result saveSdkStagedScoreCopy(const juce::File& destination, const juce::Array<juce::File>& originals, const SdkStagedScoreCopy&);
bool canCreateSdkProject(const SdkScoreInspection&);
juce::Result saveSdkEditedCopy(const juce::File& destination, const juce::File& original,
    const SdkScoreInspection&, const juce::String& title, const std::vector<SdkVelocityEdit>&,
    bool savePackage, const juce::File& python, const std::vector<SdkCopyProposal>& proposals = {},
    const juce::Array<juce::var>& audioComps = {}, SdkScoreCopyFormat format = SdkScoreCopyFormat::original,
    const std::optional<juce::String>& subtitleEdit = std::nullopt);

// The File > Open path can return either an editable project or an SDK inspection.
// Callers that require an editable project keep using the original two-argument readers.
juce::Result readOstfPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
juce::Result readOstfpPreview(juce::InputStream&, std::unique_ptr<OstfpPreview>&, SdkScoreInspection* inspection);
bool hasSdkPackageOverview(const juce::var& manifest);
SdkScoreInspection inspectSdkPackage(juce::InputStream&,
    std::shared_ptr<const ostf::OstfpStoredZipInspection>* rejected = nullptr);
juce::Result saveInspectedScore(const juce::File& destination, const std::vector<std::uint8_t>& bytes);
juce::Result checkSdkCopyDestination(const juce::File& destination, const juce::File& source);
bool canCopySdkClip(const ostf::OstfScoreOverview&, size_t track, size_t clip);
juce::Result placeSdkClip(const SdkScoreInspection&, size_t track, size_t clip, OstfpPreview&,
                          size_t destination, juce::int64 tick, juce::MemoryBlock& before);
juce::Result saveSdkClipCopy(const juce::File& destination, const juce::File& source,
                            const SdkScoreInspection&, size_t track, size_t clip);
juce::Result saveRetitledScore(const juce::File& destination, const juce::File& sourceFile,
                              const SdkScoreInspection&, const juce::String& title);
juce::Result saveInspectedWave(const juce::File& destination, const SdkWaveAsset& asset);
SdkScoreInspection inspectSdkScore(const juce::MemoryBlock&);
juce::String sdkScoreTitle(const SdkScoreInspection&);
bool isSdkCandidateScore(const SdkScoreInspection&);
struct SdkDurationTarget {
    enum Clock { sourceTicks, visitTicks, sourceFrames } clock;
    juce::String planId, itemId;
    std::uint64_t start = 0, end = 1;
};
std::vector<SdkDurationTarget> sdkDurationTargets(const SdkScoreInspection&);
juce::Result compareSdkOfferDuration(const SdkScoreInspection&, const juce::File& python,
    const juce::File& offer, const SdkDurationTarget&, const juce::String& start, const juce::String& end,
    bool& withinLimit);
juce::Result readSdkNoteWindow(const SdkScoreInspection&, const juce::File& python, const juce::String& start,
                              const juce::String& end, const juce::String& track, const juce::String& clip, juce::var& result,
                              const juce::String& performancePlan = {});
juce::String sdkFramePosition(const ostf::OstfScoreOverview&, std::uint64_t tick, std::uint32_t sampleRate);
juce::String sdkExactFrameRange(const SdkScoreInspection&, std::uint64_t start, std::uint64_t end, std::uint32_t sampleRate);
}
