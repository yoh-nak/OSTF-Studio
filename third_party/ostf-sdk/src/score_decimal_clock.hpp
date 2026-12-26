#ifndef OSTF_SCORE_DECIMAL_CLOCK_HPP
#define OSTF_SCORE_DECIMAL_CLOCK_HPP

#include "ostf/ostfp_manifest_json.hpp"
#include <jsoncons/json.hpp>
#include <jsoncons/utility/bigint.hpp>
#include <charconv>
#include <limits>
#include <string>
#include <utility>

namespace ostf::clock_detail {

// The lossless parser tags decimal tokens. Ordinary JSON strings must never count as numbers.
struct Decimal {
    std::string digits;
    std::int64_t scale;
};

inline Decimal decimal(const jsoncons::json& value) {
    std::string token;
    if (value.is_string() && (value.tag() == jsoncons::semantic_tag::bigdec || value.tag() == jsoncons::semantic_tag::bigint))
        token = value.as<std::string>();
    else if (value.is_uint64()) token = std::to_string(value.as<std::uint64_t>());
    else if (value.is_int64()) token = std::to_string(value.as<std::int64_t>());
    else throw ByteError("SDK.INVALID_STRUCTURE");

    const auto e = token.find_first_of("eE");
    std::string digits = token.substr(0, e);
    const bool negative = digits.front() == '-';
    if (negative) digits.erase(0, 1);
    const auto dot = digits.find('.');
    std::int64_t fraction = 0;
    if (dot != std::string::npos) {
        fraction = static_cast<std::int64_t>(digits.size() - dot - 1);
        digits.erase(dot, 1);
    }
    const auto first = digits.find_first_not_of('0');
    if (first == std::string::npos) return {"0", 0};
    if (negative) throw ByteError("SDK.INVALID_STRUCTURE");
    const auto last = digits.find_last_not_of('0');
    const auto adjustment = static_cast<std::int64_t>(digits.size() - last - 1) - fraction;
    std::int64_t exponent = 0;
    if (e != std::string::npos) {
        const auto* begin = token.data() + e + 1;
        if (*begin == '+') ++begin;
        const auto parsed = std::from_chars(begin, token.data() + token.size(), exponent);
        if (parsed.ec != std::errc{}) throw ByteError("SDK.RESOURCE_LIMIT");
    }
    if ((adjustment > 0 && exponent > std::numeric_limits<std::int64_t>::max() - adjustment) ||
        (adjustment < 0 && exponent < std::numeric_limits<std::int64_t>::min() - adjustment))
        throw ByteError("SDK.RESOURCE_LIMIT");
    return {digits.substr(first, last - first + 1), exponent + adjustment};
}

inline std::uint64_t count(const jsoncons::json& value, std::uint64_t maximum) {
    const auto n = decimal(value);
    // The largest OSTF tick (2^53 - 1) has sixteen digits.
    if (n.scale < 0 || n.scale > 16 || n.digits.size() + static_cast<std::size_t>(n.scale) > 16)
        throw ByteError("SDK.INVALID_STRUCTURE");
    std::uint64_t result = 0;
    std::from_chars(n.digits.data(), n.digits.data() + n.digits.size(), result);
    for (std::int64_t i = 0; i < n.scale; ++i) result *= 10;
    if (result > maximum) throw ByteError("SDK.INVALID_STRUCTURE");
    return result;
}

inline Decimal tempo(const jsoncons::json& value) {
    auto n = decimal(value);
    const auto limitScale = 4 - static_cast<std::int64_t>(n.digits.size());
    if (n.digits == "0" || n.scale > limitScale || (n.scale == limitScale && n.digits != "1"))
        throw ByteError("SDK.INVALID_STRUCTURE");
    return n;
}

using jsoncons::bigint;

inline OstfSampleFrameFraction reduced(bigint n, bigint d) {
    auto a = n;
    auto b = d;
    while (b != 0) {
        auto remainder = a % b;
        a = std::move(b);
        b = std::move(remainder);
    }
    n /= a;
    d /= a;
    const bigint maximum(std::numeric_limits<std::uint64_t>::max());
    if (n > maximum || d > maximum) throw ByteError("SDK.RESOURCE_LIMIT");
    return {static_cast<std::uint64_t>(n), static_cast<std::uint64_t>(d)};
}

inline OstfSampleFrameFraction segment(std::uint64_t ticks, std::uint64_t ppq, std::uint32_t rate, const Decimal& bpm) {
    // Bound authored decimal factors before constructing any multiprecision values.
    if (bpm.digits.size() > 39 || bpm.scale < -38 || bpm.scale > 38) throw ByteError("SDK.RESOURCE_LIMIT");
    auto coefficient = bigint::parse_radix(bpm.digits.data(), bpm.digits.size(), 10);
    const bigint maxCoefficient = (bigint(1) << 128) - 1;
    if (coefficient > maxCoefficient) throw ByteError("SDK.RESOURCE_LIMIT");
    bigint numerator = bigint(ticks) * rate * 60;
    bigint denominator = coefficient * ppq;
    for (auto i = bpm.scale; i < 0; ++i) numerator *= 10;
    for (auto i = bpm.scale; i > 0; --i) denominator *= 10;
    return reduced(std::move(numerator), std::move(denominator));
}

inline OstfSampleFrameFraction add(OstfSampleFrameFraction a, OstfSampleFrameFraction b) {
    return reduced(bigint(a.numerator) * b.denominator + bigint(b.numerator) * a.denominator,
                   bigint(a.denominator) * b.denominator);
}

} // namespace ostf::clock_detail

#endif
