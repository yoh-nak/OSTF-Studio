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

struct OstfPitchRangeDirectionOverview final {
    std::uint8_t lowPitch;
    std::uint8_t highPitch;
    std::string constraint;
};

struct OstfSpelledPitchClass final {
    char step;
    std::int8_t alter;
};

struct OstfImprovisationOverview final {
    std::string adherence;
    std::string sourceType;
    std::vector<std::string> scaleIds;
    std::optional<OstfSpelledPitchClass> explicitTonic{};
    std::vector<std::uint8_t> explicitIntervals{};
    std::optional<std::string> explicitLabel{};
};

struct OstfPhrasingOverview final {
    std::string adherence;
    std::optional<std::pair<std::uint64_t, std::uint64_t>> phraseLengthTicks{};
    std::optional<std::pair<double, double>> onsetGroupsPerQuarter{};
    std::optional<std::string> development{};
    std::optional<std::string> contour{};
    std::optional<std::string> energyShape{};
    std::optional<std::string> motifRef{};
};

struct OstfVocalFreedomOverview final {
    std::string voiceId;
    std::string textPolicy;
    std::string melodyPolicy;
    std::string adherence;
    std::optional<std::string> vocalizationKind;
    std::vector<std::vector<std::string>> candidatePhraseSets;
};

struct OstfVendorDirectionOverview final {
    std::string namespaceId;
    std::string name;
    std::optional<std::string> version;
};

struct OstfDirectionOverview final {
    std::string id;
    std::string type;
    std::uint64_t startTick;
    std::optional<std::uint64_t> durationTicks;
    std::optional<std::string> label;
    std::optional<std::string> playingRole{};
    std::optional<OstfPitchRangeDirectionOverview> pitchRange{};
    std::optional<OstfImprovisationOverview> improvisation{};
    std::optional<OstfPhrasingOverview> phrasing{};
    std::optional<OstfVocalFreedomOverview> vocalFreedom{};
    std::optional<OstfVendorDirectionOverview> vendor{};
};

struct OstfTrackOverview final {
    std::string id;
    std::string name;
    std::size_t clipCount;
    std::vector<OstfClipOverview> clips{};
    std::vector<OstfDirectionOverview> directions{};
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

struct OstfSpecialTrackOverview final {
    std::string id;
    std::string name;
    std::string kind;
    std::optional<std::string> documentId{};
    std::optional<std::string> voiceId{};
    std::optional<std::string> trackId{};
    std::vector<std::string> voiceIds{};
    std::vector<std::string> memberTrackIds{};
};

struct OstfHarmonyTarget final {
    std::string type;
    std::string id;
};

struct OstfChordVoicing final {
    std::vector<std::uint8_t> pitches;
    std::optional<std::vector<std::optional<std::uint8_t>>> velocities;
};

struct OstfHarmonySpan final {
    std::string id;
    std::uint64_t startTick;
    std::uint64_t durationTicks;
    std::optional<std::string> label;
    std::vector<OstfHarmonyTarget> targets{};
    std::optional<OstfSpelledPitchClass> tonic{};
    std::optional<OstfSpelledPitchClass> root{};
    std::optional<OstfSpelledPitchClass> bass{};
    std::vector<std::uint8_t> intervals{};
    std::optional<OstfChordVoicing> voicing{};
};

struct OstfSongScaleOverview final {
    std::string id;
    OstfSpelledPitchClass tonic;
    std::vector<std::uint8_t> intervals;
    std::optional<std::string> label;
};

struct OstfVisitSegmentOverview final {
    std::uint64_t sourceStartTick;
    std::uint64_t performanceStartTick;
    std::uint64_t durationTicks;
};

struct OstfVisitPartOverview final {
    std::string trackId;
    std::string realization;
    std::optional<std::string> role;
    std::optional<std::vector<std::string>> replacesDirectionIds;
};

struct OstfVisitOverview final {
    std::string id;
    std::vector<OstfVisitSegmentOverview> segments;
    std::vector<OstfVisitPartOverview> parts;
};

struct OstfPerformancePlanOverview final {
    std::string id;
    std::string defaultRealization;
    std::vector<OstfVisitOverview> visits;
};

struct OstfScoreOverview final {
    std::string version;
    std::string title;
    std::uint32_t ppq;
    std::vector<OstfTrackOverview> tracks;
    OstfTimelineOverview timeline{};
    std::optional<std::string> primaryMelodyTrackId{};
    std::optional<std::string> primaryLyricDocumentId{};
    std::vector<OstfSpecialTrackOverview> specialTracks{};
    std::vector<OstfHarmonySpan> chords{};
    std::vector<OstfHarmonySpan> scales{};
    std::optional<OstfSongScaleOverview> songScale{};
    std::vector<OstfPerformancePlanOverview> performancePlans{};
};

/// Validate the fields needed for a read-only Score overview.
OstfScoreOverview inspectOstfScoreOverview(const ByteSequence& score);

struct OstfEffectiveKeyScale final {
    OstfSpelledPitchClass tonic;
    std::vector<std::uint8_t> intervals;
};

/// Resolve a canonical effective Key scale at a Score tick. An ambiguous, absent or unsupported key returns nullopt.
std::optional<OstfEffectiveKeyScale> ostfEffectiveKeyScale(const OstfScoreOverview& score, std::uint64_t tick);

/// Integrate authored tempos over a half-open Score tick range for host display, in seconds.
/// Throws if no tempo is effective at the start or the map cannot describe the interval.
double ostfElapsedScoreSeconds(const OstfScoreOverview& score, std::uint64_t startTick, std::uint64_t endTick);

struct OstfSampleFrameFraction final {
    std::uint64_t numerator;
    std::uint64_t denominator;
};

/// Return the exact frame fraction for the BPM values already stored as double in the overview.
OstfSampleFrameFraction ostfElapsedSampleFrames(const OstfScoreOverview& score,
    std::uint64_t startTick, std::uint64_t endTick, std::uint32_t sampleRateHz);

/// Measure a half-open source tick selection from the original Core decimal tempos at the given sample rate.
OstfSampleFrameFraction ostfElapsedSourceSampleFrames(const ByteSequence& score,
    std::uint64_t startTick, std::uint64_t endTick, std::uint32_t sampleRateHz);

struct OstfpPreparedSessionRoute final {
    OstfPerformancePlanOverview plan;
    std::size_t anchorIndex;
};

/// Verify candidate companion pins and return the selected session route, if present.
std::optional<OstfpPreparedSessionRoute> inspectCandidatePreparedSessionRoute(
    const OstfpStoredZipInspection& archive, std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Verify candidate Production, Expression, DSP and Prepared Distributed Session Score pins.
void verifyCandidateCompanionScorePins(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Verify the package members and Score header before handing exact Score bytes to a read-only host view.
OstfpReadOnlyScore prepareOstfpReadOnlyScore(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

/// Decode local Manifest declarations using the optional jsoncons backend.
OstfpManifestProjection decodeOstfpManifestJson(const ByteSequence& manifest);

struct OstfpSuppliedExternalAsset final {
    std::string id;
    ByteSequence bytes;
};

struct OstfpExternalAssetFinding final {
    std::string code;
    std::string targetId;
    std::string pointer;
    std::string cause;
};

struct OstfpExternalAssetAssessment final {
    ArtifactIdentity originalIdentity;
    std::vector<OstfpExternalAssetFinding> findings;
    std::vector<std::string> unresolvedOptionalAssetIds;
};

/// Check external asset readiness against a verified local Manifest without opening its URIs.
/// The caller authorizes and supplies immutable bytes. Findings block use of the external assets.
/// Archive, Manifest and argument failures use ByteError. This check does not resolve document bindings.
OstfpExternalAssetAssessment preflightOstfpExternalAssets(const OstfpStoredZipInspection& archive,
    const std::vector<OstfpSuppliedExternalAsset>& supplied, std::uint64_t maxManifestBytes,
    std::uint64_t maxMemberBytes, std::uint64_t maxSuppliedBytes);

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

/// Measured identities for the standalone score and the file selected by its host.
struct SuppliedCoreResource final {
    std::string resourceId;
    std::string kind;
    std::string uri;
    std::optional<std::string> declaredSha256;
    ArtifactIdentity scoreIdentity;
    ArtifactIdentity identity;
};

/// Match host-supplied bytes to one standalone Core resource without opening its URI.
SuppliedCoreResource inspectSuppliedCoreResource(const ByteSequence& score, std::string_view resourceId,
    const ByteSequence& supplied);

} // namespace ostf

#endif
