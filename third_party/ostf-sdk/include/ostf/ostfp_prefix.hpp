#ifndef OSTF_OSTFP_PREFIX_HPP
#define OSTF_OSTFP_PREFIX_HPP

#include "ostf/byte_sequence.hpp"

#include <algorithm>
#include <string_view>

namespace ostf {

struct OstfpPrefixInspection final {
    ByteSequence original;
    static constexpr std::string_view scope = "local-header-prefix";
};

/// Recognize the two leading local records without extracting any members.
inline OstfpPrefixInspection inspectOstfpPrefix(const ByteSequence::Bytes& source, std::uint64_t maxByteLength) {
    auto original = ByteSequence::capture(source, maxByteLength);
    constexpr std::uint64_t prefixLimit = 65'700;
    const auto prefix = original.copyRange(0, std::min(prefixLimit, original.byteLength()), prefixLimit);
    const auto invalid = [] { return ByteError("SDK.INVALID_PACKAGE_HEADER"); };
    const auto little16 = [&prefix](std::size_t offset) -> std::uint32_t {
        return std::uint32_t(prefix[offset]) | (std::uint32_t(prefix[offset + 1]) << 8);
    };
    const auto little32 = [&little16](std::size_t offset) {
        return little16(offset) | (little16(offset + 2) << 16);
    };
    const auto matches = [&prefix](std::size_t offset, std::string_view expected) {
        return offset <= prefix.size() && expected.size() <= prefix.size() - offset &&
               std::equal(expected.begin(), expected.end(), prefix.data() + offset);
    };

    constexpr std::uint32_t localHeader = 0x04034b50;
    constexpr std::string_view mime = "application/vnd.ostf-project+zip";
    if (prefix.size() < 38 || little32(0) != localHeader ||
        little16(26) != 8 || !matches(30, "mimetype") || little16(8) != 0) {
        throw invalid();
    }
    if ((little16(6) & 0x2049) != 0) {
        throw ByteError("SDK.UNSUPPORTED_FORMAT");
    }

    const std::size_t data = 38 + little16(28);
    const std::size_t second = data + mime.size();
    if (little32(18) != mime.size() || little32(22) != mime.size() || !matches(data, mime) ||
        prefix.size() < second + 43 || little32(second) != localHeader ||
        little16(second + 26) != 13 || !matches(second + 30, "manifest.json") ||
        original.byteLength() < second + 43 + little16(second + 28)) {
        throw invalid();
    }
    return {std::move(original)};
}

} // namespace ostf

#endif
