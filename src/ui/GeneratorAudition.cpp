#include "ui/GeneratorAudition.h"
#include <GMPreviewData.h>
#define TSF_STATIC
#define TSF_IMPLEMENTATION
#include "tsf.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace ostfstudio::projectgenerator {
using namespace juce;
namespace {
struct PreviewTime {
    TempoMap clock;
    int first = 0, last = 0;
    double speed = 1.;

    PreviewTime(const var& score, int section, double bpm) : clock{int(score["ppq"])} {
        const auto timeline = score["timeline"];
        const auto tempos = timeline["tempoChanges"];
        if (const auto* items = tempos.getArray()) for (const auto& time : *items)
            if (!clock.append(int64(time["at"]),double(time["bpm"]))) return;
        if (clock.empty()) return;
        const auto sections = timeline["sections"];
        if (isPositiveAndBelow(section,sections.size())) {
            first = int(sections[section]["start"]);
            last = first + int(sections[section]["duration"]);
        } else last = int(timeline["duration"]);
        if (bpm > 0.) speed = clock.bpmAt(0) / bpm;
    }

    double seconds(int tick) const { return speed * (clock.secondsAt(tick)-clock.secondsAt(first)); }
};

int pitchClass(const var& spelling) {
    const auto step = spelling["step"].toString();
    const auto natural = step.isEmpty() ? -1 : String("C D EF G A B").indexOfChar(step[0]);
    return natural < 0 ? -1 : (natural + int(spelling["alter"]) + 12) % 12;
}

void addNote(AuditionPlan& plan, const PreviewTime& time, int part, int pitch, int velocity, int start, int end) {
    const int on = jmax(time.first,start), off = jmin(time.last,end);
    if (pitch < 0 || pitch > 127 || velocity < 1 || end <= on || off <= on) return;
    plan.events.push_back({time.seconds(on),part,pitch,jmin(127,velocity),AuditionEvent::attack});
    plan.events.push_back({time.seconds(off),part,pitch,0,AuditionEvent::release});
}

AuditionPlan finish(AuditionPlan plan, const PreviewTime& time) {
    plan.clock = time.clock;
    plan.firstTick = time.first;
    plan.lastTick = jmax(time.first,time.last);
    plan.speed = time.speed;
    if (time.last > time.first) plan.durationMs = roundToInt(1000. * time.seconds(time.last));
    std::stable_sort(plan.events.begin(),plan.events.end(),[](const auto& a,const auto& b) {
        if (a.seconds != b.seconds) return a.seconds < b.seconds;
        return a.kind < b.kind;
    });
    return plan;
}
}

double AuditionPlan::tickAt(double elapsedSeconds) const {
    return jlimit(double(firstTick),double(lastTick),
                  clock.tickAt(clock.secondsAt(firstTick) + elapsedSeconds / speed));
}

AuditionPlan chordAudition(const MemoryBlock& bytes, int section, double bpm) {
    const auto score = JSON::parse(bytes.toString());
    const PreviewTime time(score,section,bpm);
    AuditionPlan plan{{{0.,0,0,0,AuditionEvent::program},{0.,1,32,0,AuditionEvent::program}},{false,false}};
    const auto chords = score["harmony"]["chords"];
    if (const auto* items = chords.getArray()) for (const auto& chord : *items) {
        const int start = int(chord["start"]), end = start + int(chord["duration"]);
        const int root = pitchClass(chord["root"]), bass = pitchClass(chord["bass"]);
        const auto intervals = chord["intervals"];
        if (root < 0 || !intervals.isArray()) continue;
        addNote(plan,time,1,36 + (bass < 0 ? root : bass),73,start,end);
        for (const auto& interval : *intervals.getArray())
            addNote(plan,time,0,48 + root + int(interval),64,start,end);
    }
    return finish(std::move(plan),time);
}

AuditionPlan songAudition(const MemoryBlock& bytes, double bpm) {
    const auto score = JSON::parse(bytes.toString());
    const PreviewTime time(score,-1,bpm);
    AuditionPlan plan;
    std::map<String,int> pitches;
    const auto slots = score["soundSlots"];
    if (const auto* items = slots.getArray()) for (const auto& slot : *items)
        if (slot["midiMapping"]["note"].isInt()) pitches.emplace(slot["id"].toString(),int(slot["midiMapping"]["note"]));
    const auto tracks = score["tracks"];
    if (const auto* items = tracks.getArray()) for (const auto& track : *items) {
        if (!bool(track.getProperty("enabled",true))) continue;
        const int part = int(plan.drums.size());
        const bool drum = track["trackType"] == "drum";
        plan.drums.push_back(drum);
        const auto clips = track["clips"];
        if (const auto* regions = clips.getArray()) for (const auto& clip : *regions) {
            if (!bool(clip.getProperty("enabled",true))) continue;
            const int first = int(clip["start"]);
            const auto midi = clip["midiEvents"];
            if (const auto* messages = midi.getArray()) for (const auto& item : *messages)
                if (item["type"] == "programChange" && item["program"].isInt())
                    plan.events.push_back({time.seconds(jlimit(0,time.last,first + int(item["start"]))),part,
                                           jlimit(0,127,int(item["program"])),0,AuditionEvent::program});
            const auto notes = clip["notes"];
            if (const auto* events = notes.getArray()) for (const auto& note : *events) {
                if (!bool(note.getProperty("enabled",true))) continue;
                const auto mapped = pitches.find(note["soundSlotId"].toString());
                const int pitch = note["pitch"].isInt() ? int(note["pitch"]) : mapped == pitches.end() ? -1 : mapped->second;
                const int start = first + int(note["start"]);
                addNote(plan,time,part,pitch,int(note.getProperty("velocity",80)),start,start + int(note["duration"]));
            }
        }
    }
    return finish(std::move(plan),time);
}

struct GeneratorAudition::Playback {
    std::unique_ptr<tsf,decltype(&tsf_close)> bank{nullptr,tsf_close};
    std::vector<float> stereo;
    std::vector<int64> frames;
    size_t next = 0;
    int64 position = 0, end = 0;
    double rate = 1.;
};

GeneratorAudition::GeneratorAudition() = default;
GeneratorAudition::~GeneratorAudition() { stop(); }

Result GeneratorAudition::play(AudioDeviceManager& output, AuditionPlan next) {
    stop();
    auto* device = output.getCurrentAudioDevice();
    if (!device || !device->isOpen() || device->getActiveOutputChannels().isZero())
        return Result::fail(TRANS("Select an audio output"));
    if (std::none_of(next.events.begin(),next.events.end(),[](const auto& event) { return event.kind == AuditionEvent::attack; }))
        return Result::fail(TRANS("There are no MIDI notes to audition."));
    plan = std::move(next);
    manager = &output;
    manager->addAudioCallback(this);
    if (isPlaying()) return Result::ok();
    stop();
    return Result::fail(TRANS("The built-in GM preview bank could not be opened."));
}

void GeneratorAudition::stop() {
    if (auto* output = std::exchange(manager,nullptr)) output->removeAudioCallback(this);
    audioDeviceStopped();
}
bool GeneratorAudition::isPlaying() const { return playing.load(std::memory_order_relaxed); }
double GeneratorAudition::currentTick() const { return plan.tickAt(elapsed.load(std::memory_order_relaxed)); }

void GeneratorAudition::audioDeviceAboutToStart(AudioIODevice* device) {
    auto prepared = std::make_unique<Playback>();
    auto& bank = prepared->bank;
    bank.reset(tsf_load_memory(GMPreviewData::StudioPreview_sf2,GMPreviewData::StudioPreview_sf2Size));
    if (!bank || !tsf_set_max_voices(bank.get(),128)) return;
    for (size_t i = 0; i < plan.drums.size(); ++i)
        if (!tsf_channel_set_presetnumber(bank.get(),int(i),0,plan.drums[i] ? 1 : 0)) return;
    const double rate = device->getCurrentSampleRate();
    prepared->rate = rate;
    elapsed.store(0.,std::memory_order_relaxed);
    tsf_set_output(bank.get(),TSF_STEREO_INTERLEAVED,roundToInt(rate),-15.f);
    prepared->stereo.resize(2 * size_t(jmax(1,device->getCurrentBufferSizeSamples())));
    for (const auto& event : plan.events) prepared->frames.push_back(std::llround(rate * event.seconds));
    prepared->end = std::llround(rate * (plan.durationMs / 1000. + .22));
    playback = std::move(prepared);
    playing.store(true,std::memory_order_relaxed);
}

void GeneratorAudition::audioDeviceStopped() {
    playing.store(false,std::memory_order_relaxed);
    playback.reset();
}

void GeneratorAudition::audioDeviceIOCallbackWithContext(const float* const*, int, float* const* outputs,
                                                        int count, int samples,const AudioIODeviceCallbackContext&) {
    for (int channel = 0; channel < count; ++channel)
        if (outputs[channel]) FloatVectorOperations::clear(outputs[channel],samples);
    if (!playback || !isPlaying() || count == 0) return;
    auto& p = *playback;
    const auto limit = jmin(p.end,p.position + samples);
    for (int offset = 0; p.position < limit;) {
        while (p.next < p.frames.size() && p.frames[p.next] <= p.position) {
            const auto& event = plan.events[p.next++];
            switch (event.kind) {
                case AuditionEvent::release: tsf_channel_note_off(p.bank.get(),event.part,event.value); break;
                case AuditionEvent::program:
                    tsf_channel_set_presetnumber(p.bank.get(),event.part,event.value,plan.drums[size_t(event.part)] ? 1 : 0);
                    break;
                case AuditionEvent::attack: tsf_channel_note_on(p.bank.get(),event.part,event.value,event.velocity/127.f); break;
            }
        }
        const auto next = p.next < p.frames.size() ? jmin(limit,p.frames[p.next]) : limit;
        const int block = int(jmin<int64>(next-p.position,int64(p.stereo.size()/2)));
        tsf_render_float(p.bank.get(),p.stereo.data(),block,0);
        for (int i = 0; i < block; ++i) {
            const auto left = p.stereo[size_t(i)*2], right = p.stereo[size_t(i)*2+1];
            if (outputs[0]) outputs[0][offset+i] = count == 1 ? (left+right)*.5f : left;
            if (count >= 2 && outputs[1]) outputs[1][offset+i] = right;
        }
        p.position += block;
        offset += block;
    }
    elapsed.store(double(p.position) / p.rate,std::memory_order_relaxed);
    if (p.position >= p.end) playing.store(false,std::memory_order_relaxed);
}
}
