#include "ostf/ostfp_deflate_zlib.hpp"

#include <limits>
#include <zlib.h>

namespace ostf {

bool inflateOstfpWithZlib(const std::uint8_t* input, std::size_t inputSize,
    std::uint8_t* output, std::size_t outputSize) {
    if (inputSize > std::numeric_limits<uInt>::max() || outputSize > std::numeric_limits<uInt>::max()) return false;
    z_stream stream{};
    std::uint8_t emptyOutput{};
    stream.next_in = const_cast<Bytef*>(input);
    stream.avail_in = static_cast<uInt>(inputSize);
    stream.next_out = outputSize == 0 ? &emptyOutput : output;
    stream.avail_out = outputSize == 0 ? 1 : static_cast<uInt>(outputSize);
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) return false;
    const bool complete = inflate(&stream, Z_FINISH) == Z_STREAM_END &&
        stream.avail_in == 0 && stream.total_out == outputSize;
    inflateEnd(&stream);
    return complete;
}

} // namespace ostf
