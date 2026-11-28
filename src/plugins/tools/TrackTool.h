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
    using Callbacks=Host;
    static const char* interfaceId() { return trackToolId; }
    virtual unsigned PLUGIN_API capabilities() = 0;
    virtual void PLUGIN_API attach(const Host*) = 0;
};
// Separate private interface so previously shipped components keep their ABI.
// UTF-8 requests and replies are borrowed only during the synchronous call.
inline constexpr Steinberg::TUID sectionToolId = INLINE_UID(0xe9ce6ae1,0x9aa94dd4,0xb762d7bd,0x95d24c2c);
inline constexpr unsigned guitarNotes=4;
inline constexpr unsigned splitNotes=8, globalScope=16, audioScope=32, motifNotes=64, voicingScope=128;
inline constexpr unsigned chordNotes=256, rhythmNotes=512, quantizeNotes=1024;
inline constexpr unsigned arpeggioNotes=2048, legatoNotes=4096;
inline constexpr unsigned practiceNotes=8192, transposeNotes=16384;
inline constexpr unsigned patternTools=transposeNotes|chordNotes|rhythmNotes|quantizeNotes|arpeggioNotes|legatoNotes;
using SectionReply=void (PLUGIN_API *)(void*,const char*);
struct SectionHost {
    void* context{};
    void (PLUGIN_API *request)(void*,const char*,void*,SectionReply){};
};
struct SectionTool : Steinberg::FUnknown {
    using Callbacks=SectionHost;
    static const char* interfaceId() { return sectionToolId; }
    virtual unsigned PLUGIN_API capabilities() = 0;
    virtual void PLUGIN_API attach(const SectionHost*) = 0;
};
template<class Processor, unsigned capabilitiesMask,class Interface=TrackTool>
class Connection final : public Interface {
public:
    explicit Connection(Processor& p) : processor(p) {}
    unsigned PLUGIN_API capabilities() override { return capabilitiesMask; }
    void PLUGIN_API attach(const typename Interface::Callbacks* host) override { processor.attachTool(host); }
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID id, void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        *out = nullptr;
        if (std::memcmp(id, Interface::interfaceId(), 16) && std::memcmp(id, Steinberg::FUnknown_iid, 16)) return Steinberg::kNoInterface;
        *out = static_cast<Interface*>(this);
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
