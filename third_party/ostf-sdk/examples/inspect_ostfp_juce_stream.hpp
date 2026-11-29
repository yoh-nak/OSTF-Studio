#ifndef OSTF_EXAMPLE_INSPECT_OSTFP_JUCE_STREAM_HPP
#define OSTF_EXAMPLE_INSPECT_OSTFP_JUCE_STREAM_HPP

#include "ostf/ostfp_read_only.hpp"
#include <juce_core/juce_core.h>

namespace ostf::examples {

/// Probe a seekable JUCE stream without leaving its cursor changed for the host reader.
inline OstfpReadOnlyInspection inspectJuceOstfpStream(juce::InputStream& input, const OstfpReadOnlyLimits& limits) {
    const auto initial = input.getPosition();
    const auto length = input.getTotalLength();
    if (length < 0 || initial < 0) throw ByteError("SDK.INPUT_READ_FAILED");
    const auto read = [&input](std::uint64_t offset, std::uint8_t* destination, std::size_t size) {
        if (!input.setPosition(static_cast<juce::int64>(offset))) return false;
        while (size != 0) {
            // readOstfpReadOnly requests at most 64 KiB per callback.
            const auto count = input.read(destination, static_cast<int>(size));
            if (count <= 0 || static_cast<std::size_t>(count) > size) return false;
            destination += count;
            size -= static_cast<std::size_t>(count);
        }
        return true;
    };
    auto result = [&]() {
        try {
            return readOstfpReadOnly(static_cast<std::uint64_t>(length), read, limits);
        } catch (...) {
            if (!input.setPosition(initial)) throw ByteError("SDK.INPUT_READ_FAILED");
            throw;
        }
    }();
    if (!input.setPosition(initial)) throw ByteError("SDK.INPUT_READ_FAILED");
    return result;
}

} // namespace ostf::examples
#endif
