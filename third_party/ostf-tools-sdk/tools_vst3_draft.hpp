#pragma once

#include "pluginterfaces/base/funknown.h"

#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace ostf::tools::vst3_draft {

inline constexpr Steinberg::TUID discovery_iid =
    INLINE_UID(0x20FDA269, 0x4A5644E5, 0x97495EF6, 0x91965433);
inline constexpr Steinberg::TUID velocity_proposal_iid =
    INLINE_UID(0x78219BE3, 0xBD454255, 0x8BA1A3C4, 0x39356FC8);
inline constexpr Steinberg::TUID scale_proposal_iid =
    INLINE_UID(0xB0C2B047, 0x58984963, 0xB3F84338, 0xBD236222);
inline constexpr Steinberg::TUID note_split_proposal_iid =
    INLINE_UID(0xC05C4ED0, 0x50BE4BC6, 0x88BBB72A, 0x6FE8DAD0);
inline constexpr Steinberg::TUID tool_proposal_iid =
    INLINE_UID(0x3F0C1B63, 0x0C314662, 0x8D38F14A, 0xFC3E2453);
inline constexpr Steinberg::uint32 max_description_bytes = 65536;

class IToolDiscovery : public Steinberg::FUnknown {
public:
    // Control-thread call. A null buffer with zero capacity requests the size.
    // The tool reports the byte length without a terminator in written_or_required.
    virtual Steinberg::tresult PLUGIN_API getToolDescription(
        char* buffer, Steinberg::uint32 capacity, Steinberg::uint32* written_or_required) = 0;
};

class IVelocityProposal : public Steinberg::FUnknown {
public:
    // Control-thread, pure request. Repeat identical input for sizing and copying.
    virtual Steinberg::tresult PLUGIN_API getVelocityProposal(
        const char* selection, Steinberg::uint32 selectionSize, char* buffer,
        Steinberg::uint32 capacity, Steinberg::uint32* size) = 0;
};

class IScaleProposal : public Steinberg::FUnknown {
public:
    // Control-thread request. The host supplies a bounded harmony context.
    virtual Steinberg::tresult PLUGIN_API getScaleProposal(
        const char* context, Steinberg::uint32 contextSize, char* buffer,
        Steinberg::uint32 capacity, Steinberg::uint32* size) = 0;
};

class INoteSplitProposal : public Steinberg::FUnknown {
public:
    // Control-thread request with selected Note intervals in Score ticks.
    virtual Steinberg::tresult PLUGIN_API getNoteSplitProposal(
        const char* selection, Steinberg::uint32 selectionSize, char* buffer,
        Steinberg::uint32 capacity, Steinberg::uint32* size) = 0;
};

class IToolProposal : public Steinberg::FUnknown {
public:
    // Shared control-thread transport. The adapter validates the JSON request.
    virtual Steinberg::tresult PLUGIN_API getProposal(
        const char* request, Steinberg::uint32 requestSize, char* buffer,
        Steinberg::uint32 capacity, Steinberg::uint32* size) = 0;
};

namespace detail {
template<class Interface, class Method>
inline Steinberg::tresult readProposal(Steinberg::FUnknown& component, const Steinberg::TUID& iid,
                                      Method method, std::string_view selection, std::string& proposal,
                                      bool declineOnlyFromSize = false) {
    using namespace Steinberg;
    if (selection.empty() || selection.size() > 65536) return kInvalidArgument;
    void* raw = nullptr;
    const auto queried = component.queryInterface(iid, &raw);
    if (queried == kResultFalse && declineOnlyFromSize) return kInternalError;
    if (queried != kResultOk) return queried;
    if (!raw) return kInternalError;
    const auto release = [](Interface* value) { value->release(); };
    const std::unique_ptr<Interface, decltype(release)> tool(static_cast<Interface*>(raw), release);
    const auto inputSize = static_cast<uint32>(selection.size());
    uint32 size = 0;
    const auto sized = ((*tool).*method)(selection.data(), inputSize, nullptr, 0, &size);
    if (sized != kResultOk) return sized;
    if (size == 0 || size > 65536) return kInvalidArgument;
    std::string bytes(size, '\0');
    uint32 written = 0;
    const auto copied = ((*tool).*method)(selection.data(), inputSize, bytes.data(), size, &written);
    if (copied == kResultFalse && declineOnlyFromSize) return kInternalError;
    if (copied != kResultOk) return copied;
    if (written != size) return kInternalError;
    proposal = std::move(bytes);
    return kResultOk;
}
} // namespace detail

inline Steinberg::tresult readToolProposal(Steinberg::FUnknown& component, std::string_view request,
                                          std::string& proposal) {
    return detail::readProposal<IToolProposal>(component, tool_proposal_iid,
        &IToolProposal::getProposal, request, proposal, true);
}

inline Steinberg::tresult readVelocityProposal(Steinberg::FUnknown& component, std::string_view selection,
                                               std::string& proposal) {
    return detail::readProposal<IVelocityProposal>(component, velocity_proposal_iid,
        &IVelocityProposal::getVelocityProposal, selection, proposal);
}

inline Steinberg::tresult readScaleProposal(Steinberg::FUnknown& component, std::string_view context,
                                            std::string& proposal) {
    return detail::readProposal<IScaleProposal>(component, scale_proposal_iid,
        &IScaleProposal::getScaleProposal, context, proposal);
}

inline Steinberg::tresult readNoteSplitProposal(Steinberg::FUnknown& component, std::string_view selection,
                                                std::string& proposal) {
    return detail::readProposal<INoteSplitProposal>(component, note_split_proposal_iid,
        &INoteSplitProposal::getNoteSplitProposal, selection, proposal);
}

/** Serve a stable UTF-8 declaration prepared by the plug-in. */
inline Steinberg::tresult writeToolDescription(std::string_view declaration, char* buffer,
                                              Steinberg::uint32 capacity, Steinberg::uint32* size) noexcept {
    using namespace Steinberg;
    if (!size || (!buffer && capacity != 0)) return kInvalidArgument;
    if (declaration.empty() || declaration.size() > max_description_bytes) return kInvalidArgument;
    *size = static_cast<uint32>(declaration.size());
    if (!buffer) return kResultOk;
    if (capacity < *size) return kResultFalse;
    std::memcpy(buffer, declaration.data(), *size);
    return kResultOk;
}

enum class DiscoveryStage { queryInterface, descriptionSize, descriptionCopy };

/** Read a component's discovery description. The caller still validates the JSON declaration. */
inline Steinberg::tresult readToolDescription(Steinberg::FUnknown& component, std::string& description,
                                             DiscoveryStage* stage = nullptr) {
    if (stage) *stage = DiscoveryStage::queryInterface;
    void* raw = nullptr;
    const auto query = component.queryInterface(discovery_iid, &raw);
    if (query != Steinberg::kResultOk) return query;
    if (!raw) return Steinberg::kInternalError;
    const auto release = [](IToolDiscovery* value) { value->release(); };
    const std::unique_ptr<IToolDiscovery, decltype(release)> discovery(static_cast<IToolDiscovery*>(raw), release);
    Steinberg::uint32 size = 0;
    if (stage) *stage = DiscoveryStage::descriptionSize;
    const auto sized = discovery->getToolDescription(nullptr, 0, &size);
    if (sized != Steinberg::kResultOk) return sized;
    if (size == 0 || size > max_description_bytes) return Steinberg::kInvalidArgument;
    std::string bytes(size, '\0');
    Steinberg::uint32 written = 0;
    if (stage) *stage = DiscoveryStage::descriptionCopy;
    const auto copied = discovery->getToolDescription(bytes.data(), size, &written);
    if (copied != Steinberg::kResultOk) return copied;
    if (written != size) return Steinberg::kInternalError;
    description = std::move(bytes);
    return Steinberg::kResultOk;
}

} // namespace ostf::tools::vst3_draft
