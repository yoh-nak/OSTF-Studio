#ifndef OSTF_BYTE_SEQUENCE_HPP
#define OSTF_BYTE_SEQUENCE_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ostf {

class ByteError final : public std::runtime_error {
public:
    explicit ByteError(const char* code) : std::runtime_error(code) {}
    const char* code() const noexcept { return what(); }
};

struct ArtifactIdentity final {
    std::uint64_t byteLength;
    std::string sha256;
};

/// An owned original-byte snapshot for control-thread readers and editors.
class ByteSequence final {
public:
    using Bytes = std::vector<std::uint8_t>;

    static ByteSequence capture(const Bytes& source, std::uint64_t maxByteLength) {
        requireCount(maxByteLength);
        if (source.size() > maxByteLength) {
            throw ByteError("SDK.RESOURCE_LIMIT");
        }
        return ByteSequence(source);
    }

    std::uint64_t byteLength() const noexcept { return bytes_.size(); }
    Bytes copyBytes() const { return bytes_; }

    /// Compute the full identity using the linked host platform implementation.
    ArtifactIdentity identify() const;

    /// Copy a half-open interval without clamping, including empty ranges at the end.
    Bytes copyRange(std::uint64_t offset, std::uint64_t length, std::uint64_t maxResultBytes) const {
        requireCount(offset);
        requireCount(length);
        requireCount(maxResultBytes);
        if (length > maxResultBytes) {
            throw ByteError("SDK.RESOURCE_LIMIT");
        }
        const auto total = byteLength();
        if (offset > total || length > total - offset) {
            throw ByteError("SDK.OUT_OF_BOUNDS");
        }
        const auto begin = bytes_.cbegin() + static_cast<Bytes::difference_type>(offset);
        return Bytes(begin, begin + static_cast<Bytes::difference_type>(length));
    }

    ByteSequence snapshotRange(std::uint64_t offset, std::uint64_t length, std::uint64_t maxResultBytes) const {
        return ByteSequence(copyRange(offset, length, maxResultBytes));
    }

private:
    explicit ByteSequence(Bytes bytes) : bytes_(std::move(bytes)) {}

    static void requireCount(std::uint64_t value) {
        if (value > 9'007'199'254'740'991ULL) {
            throw ByteError("SDK.INVALID_ARGUMENT");
        }
    }

    Bytes bytes_;
};

} // namespace ostf

#endif
