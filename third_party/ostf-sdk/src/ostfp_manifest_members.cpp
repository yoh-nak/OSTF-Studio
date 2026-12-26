#include "ostfp_manifest_verification.hpp"
#include <algorithm>

#include <unordered_map>

namespace ostf {

const detail::OstfpVersionBinding* detail::findOstfpVersionBinding(std::string_view packageVersion) noexcept {
    static constexpr OstfpVersionBinding bindings[] = {
        {"1.4.0", "5.4.0", OstfpVersionFamily::baseline54},
        {"2.0.0", "6.0.0", OstfpVersionFamily::candidate60}
    };
    for (const auto& binding : bindings) {
        if (binding.packageVersion == packageVersion) return &binding;
    }
    return nullptr;
}

OstfpVersionFamily classifyOstfpVersions(std::string_view packageVersion, std::string_view scoreVersion) noexcept {
    const auto* binding = detail::findOstfpVersionBinding(packageVersion);
    return binding && binding->scoreVersion == scoreVersion ? binding->family : OstfpVersionFamily::unsupported;
}

ByteSequence verifyOstfpManifestMembers(const OstfpStoredZipInspection& archive,
    const DecodeOstfpManifest& decode, std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    return detail::verifyManifestMembers(archive, decode, maxManifestBytes, maxMemberBytes, nullptr);
}

ByteSequence detail::verifyManifestMembers(const OstfpStoredZipInspection& archive,
    const DecodeOstfpManifest& decode, std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes,
    std::optional<MemberVerificationFailure>* failure, const std::vector<std::string>& documentIds) {
    const auto manifest = decode(archive.readMember("manifest.json", maxManifestBytes));
    if (manifest.packageFormat != "OSTFP" || manifest.scoreFormat != "OSTF" ||
        classifyOstfpVersions(manifest.packageVersion, manifest.scoreVersion) == OstfpVersionFamily::unsupported) {
        throw ByteError("SDK.UNSUPPORTED_FORMAT");
    }

    std::unordered_map<std::string_view, const OstfpStoredMember*> remaining;
    for (const auto& member : archive.members) {
        if (member.path != "mimetype" && member.path != "manifest.json") {
            remaining.emplace(member.path, &member);
        }
    }

    const auto reject = [&](const std::string& path, const char* cause,
                            std::string manifestPointer = {}, std::string_view targetId = {}) {
        if (failure) {
            auto& detail = failure->emplace(MemberVerificationFailure{path, cause, std::nullopt});
            detail.manifestPointer = std::move(manifestPointer);
            detail.targetId = targetId;
        }
        throw ByteError("SDK.INVALID_MANIFEST");
    };
    const auto verify = [&](const OstfpMemberDeclaration& declaration, const char* lengthField,
                            const std::string& pointer, std::string_view targetId) {
        const auto entry = remaining.find(declaration.path);
        if (entry == remaining.end()) {
            if (failure) {
                auto& detail = failure->emplace(MemberVerificationFailure{
                    declaration.path, "Expected a uniquely declared ZIP member.", std::nullopt});
                detail.declarationPointer = pointer + "/path";
                detail.targetId = targetId;
                detail.duplicateDeclaration = std::any_of(archive.members.begin(), archive.members.end(),
                    [&](const OstfpStoredMember& member) { return member.path == declaration.path; });
            }
            throw ByteError("SDK.INVALID_MANIFEST");
        }
        if (lengthField && !declaration.byteLength)
            reject(declaration.path, "Member byte length is required.");
        if (declaration.byteLength && *declaration.byteLength != entry->second->byteLength) {
            reject(declaration.path, "Member byte length mismatch.",
                lengthField ? pointer + "/" + lengthField : std::string{}, targetId);
        }
        if (declaration.sha256.size() != 64 ||
            declaration.sha256.find_first_not_of("0123456789abcdef") != std::string::npos)
            reject(declaration.path, "Expected a lowercase SHA-256 digest.");
        const auto& member = *entry->second;
        auto bytes = member.inflated
            ? member.inflated->snapshotRange(0, member.byteLength, maxMemberBytes)
            : archive.original.snapshotRange(member.dataOffset, member.byteLength, maxMemberBytes);
        if (bytes.identify().sha256 != declaration.sha256)
            reject(member.path, "Member SHA-256 mismatch.", pointer + "/sha256", targetId);
        remaining.erase(entry);
        return bytes;
    };

    auto score = verify(manifest.score, nullptr, "/score", {});
    try {
        for (std::size_t index = 0; index < manifest.documents.size(); ++index) {
            const std::string_view id = index < documentIds.size() ? std::string_view(documentIds[index]) : std::string_view{};
            verify(manifest.documents[index], nullptr, "/documents/" + std::to_string(index), id);
        }
        for (std::size_t index = 0; index < manifest.assets.size(); ++index) {
            const auto& asset = manifest.assets[index];
            verify(asset, "sizeBytes", "/assets/" + std::to_string(index), asset.assetId);
        }
        for (std::size_t index = 0; index < manifest.history.size(); ++index)
            verify(manifest.history[index], "byteLength", "/history/" + std::to_string(index), {});
        if (!remaining.empty()) {
            for (const auto& member : archive.members) {
                if (remaining.count(member.path)) reject(member.path, "ZIP member is not declared in the Manifest.");
            }
        }
    } catch (const ByteError&) {
        if (failure && *failure) (*failure)->verifiedScore.emplace(std::move(score));
        throw;
    }
    return score;
}

} // namespace ostf
