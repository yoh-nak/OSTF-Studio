#include "ostf/ostfp_read_only.hpp"
#include "ostf/ostfp_deflate_zlib.hpp"
#include "ostf/ostfp_unicode15.hpp"

#include <algorithm>
#include <limits>

namespace ostf {

OstfpReadOnlyInspection inspectOstfpReadOnly(const ByteSequence::Bytes& bytes, const OstfpReadOnlyLimits& limits) {
    const auto archive = inspectOstfpZip(bytes, limits.archiveBytes, limits.members, limits.expandedBytes,
        inflateOstfpWithZlib, ostfpUnicode15PathKey);
    auto versions = identifyOstfpDeclaredVersions(archive, limits.manifestBytes);
    if (classifyOstfpVersions(versions.packageVersion, versions.scoreVersion) == OstfpVersionFamily::unsupported)
        return {std::move(versions), std::nullopt};
    const auto verified = prepareOstfpReadOnlyScore(archive, limits.manifestBytes, limits.memberBytes);
    return {std::move(versions), inspectOstfScoreOverview(verified.score)};
}

OstfpReadOnlyInspection readOstfpReadOnly(std::uint64_t byteLength, const ReadOstfpRange& read,
    const OstfpReadOnlyLimits& limits) {
    constexpr std::uint64_t maxSafeInteger = 9'007'199'254'740'991ULL;
    if (!read || limits.archiveBytes > maxSafeInteger) throw ByteError("SDK.INVALID_ARGUMENT");
    if (byteLength > limits.archiveBytes || byteLength > std::numeric_limits<std::size_t>::max())
        throw ByteError("SDK.RESOURCE_LIMIT");
    ByteSequence::Bytes bytes;
    if (byteLength > bytes.max_size()) throw ByteError("SDK.RESOURCE_LIMIT");
    bytes.resize(static_cast<std::size_t>(byteLength));
    for (std::size_t offset = 0; offset < bytes.size();) {
        const auto count = std::min<std::size_t>(bytes.size() - offset, 64 * 1024);
        if (!read(offset, bytes.data() + offset, count)) throw ByteError("SDK.INPUT_READ_FAILED");
        offset += count;
    }
    return inspectOstfpReadOnly(bytes, limits);
}

} // namespace ostf
