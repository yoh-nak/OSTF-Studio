#pragma once
#include "../../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include "../../ui/SdkToolProposals.h"

namespace ostfstudio::tools {
// The shared interface validates the envelope before dispatching the operation's existing payload.
template <class Tool, class Method>
Steinberg::tresult dispatchProposal(Tool& tool, Method method, const char* operation, const char* target,
        const char* request, Steinberg::uint32 length, char* output, Steinberg::uint32 capacity, Steinberg::uint32* size) {
    if (!request || !length || length > ostf::tools::vst3_draft::max_description_bytes || !size || (!output && capacity))
        return Steinberg::kInvalidArgument;
    const auto fields = sdktool::decodeRequest(std::string(request, length));
    if (!fields.isArray()) return Steinberg::kInvalidArgument;
    if (fields[0] != juce::var(1) || fields[1] != operation || fields[2] != target) return Steinberg::kResultFalse;
    const auto input = fields[3].toString();
    return (tool.*method)(input.toRawUTF8(), static_cast<Steinberg::uint32>(input.getNumBytesAsUTF8()), output, capacity, size);
}
}
