#pragma once
#include "../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include <juce_core/juce_core.h>
#include "SdkToolProposals.h"
#include <cmath>
#include <initializer_list>

namespace ostfstudio::sdktool {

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
    return negotiate(bytes, operation, target, features);
}
}
