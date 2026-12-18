// SPDX-License-Identifier: MIT
#pragma once

#include "ostf/ostfp_manifest_members.hpp"

namespace ostf::detail {

struct OstfpVersionBinding {
    std::string_view packageVersion;
    std::string_view scoreVersion;
    OstfpVersionFamily family;
};

const OstfpVersionBinding* findOstfpVersionBinding(std::string_view packageVersion) noexcept;

struct MemberVerificationFailure {
    std::string memberPath;
    const char* cause;
    // Set only when the Score passed member verification before a later failure.
    std::optional<ByteSequence> verifiedScore;
    std::string declarationPointer{};
    std::string targetId{};
    bool duplicateDeclaration = false;
    std::string manifestPointer{};
};

ByteSequence verifyManifestMembers(const OstfpStoredZipInspection& archive,
    const DecodeOstfpManifest& decode, std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes,
    std::optional<MemberVerificationFailure>* failure, const std::vector<std::string>& documentIds = {});

} // namespace ostf::detail
