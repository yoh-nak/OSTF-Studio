#pragma once
#include <pluginterfaces/base/funknown.h>
#include <atomic>
#include <cstring>

namespace ostfstudio::tools {
// Studio preview binding. The public OSTF 6 native ABI has not been frozen.
// Calls are synchronous on the message thread. attach copies the callbacks.
// The host owns the context
// until after the editor and component have been destroyed.
inline constexpr Steinberg::TUID trackToolId = INLINE_UID(0x1285d9cd,0xb7f7428a,0x99a8310b,0x6d8844a2);
enum Capability : unsigned { scaleAudition = 1, selectedVelocity = 2 };
using MapVelocity = int (PLUGIN_API *)(const void*, double quartersFromMeterChange, int numerator, int denominator, int velocity);
struct Host {
    void* context{};
    int (PLUGIN_API *selection)(void*, Steinberg::uint64* revision){};
    bool (PLUGIN_API *apply)(void*, Steinberg::uint64 revision, const void*, MapVelocity){};
};
struct TrackTool : Steinberg::FUnknown {
    virtual unsigned PLUGIN_API capabilities() = 0;
    virtual void PLUGIN_API attach(const Host*) = 0;
};
template<class Processor, unsigned capabilitiesMask>
class Connection final : public TrackTool {
public:
    explicit Connection(Processor& p) : processor(p) {}
    unsigned PLUGIN_API capabilities() override { return capabilitiesMask; }
    void PLUGIN_API attach(const Host* host) override { processor.attachTool(host); }
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID id, void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        *out = nullptr;
        if (std::memcmp(id, trackToolId, 16) && std::memcmp(id, Steinberg::FUnknown_iid, 16)) return Steinberg::kNoInterface;
        *out = static_cast<TrackTool*>(this);
        addRef();
        return Steinberg::kResultOk;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return ++refs; }
    Steinberg::uint32 PLUGIN_API release() override {
        const auto left = --refs;
        if (!left) delete this;
        return left;
    }
private:
    Processor& processor;
    std::atomic<Steinberg::uint32> refs{1};
};
}
