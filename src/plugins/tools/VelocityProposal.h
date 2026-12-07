#pragma once
#include "SectionPlan.h"
#if !defined(OSTF_NATIVE_TOOL)
#include "SharedToolProposal.h"
#else
#include "../../ui/SdkToolProposals.h"
#endif
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>

namespace ostfstudio::tools {

// A host may keep discovery or proposal interfaces after closing the editor.
struct VelocityOffset final : juce::AudioProcessorValueTreeState::Listener {
    std::atomic<int> value{0};
    void parameterChanged(const juce::String&,float v) override { value.store(juce::roundToInt(v)); }
};
struct VelocityCurve {
    int offset=0, floor=1, ceiling=127;
    int apply(int velocity) const { return std::clamp(velocity+offset, floor, ceiling); }
};

inline constexpr auto velocityDescriptor = R"({"revisions":[1],"operations":[{"operation":"edit-note-velocity","target":"note-selection","requiredHostFeatures":["edit-transaction"]}]})";

inline juce::Result buildVelocityReply(std::string_view bytes, VelocityCurve transform, std::string& reply) {
    if (bytes.empty() || bytes.size() > 65536 || bytes.find(char(0)) != std::string_view::npos
        || !juce::CharPointer_UTF8::isValidString(bytes.data(), int(bytes.size())))
        return juce::Result::fail(TRANS("Invalid velocity proposal."));
    const auto selection=juce::JSON::parse(juce::String::fromUTF8(bytes.data(),int(bytes.size())));
    if (!selection.isArray()) return juce::Result::fail(TRANS("Invalid velocity proposal."));
    juce::Array<juce::var> changes;
    std::set<juce::String> seen;
    for (const auto& row:*selection.getArray()) {
        const auto& id=row["noteId"];
        const auto& value=row["before"];
        if (!id.isString() || id.toString().isEmpty() || !seen.insert(id.toString()).second ||
            !row.hasProperty("before")) return juce::Result::fail(TRANS("Invalid velocity proposal."));
        if (value.isVoid()) continue; // The host owns the inherited velocity.
        if (!value.isInt() || int(value)<1 || int(value)>127) return juce::Result::fail(TRANS("Invalid velocity proposal."));
        const int after=transform.apply(int(value));
        if (after!=int(value)) changes.add(toolObject({{"noteId",id},{"before",value},{"after",after}}));
    }
    reply = juce::JSON::toString(changes,true).toStdString();
    return reply.size() <= 65536 ? juce::Result::ok() : juce::Result::fail(TRANS("Invalid velocity proposal."));
}

#if defined(OSTF_NATIVE_TOOL)
inline juce::Result proposeVelocity(const std::string& request, VelocityCurve curve, std::string& reply) {
    const auto fields = sdktool::decodeRequest(request);
    if (!fields.isArray() || fields[0] != juce::var(1) || fields[1] != "edit-note-velocity" || fields[2] != "note-selection")
        return juce::Result::fail(TRANS("Unsupported OSTF tool contract."));
    return buildVelocityReply(fields[3].toString().toStdString(), curve, reply);
}
#else
namespace velocityDraft=ostf::tools::vst3_draft;
class VelocityProposal final : public velocityDraft::IToolDiscovery, public velocityDraft::IVelocityProposal, public velocityDraft::IToolProposal {
public:
    explicit VelocityProposal(std::shared_ptr<const VelocityOffset> value)
        : curve([value=std::move(value)] { return VelocityCurve{value->value.load(),1,127}; }) {}
    explicit VelocityProposal(std::function<VelocityCurve()> current) : curve(std::move(current)) {}
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID id,void** out) override {
        using namespace Steinberg;
        if (!out) return kInvalidArgument;
        *out=nullptr;
        if (!std::memcmp(id,velocityDraft::discovery_iid,16) || !std::memcmp(id,FUnknown_iid,16))
            *out=static_cast<velocityDraft::IToolDiscovery*>(this);
        else if (!std::memcmp(id, velocityDraft::tool_proposal_iid, 16))
            *out = static_cast<velocityDraft::IToolProposal*>(this);
        else if (!std::memcmp(id,velocityDraft::velocity_proposal_iid,16))
            *out=static_cast<velocityDraft::IVelocityProposal*>(this);
        else return kNoInterface;
        addRef();
        return kResultOk;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return ++refs; }
    Steinberg::uint32 PLUGIN_API release() override {
        const auto left=--refs;
        if (!left) delete this;
        return left;
    }
    Steinberg::tresult PLUGIN_API getToolDescription(char* out,Steinberg::uint32 capacity,Steinberg::uint32* size) override {
        return velocityDraft::writeToolDescription(velocityDescriptor,out,capacity,size);
    }
    Steinberg::tresult PLUGIN_API getProposal(const char* request, Steinberg::uint32 length,
            char* output, Steinberg::uint32 capacity, Steinberg::uint32* size) override {
        return ostfstudio::tools::dispatchProposal(*this, &VelocityProposal::getVelocityProposal, "edit-note-velocity", "note-selection",
                                                   request, length, output, capacity, size);
    }
    Steinberg::tresult PLUGIN_API getVelocityProposal(const char* input,Steinberg::uint32 length,char* out,
                                                       Steinberg::uint32 capacity,Steinberg::uint32* size) override {
        if (!input || !length || length>65536 || std::memchr(input,0,length) ||
            !juce::CharPointer_UTF8::isValidString(input,int(length))) return Steinberg::kInvalidArgument;
        if (!size || (!out && capacity!=0)) return Steinberg::kInvalidArgument;
        const std::string_view bytes(input,length);
        const auto transform=out && sizedInput==bytes?sizedCurve:curve();
        std::string reply;
        if (buildVelocityReply(bytes, transform, reply).failed()) return Steinberg::kInvalidArgument;
        const auto result=velocityDraft::writeToolDescription(reply,out,capacity,size);
        if (result==Steinberg::kResultOk) {
            if (!out) {sizedInput=bytes;sizedCurve=transform;}
            else sizedInput.clear();
        }
        return result;
    }
private:
    std::function<VelocityCurve()> curve;
    std::string sizedInput;
    VelocityCurve sizedCurve;
    std::atomic<Steinberg::uint32> refs{1};
};
#endif
}
