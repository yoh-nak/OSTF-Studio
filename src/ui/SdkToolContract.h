#pragma once
#include "../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace ostfstudio::sdktool {
juce::var parsePayload(const std::string&);

inline bool integerIn(const juce::var& value, juce::int64 low, juce::int64 high) {
    if (!value.isInt() && !value.isInt64() && !value.isDouble()) return false;
    const auto n = static_cast<double>(value);
    return n >= static_cast<double>(low) && n <= static_cast<double>(high) && std::floor(n) == n;
}

// Studio supports revision 1. Negotiate only features available for this invocation.
inline bool supports(Steinberg::FUnknown& component, const juce::String& operation, const char* target,
                     std::initializer_list<const char*> features = {"edit-transaction"}) {
    std::string bytes;
    if (ostf::tools::vst3_draft::readToolDescription(component, bytes) != Steinberg::kResultOk) return false;
    const auto description = parsePayload(bytes);
    const auto* revisions = description["revisions"].getArray();
    const auto* operations = description["operations"].getArray();
    if (!revisions || !operations) return false;
    bool revisionOne = false;
    for (const auto& value : *revisions) {
        if (!integerIn(value, 1, 9007199254740991LL)) return false;
        revisionOne |= double(value) == 1;
    }
    bool matched = false;
    for (const auto& op : *operations) {
        const auto* required = op["requiredHostFeatures"].getArray();
        if (!required || !op["operation"].isString() || op["operation"].toString().isEmpty() ||
            !op["target"].isString() || op["target"].toString().isEmpty()) return false;
        bool eligible = true;
        for (const auto& f : *required) {
            if (!f.isString() || f.toString().isEmpty()) return false;
            if (std::none_of(features.begin(), features.end(), [&](const char* name) { return f.toString() == name; }))
                eligible = false;
        }
        matched |= eligible && op["operation"] == operation && op["target"] == target;
    }
    return revisionOne && matched;
}
}
