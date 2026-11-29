#ifndef OSTF_OSTFP_STORED_ZIP_HPP
#define OSTF_OSTFP_STORED_ZIP_HPP

#include "ostf/ostfp_prefix.hpp"

#include <string>
#include <functional>
#include <optional>

namespace ostf {

struct OstfpStoredMember final {
    std::string path;
    std::uint64_t dataOffset;
    std::uint64_t byteLength;
    std::optional<ByteSequence> inflated{};
};

struct OstfpStoredZipInspection final {
    const ByteSequence original;
    const std::vector<OstfpStoredMember> members;
    static constexpr std::string_view scope = "stored-zip32";

    ByteSequence readMember(std::string_view path, std::uint64_t maxByteLength) const;
    ByteSequence readVerifiedMember(std::string_view path, const ArtifactIdentity& expected, std::uint64_t maxByteLength) const;
};

/// Validate a stored ZIP32 archive with ordinary ASCII member paths.
OstfpStoredZipInspection inspectOstfpStoredZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes);

/// Inflate one raw stream. Return true only after consuming all input and filling exactly outputSize bytes.
using InflateOstfpMember = std::function<bool(const std::uint8_t* input, std::size_t inputSize,
    std::uint8_t* output, std::size_t outputSize)>;

/// Validate Unicode 15 repertoire and NFC, then return the Unicode 15 full case-folded collision key.
/// Reject invalid names with ByteError. The original UTF-8 bytes remain the member's lookup name.
using OstfpUnicodePathKey = std::function<std::string(std::string_view)>;

/// Validate stored or Deflate ZIP32 members while retaining the exact original archive.
OstfpStoredZipInspection inspectOstfpZip32(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate);

/// Validate single-disk ZIP32 or ZIP64 within the supplied in-memory limits.
OstfpStoredZipInspection inspectOstfpZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate = {});

/// Read with host-provided Unicode 15 path validation and collision keys.
OstfpStoredZipInspection inspectOstfpZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate, const OstfpUnicodePathKey& unicodePathKey);

} // namespace ostf

#endif
