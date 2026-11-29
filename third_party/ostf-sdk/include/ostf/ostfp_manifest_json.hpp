#ifndef OSTF_OSTFP_MANIFEST_JSON_HPP
#define OSTF_OSTFP_MANIFEST_JSON_HPP

#include "ostf/ostfp_manifest_members.hpp"

namespace ostf {

struct OstfpDeclaredVersions final {
    std::string packageVersion;
    std::string scoreVersion;
};

/// Inspect the declared versions for host routing. Document and member validation is a separate step.
OstfpDeclaredVersions identifyOstfpDeclaredVersions(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes);

struct OstfpReadOnlyScore final {
    OstfpVersionFamily family;
    ByteSequence score;
};

/// Read the declared version of bounded standalone or embedded Score bytes.
std::string identifyOstfScoreVersion(const ByteSequence& score);

struct OstfNoteOverview final {
    std::string id;
    std::int64_t relativeStartTick;
    std::uint64_t startTick;
    std::uint64_t durationTicks;
    std::optional<std::uint8_t> pitch;
    std::optional<std::string> soundSlotId;
    std::optional<std::uint8_t> velocity;
    bool enabled;
};

struct OstfClipOverview final {
    std::string id;
    std::optional<std::string> name;
    std::uint64_t startTick;
    std::uint64_t durationTicks;
    bool enabled;
    std::size_t noteCount;
    std::vector<OstfNoteOverview> notes{};
};

struct OstfTrackOverview final {
    std::string id;
    std::string name;
    std::size_t clipCount;
    std::vector<OstfClipOverview> clips{};
};

struct OstfTempoOverview final {
    std::uint64_t atTick;
    double bpm;
};

struct OstfMeterOverview final {
    std::uint64_t atTick;
    std::uint8_t numerator;
    std::uint8_t denominator;
    std::vector<std::uint8_t> beatGroups;
};

struct OstfSectionOverview final {
    std::string id;
    std::string name;
    std::uint64_t startTick;
    std::uint64_t durationTicks;
    std::optional<std::string> role;
};

struct OstfSpelledPitchClass final {
    char step;
    std::int8_t alter;
};

struct OstfKeyOverview final {
    std::string state;
    std::optional<OstfSpelledPitchClass> tonic;
    std::optional<std::string> mode;
    std::optional<std::string> label;
};

struct OstfKeyChangeOverview final {
    std::string id;
    std::uint64_t atTick;
    OstfKeyOverview key;
    std::optional<std::string> label;
};

struct OstfTimelineOverview final {
    std::vector<OstfTempoOverview> tempos;
    std::vector<OstfMeterOverview> meters;
    std::optional<std::uint64_t> durationTicks;
    std::optional<std::uint64_t> barOriginTick;
    std::vector<OstfSectionOverview> sections;
    std::optional<OstfKeyOverview> initialKey;
    std::vector<OstfKeyChangeOverview> keyChanges;
};

struct OstfScoreOverview final {
    std::string version;
    std::string title;
    std::uint32_t ppq;
    std::vector<OstfTrackOverview> tracks;
    OstfTimelineOverview timeline{};
};

/// Validate the fields needed for a read-only Score overview.
OstfScoreOverview inspectOstfScoreOverview(const ByteSequence& score);

/// Integrate authored tempos over a half-open Score tick range for host display, in seconds.
/// Throws if no tempo is effective at the start or the map cannot describe the interval.
double ostfElapsedScoreSeconds(const OstfScoreOverview& score, std::uint64_t startTick, std::uint64_t endTick);

struct OstfSampleFrameFraction final {
    std::uint64_t numerator;
    std::uint64_t denominator;
};

/// Return elapsed sample frames as a reduced exact fraction, subject to uint64 arithmetic limits.
OstfSampleFrameFraction ostfElapsedSampleFrames(const OstfScoreOverview& score,
    std::uint64_t startTick, std::uint64_t endTick, std::uint32_t sampleRateHz);

/// Verify the package members and Score header before handing exact Score bytes to a read-only host view.
OstfpReadOnlyScore prepareOstfpReadOnlyScore(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Decode local Manifest declarations using the optional jsoncons backend.
OstfpManifestProjection decodeOstfpManifestJson(const ByteSequence& manifest);

/// Read an embedded asset by its Manifest ID after verifying all local member claims.
ByteSequence readOstfpEmbeddedAsset(const OstfpStoredZipInspection& archive, std::string_view assetId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Resolve an explicit Manifest binding. The caller supplies the resource identity from its document parser.
ByteSequence readOstfpBoundResource(const OstfpStoredZipInspection& archive, std::string_view documentPath,
    std::string_view resourceKind, std::string_view resourceId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Verify the bound source declaration in Score, Production Session or Portable DSP.
ByteSequence readOstfpDeclaredResource(const OstfpStoredZipInspection& archive, std::string_view documentPath,
    std::string_view resourceKind, std::string_view resourceId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

} // namespace ostf

#endif
