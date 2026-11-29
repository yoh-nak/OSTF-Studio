#include <juce_core/juce_core.h>
#include <jsoncons/json.hpp>
#include <jsoncons/json_cursor.hpp>
#include <charconv>
#include <cmath>
#include <set>

namespace ostfstudio::sdktool {
namespace {
constexpr std::int64_t maxSafeInteger = 9007199254740991LL;

// Identify a nonzero decimal by its signed digits and power of ten.
// Both inputs here already describe finite doubles and have valid JSON syntax.
std::pair<std::string, int> decimalParts(std::string_view token) {
    const auto e = token.find_first_of("eE");
    auto digits = std::string(token.substr(0, e));
    int power = 0;
    if (e != token.npos) {
        auto exponent = token.substr(e + 1);
        if (exponent.front() == '+') exponent.remove_prefix(1);
        std::from_chars(exponent.data(), exponent.data() + exponent.size(), power);
    }
    const auto dot = digits.find('.');
    if (dot != digits.npos) {
        power -= static_cast<int>(digits.size() - dot - 1);
        digits.erase(dot, 1);
    }
    const auto first = digits.front() == '-' ? 1u : 0u;
    digits.erase(first, digits.find_first_not_of('0', first) - first);
    while (digits.back() == '0') { digits.pop_back(); ++power; }
    return {digits, power};
}

bool roundTrips(std::string_view token) {
    if (token.size() > 128) return false;
    if (token.substr(0, token.find_first_of("eE")).find_first_not_of("-0.") == token.npos) return true;
    double number = 0;
    const auto parsed = jsoncons::decstr_to_double(token.data(), token.size(), number);
    if (!parsed || !std::isfinite(number) || number == 0 || std::abs(number) > double(maxSafeInteger)) return false;
    return decimalParts(token) == decimalParts(jsoncons::json(number).to_string());
}
}

// Validate a complete message before JUCE converts its objects to named properties.
juce::var parsePayload(const std::string& bytes) {
    if (bytes.empty() || bytes.size() > 65536 || bytes.starts_with("\xef\xbb\xbf") ||
        bytes.find('\0') != std::string::npos || !juce::CharPointer_UTF8::isValidString(bytes.data(), int(bytes.size()))) return {};
    using Event = jsoncons::staj_event_type;
    try {
        std::vector<std::set<std::string>> objects;
        jsoncons::json_string_cursor cursor(bytes, jsoncons::json_options{}.max_nesting_depth(64).lossless_number(true));
        for (; !cursor.done(); cursor.next()) {
            const auto& event = cursor.current();
            switch (event.event_type()) {
                case Event::begin_object: objects.emplace_back(); break;
                case Event::end_object: objects.pop_back(); break;
                case Event::uint64_value:
                    if (event.get<std::uint64_t>() > maxSafeInteger) return {};
                    break;
                case Event::int64_value:
                    if (const auto n = event.get<std::int64_t>(); n < -maxSafeInteger || n > maxSafeInteger) return {};
                    break;
                case Event::key:
                case Event::string_value: {
                    const auto text = event.get<std::string>();
                    if (event.tag() == jsoncons::semantic_tag::bigint ||
                        (event.tag() == jsoncons::semantic_tag::bigdec && !roundTrips(text))) return {};
                    if (text.find('\0') != std::string::npos ||
                        (event.event_type() == Event::key && !objects.back().insert(text).second)) return {};
                    break;
                }
                default: break;
            }
        }
        cursor.check_done();
    } catch (const std::exception&) { return {}; }
    return juce::JSON::parse(juce::String::fromUTF8(bytes.data(), int(bytes.size())));
}
}
