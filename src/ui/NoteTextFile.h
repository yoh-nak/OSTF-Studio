#pragma once
#include <juce_core/juce_core.h>
#include <cstring>

namespace ostfstudio::note_file {

enum class ReadResult { ok, unreadable, encoding };

inline ReadResult read(const juce::File& file, juce::String& text) {
    constexpr auto maxBytes = 4 * 1024 * 1024;
    if (!file.existsAsFile() || file.getSize() > maxBytes) return ReadResult::unreadable;
    juce::MemoryBlock data;
    if (!file.loadFileAsData(data) || data.getSize() > maxBytes) return ReadResult::unreadable;
    const auto* bytes = static_cast<const char*>(data.getData());
    const int length = static_cast<int>(data.getSize());
    if (length == 0) {
        text.clear();
        return ReadResult::ok;
    }
    const auto first = static_cast<unsigned char>(bytes[0]);
    const auto second = length >= 2 ? static_cast<unsigned char>(bytes[1]) : 0;
    const bool utf16 = (first == 0xff && second == 0xfe) || (first == 0xfe && second == 0xff);
    if (utf16 ? length % 2 != 0 : (std::memchr(bytes, 0, data.getSize())
                                    || !juce::CharPointer_UTF8::isValidString(bytes, length)))
        return ReadResult::encoding;
    text = juce::String::createStringFromData(bytes, length);
    return ReadResult::ok;
}

inline bool write(const juce::File& file, const juce::String& text) {
    juce::TemporaryFile pending(file, juce::TemporaryFile::useHiddenFile);
    {
        juce::FileOutputStream stream(pending.getFile());
        if (!stream.openedOk() || !stream.write(text.toRawUTF8(), text.getNumBytesAsUTF8())) return false;
        stream.flush();
        if (stream.getStatus().failed()) return false;
    }
    return pending.overwriteTargetFileWithTemporary();
}

} // namespace ostfstudio::note_file
