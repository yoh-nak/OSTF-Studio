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
inline Steinberg::tresult requestProposal(Steinberg::FUnknown& component, const char* operation, const char* target,
        const std::string& input, std::string& output, decltype(&ostf::tools::vst3_draft::readVelocityProposal) legacy) {
    namespace draft = ostf::tools::vst3_draft;
    std::string description;
    if (draft::readToolDescription(component, description) != Steinberg::kResultOk
        || !negotiate(description, operation, target, {"edit-transaction"})) return Steinberg::kNoInterface;
    void* raw = nullptr;
    const auto status = component.queryInterface(draft::tool_proposal_iid, &raw);
    if (status == Steinberg::kNoInterface) return legacy(component, input, output);
    if (status != Steinberg::kResultOk) return status;
    if (!raw) return Steinberg::kInternalError;
    auto shared = Steinberg::owned(static_cast<draft::IToolProposal*>(raw));
    std::string request;
    if (encodeRequest(description, operation, target, input, request).failed()) return Steinberg::kInvalidArgument;
    return draft::readToolProposal(*shared, request, output);
}
}
