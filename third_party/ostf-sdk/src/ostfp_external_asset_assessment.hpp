// SPDX-License-Identifier: MIT
#pragma once

#include "ostf/ostfp_manifest_json.hpp"
#include "ostfp_manifest_verification.hpp"

#include <string_view>
#include <unordered_map>
#include <utility>

namespace ostf::detail {

struct OpeningCompanionDocument {
    OstfpMemberDeclaration declaration;
    std::string id;
};

struct OpeningOpaqueCompanion {
    std::string path;
    std::string id;
    std::size_t declarationIndex;
};

struct OpeningRetainedAudioCandidate {
    std::string id;
    std::string deviceId;
    std::string graphId;
    std::string assetId;
    std::vector<std::string> savedRegionIds;
};

struct OpeningCompanionFinding {
    std::string memberPath;
    std::string pointer;
    const char* cause;
    std::string targetId{};
    const char* code = "SDK.INVALID_MANIFEST";
};

struct OpeningVerifiedExternalAsset {
    std::string id;
    std::string pointer;
    ArtifactIdentity identity;
};

// Keep verified package facts for the opening report.
struct OpeningAssetContext {
    std::string scorePath;
    std::string scoreSha256;
    std::optional<std::string> productionSha256;
    std::vector<OstfpResourceBinding> bindings;
    std::unordered_map<std::string, OstfpMemberDeclaration> localAssets;
    std::optional<std::pair<std::size_t, const char*>> invalidBinding;
    bool hasProductionAssetBindings = false;
    bool mayHaveRetainedRender = false;
    std::optional<std::vector<OpeningRetainedAudioCandidate>> retainedAudioCandidates;
    std::optional<OpeningCompanionFinding> retainedMembershipFinding;
    std::vector<OpeningCompanionDocument> companionDocuments;
    std::vector<OpeningCompanionFinding> unboundResources;
    std::vector<OpeningOpaqueCompanion> requiredOpaqueCompanions;
    std::optional<ByteSequence> score;
    std::optional<MemberVerificationFailure> memberFailure;
    std::vector<OstfpExternalAssetFinding> optionalFindings;
    std::vector<OpeningVerifiedExternalAsset> verifiedExternalAssets;
};
OstfpExternalAssetAssessment assessExternalAssets(const OstfpStoredZipInspection& archive,
    const std::vector<OstfpSuppliedExternalAsset>& supplied, std::uint64_t maxManifestBytes,
    std::uint64_t maxMemberBytes, std::uint64_t maxSuppliedBytes,
    OpeningAssetContext* opening);

struct OpeningVersionAssessment {
    std::optional<OstfpDeclaredVersions> versions;
    const char* pointer;
    const char* cause;
};

OpeningVersionAssessment inspectOpeningVersions(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes);

// Called with the verified Score member and its declared Core version.
OstfScoreOverview inspectOpeningScoreOverview(const ByteSequence& score, std::string_view expectedVersion,
    const char*& unsupportedHeaderPointer, OpeningAssetContext* opening = nullptr);

std::optional<OpeningCompanionFinding> inspectOpeningCompanions(
    const OstfpStoredZipInspection& archive, OpeningAssetContext& opening,
    const std::string& scoreVersion, std::uint64_t maxMemberBytes);

} // namespace ostf::detail
