#ifndef OSTF_OSTFP_DEFLATE_ZLIB_HPP
#define OSTF_OSTFP_DEFLATE_ZLIB_HPP

#include <cstddef>
#include <cstdint>

namespace ostf {

/// Optional zlib backend for inspectOstfpZip32.
bool inflateOstfpWithZlib(const std::uint8_t* input, std::size_t inputSize,
    std::uint8_t* output, std::size_t outputSize);

} // namespace ostf

#endif
