// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <cstring>
#include <memory>

namespace ostfstudio::singing {
struct SdkTake {
    static constexpr size_t limit = 24 + 2 * 60 * 48000;
    juce::MemoryBlock state;
    juce::String label;
    double first{};
    size_t frames{};

    static std::shared_ptr<const SdkTake> decode(const void* data, size_t size, juce::String name) {
        if (!data || size < 26 || size > limit || std::memcmp(data,"OSTFPCM1",8)) return {};
        const auto* b = static_cast<const juce::uint8*>(data);
        const auto count = juce::ByteOrder::littleEndianInt(b+12);
        const auto start = juce::ByteOrder::littleEndianInt64(b+16);
        if (juce::ByteOrder::littleEndianInt(b+8)!=48000 || count!=(size-24)/2 || (size&1)
            || start > juce::uint64(2147483647)*48000-count) return {};
        auto result = std::make_shared<SdkTake>();
        result->state = juce::MemoryBlock(data,size);
        result->label = name.substring(0,128);
        result->first = double(start);
        result->frames = count;
        return result;
    }
    static std::shared_ptr<const SdkTake> read(const juce::File& file, const juce::String& name) {
        juce::MemoryBlock bytes;
        if (file.getSize() > juce::int64(limit) || !file.loadFileAsData(bytes)) return {};
        return decode(bytes.getData(),bytes.getSize(),name);
    }
    void play(juce::AudioBuffer<float>& buffer, double rate, juce::AudioPlayHead* head) const {
        // The caller cleared the buffer. No file, worker or state access on this path.
        if (!head || !(rate>0)) return;
        const auto pos = head->getPosition();
        if (!pos || !pos->getIsPlaying()) return;
        double start;
        if (auto samples=pos->getTimeInSamples()) start=double(*samples);
        else if (auto seconds=pos->getTimeInSeconds()) start=std::round(*seconds*rate);
        else return;
        const auto* pcm = static_cast<const juce::uint8*>(state.getData())+24;
        auto sample = [&](size_t i) {
            if (i>=frames) return 0;
            const int x = int(pcm[2*i])+256*int(pcm[2*i+1]);
            return x>=32768 ? x-65536 : x;
        };
        for (int i=0;i<buffer.getNumSamples();++i) {
            const double t=(start+i)*48000./rate-first;
            if (!(t>=0 && t<double(frames))) continue;
            const size_t index=size_t(t);
            const double a=sample(index);
            const float value=float((a+(sample(index+1)-a)*(t-double(index)))/32768.);
            for (int ch=0;ch<buffer.getNumChannels();++ch) buffer.setSample(ch,i,value);
        }
    }
};

// Only locally configured tools are executable. Imported scores cannot specify commands.
inline juce::StringArray sdkScoreVoices(const juce::MemoryBlock& raw) {
    juce::StringArray ids;
    if (!raw.getSize() || raw.getSize()>1048576) return ids;
    const auto score=juce::JSON::parse(raw.toString());
    if (score["format"].toString()!="OSTF") return ids;
    const auto voices=score["lyrics"]["voices"];
    if (auto* list=voices.getArray()) {
        for (const auto& voice:*list) {
            const auto value=voice["id"];
            const auto id=value.toString();
            if (!value.isString() || id.isEmpty() || ids.contains(id)) return {};
            ids.add(id);
        }
    }
    return ids;
}

struct SdkJob {
    juce::TemporaryFile input{".ostf"}, output{".ostfpcm"};
    juce::ChildProcess child;
    juce::String label, error;
    int generation{};
    ~SdkJob() { if (child.isRunning()) child.kill(); }
    bool start(const juce::MemoryBlock& score, const juce::String& voice,
               const juce::String& profile, int revision) {
        auto python=juce::SystemStats::getEnvironmentVariable("OSTF_SINGING_PYTHON",{});
        auto root=juce::SystemStats::getEnvironmentVariable("OSTF_SINGING_SDK",{});
        if (!juce::File::isAbsolutePath(python) || !juce::File(python).existsAsFile()) {
            error="Set OSTF_SINGING_PYTHON to a trusted Python executable and restart the host.";
            return false;
        }
        if (!juce::File::isAbsolutePath(root) || !juce::File(root).getChildFile(
                "examples/sdk/offline-singing/clap/render_voice.py").existsAsFile()) {
            error="Set OSTF_SINGING_SDK to the SDK source folder containing render_voice.py.";
            return false;
        }
        error="Unsupported voice ID or singer profile.";
        if (voice.isEmpty() || voice.length()>256
            || !voice.containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._:-")
            || (profile!="extended" && profile!="compact-wide")) return false;
        const auto script=juce::File(root).getChildFile("examples/sdk/offline-singing/clap/render_voice.py");
        error="Cannot prepare score. Check temporary storage and the 1 MiB limit.";
        if (!score.getSize() || score.getSize()>1048576
            || !input.getFile().replaceWithData(score.getData(),score.getSize())) return false;
        generation=revision;
        label=voice+" / "+profile;
        if (!child.start(juce::StringArray{python,"-I","-B","-X","utf8",script.getFullPathName(),
            "--score",input.getFile().getFullPathName(),"--voice="+voice,"--singer="+profile,
            "--output",output.getFile().getFullPathName()})) {
            error="Cannot launch the SDK singing worker.";
            return false;
        }
        error.clear();
        return true;
    }
};
}
