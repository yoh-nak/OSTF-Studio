#ifndef OSTF_OSTFP_MANIFEST_MEMBERS_HPP
#define OSTF_OSTFP_MANIFEST_MEMBERS_HPP

#include "ostf/ostfp_stored_zip.hpp"

#include <functional>
#include <optional>

namespace ostf {

enum class OstfpVersionFamily { baseline54, candidate60, unsupported };

/// Match an exact version pair supported by the SDK member verifier.
OstfpVersionFamily classifyOstfpVersions(std::string_view packageVersion, std::string_view scoreVersion) noexcept;

struct OstfpMemberDeclaration final {
    std::string path;
    std::string sha256;
    std::optional<std::uint64_t> byteLength;
    std::string assetId{};
    std::string purpose{};
    std::string mediaType{};
    std::string role{};
    std::string family{};
    std::string version{};
};

struct OstfpResourceBinding final {
    std::string documentPath;
    std::string resourceKind;
    std::string resourceId;
    std::string assetId;
};

struct OstfpManifestProjection final {
    std::string packageFormat;
    std::string packageVersion;
    std::string scoreFormat;
    std::string scoreVersion;
    OstfpMemberDeclaration score;
    std::vector<OstfpMemberDeclaration> documents;
    std::vector<OstfpMemberDeclaration> assets;
    std::vector<OstfpMemberDeclaration> history;
    std::vector<OstfpResourceBinding> bindings{};
};

/// Decode the supplied Manifest snapshot using the host's strict JSON parser.
using DecodeOstfpManifest = std::function<OstfpManifestProjection(const ByteSequence&)>;

/// Check completeness and byte identity of the host-decoded local declarations.
ByteSequence verifyOstfpManifestMembers(const OstfpStoredZipInspection& archive,
    const DecodeOstfpManifest& decode, std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes);

} // namespace ostf

#endif
