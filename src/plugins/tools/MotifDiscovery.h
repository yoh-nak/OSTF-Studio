#pragma once
#include "../../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include <atomic>
namespace ostfstudio::tools {
// Application extension. A host must also provide Studio's selection and take-edit bridge.
inline constexpr auto motifOperation="org.ostf.studio.vary-motif";
namespace draft=ostf::tools::vst3_draft;
class MotifDiscovery final : public draft::IToolDiscovery {
public:
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        *out=nullptr;
        if (std::memcmp(id,draft::discovery_iid,16) && std::memcmp(id,Steinberg::FUnknown_iid,16)) return Steinberg::kNoInterface;
        *out=static_cast<draft::IToolDiscovery*>(this); addRef(); return Steinberg::kResultOk;
    }
    Steinberg::uint32 PLUGIN_API addRef() override {return ++refs;}
    Steinberg::uint32 PLUGIN_API release() override {auto left=--refs;if (!left) delete this;return left;}
    Steinberg::tresult PLUGIN_API getToolDescription(char* out,Steinberg::uint32 capacity,Steinberg::uint32* size) override {
        return draft::writeToolDescription(R"({"revisions":[1],"operations":[{"operation":"org.ostf.studio.vary-motif","target":"note-selection","requiredHostFeatures":["org.ostf.studio.section-tool","edit-transaction"]}]})",out,capacity,size);
    }
private:
    std::atomic<Steinberg::uint32> refs{1};
};
}
