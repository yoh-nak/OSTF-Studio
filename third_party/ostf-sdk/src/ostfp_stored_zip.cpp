#include "ostf/ostfp_stored_zip.hpp"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <unordered_set>

namespace ostf {
namespace {
constexpr std::uint32_t localSignature = 0x04034b50;
constexpr std::uint32_t centralSignature = 0x02014b50;
constexpr std::uint32_t endSignature = 0x06054b50;
constexpr std::uint64_t maxCount = 9'007'199'254'740'991ULL;

[[noreturn]] void invalid() { throw ByteError("SDK.INVALID_PACKAGE_HEADER"); }
[[noreturn]] void unsupported() { throw ByteError("SDK.UNSUPPORTED_FORMAT"); }

std::uint32_t read16(const ByteSequence::Bytes& source, std::size_t at) {
    return std::uint32_t(source[at]) | (std::uint32_t(source[at + 1]) << 8);
}

std::uint32_t read32(const ByteSequence::Bytes& source, std::size_t at) {
    return read16(source, at) | (read16(source, at + 2) << 16);
}

std::uint64_t read64(const ByteSequence::Bytes& source, std::size_t at) {
    return read32(source, at) | (std::uint64_t(read32(source, at + 4)) << 32);
}

struct DirectoryExtent {
    std::uint64_t count, offset, size;
    std::size_t end;
};

DirectoryExtent readDirectoryExtent(const ByteSequence::Bytes& source, std::size_t tail, bool zip64) {
    const auto diskCount = read16(source, tail + 8);
    DirectoryExtent extent{read16(source, tail + 10), read32(source, tail + 16),
        read32(source, tail + 12), tail};
    if (read16(source, tail + 4) != 0 || read16(source, tail + 6) != 0) unsupported();
    const bool sentinel = extent.count == 0xffff || diskCount == 0xffff ||
        extent.offset == 0xffffffffU || extent.size == 0xffffffffU;
    if (!sentinel && extent.offset + extent.size == tail && diskCount == extent.count) return extent;
    if (!zip64 && sentinel) unsupported();
    if (!zip64 || tail < 76 || read32(source, tail - 20) != 0x07064b50) invalid();
    const auto locator = tail - 20;
    const auto record = locator - 56;
    if (read32(source, locator + 4) != 0 || read32(source, locator + 16) != 1) unsupported();
    if (read64(source, locator + 8) != record || read32(source, record) != 0x06064b50) invalid();
    if (read64(source, record + 4) != 44 || read32(source, record + 16) != 0 ||
        read32(source, record + 20) != 0) unsupported();
    const DirectoryExtent wide{read64(source, record + 32), read64(source, record + 48),
        read64(source, record + 40), record};
    if (read64(source, record + 24) != wide.count ||
        (diskCount != 0xffff && diskCount != wide.count) ||
        (extent.count != 0xffff && extent.count != wide.count) ||
        (extent.size != 0xffffffffU && extent.size != wide.size) ||
        (extent.offset != 0xffffffffU && extent.offset != wide.offset)) invalid();
    return wide;
}

void readWideFields(const ByteSequence::Bytes& source, std::size_t start, std::size_t length,
    bool zip64, std::initializer_list<std::uint64_t*> fields) {
    std::size_t needed = 0;
    for (const auto field : fields) if (*field == 0xffffffffU) needed += 8;
    if (!zip64 && (length || needed)) unsupported();
    if (length == 0 && needed == 0) return;
    if (length < 4) invalid();
    if (read16(source, start) != 1) unsupported();
    if (needed == 0 || length != needed + 4 || read16(source, start + 2) != needed) invalid();
    start += 4;
    for (const auto field : fields) {
        if (*field != 0xffffffffU) continue;
        *field = read64(source, start);
        start += 8;
    }
}

constexpr auto crcTable() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t value = 0; value < table.size(); ++value) {
        auto remainder = value;
        for (int bit = 0; bit < 8; ++bit)
            remainder = (remainder >> 1) ^ ((remainder & 1) ? 0xedb88320U : 0);
        table[value] = remainder;
    }
    return table;
}

std::uint32_t crc32(const ByteSequence::Bytes& source, std::size_t start, std::size_t length) {
    static constexpr auto table = crcTable();
    std::uint32_t value = 0xffffffffU;
    for (std::size_t index = 0; index < length; ++index)
        value = (value >> 8) ^ table[(value ^ source[start + index]) & 0xffU];
    return value ^ 0xffffffffU;
}

std::string pathKey(std::string_view path) {
    if (path.empty() || path.size() > 4096) unsupported();
    std::string key;
    key.reserve(path.size());
    while (!path.empty()) {
        const auto separator = path.find('/');
        const auto part = path.substr(0, separator);
        if (part.empty() || part == "." || part == ".." || part.back() == '.') unsupported();
        for (char letter : part) {
            if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
            if (!((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') ||
                  letter == '-' || letter == '_' || letter == '.')) unsupported();
            key.push_back(letter);
        }
        if (separator == std::string_view::npos) break;
        key.push_back('/');
        path.remove_prefix(separator + 1);
        if (path.empty()) unsupported();
    }
    return key;
}

std::string unicodeAwarePathKey(std::string_view path, std::uint32_t flags, const OstfpUnicodePathKey& key) {
    if (!key) return pathKey(path);
    if (path.empty() || path.size() > 4096) invalid();
    std::size_t count = 0;
    for (std::size_t at = 0; at < path.size();) {
        const auto lead = static_cast<unsigned char>(path[at++]);
        std::uint32_t value = lead;
        if (lead >= 0x80) {
            if ((flags & 0x0800) == 0) unsupported();
            if (lead < 0xc2 || lead > 0xf4) invalid();
            const unsigned width = lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
            const auto minimum = width == 2 ? 0x80U : width == 3 ? 0x800U : 0x10000U;
            value = lead & (0x7fU >> width);
            for (unsigned index = 1; index < width; ++index) {
                if (at == path.size()) invalid();
                const auto next = static_cast<unsigned char>(path[at++]);
                if ((next & 0xc0U) != 0x80U) invalid();
                value = (value << 6) | (next & 0x3fU);
            }
            if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) invalid();
        }
        if (++count > 1024 || value < 0x20 || (value >= 0x7f && value <= 0x9f) ||
            value == '\\' || value == ':' || value == '%') invalid();
    }
    for (std::size_t start = 0;;) {
        const auto slash = path.find('/', start);
        const auto part = path.substr(start, slash == std::string_view::npos ? slash : slash - start);
        if (part.empty() || part == "." || part == "..") invalid();
        if (slash == std::string_view::npos) break;
        start = slash + 1;
    }
    auto folded = key(path);
    if (folded.empty()) invalid();
    return folded;
}

std::size_t findEnd(const ByteSequence::Bytes& source) {
    if (source.size() < 22) invalid();
    const auto last = source.size() - 22;
    const auto first = last - std::min<std::size_t>(last, 65535);
    for (auto at = last;; --at) {
        if (read32(source, at) == endSignature && read16(source, at + 20) == last - at) return at;
        if (at == first) invalid();
    }
}
}

ByteSequence OstfpStoredZipInspection::readMember(std::string_view path, std::uint64_t maxByteLength) const {
    const auto entry = std::find_if(members.begin(), members.end(),
        [path](const OstfpStoredMember& member) { return member.path == path; });
    if (entry == members.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
    if (entry->inflated) return entry->inflated->snapshotRange(0, entry->byteLength, maxByteLength);
    return original.snapshotRange(entry->dataOffset, entry->byteLength, maxByteLength);
}

OstfpStoredZipInspection inspectOstfpStoredZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes) {
    return inspectOstfpZip32(source, maxArchiveBytes, maxMembers, maxExpandedBytes, {});
}

static OstfpStoredZipInspection inspectZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate, bool zip64, const OstfpUnicodePathKey& unicodePathKey) {
    if (maxMembers > maxCount || maxExpandedBytes > maxCount) throw ByteError("SDK.INVALID_ARGUMENT");
    auto prefix = inspectOstfpPrefix(source, maxArchiveBytes);
    const auto [count, central, centralSize, tail] = readDirectoryExtent(source, findEnd(source), zip64);
    if (count > maxMembers) throw ByteError("SDK.RESOURCE_LIMIT");
    if (count < 2 || central > tail || centralSize != tail - central || count > centralSize / 46) invalid();

    std::vector<std::pair<std::uint64_t, std::size_t>> directory;
    directory.reserve(count);
    std::size_t cursor = central;
    for (std::size_t index = 0; index < count; ++index) {
        if (tail - cursor < 46 || read32(source, cursor) != centralSignature) invalid();
        const auto nameLength = read16(source, cursor + 28);
        const auto extraLength = read16(source, cursor + 30);
        const auto commentLength = read16(source, cursor + 32);
        if (nameLength + extraLength + commentLength > tail - cursor - 46) invalid();
        std::uint64_t size = read32(source, cursor + 24), packed = read32(source, cursor + 20);
        std::uint64_t offset = read32(source, cursor + 42);
        readWideFields(source, cursor + 46 + nameLength, extraLength, zip64, {&size, &packed, &offset});
        directory.emplace_back(offset, cursor);
        cursor += 46 + nameLength + extraLength + commentLength;
    }
    if (cursor != tail) invalid();
    std::sort(directory.begin(), directory.end());

    std::vector<OstfpStoredMember> members;
    std::unordered_set<std::string> names;
    std::uint64_t expanded = 0;
    std::size_t local = 0;
    for (std::size_t index = 0; index < count; ++index) {
        const auto [offset, entry] = directory[index];
        const auto nameLength = read16(source, entry + 28);
        const auto extraLength = read16(source, entry + 30);
        const auto flags = read16(source, entry + 8);
        const auto method = read16(source, entry + 10);
        std::uint64_t packed = read32(source, entry + 20), size = read32(source, entry + 24);
        auto wideOffset = std::uint64_t(read32(source, entry + 42));
        const bool wideSizes = packed == 0xffffffffU || size == 0xffffffffU;
        readWideFields(source, entry + 46 + nameLength, extraLength, zip64, {&size, &packed, &wideOffset});
        const auto attributes = read32(source, entry + 38);
        const auto kind = (attributes >> 16) & 0xf000;
        const bool deflated = method == 8 && bool(inflate);
        const bool descriptor = (flags & 8U) != 0;
        if ((flags & ~(deflated ? 0x080eU : 0x0808U)) != 0 || (method != 0 && !deflated) ||
            read16(source, entry + 34) != 0 ||
            (attributes & 0x10) != 0 || (kind != 0 && kind != 0x8000)) unsupported();
        if ((!deflated && packed != size) || local > central || central - local < 30) invalid();
        if (offset != local) invalid();
        const std::string path(reinterpret_cast<const char*>(source.data() + entry + 46), nameLength);
        if (!names.insert(unicodeAwarePathKey(path, flags, unicodePathKey)).second) invalid();
        if ((index == 0 && path != "mimetype") || (index == 1 && path != "manifest.json")) invalid();
        if (size > maxExpandedBytes - expanded) throw ByteError("SDK.RESOURCE_LIMIT");
        expanded += size;

        const auto crc = read32(source, entry + 16);
        const auto matchesLocal = [descriptor](std::uint64_t localValue, std::uint64_t expected) {
            return localValue == expected || (descriptor && localValue == 0);
        };
        if (read32(source, local) != localSignature || read16(source, local + 6) != flags ||
            read16(source, local + 8) != method || !matchesLocal(read32(source, local + 14), crc) ||
            read16(source, local + 26) != nameLength) invalid();
        const auto localExtra = read16(source, local + 28);
        if (nameLength + localExtra > central - local - 30) invalid();
        std::uint64_t localPacked = read32(source, local + 18), localSize = read32(source, local + 22);
        const bool wideDescriptor = wideSizes || localPacked == 0xffffffffU || localSize == 0xffffffffU;
        readWideFields(source, local + 30 + nameLength, localExtra, zip64, {&localSize, &localPacked});
        if (!matchesLocal(localPacked, packed) || !matchesLocal(localSize, size)) invalid();
        const auto data = local + 30 + nameLength + localExtra;
        const std::string_view localPath(reinterpret_cast<const char*>(source.data() + local + 30), nameLength);
        if (path != localPath || packed > central - data) invalid();
        local = data + packed;
        if (descriptor) {
            const auto next = index + 1 == count ? central : directory[index + 1].first;
            if (next < local || next > central) invalid();
            const auto length = next - local;
            const auto fields = wideDescriptor ? 20U : 12U;
            if (length != fields && length != fields + 4) invalid();
            if (length == fields + 4) {
                if (read32(source, local) != 0x08074b50) invalid();
                local += 4;
            }
            if (read32(source, local) != crc ||
                (wideDescriptor ? read64(source, local + 4) : read32(source, local + 4)) != packed ||
                (wideDescriptor ? read64(source, local + 12) : read32(source, local + 8)) != size) invalid();
            local = next;
        }
        OstfpStoredMember member{path, data, size};
        if (deflated) {
            ByteSequence::Bytes output(size);
            if (!inflate(source.data() + data, packed, output.data(), output.size()) ||
                crc32(output, 0, output.size()) != crc) invalid();
            member.inflated = ByteSequence::capture(output, size);
        } else if (crc32(source, data, size) != crc) invalid();
        members.push_back(std::move(member));
    }
    if (local != central) invalid();
    return {std::move(prefix.original), std::move(members)};
}

OstfpStoredZipInspection inspectOstfpZip32(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate) {
    return inspectZip(source, maxArchiveBytes, maxMembers, maxExpandedBytes, inflate, false, {});
}

OstfpStoredZipInspection inspectOstfpZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate) {
    return inspectZip(source, maxArchiveBytes, maxMembers, maxExpandedBytes, inflate, true, {});
}

OstfpStoredZipInspection inspectOstfpZip(const ByteSequence::Bytes& source,
    std::uint64_t maxArchiveBytes, std::uint64_t maxMembers, std::uint64_t maxExpandedBytes,
    const InflateOstfpMember& inflate, const OstfpUnicodePathKey& unicodePathKey) {
    return inspectZip(source, maxArchiveBytes, maxMembers, maxExpandedBytes, inflate, true, unicodePathKey);
}

} // namespace ostf
