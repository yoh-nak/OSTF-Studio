#include "ostf/ostfp_stored_zip.hpp"

namespace ostf {

ByteSequence OstfpStoredZipInspection::readVerifiedMember(std::string_view path, const ArtifactIdentity& expected,
                                                        std::uint64_t maxByteLength) const {
    if (expected.sha256.size() != 64 || expected.sha256.find_first_not_of("0123456789abcdef") != std::string::npos) {
        throw ByteError("SDK.INVALID_ARGUMENT");
    }
    auto member = readMember(path, maxByteLength);
    if (member.byteLength() != expected.byteLength || member.identify().sha256 != expected.sha256) {
        throw ByteError("SDK.STALE_ARTIFACT");
    }
    return member;
}

} // namespace ostf
