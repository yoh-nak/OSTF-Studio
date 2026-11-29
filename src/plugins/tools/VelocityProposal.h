#pragma once
#include "../../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include "SectionPlan.h"
#include "SharedToolProposal.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>

namespace ostfstudio::tools {
namespace velocityDraft=ostf::tools::vst3_draft;

// A host may keep discovery or proposal interfaces after closing the editor.
struct VelocityOffset final : juce::AudioProcessorValueTreeState::Listener {
    std::atomic<int> value{0};
    void parameterChanged(const juce::String&,float v) override { value.store(juce::roundToInt(v)); }
};
struct VelocityCurve {
    int offset=0, floor=1, ceiling=127;
    int apply(int velocity) const { return std::clamp(velocity+offset, floor, ceiling); }
};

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
        return velocityDraft::writeToolDescription(R"({"revisions":[1],"operations":[{"operation":"edit-note-velocity","target":"note-selection","requiredHostFeatures":["edit-transaction"]}]})",out,capacity,size);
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
        const auto selection=juce::JSON::parse(juce::String::fromUTF8(input,int(length)));
        if (!selection.isArray()) return Steinberg::kInvalidArgument;
        juce::Array<juce::var> changes;
        std::set<juce::String> seen;
        for (const auto& row:*selection.getArray()) {
            const auto& id=row["noteId"];
            const auto& value=row["before"];
            if (!id.isString() || id.toString().isEmpty() || !seen.insert(id.toString()).second ||
                !row.hasProperty("before")) return Steinberg::kInvalidArgument;
            if (value.isVoid()) continue; // The host owns the inherited velocity.
            if (!value.isInt() || int(value)<1 || int(value)>127) return Steinberg::kInvalidArgument;
            const int after=transform.apply(int(value));
            if (after!=int(value)) changes.add(toolObject({{"noteId",id},{"before",value},{"after",after}}));
        }
        const auto result=velocityDraft::writeToolDescription(juce::JSON::toString(changes,true).toStdString(),out,capacity,size);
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
}
