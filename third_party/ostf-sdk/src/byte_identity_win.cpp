#include "ostf/byte_sequence.hpp"

#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <memory>

namespace ostf {
namespace {
void requireSuccess(NTSTATUS status) {
    if (status < 0) {
        throw ByteError("SDK.CRYPTO_UNAVAILABLE");
    }
}
}

ArtifactIdentity ByteSequence::identify() const {
    BCRYPT_ALG_HANDLE algorithmHandle = nullptr;
    requireSuccess(BCryptOpenAlgorithmProvider(&algorithmHandle, BCRYPT_SHA256_ALGORITHM, nullptr, 0));
    const auto closeAlgorithm = [](void* handle) { BCryptCloseAlgorithmProvider(handle, 0); };
    const std::unique_ptr<void, decltype(closeAlgorithm)> algorithm(algorithmHandle, closeAlgorithm);

    BCRYPT_HASH_HANDLE hashHandle = nullptr;
    requireSuccess(BCryptCreateHash(algorithm.get(), &hashHandle, nullptr, 0, nullptr, 0, 0));
    const auto closeHash = [](void* handle) { BCryptDestroyHash(handle); };
    const std::unique_ptr<void, decltype(closeHash)> hash(hashHandle, closeHash);

    constexpr std::size_t chunkSize = 16 * 1024 * 1024;
    for (std::size_t offset = 0; offset < bytes_.size();) {
        const auto remaining = bytes_.size() - offset;
        const auto length = static_cast<ULONG>(remaining < chunkSize ? remaining : chunkSize);
        // CNG uses a mutable pointer type for its read-only input.
        requireSuccess(BCryptHashData(hash.get(), const_cast<PUCHAR>(bytes_.data() + offset), length, 0));
        offset += length;
    }
    std::array<UCHAR, 32> digest{};
    requireSuccess(BCryptFinishHash(hash.get(), digest.data(), static_cast<ULONG>(digest.size()), 0));
    constexpr char hex[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(digest.size() * 2);
    for (const auto byte : digest) {
        encoded.push_back(hex[byte >> 4]);
        encoded.push_back(hex[byte & 15]);
    }
    return {byteLength(), std::move(encoded)};
}

} // namespace ostf
