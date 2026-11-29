#include "ostf/ostfp_unicode15.hpp"
#include "ostf/byte_sequence.hpp"

#include <algorithm>
#include <array>
#include <iterator>

namespace ostf {
namespace {
template<std::size_t N> using Entry = std::array<char32_t, N>;
struct Mapping {
    char32_t point;
    unsigned length;
    char32_t values[3];
};

#include "unicode15_path_data.inc"

constexpr char32_t sBase = 0xac00, lBase = 0x1100, vBase = 0x1161, tBase = 0x11a7;
constexpr char32_t lCount = 19, vCount = 21, tCount = 28, nCount = vCount * tCount, sCount = lCount * nCount;

template<std::size_t N>
const Mapping* lookup(const Mapping (&entries)[N], char32_t value) {
    const auto found = std::lower_bound(std::begin(entries), std::end(entries), value,
        [](const auto& row, auto point) { return row.point < point; });
    return found != std::end(entries) && found->point == value ? found : nullptr;
}

char32_t combiningClass(char32_t value) {
    const auto found = std::lower_bound(std::begin(classes), std::end(classes), Entry<2>{value, 0});
    return found != std::end(classes) && (*found)[0] == value ? (*found)[1] : 0;
}

void decompose(char32_t value, std::u32string& result) {
    if (value >= sBase && value < sBase + sCount) {
        const auto index = value - sBase;
        result.push_back(lBase + index / nCount);
        result.push_back(vBase + index % nCount / tCount);
        if (index % tCount) result.push_back(tBase + index % tCount);
    } else if (const auto* row = lookup(decompositions, value)) {
        for (unsigned index = 0; index < row->length; ++index) decompose(row->values[index], result);
    } else {
        result.push_back(value);
    }
}

std::u32string nfd(std::u32string_view source) {
    std::u32string result;
    for (const auto value : source) decompose(value, result);
    for (auto first = result.begin(); first != result.end();) {
        if (combiningClass(*first) == 0) ++first;
        const auto last = std::find_if(first, result.end(), [](auto value) { return combiningClass(value) == 0; });
        std::stable_sort(first, last, [](auto a, auto b) { return combiningClass(a) < combiningClass(b); });
        first = last;
    }
    return result;
}

char32_t combine(char32_t first, char32_t second) {
    if (first >= lBase && first < lBase + lCount && second >= vBase && second < vBase + vCount)
        return sBase + ((first - lBase) * vCount + second - vBase) * tCount;
    if (first >= sBase && first < sBase + sCount && (first - sBase) % tCount == 0 &&
        second > tBase && second < tBase + tCount)
        return first + second - tBase;
    const auto found = std::lower_bound(std::begin(compositions), std::end(compositions), Entry<3>{first, second, 0});
    return found != std::end(compositions) && (*found)[0] == first && (*found)[1] == second ? (*found)[2] : 0;
}

std::u32string compose(std::u32string_view source) {
    std::u32string result;
    std::size_t starter = 0;
    char32_t previousClass = 0;
    for (const auto value : source) {
        const auto current = combiningClass(value);
        if (!result.empty() && (previousClass == 0 || previousClass < current)) {
            if (const auto combined = combine(result[starter], value)) {
                result[starter] = combined;
                continue;
            }
        }
        if (current == 0) starter = result.size();
        previousClass = current;
        result.push_back(value);
    }
    return result;
}

std::string encode(std::u32string_view source) {
    std::string result;
    for (auto point : source) {
        if (point < 0x80) {
            result.push_back(static_cast<char>(point));
            continue;
        }
        const unsigned width = point < 0x800 ? 2 : point < 0x10000 ? 3 : 4;
        const unsigned prefix = width == 2 ? 0xc0 : width == 3 ? 0xe0 : 0xf0;
        result.push_back(static_cast<char>(prefix | (point >> (6 * (width - 1)))));
        for (unsigned index = width - 1; index > 0; --index)
            result.push_back(static_cast<char>(0x80 | ((point >> (6 * (index - 1))) & 0x3f)));
    }
    return result;
}

std::u32string decode(std::string_view source) {
    std::u32string result;
    for (std::size_t offset = 0; offset < source.size();) {
        const auto lead = static_cast<unsigned char>(source[offset++]);
        if (lead < 0x80) {
            result.push_back(lead);
            continue;
        }
        if (lead < 0xc2 || lead > 0xf4) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
        const unsigned width = lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
        if (source.size() - offset < width - 1) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
        char32_t point = lead & (0x7fU >> width);
        for (unsigned index = 1; index < width; ++index) {
            const auto byte = static_cast<unsigned char>(source[offset++]);
            if ((byte & 0xc0U) != 0x80U) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
            point = (point << 6) | (byte & 0x3fU);
        }
        if (point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff)) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
        result.push_back(point);
    }
    if (encode(result) != source) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
    return result;
}
}

std::string ostfpUnicode15PathKey(std::string_view path) {
    if (path.empty()) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
    const auto points = decode(path);
    for (const auto point : points) {
        const auto found = std::lower_bound(std::begin(repertoire), std::end(repertoire), point,
            [](const auto& range, auto value) { return range[1] < value; });
        if (found == std::end(repertoire) || point < (*found)[0]) throw ByteError("SDK.UNSUPPORTED_FORMAT");
    }
    const auto decomposed = nfd(points);
    if (compose(decomposed) != points) throw ByteError("SDK.INVALID_PACKAGE_HEADER");
    std::u32string folded;
    for (const auto point : decomposed) {
        if (const auto* row = lookup(folds, point)) folded.append(row->values, row->length);
        else folded.push_back(point);
    }
    return encode(compose(nfd(folded)));
}

} // namespace ostf
