#include "ui/MainComponent.h"
#include "ui/GlobalTimelineEdit.h"
#include "ui/ScoreDrumSlot.h"
#include "ui/AiGenerationControls.h"
#include "ui/ToolControlLookAndFeel.h"
#include "ui/GeneratorAudition.h"
#include "plugins/studio/HostAudio.h"
#include "BinaryData.h"
#include <span>
#include "plugins/tools/SectionPlan.h"
#include "ui/OptionalToolModule.h"
#include "plugins/tools/project-generator/Catalogue.h"
#define OSTF_NATIVE_TOOL 1
#include "plugins/tools/SelectionToolProcessor.h"

namespace {
using namespace juce;
using namespace ostfstudio::projectgenerator;
using ostfstudio::OstfpPreview;
using ostfstudio::tools::toolObject;
constexpr auto generatorTitle = "New Project Generator";
enum class Destination { templateOnly, chords, song };

constexpr std::array partRoles{"melody","harmony","rhythmGuitar","bass","drums","texture","percussion","strings","accents","arpeggio"};
constexpr std::array roleNames{"Lead melody","Chord accompaniment","Rhythm guitar","Bass","Main drum groove","Sustained texture",
                               "Secondary percussion","Countermelody","Ensemble accents","Arpeggio"};
constexpr std::array programs{80,0,27,33,0,89,0,48,61,81};

struct AuthoredPart {
    String name;
    int role = 0;
    int program = -1;
    String id;
    bool drum = false;
    String customRole;
};

struct AuthoredSection {
    int kind, bars;
    String name;
};

Result writeTemplate(const String& title, int genre, int mood, int bpm, int meterIndex, int key, bool minor,
                     const std::vector<AuthoredSection>& plan, const std::vector<int>& trackPlan,
                     const std::array<AuthoredPart,parts.size()>& choices, MemoryBlock& bytes,
                     const std::vector<AuthoredPart>& extra = {}) {
    auto score = JSON::parse(String::fromUTF8(BinaryData::NewProject_ostf, BinaryData::NewProject_ostfSize));
    const auto timing = meters[size_t(meterIndex)];
    const auto barTicks = int(score["ppq"]) * 4 * timing.numerator / timing.denominator;
    Array<var> sections, tracks;
    int start = 0;
    for (const auto& section : plan) {
        const auto duration = section.bars * barTicks;
        sections.add(toolObject({{"id","section-" + String(sections.size() + 1)}, {"name",section.name},
                                 {"role",sectionKinds[size_t(section.kind)].role}, {"start",start}, {"duration",duration}}));
        start += duration;
    }
    auto& timeline = *score["timeline"].getDynamicObject();
    timeline.setProperty("duration", start);
    timeline.setProperty("sections", sections);
    timeline.setProperty("meterChanges", Array<var>{toolObject({{"at",0},{"numerator",timing.numerator},{"denominator",timing.denominator}})});
    timeline.setProperty("tempoChanges", Array<var>{toolObject({{"at",0},{"bpm",bpm}})});

    const String tonic(roots[size_t(key)]);
    const auto mode = minor ? "minor" : "major";
    auto& song = *score["song"].getDynamicObject();
    song.setProperty("title", title);
    song.setProperty("genres", Array<var>{toolObject({{"id","template-genre"},{"name",genres[size_t(genre)].name}})});
    song.setProperty("moods", Array<var>{toolObject({{"id","template-mood"},{"name",moods[size_t(mood)]}})});
    song.setProperty("key", toolObject({{"state","tonal"},{"mode",mode},{"label",tonic + " " + mode},
        {"tonic",toolObject({{"step",tonic.substring(0,1)},{"alter",tonic.endsWith("#") ? 1 : tonic.endsWith("b") ? -1 : 0}})}}));

    constexpr std::array channels{1, 2, 3, 4, 10, 6, 10, 8, 9, 11};
    const auto append = [&](String id, const AuthoredPart& choice, bool drum, int channel) {
        const auto role = choice.customRole.isNotEmpty() ? choice.customRole : String(partRoles[size_t(choice.role)]);
        Array<var> clips;
        if (choice.program >= 0) {
            const auto patch = toolObject({{"id",id + "-program"}, {"type","programChange"},
                                           {"start",0}, {"program",choice.program}});
            clips.add(toolObject({{"id",id + "-setup"}, {"start",0}, {"duration",barTicks},
                                  {"notes",Array<var>{}}, {"midiEvents",Array<var>{patch}}}));
        }
        const auto midi = toolObject({{"mode","singleChannel"},{"channel",channel}});
        tracks.add(toolObject({{"id",id},{"name",choice.name},{"trackType",drum ? "drum" : "melodic"},
                               {"role",role},{"midi",midi},{"clips",clips}}));
        if (String(role) == "melody" && !song.hasProperty("primaryMelodyTrackId"))
            song.setProperty("primaryMelodyTrackId",id);
    };
    for (const auto index : trackPlan) {
        const auto which = size_t(index);
        append(parts[which].id,choices[which],String(parts[which].type) == "drum",channels[which]);
    }
    constexpr std::array additionalChannels{12,13,14,15,16,1,2,3,4,5,6,7,8,9,11};
    size_t pitched = 0;
    for (const auto& part : extra)
        append(part.id,part,part.drum,part.drum ? 10 : additionalChannels[pitched++ % additionalChannels.size()]);
    score.getDynamicObject()->setProperty("tracks", tracks);
    const auto json = JSON::toString(score, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    std::unique_ptr<OstfpPreview> checked;
    const auto status = ostfstudio::readOstfPreview(stream, checked);
    if (status.wasOk()) bytes = checked->sourceScore;
    return status;
}

constexpr auto compositionSchema = R"({"type":"object","additionalProperties":false,"required":["sections"],"properties":{
"sections":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["id","chords","parts"],"properties":{
"id":{"type":"string"},"chords":{"type":"array","items":{"type":"object","additionalProperties":false,"required":["symbol","steps"],"properties":{"symbol":{"type":"string"},"steps":{"type":"integer"}}}},"parts":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["id","bars","notes"],"properties":{
"id":{"type":"string"},"bars":{"type":"integer"},"notes":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["step","length","pitch","velocity"],"properties":{
"step":{"type":"integer"},"length":{"type":"integer"},"pitch":{"type":"integer"},"velocity":{"type":"integer"}}}}}}}}}}}})";

int stepsInBar(const var& score) {
    const auto meter = score["timeline"]["meterChanges"];
    if (meter.size() != 1 || int(meter[0]["at"]) != 0) return 0;
    const auto beats = int(meter[0]["numerator"]);
    const auto unit = int(meter[0]["denominator"]);
    return (unit == 4 || unit == 8) && beats >= 1 && beats <= 12 ? beats * 16 / unit : 0;
}

constexpr std::array partFunctions{
    "Lead theme and recurring motifs", "Chord voicings and comping", "Rhythmic strums and riffs",
    "Bass movement and chord foundations", "Main groove and section fills", "Sustained harmonic texture",
    "Secondary rhythm and accents", "Sustained lines and countermelody", "Short ensemble accents",
    "Arpeggios and counterlines"
};

String partFunction(const String& role) {
    for (size_t i = 0; i < partRoles.size(); ++i)
        if (role == partRoles[i]) return TRANS(partFunctions[i]);
    return {};
}

int pitchClass(const var& spelling) {
    const auto step = spelling["step"].toString();
    const int natural = step.isNotEmpty() ? String("C D EF G A B").indexOfChar(step[0]) : -1;
    return natural < 0 ? -1 : (natural + int(spelling["alter"]) + 12) % 12;
}

struct LocalArrangement { int focus, density, take; };

Array<var> sketchNotes(const var& track, const var& chords, const var& section,
                       int stepTicks, int barSteps, int meterUnit, LocalArrangement options, const String& genre) {
    Array<var> notes;
    const int first = int(section["start"]), duration = int(section["duration"]);
    const auto part = track["role"].toString();
    const auto role = section["role"].toString();
    const bool strong = role == "chorus" || role == "drop" || role == "hook" || role == "reprise";
    const bool quiet = role == "intro" || role == "outro" || role == "breakdown";
    const bool compound = meterUnit == 8 && barSteps % 6 == 0;
    const int pulse = compound ? 6 : 4;
    const bool trap = genre == "Trap";
    const bool halfTime = trap || genre == "Hip-hop" || genre == "Ambient" || genre == "Lo-fi";
    const bool fourOnTheFloor = genre == "Disco" || genre == "Techno" || genre == "Trance" || genre == "House";
    const int variation = options.take % 7;
    const int strength = (strong ? 88 : quiet ? 60 : 73) + (options.focus == 3 ? 6 : 0);
    const auto add = [&](int at,int length,int pitch,int velocity) {
        if (at < 0 || at >= duration || length < 1) return;
        notes.add(toolObject({{"start",at},{"duration",jmin(length,duration-at)},{"pitch",pitch},
                              {"velocity",jlimit(1,127,velocity)}}));
    };
    if (track["trackType"].toString() == "drum") {
        const int bar = stepTicks * barSteps, beat = stepTicks * pulse;
        for (int at = 0; at < duration; at += bar) {
            const int patternBar = at / bar;
            for (int beatAt = 0, beatIndex = 0; beatAt < bar; beatAt += beat, ++beatIndex) {
                const bool downbeat = beatIndex == 0;
                const int tick = at + beatAt;
                if (part == "percussion") {
                    if ((beatIndex + variation) % 2 != 0 || strong)
                        add(tick + beat/2,stepTicks,70 + variation%2,strength-16);
                } else {
                    if (fourOnTheFloor || downbeat || (beatIndex + variation) % 4 == 2 || (options.focus == 3 && strong))
                        add(tick,stepTicks,36,strength+5);
                    if (halfTime ? beatIndex == 2 : beatIndex % 2 != 0) add(tick,stepTicks,38,strength);
                    add(tick,stepTicks,42,strength-18);
                    if (trap && strong && beatIndex % 2 != 0) {
                        add(tick + beat/3,stepTicks/2,42,strength-24);
                        add(tick + 2*beat/3,stepTicks/2,42,strength-18);
                    } else if (options.density == 3 || (strong && options.density > 1))
                        add(tick + beat/2,stepTicks,patternBar % 4 == 3 ? 46 : 42,strength-22);
                }
            }
        }
        return notes;
    }
    for (const auto& chord : *chords.getArray()) {
        const int start = int(chord["start"]), end = start + int(chord["duration"]);
        const int at = jmax(start,first), last = jmin(end,first+duration);
        const auto* intervals = chord["intervals"].getArray();
        const int root = pitchClass(chord["root"]);
        if (root < 0 || !intervals || intervals->isEmpty() || last <= at) continue;
        const int span = last-at;
        const auto tone = [&](int octave,int degree) {
            const int pitch = octave + root + int((*intervals)[degree % intervals->size()]);
            return jlimit(0,127,pitch);
        };
        const int phase = (at-first) / (stepTicks*pulse);
        const int rhythm = stepTicks * (options.density == 1 || quiet ? pulse*2 : options.density == 3 ? pulse/2 : pulse);
        if (part == "bass") {
            const int bass = pitchClass(chord["bass"]);
            for (int offset = 0; offset < span; offset += rhythm)
                add(at-first+offset,jmin(span-offset,rhythm*7/8),offset == 0 && bass >= 0 ? 36+bass
                    : tone(36,offset == 0 ? 0 : (offset/rhythm+variation)%3),strength-2);
        } else if (part == "melody" || part == "arpeggio") {
            for (int offset = part == "arpeggio" ? jmin(stepTicks,span-1) : 0; offset < span; offset += rhythm) {
                const int motif[] {0,2,1,2,0,1,2};
                const int index = (phase+offset/rhythm+variation) % int(std::size(motif));
                add(at-first+offset,jmin(span-offset,rhythm*3/4),tone(part == "melody" ? 60 : 72,motif[index]),
                    strength + (part == "melody" && options.focus == 2 ? 12 : -4));
            }
        } else if (part == "texture" || part == "strings") {
            const int voices = part == "texture" || options.focus == 4 ? 3 : 2;
            for (int degree = 0; degree < jmin(voices,intervals->size()); ++degree)
                add(at-first,span,tone(part == "strings" ? 60 : 48,degree),strength-23);
        } else {
            const int stride = (part == "accents" || quiet) ? span : rhythm;
            for (int offset = 0; offset < span; offset += stride)
                for (int degree = 0; degree < jmin(options.density == 1 ? 2 : 3,intervals->size()); ++degree)
                    add(at-first+offset,jmin(span-offset,jmax(1,stride*(part == "harmony" ? 3 : 1)/4)),
                        tone(part == "accents" ? 60 : 48,degree),strength-(part == "rhythmGuitar" ? 10 : 14));
        }
    }
    return notes;
}

struct DraftScope {
    bool keepPerformances = false;
    StringArray excludedTracks;
};

bool acceptsMidi(const var& track, const DraftScope& scope) {
    return (track["trackType"] == "melodic" || track["trackType"] == "drum")
        && track["clips"].isArray() && !scope.excludedTracks.contains(track["id"].toString());
}

bool acceptsDraft(const var& track, const var& section, const DraftScope& scope) {
    if (!acceptsMidi(track,scope)) return false;
    if (!scope.keepPerformances) return true;
    const int start = int(section["start"]), end = start + int(section["duration"]);
    const auto clips = track["clips"];
    for (const auto& clip : *clips.getArray()) {
        const int clipStart = int(clip["start"]), clipEnd = clipStart + int(clip["duration"]);
        if (start >= clipEnd || end <= clipStart) continue;
        if (clip["notes"].size() > 0) return false;
        const auto events = clip["midiEvents"];
        if (const auto* list = events.getArray())
            for (const auto& entry : *list)
                if (entry["type"] != "programChange") return false;
    }
    return true;
}

String compositionPrompt(const var& score, const String& brief, bool wholeSong, const DraftScope& scope = {}) {
    Array<var> tracks;
    const auto sections = score["timeline"]["sections"];
    if (wholeSong)
        for (const auto& track : *score["tracks"].getArray()) {
            if (!acceptsMidi(track,scope)) continue;
            Array<var> available;
            for (const auto& section : *sections.getArray())
                if (acceptsDraft(track,section,scope)) available.add(section["id"]);
            if (!available.isEmpty()) tracks.add(toolObject({{"id",track["id"]},{"role",track["role"]},{"name",track["name"]},
                {"type",track["trackType"]},{"function",partFunction(track["role"].toString())},{"availableSections",available}}));
        }
    const auto chords = score["harmony"]["chords"];
    const auto context = toolObject({{"title",score["song"]["title"]},{"key",score["song"]["key"]["label"]},
        {"genres",score["song"]["genres"]},{"moods",score["song"]["moods"]},{"stepsPerBar",stepsInBar(score)},
        {"tickPerStep",int(score["ppq"])/4},{"timeline",score["timeline"]},{"tracks",tracks},
        {"existingChords",chords}});
    const String instructions = wholeSong
        ? "Compose a complete MIDI arrangement for this fixed template. Include contrasting section energy and a recognizable lead motif. "
          "Use parts with exact track IDs and only their availableSections. Omit resting parts and make each listed track play somewhere. Each part is a repeating phrase of 1 to 4 bars. "
          "Use up to 32 notes per phrase. A note has a zero-based sixteenth-note step, positive length in sixteenths, MIDI pitch and velocity. "
          "Stay inside the phrase. Use General MIDI drum pitches for drum parts. Fit pitched parts to the chords. "
          "If existingChords is non-empty, honor it and return empty chords arrays."
        : "Compose only a chord progression for this fixed template. Use existingChords as reference when asked "
          "to revise an existing draft. For a targeted change, keep the other sections' harmony. Return empty parts arrays.";
    return instructions + "\nReturn every section in the supplied order and use its exact ID. "
        "When supplying harmony, return consecutive {symbol, steps} spans, measured in sixteenth notes. "
        "Their durations must sum to the section duration divided by tickPerStep. Use a musical mix of holds across bars and "
        "changes inside bars. For example in 4/4, 24 steps holds for a bar and a half, and 8 steps lasts half a bar. "
        "Use changing harmonic rhythm across sections and make cadences intentional, unless the brief asks for a fixed rhythm. "
        "Never exceed the section length. Use Studio chord symbols such as C, Am7, F#dim or G7(b9). Use supported qualities: major (no suffix), m, 5, dim, aug, sus2, sus4, 6, m6, 7, maj7, m7, m7b5, dim7, 9, maj9, m9, add9, 11, 13, 7(b9). Make phrase endings intentional. "
        "Only propose music. The host owns titles, timing, structure and track settings.\nTemplate:\n"
        + JSON::toString(context, true) + "\nMusical brief:\n" + brief;
}

struct ChordSpan {
    String symbol;
    int steps;
};

std::optional<std::vector<ChordSpan>> readChordSpans(const var& sequence,int sectionSteps,int barSteps) {
    if (!sequence.isArray() || sequence.size() < 1 || sequence.size() > sectionSteps) return {};
    const auto first = sequence[0];
    const bool timed = first.isObject() || first.toString().containsChar('@');
    const int count = timed ? sequence.size() : sectionSteps / barSteps;
    if (!timed && sequence.size() > count) return {};
    std::vector<ChordSpan> spans;
    int remaining = sectionSteps;
    for (int i = 0; i < count; ++i) {
        const auto entry = sequence[i % sequence.size()];
        auto symbol = entry.isObject() ? entry["symbol"].toString() : entry.toString();
        int steps = barSteps;
        if (entry.isObject()) {
            if (!timed || !entry["symbol"].isString() || !integerIn(entry["steps"],1,remaining)) return {};
            steps = int(entry["steps"]);
        } else if (symbol.containsChar('@')) {
            const auto length = symbol.fromLastOccurrenceOf("@",false,false);
            if (!timed || length.isEmpty() || length.length() > 4 || !length.containsOnly("0123456789")) return {};
            steps = length.getIntValue();
            symbol = symbol.upToFirstOccurrenceOf("@",false,false);
        } else if (!entry.isString() || timed) return {};
        symbol = symbol.trim();
        if (symbol.isEmpty() || symbol.length() > 24 || steps < 1 || steps > remaining) return {};
        if (!spans.empty() && spans.back().symbol == symbol) spans.back().steps += steps;
        else spans.push_back({symbol,steps});
        remaining -= steps;
    }
    if (remaining != 0) return {};
    return spans;
}

Result writeComposition(const MemoryBlock& before, const var& response, bool wholeSong, MemoryBlock& output,
                        const var& draftChords = {}, std::optional<LocalArrangement> local = {}, const DraftScope& scope = {}) {
    auto score = JSON::parse(before.toString());
    const auto sections = score["timeline"]["sections"];
    const auto planned = response["sections"];
    auto tracks = score["tracks"];
    const auto stepTicks = int(score["ppq"]) / 4;
    const auto barTicks = stepsInBar(score) * stepTicks;
    const auto invalid = [] { return Result::fail(TRANS("The AI proposal did not match the template.")); };
    if (!sections.isArray() || sections.size() == 0 || !tracks.isArray() || tracks.size() == 0
        || (!local && (!planned.isArray() || planned.size() != sections.size())) || barTicks <= 0) return invalid();

    if (wholeSong && draftChords.isArray())
        score["harmony"].getDynamicObject()->setProperty("chords",draftChords);
    const bool keepChords = wholeSong && score["harmony"]["chords"].size() > 0;
    if (local && !keepChords) return invalid();
    const auto noteProperties = [&](const var& track, int pitch) {
        return track["trackType"] == "drum"
            ? toolObject({{"soundSlotId",ostfstudio::ensureScoreDrumSlot(score,track,pitch)}})
            : toolObject({{"pitch",pitch}});
    };
    const auto genres = score["song"]["genres"];
    const auto genreName = genres.isArray() && genres.size() > 0 ? genres[0]["name"].toString() : String{};
    Array<var> chords;
    StringArray writtenTracks, expectedTracks;
    if (wholeSong && !scope.keepPerformances) {
        for (auto& track : *tracks.getArray()) {
            auto clips = track["clips"];
            if (!clips.isArray()) return invalid();
            for (int j = clips.size(); --j >= 0;)
                if (clips[j]["id"].toString().startsWith("generator-music-")) clips.getArray()->remove(j);
        }
    }
    for (int index = 0; index < sections.size(); ++index) {
        const auto section = sections[index];
        const int start = int(section["start"]), duration = int(section["duration"]);
        const int bars = duration / barTicks;
        const auto suffix = String(index + 1);
        const auto clipFor = [&](const var& track) {
            return "generator-music-" + (scope.keepPerformances ? Uuid().toString() : track["id"].toString() + "-" + suffix);
        };
        if (wholeSong) for (const auto& track : *tracks.getArray())
            if (acceptsDraft(track,section,scope)) expectedTracks.addIfNotAlreadyThere(track["id"].toString());
        if (local) {
            if (duration <= 0 || duration % barTicks != 0) return invalid();
            for (auto& track : *tracks.getArray()) {
                if (!acceptsDraft(track,section,scope)) continue;
                auto notes = sketchNotes(track,score["harmony"]["chords"],section,stepTicks,stepsInBar(score),int(score["timeline"]["meterChanges"][0]["denominator"]),*local,genreName);
                if (notes.isEmpty()) continue;
                const auto id = track["id"].toString();
                const auto clipId = clipFor(track);
                for (int i = 0; i < notes.size(); ++i) {
                    auto& note = notes.getReference(i);
                    auto* node = note.getDynamicObject();
                    node->setProperty("id",clipId + "-note-" + String(i+1));
                    if (track["trackType"] == "drum") {
                        node->setProperty("soundSlotId",ostfstudio::ensureScoreDrumSlot(score,track,int(note["pitch"])));
                        node->removeProperty("pitch");
                    }
                }
                auto clips = track["clips"];
                clips.getArray()->add(toolObject({{"id",clipId},{"start",start},{"duration",duration},{"notes",notes}}));
                writtenTracks.addIfNotAlreadyThere(id);
            }
            continue;
        }
        const auto proposal = planned[index];
        const auto cycle = proposal["chords"];
        const auto performances = proposal["parts"];
        if (proposal["id"] != section["id"] || !cycle.isArray() || !performances.isArray()
            || bars < 1 || (!scope.keepPerformances && bars > maxSections) || duration % barTicks != 0
            || (!wholeSong && performances.size() > 0) || performances.size() > tracks.size()) return invalid();
        if (!keepChords) {
            const auto spans = readChordSpans(cycle,duration / stepTicks,stepsInBar(score));
            if (!spans) return Result::fail(TRANS("Chord durations must fill the section.") + " / " + section["name"].toString());
            int at = start;
            for (const auto& span : *spans) {
                const int ticks = span.steps * stepTicks;
                auto event = toolObject({{"id","generator-chord-" + suffix + "-" + String(at - start + 1)},
                    {"start",at},{"duration",ticks}});
                if (const auto edit = ostfstudio::editChordSymbol(event,span.symbol); edit.failed())
                    return Result::fail(TRANS("Unsupported chord symbol") + " / " + section["name"].toString() + " / " + span.symbol);
                chords.add(event);
                at += ticks;
            }
        }
        StringArray sectionTracks;
        for (const auto& performance : *performances.getArray()) {
            const auto id = performance["id"].toString();
            auto dest = std::find_if(tracks.getArray()->begin(), tracks.getArray()->end(),
                                     [&](const auto& track) { return track["id"] == id; });
            const auto list = performance["notes"];
            if (dest == tracks.getArray()->end() || sectionTracks.contains(id) || !acceptsDraft(*dest,section,scope)
                || !integerIn(performance["bars"], 1, std::min(4, bars))
                || !list.isArray() || list.size() < 1 || list.size() > 32) return invalid();
            const int phraseSteps = int(performance["bars"]) * stepsInBar(score);
            for (const auto& note : *list.getArray()) {
                if (!integerIn(note["step"],0,phraseSteps - 1)
                    || !integerIn(note["length"],1,phraseSteps - int(note["step"]))
                    || !integerIn(note["pitch"],0,127) || !integerIn(note["velocity"],1,127)) return invalid();
            }
            const auto clipId = clipFor(*dest);
            Array<var> notes;
            for (int base = 0; base < duration; base += phraseSteps * stepTicks) {
                for (const auto& note : *list.getArray()) {
                    const int at = base + int(note["step"]) * stepTicks;
                    if (at >= duration) continue;
                    auto event = noteProperties(*dest,int(note["pitch"]));
                    auto* node = event.getDynamicObject();
                    node->setProperty("id",clipId + "-note-" + String(notes.size() + 1));
                    node->setProperty("start",at);
                    node->setProperty("duration",std::min(duration - at, int(note["length"]) * stepTicks));
                    node->setProperty("velocity",note["velocity"]);
                    notes.add(std::move(event));
                }
            }
            auto clips = (*dest)["clips"];
            clips.getArray()->add(toolObject({{"id",clipId},{"start",start},{"duration",duration},{"notes",notes}}));
            sectionTracks.add(id);
            writtenTracks.addIfNotAlreadyThere(id);
        }
    }
    if (wholeSong && writtenTracks.isEmpty())
        return Result::fail(TRANS("No new MIDI parts could be drafted in the available sections."));
    if (wholeSong && !scope.keepPerformances && writtenTracks.size() != expectedTracks.size()) return invalid();
    if (!keepChords) score["harmony"].getDynamicObject()->setProperty("chords", chords);
    auto document = score["document"];
    if (auto* metadata = document.getDynamicObject()) {
        metadata->setProperty("parents", Array<var>{toolObject({{"documentId",document["id"]},
            {"revisionId",document["revisionId"]},{"sha256",SHA256(before).toHexString()}})});
        metadata->setProperty("revisionId", "studio-" + Uuid().toString());
        metadata->setProperty("modifiedBy", toolObject({{"name","OSTF Studio"}}));
    }
    const auto json = JSON::toString(score, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    std::unique_ptr<OstfpPreview> checked;
    const auto result = ostfstudio::readOstfPreview(stream, checked);
    if (result.wasOk()) output = checked->sourceScore;
    return result;
}

Array<var> chordPatterns(const MemoryBlock& bytes) {
    const auto score = JSON::parse(bytes.toString());
    const auto sections = score["timeline"]["sections"];
    const auto chords = score["harmony"]["chords"];
    const auto stepTicks = int(score["ppq"]) / 4;
    const auto ticks = stepsInBar(score) * stepTicks;
    Array<var> rows;
    for (int i = 0; i < sections.size(); ++i) {
        const auto section = sections[i];
        const auto start = int(section["start"]);
        const auto duration = int(section["duration"]);
        const auto end = start + duration;
        Array<var> cells,timed;
        std::vector<std::pair<int,int>> spans;
        StringArray labels;
        bool offBar = false;
        if (ticks > 0 && chords.isArray()) for (const auto& chord : *chords.getArray()) {
            const int chordStart = int(chord["start"]), chordEnd = chordStart + int(chord["duration"]);
            if (chordStart >= end) break;
            const int first = jmax(start,chordStart), last = jmin(end,chordEnd);
            if (last <= first) continue;
            const auto label = chord["label"].toString();
            spans.emplace_back(first,last);
            labels.add(label);
            timed.add(label + "@" + String((last - first) / stepTicks));
            offBar |= (first-start) % ticks != 0 || (last-start) % ticks != 0;
        }
        const int bars = ticks > 0 ? duration / ticks : 0;
        size_t cursor = 0;
        for (int bar = 0; bar < bars; ++bar) {
            const int at = start + bar * ticks;
            while (cursor < spans.size() && spans[cursor].second <= at) ++cursor;
            StringArray symbols;
            for (size_t j = cursor; j < spans.size() && spans[j].first < at + ticks; ++j)
                symbols.add(labels[int(j)]);
            cells.add(symbols.joinIntoString(" / "));
        }
        rows.add(toolObject({{"id",section["id"]},{"name",section["name"]},{"role",section["role"]},
            {"first",ticks > 0 ? start / ticks + 1 : 0},{"bars",bars},
            {"chords",offBar ? timed : cells},{"barCells",cells},{"parts",Array<var>{}}}));
    }
    return rows;
}

using Degrees = std::array<int,4>;
enum class ChordColour { triads, power, sevenths, suspended, blues };
struct HarmonyProfile {
    ChordColour colour;
    std::array<Degrees,3> patterns;
};
constexpr std::array harmonyProfiles{
    HarmonyProfile{ChordColour::triads,    {{{0,4,5,3},{0,5,3,4},{3,4,2,5}}}}, // Pop
    HarmonyProfile{ChordColour::power,     {{{0,3,4,0},{0,6,3,4},{5,3,0,4}}}}, // Rock
    HarmonyProfile{ChordColour::suspended, {{{0,5,2,6},{5,3,0,6},{0,6,5,6}}}}, // Electronic
    HarmonyProfile{ChordColour::sevenths,  {{{1,4,0,5},{0,5,1,4},{2,5,1,4}}}}, // Jazz
    HarmonyProfile{ChordColour::triads,    {{{0,3,0,4},{0,2,3,4},{5,3,1,4}}}}, // Acoustic
    HarmonyProfile{ChordColour::triads,    {{{3,4,2,5},{0,4,5,2},{1,4,0,5}}}}, // J-Pop
    HarmonyProfile{ChordColour::power,     {{{0,5,6,0},{0,1,5,6},{0,6,5,4}}}}, // Metal
    HarmonyProfile{ChordColour::suspended, {{{0,5,3,6},{0,3,5,3},{5,6,0,0}}}}, // House
    HarmonyProfile{ChordColour::sevenths,  {{{0,0,3,3},{5,5,2,4},{0,6,5,6}}}}, // Hip-hop
    HarmonyProfile{ChordColour::sevenths,  {{{0,5,1,4},{2,5,1,4},{3,2,5,1}}}}, // R&B
    HarmonyProfile{ChordColour::blues,     {{{0,0,3,0},{0,3,0,0},{0,0,3,4}}}}, // Blues
    HarmonyProfile{ChordColour::sevenths,  {{{0,2,1,4},{1,4,2,5},{0,5,1,4}}}}, // Bossa nova
    HarmonyProfile{ChordColour::triads,    {{{0,4,0,3},{0,3,4,3},{5,3,0,4}}}}, // Reggae
    HarmonyProfile{ChordColour::blues,     {{{0,0,0,3},{0,3,0,4},{1,1,4,4}}}}, // Funk
    HarmonyProfile{ChordColour::suspended, {{{0,0,5,3},{0,6,3,3},{5,5,2,0}}}}, // Ambient
    HarmonyProfile{ChordColour::triads,    {{{0,5,3,4},{0,2,5,4},{0,6,5,4}}}}, // Classical / Cinematic
    HarmonyProfile{ChordColour::triads,    {{{0,3,4,0},{0,4,5,3},{1,3,4,0}}}}, // Country
    HarmonyProfile{ChordColour::sevenths,  {{{0,3,4,0},{1,4,0,5},{0,5,3,4}}}}, // Latin
    HarmonyProfile{ChordColour::suspended, {{{0,6,5,6},{0,5,2,6},{0,3,6,5}}}}, // Drum & Bass
    HarmonyProfile{ChordColour::sevenths,  {{{0,2,1,4},{0,5,3,4},{2,5,1,4}}}}, // Lo-fi
    HarmonyProfile{ChordColour::sevenths, {{{0,5,1,4},{3,4,2,5},{2,5,1,4}}}},
    HarmonyProfile{ChordColour::sevenths, {{{5,3,0,4},{0,2,5,3},{3,1,5,4}}}},
    HarmonyProfile{ChordColour::sevenths, {{{0,2,5,1},{3,2,5,1},{2,5,1,4}}}},
    HarmonyProfile{ChordColour::sevenths, {{{0,3,0,4},{1,4,0,5},{3,3,1,4}}}},
    HarmonyProfile{ChordColour::sevenths, {{{0,5,1,4},{5,1,3,4},{3,4,2,5}}}},
    HarmonyProfile{ChordColour::suspended, {{{0,0,3,0},{0,0,6,0},{0,5,0,6}}}},
    HarmonyProfile{ChordColour::suspended, {{{0,5,3,6},{5,6,0,3},{0,3,2,6}}}},
    HarmonyProfile{ChordColour::triads, {{{0,0,5,6},{0,2,5,0},{0,3,5,6}}}}
};
static_assert(harmonyProfiles.size() == genres.size());

std::optional<size_t> genreIndex(String name) {
    name = name.trim();
    if (name.equalsIgnoreCase("R&B") || name.equalsIgnoreCase("RnB") || name.equalsIgnoreCase("Soul"))
        name = "R&B / Soul";
    if (name.equalsIgnoreCase("Hip Hop")) name = "Hip-hop";
    if (name.equalsIgnoreCase("Drum and Bass") || name.equalsIgnoreCase("DnB")) name = "Drum & Bass";
    if (name.equalsIgnoreCase("Lofi")) name = "Lo-fi";
    for (size_t i = 0; i < genres.size(); ++i)
        if (name.equalsIgnoreCase(genres[i].name) || name.equalsIgnoreCase(TRANS(genres[i].name))) return i;
    return {};
}

String genreDisplay(const String& name) {
    const auto index = genreIndex(name);
    return index ? TRANS(genres[*index].name) : name;
}

Array<var> localPattern(const var& score, const var& section, int variation) {
    const auto song = score["song"];
    const auto tonic = song["key"]["tonic"];
    const auto step = tonic["step"].toString();
    const auto natural = step.isNotEmpty() ? String("C D EF G A B").indexOfChar(step[0]) : 0;
    const int key = jmax(0,natural) + int(tonic["alter"]);
    const bool minor = song["key"]["mode"] == "minor";
    const auto genreList = song["genres"];
    const auto genre = genreList.size() ? genreList[0]["name"].toString() : String{};
    const auto& profile = harmonyProfiles[genreIndex(genre).value_or(0)];
    const auto moodList = song["moods"];
    const auto mood = moodList.size() ? moodList[0]["name"].toString() : String{};
    const bool soft = mood == "Calm" || mood == "Reflective";
    const bool strong = mood == "Energetic";
    const auto role = section["role"].toString();
    const bool cadence = role == "outro" || role == "coda" || role == "turnaround";
    const bool lift = role == "chorus" || role == "hook" || role == "drop" || role == "reprise";
    const bool transition = role == "bridge" || role == "pre-chorus" || role == "build-up";
    const int candidate = (variation + (soft ? 1 : strong ? 2 : 0)) % 3;
    auto degrees = profile.patterns[size_t(candidate)];
    if (lift && genre != "Blues") std::rotate(degrees.begin(),degrees.begin() + 1,degrees.end());
    if (transition) degrees = {degrees[2],degrees[1],1,4};
    if (cadence) degrees = {degrees[0],degrees[2],4,0};
    constexpr std::array major{0,2,4,5,7,9,11}, naturalMinor{0,2,3,5,7,8,10};
    constexpr std::array majorTriads{"","m","m","","","m","dim"};
    constexpr std::array minorTriads{"m","dim","","m","","",""};
    constexpr std::array majorSevenths{"maj7","m7","m7","maj7","7","m7","m7b5"};
    constexpr std::array minorSevenths{"m7","m7b5","maj7","m7","7","maj7","7"};
    const bool bluesForm = genre == "Blues" && int(section["bars"]) >= 12 && !transition && !cadence;
    const std::array blues{0,candidate == 1 ? 3 : 0,0,0,3,3,0,0,4,3,0,candidate == 2 ? 0 : 4};
    const int bars = int(section["bars"]);
    // EDM and funk can deliberately loop. Other genres let each section breathe and change its ending.
    const bool grooveLoop = genre == "House" || genre == "Electronic" || genre == "Funk" || genre == "Reggae"
        || genre == "Drum & Bass" || genre == "Latin" || genre == "Disco" || genre == "Techno"
        || genre == "Trance" || genre == "Trap";
    const bool holdOpening = !grooveLoop && !transition && !lift && bars >= 3;
    const int length = bars;
    const bool flats = step == "F" || int(tonic["alter"]) < 0;
    constexpr std::array sharpNames{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    constexpr std::array flatNames{"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
    Array<var> result;
    for (int bar = 0; bar < length; ++bar) {
        int degreeIndex = degrees[size_t(bar % 4)];
        if (bluesForm) degreeIndex = blues[size_t(bar % 12)];
        else {
            if (holdOpening && (bar == 1 || (soft && bar == 2 && bars >= 6))) degreeIndex = degrees[0];
            if (!grooveLoop && !cadence && !transition && bars >= 6 && bar >= bars - 3) {
                const std::array ending{lift ? degrees[0] : degrees[2], candidate == 1 ? 3 : 1, lift ? 0 : 4};
                degreeIndex = ending[size_t(bar - (bars - 3))];
            }
            if (cadence && bar == length - 1) degreeIndex = 0;
            if (cadence && bar == length - 2 && bars >= 3) degreeIndex = 4;
        }
        const auto degree = size_t(degreeIndex);
        const auto root = size_t((key + (minor ? naturalMinor[degree] : major[degree]) + 12) % 12);
        auto suffix = (minor ? minorTriads : majorTriads)[degree];
        if (profile.colour == ChordColour::power) suffix = soft && !minor && degree == 0 ? "add9" : "5";
        if (profile.colour == ChordColour::sevenths) suffix = (minor ? minorSevenths : majorSevenths)[degree];
        if (profile.colour == ChordColour::blues && (degree == 0 || degree == 3 || degree == 4))
            suffix = minor && degree != 4 ? "m7" : "7";
        if (profile.colour == ChordColour::suspended && degree != 6)
            suffix = minor && (degree == 0 || degree == 3) ? "m7" : soft ? "add9" : "sus4";
        if (strong && degree == 4 && profile.colour != ChordColour::power) suffix = "7";
        result.add(String((flats ? flatNames : sharpNames)[root]) + suffix);
    }
    const auto meter = score["timeline"]["meterChanges"][0];
    const int stepsPerBar = int(meter["numerator"]) * 16 / jmax(1,int(meter["denominator"]));
    if (candidate == 2 && !grooveLoop && !bluesForm && (lift || cadence || transition)
        && bars >= 4 && stepsPerBar >= 4 && result[bars - 2] != result[bars - 1]) {
        Array<var> timed;
        for (int bar = 0; bar < bars - 1; ++bar)
            timed.add(result[bar].toString() + "@" + String(stepsPerBar));
        const int arrival = stepsPerBar / 2;
        timed.add(result[bars - 2].toString() + "@" + String(stepsPerBar - arrival));
        timed.add(result[bars - 1].toString() + "@" + String(arrival));
        return timed;
    }
    return result;
}

class GeneratorModule {
public:
    bool open() {
        const auto file = generatorModuleFile();
        if (!file.existsAsFile() || !library.open(file.getFullPathName())) return false;
        generate = reinterpret_cast<GenerateDraft>(library.getFunction(entryPoint));
        return generate != nullptr;
    }

    std::optional<Draft> run(int genre, int mood, int form) const {
        const auto input = JSON::toString(toolObject({{"genre",genre},{"mood",mood},{"form",form}}), true);
        std::array<char,4096> output{};
        const auto count = generate(input.toRawUTF8(), int(input.getNumBytesAsUTF8()), output.data(), int(output.size()));
        if (count <= 0 || count > int(output.size())) return {};
        return readDraft(JSON::parse(String::fromUTF8(output.data(), count)));
    }

private:
    DynamicLibrary library;
    GenerateDraft generate = nullptr;
};

class GeneratorEditor final : public AudioProcessorEditor {
public:
    GeneratorEditor(AudioProcessor& processor, std::unique_ptr<Component> content)
        : AudioProcessorEditor(processor), panel(std::move(content)) {
        addAndMakeVisible(*panel);
        setResizable(true, false);
        limits.setMinimumSize(750, 570);
        setConstrainer(&limits);
        setSize(panel->getWidth(), panel->getHeight());
    }
    ~GeneratorEditor() override { setConstrainer(nullptr); }
    void resized() override { panel->setBounds(getLocalBounds()); }
private:
    std::unique_ptr<Component> panel;
    ComponentBoundsConstrainer limits;
};

class GeneratorProcessor final : public ostfstudio::tools::SelectionToolProcessor<ostfstudio::tools::globalScope> {
public:
    using MakePanel = std::function<std::unique_ptr<Component>(AudioProcessor&)>;
    explicit GeneratorProcessor(MakePanel make) : SelectionToolProcessor(generatorTitle), makePanel(std::move(make)) {}
    AudioProcessorEditor* createEditor() override { return new GeneratorEditor(*this, makePanel(*this)); }
private:
    MakePanel makePanel;
};

struct SectionRow final : Component {
    SectionRow(Section section, int index, std::function<void()> update)
        : kind(section.kind) {
        addAndMakeVisible(name);
        name.setTitle(TRANS("Section name"));
        name.setInputRestrictions(64);
        name.setText(TRANS(sectionKinds[size_t(kind)].name), false);
        addAndMakeVisible(length);
        length.setTitle(TRANS("Bars"));
        length.setComponentID("template-section-bars-" + String(index + 1));
        length.setSliderStyle(Slider::IncDecButtons);
        length.setTextBoxStyle(Slider::TextBoxLeft, false, 42, 27);
        length.setRange(1, 32, 1);
        length.setValue(section.bars, dontSendNotification);
        length.onValueChange = std::move(update);
        addAndMakeVisible(range);
        addAndMakeVisible(actions);
        actions.setTitle(TRANS("Section actions"));
        range.setJustificationType(Justification::centredLeft);
        range.setInterceptsMouseClicks(false, false);
    }
    AuthoredSection section() const {
        auto sectionName = name.getText().trim();
        if (sectionName.isEmpty()) sectionName = TRANS(sectionKinds[size_t(kind)].name);
        return {kind, roundToInt(length.getValue()), sectionName};
    }
    void resized() override {
        auto row = getLocalBounds().reduced(0, 3);
        actions.setBounds(row.removeFromRight(36).withTrimmedLeft(5));
        range.setBounds(row.removeFromRight(74).withTrimmedLeft(10));
        length.setBounds(row.removeFromRight(97));
        name.setBounds(row.withTrimmedRight(10));
    }
    const int kind;
    TextEditor name;
    Slider length;
    Label range;
    TextButton actions{String::charToString(0x2026)};
};

struct CompositionProposal {
    MemoryBlock before, after;
    String error;
    DraftScope scope;
};

class SongPreview final : public Component {
public:
    int minimumHeight() const { return 53 + tracks.size() * 28; }
    int playheadX() const { return roundToInt(tickX(playhead.value_or(0.))); }
    void setPlayhead(std::optional<double> tick) {
        const int old = playheadX();
        playhead = tick;
        const int next = playheadX();
        repaint(old-4,0,9,getHeight());
        repaint(next-4,0,9,getHeight());
    }
    void load(const MemoryBlock& bytes) {
        const auto score = JSON::parse(bytes.toString());
        const auto timeline = score["timeline"];
        sections = timeline["sections"];
        chords = score["harmony"]["chords"];
        tracks = score["tracks"];
        slotPitches.clear();
        const auto slots = score["soundSlots"];
        if (const auto* items = slots.getArray()) for (const auto& slot : *items)
            if (slot["midiMapping"]["note"].isInt())
                slotPitches.emplace(slot["id"].toString(),int(slot["midiMapping"]["note"]));
        total = jmax(1,int(timeline["duration"]));
        repaint();
    }

    void paint(Graphics& g) override {
        auto content = getLocalBounds().reduced(1);
        g.setColour(Colour(0xff17232b));
        g.fillRoundedRectangle(content.toFloat(),6.f);
        const int gutter = gutterWidth();
        const auto x = [&](int tick) { return tickX(double(tick)); };
        auto ruler = content.removeFromTop(30);
        g.setFont(FontOptions(16.f,Font::bold));
        g.setColour(Colour(0xffbde5e0));
        g.drawText(TRANS("Overview"),ruler.removeFromLeft(gutter).reduced(6,0),Justification::centredLeft,true);
        const auto* form = sections.getArray();
        if (form) for (const auto& section : *form) {
            const auto start = int(section["start"]);
            const auto left = x(start), right = x(start+int(section["duration"]));
            g.setColour(Colour(0xff293e49));
            g.fillRect(Rectangle<float>{left,2.f,jmax(0.f,right-left-1.f),26.f});
            if (right-left > 16) {
                g.setColour(Colour(0xffd7e8e8));
                g.drawText(section["name"].toString(),Rectangle<float>{left+3,2.f,right-left-5.f,26.f},Justification::centredLeft,true);
            }
        }
        auto harmony = content.removeFromTop(21);
        g.setColour(Colour(0xffabc5ca));
        g.drawText(TRANS("Chords"),harmony.removeFromLeft(gutter).reduced(6,0),Justification::centredLeft,true);
        if (const auto* events = chords.getArray()) for (const auto& chord : *events) {
            const int start = int(chord["start"]);
            const float left = x(start), width = x(start+int(chord["duration"]))-left;
            g.setColour(Colour(0xff39525a));
            g.fillRect(Rectangle<float>{left,float(harmony.getY()),jmax(0.f,width-.8f),float(harmony.getHeight()-2)});
            if (width > 17) {
                g.setColour(Colour(0xffe3f0e9));
                g.drawText(chord["label"].toString(),Rectangle<float>{left+2,float(harmony.getY()),width-3.f,float(harmony.getHeight())},
                           Justification::centredLeft,true);
            }
        }
        static constexpr std::array<uint32,5> colours{0xff85cfbf,0xff91bee5,0xffdba982,0xffb6a3d7,0xffb9cc83};
        if (const auto* items = tracks.getArray()) for (int index=0; index<items->size(); ++index) {
            const auto& track = items->getReference(index);
            const auto row = content.removeFromTop(content.getHeight() / (items->size()-index));
            g.setColour(Colour(index%2 ? 0xff22323b : 0xff1c2b34));
            g.fillRect(row);
            const auto ink = Colour(colours[size_t(index)%colours.size()]);
            g.setColour(ink);
            g.drawText(track["name"].toString(),row.withWidth(gutter).reduced(6,0),Justification::centredLeft,true);
            if (form) for (const auto& section : *form) {
                g.setColour(Colour(0xff42555d));
                g.drawVerticalLine(roundToInt(x(int(section["start"]))),float(row.getY()),float(row.getBottom()));
            }
            int low = 127, high = 0;
            const auto clips = track["clips"];
            if (const auto* spans = clips.getArray()) {
                for (const auto& clip : *spans) if (const auto* notes = clip["notes"].getArray())
                    for (const auto& note : *notes) {
                        low = jmin(low,notePitch(note));
                        high = jmax(high,notePitch(note));
                    }
                g.setColour(ink);
                for (const auto& clip : *spans) if (const auto* notes = clip["notes"].getArray())
                    for (const auto& note : *notes) {
                        const int at = int(clip["start"])+int(note["start"]);
                        const float left = x(at);
                        const float fraction = high > low ? float(notePitch(note)-low)/float(high-low) : .5f;
                        const float y = float(row.getBottom()-4)-fraction*float(jmax(1,row.getHeight()-8));
                        g.fillRect(Rectangle<float>{left,y,jmax(1.f,x(at+int(note["duration"]))-left),2.f});
                    }
            }
        }
        if (playhead) {
            const float xPosition = tickX(*playhead);
            g.setColour(Colour(0xffffcb76));
            g.fillRect(xPosition - 1.f,1.f,2.f,float(getHeight()-2));
            g.fillRect(xPosition - 4.f,1.f,8.f,5.f);
        }
    }
private:
    int gutterWidth() const { return jlimit(140,175,getWidth()/5); }
    float tickX(double tick) const {
        return float(gutterWidth() + jlimit(0.,double(total),tick) * double(getWidth()-gutterWidth()-5) / total);
    }
    std::optional<double> playhead;
    int notePitch(const var& note) const {
        if (note["pitch"].isInt()) return int(note["pitch"]);
        const auto found = slotPitches.find(note["soundSlotId"].toString());
        return found == slotPitches.end() ? 60 : found->second;
    }
    var sections,chords,tracks;
    std::map<String,int> slotPitches;
    int total=1;
};

class ProgressionMap final : public Component {
public:
    std::function<void(int)> selectSection;
    void setPlayhead(std::optional<double> bar) {
        playhead = bar;
        repaint();
    }
    Rectangle<int> playheadCell() const {
        if (!playhead) return {};
        int y = 0;
        for (const auto& row : rows) {
            const int bar = int(std::floor(*playhead)) - int(row["first"]);
            if (isPositiveAndBelow(bar,int(row["bars"]))) return cellAt(y,bar);
            y += rowHeight(row);
        }
        return {};
    }

    void bind(Array<var> next, int selected, int width) {
        rows = std::move(next);
        active = selected;
        resizeToWidth(width);
    }

    void resizeToWidth(int width) {
        columns = jmax(3,(width - 22) / 95);
        int height = 0;
        for (const auto& row : rows) height += rowHeight(row);
        setSize(jmax(1,width),height);
        repaint();
    }

    void paint(Graphics& g) override {
        int y = 0;
        for (int index = 0; index < rows.size(); ++index) {
            const auto& row = rows.getReference(index);
            const auto area = Rectangle<int>(0,y,getWidth(),rowHeight(row) - 6);
            y += rowHeight(row);
            if (!g.clipRegionIntersects(area)) continue;
            const bool selected = active == index;
            g.setColour(selected ? Colour(0xff294953) : Colour(0xff243238));
            g.fillRoundedRectangle(area.toFloat(),6.f);
            g.setColour(selected ? Colour(0xffa7e5de) : Colour(0xffd4e0e3));
            g.setFont(FontOptions(16.f,Font::bold));
            const int start = int(row["first"]);
            const int bars = int(row["bars"]);
            g.drawFittedText(row["name"].toString() + "  /  " + String(start) + " - " + String(start + bars - 1),
                             area.reduced(10,0).removeFromTop(26),Justification::centredLeft,1);
            const auto chords = row["barCells"];
            for (int bar = 0; bar < bars; ++bar) {
                const auto tile = cellAt(area.getY(),bar);
                g.setColour(Colour(0xff152327));
                g.fillRoundedRectangle(tile.toFloat(),3.f);
                g.setFont(FontOptions(12.f));
                g.setColour(Colour(0xffa1b5bd));
                g.drawText(String(start + bar),tile.reduced(5,0).removeFromTop(12),Justification::centredLeft);
                g.setFont(FontOptions(16.f,Font::bold));
                g.setColour(Colour(0xffdef1f1));
                g.drawFittedText(chords.size() > 0 ? chords[bar % chords.size()].toString() : String("-"),
                                 tile.reduced(5,0).removeFromBottom(19),Justification::centredLeft,1);
            }
        }
        const auto cursor = playheadCell();
        if (!cursor.isEmpty()) {
            const auto x = float(cursor.getX() + (*playhead - std::floor(*playhead)) * cursor.getWidth());
            g.setColour(Colour(0xffffcb76));
            g.drawRoundedRectangle(cursor.toFloat(),3.f,1.5f);
            g.fillRect(x-1.f,float(cursor.getY()),2.f,float(cursor.getHeight()));
        }
    }

    void mouseDown(const MouseEvent& event) override {
        int bottom = 0;
        for (int i = 0; i < rows.size(); ++i) {
            bottom += rowHeight(rows.getReference(i));
            if (event.y >= bottom) continue;
            if (selectSection) selectSection(i);
            break;
        }
    }

private:
    int rowHeight(const var& row) const { return 38 + 34 * ((int(row["bars"]) + columns - 1) / columns); }
    Rectangle<int> cellAt(int y,int bar) const {
        const int width = (getWidth() - 16) / columns;
        return {8 + bar % columns * width,y + 28 + bar / columns * 34,width - 4,30};
    }
    std::optional<double> playhead;
    int columns = 3, active = -1;
    Array<var> rows;
};

class PromptIdeas final : public Component {
public:
    std::function<void(const String&)> insert;

    explicit PromptIdeas(bool song = false) : forSong(song) {
        view.setViewedComponent(&list,false);
        view.setScrollBarsShown(true,false);
        addAndMakeVisible(view);
        search.setComponentID("prompt-search");
        search.setTitle(TRANS("Search prompt examples"));
        search.setFont(FontOptions(16.f));
        search.setTextToShowWhenEmpty(TRANS("Search prompt examples"),Colour(0xffa9bfc6));
        search.onTextChange = [this] { rebuild(); };
        addAndMakeVisible(search);
        rebuild();
    }

    void setContext(const var& score) {
        const auto genreList = score["song"]["genres"];
        const auto moodList = score["song"]["moods"];
        const auto genre = genreList.size() ? genreList[0]["name"].toString() : String{};
        const auto mood = moodList.size() ? moodList[0]["name"].toString() : String{};
        contextGenre = genre;
        contextMood = mood;
        selectedSection.clear();
        search.setText({},false);
        rebuild();
    }

    void setSection(String section) {
        if (section == selectedSection) return;
        selectedSection = std::move(section);
        rebuild();
    }

private:
    void rebuild() {
        static constexpr const char* genreTips[][2] {
            {"Hold a simple verse harmony and brighten the chorus with a bass inversion.","Keep the verse light and double the chorus hook with an instrument in a higher register."},
            {"Anchor the riff on a pedal tone, then open the chorus with a decisive cadence.","Build the verse around a repeated guitar riff and open the chords and drums in the chorus."},
            {"Hold the harmony in the build-up and change its bass on the drop.","Start with a short synth pattern and bring in a heavier bass and drum pattern on the drop."},
            {"Use guide-tone voice leading and a contrasting turnaround into the next section.","Use sparse chord comping, a walking bass where it fits, and vary the lead around a recognizable theme."},
            {"Use open voicings and a gentle descending bass between sections.","Let fingerpicked notes carry the pulse and leave space between phrases for the lead."},
            {"Use a rising bass line through the pre-chorus and give the last chorus a stronger arrival.","Introduce a hook early, reserve the highest lead register for the final chorus, and let the bridge thin out."},
            {"Use a low pedal and power chords. Vary the breakdown with a short dissonant passing chord.","Lock bass and kick to the riff and contrast the dense section with a half-time breakdown."},
            {"Keep a short harmonic loop and create tension with a suspension before the drop.","Keep kick and bass steady and add layers gradually. Thin the drums before the drop."},
            {"Give a relaxed loop a related passing chord at the phrase ending.","Use a compact bass motif and leave gaps in the melodic parts around the beat."},
            {"Use sevenths and smooth inversions, with a stronger turnaround into the final hook.","Let warm keyboard voicings answer the lead; keep the bass phrasing connected to the kick."},
            {"Define a clear 12-bar statement and vary its closing two bars.","Use a short call-and-response phrase over the shuffle and mark the turnaround with a drum fill."},
            {"Use gently moving seventh chords and short chromatic passing connections.","Give bass and guitar separate syncopated patterns with a light percussion texture."},
            {"Leave room for the offbeat pulse with sustained chords and a clear bass movement.","Put short chords on offbeats and let the bass carry the melody between phrases."},
            {"Use a short dominant or minor-seventh vamp and a punchy section change.","Interlock clipped guitar or keys with a syncopated bass line and sparse ensemble hits."},
            {"Use long harmonic spans with common tones and slow bass movement.","Let soft pitched layers enter at different times and leave plenty of space before the next gesture."},
            {"Introduce a clear theme harmony, develop it with a pedal, and save the widest cadence for the end.","Introduce the theme with one instrument, pass it between parts, and gradually widen the register."},
            {"Use open major voicings, a clear bass descent and a turnaround that returns to the verse.","Use a steady two-step or waltz pulse and answer the lead with a short guitar or string phrase."},
            {"Keep the montuno harmony compact and use a short dominant approach before the refrain.","Separate the bass tumbao, keys and percussion. Give brass short answers at phrase ends."},
            {"Hold a two-bar harmonic centre through the drop and vary the brightness in the breakdown.","Lock the bass to a fast breakbeat and use half-time space to contrast the breakdown."},
            {"Use close major-seventh voicings and a gentle turnaround without crowding the loop.","Keep the drums soft, place the bass behind short keyboard phrases, and leave gaps in the lead."},
            {"Use maj7 chords, a descending bass and a secondary dominant before the hook.","Let clean guitar and electric piano trade offbeat figures over a melodic bass."},
            {"Keep the verse motif tight and change the bass under the repeated hook.","Contrast the rap and vocal ranges; add a dance break before the final hook."},
            {"Move inner voices by semitone through rootless seventh and ninth chords.","Give the vocal room with loose keyboard comping, muted guitar and late bass pickups."},
            {"Use a plagal cadence and let passing diminished chords lead into the refrain.","Answer the lead with staggered choir entries and bring in the full rhythm section at the refrain."},
            {"Use a stable minor-seventh vamp with a brighter arrival when the strings enter.","Layer octave bass and clipped guitar around four-on-the-floor drums, then bring in strings."},
            {"Keep the tonic pedal and alter just one upper chord tone at each transition.","Let filter-like changes emerge from register, note length and percussion layers."},
            {"Hold suspended harmony through the breakdown and resolve as the kick returns.","Develop the arpeggio in layers and leave bass out during the breakdown."},
            {"Hold dark minor harmony under the hook and change the 808 root at phrase endings.","Use a half-time snare and short triplet hats around a sparse bell melody."}
        };
        static_assert(std::size(genreTips) == genres.size());
        static constexpr const char* moodTips[] {
            "Keep contrast clear and avoid making every section equally dense.",
            "Use fewer changes and leave space after the main phrases.",
            "Bring out a brighter register and a clear resolution without speeding up the pulse.",
            "Build energy through the phrase and place the strongest changes at arrivals.",
            "Keep the phrasing gentle and let the last notes of each section linger."
        };
        static_assert(std::size(moodTips) == moods.size());
        static constexpr std::array ideas{
            Idea{"Pop chorus lift", "Keep the key. Give the verse a two-bar tonic hold, then use a brighter progression in the chorus."},
            Idea{"Warmer R&B", "Use maj7 and m7 colours, stepwise bass, and a gentle ii-V into the last chorus."},
            Idea{"Jazz turnaround", "Use ii-V-I where it fits. Give the final chorus a turnaround that resolves at the start of the outro."},
            Idea{"Guitar rock", "Keep the verse on a tonic pedal. Use power chords and a stronger cadence at the chorus."},
            Idea{"12-bar blues", "Use I7, IV7 and V7 across the blues sections. Try a quick change and a varied last two bars."},
            Idea{"Sparse ambient", "Hold the opening harmony for several bars. Use add9 or sus2 to add space without a dense turnaround."},
            Idea{"Bass-led house", "Keep a stable repeating groove in the drop and build tension during the lead-in with suspended chords."},
            Idea{"J-Pop bridge", "Give the bridge a darker colour, then use a dominant preparation before the final chorus."},
            Idea{"Bossa nova", "Use gentle seventh chords and descending bass motion. Keep the harmony calm under the melody."},
            Idea{"Cinematic arrival", "Start with a pedal tone, open up the harmony gradually and save the strongest resolution for the ending."},
            Idea{"Vary the second verse", "Bring back the first verse motif, but change its last two bars to lead into the chorus."},
            Idea{"Different section speeds", "Let changes happen every two bars in the verse. Move faster through the pre-chorus, then settle on the chorus downbeat."},
            Idea{"Deceptive ending", "Avoid resolving the first chorus to the tonic. Give the last chorus a clear landing instead."},
            Idea{"Slash chords", "Use slash chords for a mostly stepwise bass line. Avoid large bass leaps between adjacent chords."},
            Idea{"Minor to brighter chorus", "Keep the overall key. Use the relative-major colour in the chorus and return to the minor tonic in the outro."},
            Idea{"Short intro, long release", "Use very little motion in the intro, make the middle build in energy and hold the final chord."},
            Idea{"Instrumental breakdown", "Reduce the breakdown to one or two harmonies. Let the bass create contrast before the main progression returns."},
            Idea{"Keep my structure", "Keep section names, lengths, meter and key. Make each section serve a different harmonic role."}
        };
        static constexpr std::array moreHarmony{
            Idea{"Suspended arrival","Resolve suspended chords at the first downbeat of the new section."},
            Idea{"Two endings","Use the same opening harmony for both refrains and give the last one a different cadence."},
            Idea{"Common-tone bridge","Keep one common tone across the first three chords of the bridge while the bass moves."},
            Idea{"Faster approach to the hook","Hold the verse chords for longer and change chords twice in the last bar before the hook."},
            Idea{"Brief tonic pedal","Anchor the opening on the tonic and change the upper chords without moving the bass."}
        };
        static constexpr std::array moreArrangement{
            Idea{"Independent registers","Put bass, accompaniment and lead in separate registers. Reserve the highest line for the last chorus."},
            Idea{"Instrument entrances","Bring in one new part at each section change and hold the full ensemble until the final arrival."},
            Idea{"Fill before the downbeat","Put short drum or bass fills before transitions and leave room for the downbeat."},
            Idea{"Vary the repeated chorus","Keep the same lead motif but vary the accompaniment rhythm and backing register on the repeat."},
            Idea{"Metric phrasing","Accent the meter's strong beats and avoid cutting off sustained notes at the phrase boundary."}
        };
        static constexpr std::array arrangements{
            Idea{"Motif and response","Introduce a short lead motif. Repeat it in the next verse, with brief answers from guitar or keys."},
            Idea{"Build to the chorus","Keep the verses light. Let drums and bass build into the chorus and add a higher countermelody there."},
            Idea{"Pads and space","Hold soft pad and string notes. Let the bass enter late and leave space between lead phrases."},
            Idea{"Pocket groove","Keep the kick and bass locked together. Use short offbeat comping and a fill only at section boundaries."},
            Idea{"Guitar-led arrangement","Give the rhythm guitar a riff in the verse and open strums in the chorus. Keep the keyboard out of its range."},
            Idea{"Bridge contrast","Thin the bridge to a few parts, then bring back the main motif with a different register in the final chorus."},
            Idea{"Quiet ending","Gradually drop the rhythm parts. Let a sustained chord and a short answer from the lead end the song."},
            Idea{"Call and response","Alternate lead phrases with brass or synth responses. Keep the responses out of the lead's register."}
        };
        cards.clear();
        const auto query = search.getText().trim();
        const auto add = [this, &query](String title, String detail) {
            if (query.isNotEmpty() && !title.containsIgnoreCase(query) && !detail.containsIgnoreCase(query)) return;
            auto* card = cards.add(new Card(title,detail));
            list.addAndMakeVisible(card);
            card->choice.onClick = [this, card] { if (insert) insert(card->detail.getText()); };
        };
        if (const auto index = genreIndex(contextGenre))
            add(TRANS("Genre") + " / " + genreDisplay(contextGenre),TRANS(genreTips[*index][forSong ? 1 : 0]));
        else if (contextGenre.isNotEmpty())
            add(TRANS("Genre") + " / " + contextGenre,
                TRANS("Use the song genre as the starting point and preserve its key and section plan."));
        for (size_t i = 0; i < moods.size(); ++i)
            if (query.isNotEmpty() || contextMood.equalsIgnoreCase(moods[i]) || contextMood.equalsIgnoreCase(TRANS(moods[i])))
                add(TRANS("Mood") + " / " + TRANS(moods[i]),TRANS(moodTips[i]));
        if (selectedSection.isNotEmpty())
            add(TRANS("This section") + " / " + selectedSection,
                TRANS("Focus the changes on this section and keep the other sections recognizable.") + " " + selectedSection);
        if (forSong) {
            for (const auto& idea : arrangements) add(TRANS(idea.title),TRANS(idea.text));
            for (const auto& idea : moreArrangement) add(TRANS(idea.title),TRANS(idea.text));
        } else {
            for (size_t i = contextGenre.isEmpty() ? 0 : 10; i < ideas.size(); ++i)
                add(TRANS(ideas[i].title),TRANS(ideas[i].text));
            for (const auto& idea : moreHarmony) add(TRANS(idea.title),TRANS(idea.text));
        }
        view.setViewPosition(0,0);
        resized();
        repaint();
    }

public:
    ~PromptIdeas() override { view.setViewedComponent(nullptr,false); }

    void paint(Graphics& g) override {
        const auto box = getLocalBounds().toFloat().reduced(1);
        g.setColour(Colour(0xff202e35));
        g.fillRoundedRectangle(box,7.f);
        g.setColour(Colour(0xff627c85));
        g.drawRoundedRectangle(box.reduced(.5f),7.f,1.f);
        auto heading = getLocalBounds().reduced(12,0);
        g.setColour(Colour(0xffa9e1d8));
        g.setFont(FontOptions(21.f,Font::bold));
        g.drawText(TRANS("Prompt guide"),heading.removeFromTop(34),Justification::centredLeft);
        g.setColour(Colour(0xffc1d2d7));
        g.setFont(FontOptions(15.f));
        const auto context = contextGenre.isEmpty() ? TRANS("Choose an idea to add to your prompt.")
            : TRANS("Genre") + " / " + genreDisplay(contextGenre);
        g.drawFittedText(context,heading.removeFromTop(28),Justification::topLeft,2);
        if (cards.isEmpty())
            g.drawFittedText(TRANS("No prompt examples match."),view.getBounds().withHeight(40),Justification::centredLeft,2);
    }

    void resized() override {
        auto content = getLocalBounds().reduced(10,7).withTrimmedTop(50);
        search.setBounds(content.removeFromTop(29));
        content.removeFromTop(9);
        view.setBounds(content);
        const int width = jmax(1,view.getWidth() - view.getScrollBarThickness());
        int top = 0;
        for (auto* card : cards) {
            const int height = card->heightFor(width);
            card->setBounds(0,top,width,height);
            top += height + 8;
        }
        list.setSize(width,top);
    }

private:
    struct Idea { const char* title; const char* text; };
    struct Card final : Component {
        Card(const String& title, const String& body) : choice(title) {
            detail.setText(body,dontSendNotification);
            detail.setFont(FontOptions(18.f));
            detail.setJustificationType(Justification::topLeft);
            addAndMakeVisible(choice);
            addAndMakeVisible(detail);
        }
        int heightFor(int width) const {
            AttributedString text;
            text.append(detail.getText(),detail.getFont());
            TextLayout layout;
            layout.createLayout(text,float(jmax(1,width - 20)));
            return 49 + int(std::ceil(layout.getHeight()));
        }
        void resized() override {
            auto box = getLocalBounds().reduced(4);
            choice.setBounds(box.removeFromTop(31));
            detail.setBounds(box.reduced(5,3));
        }
        TextButton choice;
        Label detail;
    };
    Component list;
    Viewport view;
    OwnedArray<Card> cards;
    TextEditor search;
    bool forSong;
    String contextGenre, contextMood, selectedSection;
};

class GeneratorLookAndFeel final : public ostfstudio::console::ToolControlLookAndFeel {
public:
    using ToolControlLookAndFeel::ToolControlLookAndFeel;
    Font getTextButtonFont(TextButton&,int height) override { return FontOptions(jmin(16.f,height*.72f)); }
    Font getComboBoxFont(ComboBox&) override { return FontOptions(16.f); }
    Font getPopupMenuFont() override { return FontOptions(16.f); }
};

class GeneratorPanel final : public Component, private Timer {
public:
    using BuildTemplate = std::function<std::optional<MemoryBlock>()>;
    using OpenTemplate = std::function<void(Component&, BuildTemplate, Destination)>;

    using GenerationStatus = std::function<void(String)>;
    using GenerateMusic = std::function<void(String, bool, const CompositionProposal&, GenerationStatus,
                                             std::function<void(CompositionProposal)>)>;
    using ApplyMusic = std::function<Result(const CompositionProposal&)>;
    using ReadCurrent = std::function<CompositionProposal()>;

    GeneratorPanel(std::shared_ptr<GeneratorModule> generator, OpenTemplate create,
                   const ostfstudio::console::Finish& finish = ostfstudio::console::finishes[0],
                   GenerateMusic compose = {}, ApplyMusic apply = {}, AudioProcessor* owner = nullptr,
                   std::function<AudioDeviceManager*()> output = {}, ReadCurrent readCurrent = {})
        : module(std::move(generator)), style(finish), background(finish.background), surface(finish.panel), accent(finish.accent) {
        setLookAndFeel(&style);
        if (owner) audition = std::make_unique<GeneratorAudition>();
        auto listen = [this,output](bool section) {
            if (!audition || !output) return;
            auto* manager = output();
            if (!manager) return;
            const auto& bytes = composition.after.getSize() ? composition.after : composition.before;
            auto plan = stage == Destination::song ? songAudition(bytes,previewTempo.getValue())
                : chordAudition(bytes,section ? sectionChoice.getSelectedItemIndex() : -1,previewTempo.getValue());
            const auto result = audition->play(*manager,std::move(plan));
            status.setText(result.wasOk() ? TRANS("Listening with the built-in GM preview.") : result.getErrorMessage(),dontSendNotification);
            stopAudition.setEnabled(result.wasOk());
            if (result.wasOk()) {
                updatePlayhead();
                startTimerHz(24);
            }
        };
        auditionSection.setComponentID("listen-progression-section");
        auditionSong.setComponentID("listen-generator-song");
        stopAudition.setComponentID("stop-progression");
        auditionSection.onClick = [listen] { listen(true); };
        auditionSong.onClick = [listen] { listen(false); };
        stopAudition.onClick = [this] { stopListening(); };
        stopAudition.setEnabled(false);
        previewTempo.setComponentID("audition-tempo");
        previewTempo.setSliderStyle(Slider::IncDecButtons);
        previewTempo.setTextBoxStyle(Slider::TextBoxLeft,false,52,26);
        previewTempo.setRange(20,300,1);
        previewTempo.setTextValueSuffix(" BPM");
        previewTempo.setTitle(TRANS("Audition tempo"));
        previewTempo.onValueChange = [this] { stopListening(); };
        resetAuditionTempo.onClick = [this] { previewTempo.setValue(scoreBpm,sendNotificationSync); };
        for (auto* child : std::array<Component*,14>{&title,&genre,&mood,&form,&tempo,&meter,&key,&mode,
                &previewForm,&findForm,&generate,&status,&summary,&viewport}) addAndMakeVisible(child);
        sectionGrid.addAndMakeVisible(addSection);
        title.setTitle(TRANS("Song title"));
        title.setInputRestrictions(96);
        title.setText(TRANS("New song"), false);
        std::array<const char*, genres.size()> genreNames{};
        for (size_t i = 0; i < genres.size(); ++i) genreNames[i] = genres[i].name;
        populate(genre, genreNames, TRANS("Genre"), "template-genre");
        populate(mood, moods, TRANS("Mood"), "template-mood");
        form.setTitle(TRANS("Song form"));
        form.setComponentID("template-form");
        refreshForms();
        populate(key, roots, TRANS("Key"), "template-key");
        populate(mode, std::array{"Major","Minor"}, TRANS("Mode"), "template-mode");
        std::array<const char*, meters.size()> meterNames{};
        for (size_t i = 0; i < meters.size(); ++i) meterNames[i] = meters[i].label;
        populate(meter, meterNames, TRANS("Time signature"), "template-meter");
        tempo.setTitle(TRANS("Tempo (BPM)"));
        tempo.setComponentID("template-tempo");
        tempo.setSliderStyle(Slider::IncDecButtons);
        tempo.setTextBoxStyle(Slider::TextBoxLeft, false, 48, 28);
        tempo.setRange(40, 220, 1);
        viewport.setComponentID("template-sections");
        viewport.setViewedComponent(&sectionGrid, false);
        viewport.setScrollBarsShown(true, false);
        status.setMinimumHorizontalScale(.85f);
        summary.setJustificationType(Justification::centredLeft);
        summary.setMinimumHorizontalScale(.72f);
        summary.setColour(Label::textColourId, accent);
        partList.setComponentID("template-tracks");
        partList.setViewedComponent(&partGrid,false);
        partList.setScrollBarsShown(true,false);
        addAndMakeVisible(partList);
        addAndMakeVisible(addTrack);
        addTrack.setComponentID("template-add-track");
        addTrack.onClick = [this] {
            PopupMenu options;
            options.addItem(1,TRANS("Add melodic track"));
            options.addItem(2,TRANS("Add drum or percussion track"));
            options.showMenuAsync(PopupMenu::Options().withTargetComponent(&addTrack),
                [safe=SafePointer<GeneratorPanel>(this)](int item) {
                    if (safe && item > 0) safe->appendTrack(item == 2);
                });
        };
        for (size_t i = 0; i < partChecks.size(); ++i) {
            auto& button = partChecks[i];
            partChoices[i] = {TRANS(parts[i].name),int(i),programs[i]};
            refreshPart(i);
            button.setComponentID("template-part-" + String(parts[i].id));
            button.onClick = [this] { updatePreview(); };
            partGrid.addAndMakeVisible(button);
            auto& edit = editParts[i];
            edit.setButtonText("...");
            edit.setTitle(TRANS("Edit instrument part"));
            edit.setTooltip(TRANS("Edit instrument part"));
            edit.setComponentID("template-edit-" + String(parts[i].id));
            edit.onClick = [this,i] { editPart(i); };
            partGrid.addAndMakeVisible(edit);
        }
        previewNotice.setText(TRANS("GM sounds are for preview. Assign instruments to the MIDI tracks after applying."),dontSendNotification);
        previewNotice.setFont(FontOptions(15.f));
        previewNotice.setMinimumHorizontalScale(.85f);
        generate.setComponentID("template-generate");
        createChords.setComponentID("template-to-chords");
        addAndMakeVisible(createChords);
        useCurrent.setComponentID("template-from-current");
        useCurrent.setEnabled(bool(readCurrent));
        addAndMakeVisible(useCurrent);
        useCurrent.onClick = [this,readCurrent] {
            if (!readCurrent) return;
            auto source = readCurrent();
            if (source.error.isNotEmpty()) {
                status.setText(source.error,dontSendNotification);
                return;
            }
            const auto score = JSON::parse(source.before.toString());
            const bool hasChords = score["harmony"]["chords"].size() > 0;
            showComposition(hasChords ? Destination::song : Destination::chords,source.before,std::move(source.scope));
        };
        createChords.setColour(TextButton::buttonColourId, style.findColour(TextButton::buttonOnColourId));
        previewForm.setComponentID("template-preview");
        previewForm.onClick = [this] { regenerate(); };
        findForm.setComponentID("find-template");
        findForm.onClick = [this] { findTemplate(); };
        const auto requestTemplate = [this, create](Destination next) {
            if (!create) return;
            create(*this, [safe = SafePointer<GeneratorPanel>(this)]() -> std::optional<MemoryBlock> {
                if (!safe || (!safe->templateCurrent() && !safe->regenerate())) return {};
                return safe->buildTemplate();
            }, next);
        };
        generate.onClick = [requestTemplate] { requestTemplate(Destination::templateOnly); };
        createChords.onClick = [requestTemplate] { requestTemplate(Destination::chords); };
        addSection.setComponentID("template-add-section");
        addSection.onClick = [this] {
            PopupMenu menu;
            for (size_t i = 0; i < sectionKinds.size(); ++i)
                menu.addItem(int(i + 1), TRANS(sectionKinds[i].name));
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&addSection),
                [safe = SafePointer<GeneratorPanel>(this)](int item) {
                    if (!safe || !item || !safe->templateCurrent() || safe->sectionRows.size() >= maxSections) return;
                    safe->appendSection({item - 1, 4});
                    safe->layoutSections();
                    safe->viewport.setViewPosition(0, safe->sectionGrid.getHeight());
                    safe->updatePreview();
                });
        };
        for (auto* field : {&genre,&mood,&form})
            field->onChange = [this] {
                refreshForms();
                updatePreview();
                if (!templateCurrent())
                    status.setText(TRANS("Preview the selected form or create and open its template."), dontSendNotification);
            };
        for (auto* child : compositionControls()) addChildComponent(child);
        brief.setTitle(TRANS("Musical brief"));
        brief.setMultiLine(true);
        brief.setReturnKeyStartsNewLine(true);
        brief.setInputRestrictions(2000);
        brief.setTextToShowWhenEmpty(TRANS("Describe the sound or leave blank to use the template settings."), accent.withAlpha(.8f));
        addChildComponent(busy);
        busy.setComponentID("generator-ai-busy");
        const auto run = [this, compose](bool fullSong) {
            if (!compose || composing) return;
            stopListening();
            composing = true;
            syncCompositionControls();
            busy.show(TRANS("Checking AI connection..."));
            status.setText(TRANS("Checking AI connection..."),dontSendNotification);
            const auto instructions = fullSong
                ? "Arrangement focus: " + songFocus.getText() + "\nPart density: " + songDensity.getText()
                    + "\n" + songBrief.getText().trim()
                : brief.getText().trim();
            compose(instructions,fullSong,fullSong ? priorChordDraft : composition,
                [safe = SafePointer<GeneratorPanel>(this)](String message) {
                    if (safe && safe->composing) {
                        safe->busy.show(message);
                        safe->status.setText(message,dontSendNotification);
                    }
                },
                [safe = SafePointer<GeneratorPanel>(this),fullSong](CompositionProposal next) {
                    if (!safe) return;
                    safe->composing = false;
                    safe->busy.setVisible(false);
                    if (next.error.isEmpty() && next.after.getSize() > 0) {
                        if (fullSong) {
                            safe->addSongCandidate(std::move(next),TRANS("AI draft"));
                        } else {
                            safe->selectDraft(-1);
                            safe->loadProgression(next.after);
                            safe->composition = std::move(next);
                            safe->recordChordDraft(TRANS("AI draft"));
                        }
                        safe->status.setText(fullSong ? TRANS("Review the complete arrangement before applying.")
                                                       : TRANS("Review the progression and apply it to the chord lane."),dontSendNotification);
                    } else safe->status.setText(next.error,dontSendNotification);
                    safe->syncCompositionControls();
                });
        };
        for (int i = 0; i < int(localChoices.size()); ++i) {
            auto& button = localChoices[size_t(i)];
            button.setComponentID("local-progression-" + String(i + 1));
            button.setButtonText(TRANS("Local draft") + " " + String(i + 1));
            button.setClickingTogglesState(false);
            button.onClick = [this, i] { chooseLocal(i); };
        }
        chordHistory.setComponentID("chord-drafts");
        chordHistory.setTitle(TRANS("Chord drafts"));
        chordHistory.setTextWhenNothingSelected(TRANS("Chord drafts"));
        chordHistory.onChange = [this] {
            const int index = chordHistory.getSelectedItemIndex();
            if (composing || !isPositiveAndBelow(index,int(chordDrafts.size()))) return;
            stopListening();
            const auto& draft = chordDrafts[size_t(index)];
            composition.after = draft.score;
            loadProgression(draft.score);
            variations = draft.variations;
            selectDraft(draft.local);
            status.setText(TRANS("Review the progression and apply it to the chord lane."),dontSendNotification);
            syncCompositionControls();
        };
        variation.onClick = [this] {
            const int index = sectionChoice.getSelectedItemIndex();
            if (!isPositiveAndBelow(index, progression.size())) return;
            const auto score = JSON::parse(composition.before.toString());
            progression.getReference(index).getDynamicObject()->setProperty("chords",
                localPattern(score, progression[index], ++variations[size_t(index)]));
            if (rebuildProgression()) recordChordDraft(TRANS("Section variation"));
        };
        sectionChoice.setComponentID("progression-section");
        sectionChoice.setTitle(TRANS("Section"));
        sectionChoice.onChange = [this] { showPattern(); };
        mapView.setViewedComponent(&progressionMap, false);
        mapView.setScrollBarsShown(true, false);
        progressionMap.selectSection = [this](int index) { sectionChoice.setSelectedItemIndex(index,sendNotificationSync); };
        pattern.setComponentID("progression-pattern");
        pattern.setTitle(TRANS("Chords per bar"));
        pattern.setTooltip(TRANS("Use chords separated by spaces, or chord@steps for timed spans. One step is a sixteenth note."));
        pattern.setInputRestrictions(800);
        pattern.setTextToShowWhenEmpty(TRANS("Enter chord symbols separated by spaces, e.g. Dm7 G7 Cmaj7"), accent);
        updatePattern.setComponentID("progression-update");
        updatePattern.onClick = [this] {
            const int index = sectionChoice.getSelectedItemIndex();
            if (!isPositiveAndBelow(index, progression.size())) return;
            Array<var> symbols;
            for (const auto& token : StringArray::fromTokens(pattern.getText(), " ,|", ""))
                if (token.isNotEmpty()) symbols.add(token);
            auto* row = progression.getReference(index).getDynamicObject();
            const auto previous = row->getProperty("chords");
            row->setProperty("chords", symbols);
            if (rebuildProgression()) recordChordDraft(TRANS("Section edit"));
            else {
                row->setProperty("chords", previous);
                showPattern();
            }
        };
        brief.setComponentID("composition-brief");
        promptGuide.setComponentID("composition-guide");
        promptGuide.insert = [this](const String& idea) {
            if (composing) return;
            auto existing = brief.getText().trimEnd();
            if (existing.isNotEmpty()) existing += "\n";
            if (existing.length() + idea.length() > 2000) {
                status.setText(TRANS("Shorten the prompt before adding another idea."),dontSendNotification);
                return;
            }
            brief.setText(existing + idea);
            brief.moveCaretToEnd();
        };
        chordsOnly.setComponentID("compose-chords");
        wholeSong.setComponentID("compose-song");
        nextToSong.setComponentID("compose-next-to-song");
        songBrief.setComponentID("song-draft-brief");
        songBrief.setTitle(TRANS("AI arrangement instructions"));
        songBrief.setMultiLine(true);
        songBrief.setInputRestrictions(2000);
        songBrief.setTextToShowWhenEmpty(TRANS("Describe the roles, dynamics and texture of the parts."),accent.withAlpha(.85f));
        populate(songFocus,std::array{"Balanced arrangement","Melody forward","Rhythm forward","Instrumental texture"},
            TRANS("Arrangement focus"),"song-draft-focus");
        populate(songDensity,std::array{"Sparse parts","Moderate density","Full arrangement"},
            TRANS("Part density"),"song-draft-density");
        songDensity.setSelectedId(2,dontSendNotification);
        songSummary.setMinimumHorizontalScale(.7f);
        songSummary.setFont(FontOptions(17.f,Font::bold));
        songTracks.setFont(FontOptions(16.f));
        status.setFont(FontOptions(16.f));
        summary.setFont(FontOptions(16.f));
        songBrief.setFont(FontOptions(17.f));
        brief.setFont(FontOptions(17.f));
        pattern.setFont(FontOptions(16.f));
        title.setFont(FontOptions(16.f));
        songTracks.setMinimumHorizontalScale(.65f);
        songTracks.setColour(Label::textColourId,accent);
        songPromptGuide.setComponentID("song-prompt-guide");
        songPromptGuide.insert = [this](const String& idea) {
            const auto existing = songBrief.getText().trim();
            const auto next = existing.isEmpty() ? idea : existing + "\n" + idea;
            if (next.length() <= 2000) {
                songBrief.setText(next);
                songBrief.moveCaretToEnd();
            } else status.setText(TRANS("Shorten the prompt before adding another idea."),dontSendNotification);
        };
        songView.setComponentID("song-preview-scroll");
        songView.setViewedComponent(&songPreview,false);
        songView.setScrollBarsShown(true,true);
        songZoom.setComponentID("song-preview-width");
        songZoom.setTitle(TRANS("Preview track width"));
        songZoom.addItem(TRANS("Fit width"),1);
        for (int i = 2; i <= 4; ++i) songZoom.addItem(String(i*100) + "%",i);
        songZoom.setSelectedId(1,dontSendNotification);
        songZoom.onChange = [this] { layoutSongPreview(); };
        songCandidates.setComponentID("song-candidates");
        songCandidates.setTitle(TRANS("Composition drafts"));
        songCandidates.setTextWhenNothingSelected(TRANS("No composition drafts yet"));
        songCandidates.onChange = [this] { selectSongCandidate(songCandidates.getSelectedId()); };
        localSong.setComponentID("compose-song-local");
        localSong.onClick = [this] {
            if (composing || stage != Destination::song) return;
            CompositionProposal draft{priorChordDraft.before,{},{},priorChordDraft.scope};
            const auto& reference = priorChordDraft.after.getSize() ? priorChordDraft.after : priorChordDraft.before;
            const auto chords = JSON::parse(reference.toString())["harmony"]["chords"];
            const LocalArrangement settings{songFocus.getSelectedId(),songDensity.getSelectedId(),localSongTake++};
            const auto result = writeComposition(draft.before,{},true,draft.after,chords,settings,draft.scope);
            if (result.wasOk()) {
                addSongCandidate(std::move(draft),TRANS("Local draft"));
                status.setText(TRANS("Compare drafts, then apply the one you want."),dontSendNotification);
            } else status.setText(result.getErrorMessage(),dontSendNotification);
            syncCompositionControls();
        };
        nextToSong.onClick = [this] {
            if (composing) return;
            stopListening();
            if (priorChordDraft.before != composition.before) clearSongCandidates();
            else if (priorChordDraft.after != composition.after) songCandidates.setSelectedId(0,dontSendNotification);
            priorChordDraft = composition;
            const auto& reference = composition.after.getSize() ? composition.after : composition.before;
            const auto source = JSON::parse(reference.toString());
            const auto& chords = source["harmony"]["chords"];
            if (!chords.isArray() || chords.size() == 0) return;
            const auto meter = source["timeline"]["meterChanges"][0];
            songSummary.setText(source["song"]["title"].toString() + "  /  " + source["song"]["key"]["label"].toString()
                + "  /  " + String(int(meter["numerator"])) + "/" + String(int(meter["denominator"]))
                + "  /  " + String(chords.size()) + " " + TRANS("chord events"),dontSendNotification);
            StringArray tracks;
            if (const auto* items = source["tracks"].getArray())
                for (const auto& track : *items) tracks.add(track["name"].toString());
            songTracks.setText(TRANS("Tracks") + "  /  " + tracks.joinIntoString(", "),dontSendNotification);
            songPreview.load(reference);
            layoutSongPreview();
            if (songCandidates.getSelectedId() != 0) selectSongCandidate(songCandidates.getSelectedId());
            showStage(Destination::song);
            status.setText(TRANS("Choose how the parts should play, then generate a draft."),dontSendNotification);
        };
        applyMusic.setComponentID("compose-apply");
        chordsOnly.onClick = [run] { run(false); };
        wholeSong.onClick = [run] { run(true); };
        applyMusic.onClick = [this, apply] {
            if (!apply || composition.after.getSize() == 0) return;
            stopListening();
            const auto committed = composition.after;
            const auto result = apply(composition);
            status.setText(result.wasOk() ? TRANS("Generated music applied to the arrangement.") : result.getErrorMessage(),
                           dontSendNotification);
            if (result.wasOk()) {
                composition = {committed,{},{},composition.scope};
                if (stage == Destination::song) {
                    priorChordDraft = composition;
                    clearSongCandidates();
                }
                if (auto* window = findParentComponentOfClass<DocumentWindow>()) window->setVisible(false);
            }
            syncCompositionControls();
        };
        backToChords.setComponentID("compose-back-to-chords");
        backToChords.onClick = [this] {
            composition = priorChordDraft;
            loadProgression(composition.after.getSize() > 0 ? composition.after : composition.before);
            showStage(Destination::chords);
            status.setText(TRANS("Review the progression and apply it to the chord lane."),dontSendNotification);
        };
        tuneTemplate.setComponentID("compose-new-template");
        tuneTemplate.onClick = [this] {
            stopListening();
            composition = {};
            priorChordDraft = {};
            clearSongCandidates();
            songBrief.clear();
            showStage(Destination::templateOnly);
            status.setText(TRANS("Create a template to continue to music generation."), dontSendNotification);
        };
        setSize(902, 594);
        regenerate();
    }

    ~GeneratorPanel() override {
        stopListening();
        mapView.setViewedComponent(nullptr, false);
        songView.setViewedComponent(nullptr,false);
        viewport.setViewedComponent(nullptr, false);
        partList.setViewedComponent(nullptr,false);
        setLookAndFeel(nullptr);
    }

    void showComposition(Destination next, const MemoryBlock& score, DraftScope scope = {}) {
        brief.clear();
        chordDrafts.clear();
        chordHistory.clear(dontSendNotification);
        composition = {score, {}, {},std::move(scope)};
        const auto source = JSON::parse(score.toString());
        promptGuide.setContext(source);
        songPromptGuide.setContext(source);
        const auto initialMeter = source["timeline"]["meterChanges"][0];
        ticksPerBar = jmax(1,int(source["ppq"]) * 4 * int(initialMeter["numerator"]) / jmax(1,int(initialMeter["denominator"])));
        songView.setViewPosition(0,0);
        const auto tempos = source["timeline"]["tempoChanges"];
        scoreBpm = tempos.size() ? jlimit(20.,300.,double(tempos[0]["bpm"])) : 120.;
        previewTempo.setValue(scoreBpm,dontSendNotification);
        loadProgression(score);
        showStage(Destination::chords);
        if (next == Destination::song) nextToSong.onClick();
        else chooseLocal(0);
    }

    void paint(Graphics& g) override {
        g.fillAll(background.darker(.13f));
        ColourGradient wash(background.interpolatedWith(surface, .36f), 0.f, 0.f,
                            background.darker(.22f), float(getWidth()), 63.f, false);
        g.setGradientFill(wash);
        g.fillRect(getLocalBounds().removeFromTop(65));
        g.setColour(accent.withAlpha(.45f));
        g.drawHorizontalLine(65, 0.f, float(getWidth()));
        label(g, TRANS(generatorTitle), {22, 8, 410, 31}, 24, true);
        const auto subtitle = stage == Destination::chords ? TRANS("Chord progression / Choose the harmony")
                            : stage == Destination::song ? TRANS("Song draft / Generate and compare arrangements")
                            : TRANS("Template / Choose the structure and parts");
        label(g, subtitle, {22, 39, 635, 20}, 13);
        if (stage == Destination::song) {
            for (const auto* control : std::array<const Component*,3>{&songFocus,&songDensity,&songBrief})
                label(g,control->getTitle(),control->getBounds().translated(0,-18).withHeight(16),13);
        }
        if (stage != Destination::templateOnly) return;
        drawPanel(g, settings);
        drawPanel(g, preview);
        label(g, TRANS("Choose a starting point"), settings.reduced(14).removeFromTop(22), 17, true);
        label(g, TRANS("Section plan"), preview.reduced(14).removeFromTop(22), 17, true);
        label(g, TRANS("Section name"), columns, 12);
        label(g, TRANS("Bars"), columns.withLeft(columns.getRight() - 206), 12);
        label(g, TRANS("Song position"), columns.withLeft(columns.getRight() - 100), 12);
        label(g, TRANS("Empty tracks to create"), partHeading, 14, true);
        for (const auto* item : std::array<const Component*,8>{&title,&genre,&mood,&form,&tempo,&meter,&key,&mode})
            label(g, item->getTitle(), item->getBounds().translated(0,-17).withHeight(16), 12);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(16);
        area.removeFromTop(63);
        auto bottom = area.removeFromBottom(40);
        busy.setBounds(getLocalBounds());
        if (stage != Destination::templateOnly) {
            auto destinations = bottom.removeFromRight(stage == Destination::chords ? jmin(465,bottom.getWidth()) : 232);
            if (stage == Destination::chords)
                applyMusic.setBounds(destinations.removeFromLeft(destinations.getWidth()/2).reduced(3,4));
            else applyMusic.setBounds(destinations.reduced(3,4));
            if (stage == Destination::chords) {
                nextToSong.setBounds(destinations.reduced(3,4));
                tuneTemplate.setBounds(bottom.removeFromLeft(150).reduced(0,4));
            } else backToChords.setBounds(bottom.removeFromLeft(174).reduced(0,4));
            status.setBounds(bottom.reduced(10,0));
            previewNotice.setBounds(area.removeFromBottom(25).reduced(3,0));
            if (stage == Destination::chords) {
                auto ideas = area.removeFromRight(jlimit(272,620,area.getWidth()*39/100));
                promptGuide.setBounds(ideas.withTrimmedLeft(10).withTrimmedTop(5));
                auto controls = area.removeFromTop(37);
                const int draftWidth = controls.getWidth()/3;
                for (auto& button : localChoices)
                    button.setBounds(controls.removeFromLeft(draftWidth).reduced(2,4));
                auto listen = area.removeFromTop(36);
                auditionSection.setBounds(listen.removeFromLeft(92).reduced(2,4));
                auditionSong.setBounds(listen.removeFromLeft(92).reduced(2,4));
                stopAudition.setBounds(listen.removeFromLeft(65).reduced(2,4));
                previewTempo.setBounds(listen.removeFromRight(106).reduced(2,4));
                resetAuditionTempo.setBounds(listen.removeFromRight(83).reduced(2,4));
                brief.setBounds(area.removeFromTop(60).reduced(2,3));
                auto ai = area.removeFromTop(36);
                chordsOnly.setBounds(ai.removeFromLeft(jmin(230,ai.getWidth()/2)).reduced(2,3));
                chordHistory.setBounds(ai.removeFromRight(jmin(250,ai.getWidth())).reduced(2,3));
                auto row = area.removeFromTop(37);
                sectionChoice.setBounds(row.removeFromLeft(jmin(160,row.getWidth()/3)).reduced(2,4));
                variation.setBounds(row.removeFromRight(91).reduced(2,4));
                updatePattern.setBounds(row.removeFromRight(97).reduced(2,4));
                pattern.setBounds(row.reduced(2,4));
            } else {
                auto ideas = area.removeFromRight(jlimit(272,540,area.getWidth()*34/100));
                songPromptGuide.setBounds(ideas.withTrimmedLeft(10).withTrimmedTop(5));
                songSummary.setBounds(area.removeFromTop(29).reduced(4,0));
                songTracks.setBounds(area.removeFromTop(29).reduced(4,0));
                area.removeFromTop(18);
                auto rules = area.removeFromTop(36);
                songFocus.setBounds(rules.removeFromLeft(rules.getWidth()/2).reduced(3,3));
                songDensity.setBounds(rules.reduced(3,3));
                area.removeFromTop(18);
                songBrief.setBounds(area.removeFromTop(65).reduced(3,3));
                auto listen = area.removeFromTop(36);
                auditionSong.setBounds(listen.removeFromLeft(135).reduced(2,4));
                stopAudition.setBounds(listen.removeFromLeft(65).reduced(2,4));
                previewTempo.setBounds(listen.removeFromRight(106).reduced(2,4));
                resetAuditionTempo.setBounds(listen.removeFromRight(83).reduced(2,4));
                auto generateRow = area.removeFromTop(38);
                localSong.setBounds(generateRow.removeFromLeft(generateRow.getWidth()/2).reduced(3,4));
                wholeSong.setBounds(generateRow.reduced(3,4));
                auto choices = area.removeFromTop(36);
                songZoom.setBounds(choices.removeFromRight(jmin(158,choices.getWidth()/3)).reduced(3,4));
                songCandidates.setBounds(choices.reduced(3,4));
            }
            const auto content = area.withTrimmedTop(12).withTrimmedBottom(8);
            if (stage == Destination::chords) {
                mapView.setBounds(content);
                progressionMap.resizeToWidth(mapView.getMaximumVisibleWidth());
            } else {
                songView.setBounds(content);
                layoutSongPreview();
            }
            return;
        }
        auto destinations = bottom.removeFromRight(jmin(465,bottom.getWidth()));
        generate.setBounds(destinations.removeFromLeft(destinations.getWidth()/2).reduced(3,4));
        createChords.setBounds(destinations.reduced(3,4));
        useCurrent.setBounds(bottom.removeFromLeft(jmin(220,bottom.getWidth())).reduced(3,4));
        status.setBounds(area.removeFromBottom(24));
        area.removeFromBottom(8);
        settings = area.removeFromLeft(jlimit(258,330,area.getWidth() * 37 / 100));
        area.removeFromLeft(12);
        preview = area;
        auto left = settings.reduced(14);
        left.removeFromTop(43);
        const auto single = [&](Component& c) { c.setBounds(left.removeFromTop(27)); left.removeFromTop(23); };
        single(title);
        single(genre);
        single(mood);
        single(form);
        auto formActions = left.removeFromTop(32);
        previewForm.setBounds(formActions.removeFromLeft(formActions.getWidth()/2).withTrimmedRight(3));
        findForm.setBounds(formActions.withTrimmedLeft(3));
        left.removeFromTop(24);
        const auto pair = [&](Component& a, Component& b) {
            auto row = left.removeFromTop(27);
            a.setBounds(row.removeFromLeft(row.getWidth()/2).withTrimmedRight(6));
            b.setBounds(row.withTrimmedLeft(6));
            left.removeFromTop(23);
        };
        pair(tempo,meter);
        pair(key,mode);

        auto right = preview.reduced(14);
        right.removeFromTop(30);
        summary.setBounds(right.removeFromTop(25));
        columns = right.removeFromTop(18);
        columns.removeFromRight(viewport.getScrollBarThickness());
        auto tracks = right.removeFromBottom(jlimit(150,260,right.getHeight()*47/100));
        partHeading = tracks.removeFromTop(24);
        const int rosterWidth = jmin(tracks.getWidth(),756);
        addTrack.setBounds(partHeading.withWidth(rosterWidth).removeFromRight(148).reduced(0,1));
        partHeading.setWidth(jmax(0,rosterWidth-152));
        partList.setBounds(tracks.withWidth(rosterWidth));
        layoutParts();
        viewport.setBounds(right);
        layoutSections();
    }

private:
    std::array<Component*,33> compositionControls() {
        return {&brief,&songView,&songZoom,&chordHistory,&chordsOnly,&wholeSong,&applyMusic,&tuneTemplate,&promptGuide,
                &songPromptGuide,&localSong,&songCandidates,&previewNotice,
                &localChoices[0],&localChoices[1],&localChoices[2],&variation,&sectionChoice,&pattern,&updatePattern,&mapView,
                &auditionSection,&auditionSong,&stopAudition,&previewTempo,&resetAuditionTempo,&backToChords,&nextToSong,&songBrief,&songFocus,&songDensity,&songSummary,&songTracks};
    }

    struct AddedPart {
        AuthoredPart data;
        ToggleButton selected;
        TextButton edit{"..."};
    };

    static void partCaption(ToggleButton& button,const AuthoredPart& part) {
        const auto role = part.customRole.isNotEmpty() ? part.customRole : TRANS(roleNames[size_t(part.role)]);
        button.setButtonText(part.name == role ? part.name : part.name + "  /  " + role);
        button.setTooltip(TRANS(partFunctions[size_t(part.role)]));
    }

    void refreshPart(size_t index) { partCaption(partChecks[index],partChoices[index]); }

    void layoutParts() {
        const int width = jmax(1,partList.getWidth()-partList.getScrollBarThickness());
        const int count = int(partChecks.size()) + addedParts.size();
        const auto set = [width](int i,ToggleButton& button,TextButton& edit) {
            auto cell = Rectangle<int>(i%2*(width/2),i/2*26,width/2,26).reduced(2,1);
            edit.setBounds(cell.removeFromRight(30).reduced(1,0));
            button.setBounds(cell);
        };
        for (int i=0;i<int(partChecks.size());++i) set(i,partChecks[size_t(i)],editParts[size_t(i)]);
        for (int i=0;i<addedParts.size();++i) {
            auto* row = addedParts[i];
            // Use the common container so tab order and scrolling follow the preset and added rows.
            set(int(partChecks.size())+i,row->selected,row->edit);
        }
        const int end = ((count+1)/2)*26;
        partGrid.setSize(width,end);
    }

    void appendTrack(bool drum) {
        if (selectedParts().size() + selectedAddedParts().size() >= OstfpPreview::maxTracks) return;
        auto* row = addedParts.add(new AddedPart());
        row->data = {TRANS(drum ? "New drum track" : "New MIDI track"),drum ? 6 : 1,drum ? 0 : -1,
                     "part-" + Uuid().toString(),drum};
        row->selected.setToggleState(true,dontSendNotification);
        partCaption(row->selected,row->data);
        row->selected.onClick = [this] { updatePreview(); };
        row->edit.setTitle(TRANS("Edit instrument part"));
        row->edit.onClick = [this,row] {
            editPartDialog(row->data,row->data.drum,row->edit,[this,row](AuthoredPart choice) {
                row->data = std::move(choice);
                partCaption(row->selected,row->data);
            },[this,row] {
                addedParts.removeObject(row);
                layoutParts();
                updatePreview();
            });
        };
        partGrid.addAndMakeVisible(row->selected);
        partGrid.addAndMakeVisible(row->edit);
        layoutParts();
        updatePreview();
        partList.setViewPosition(0,partGrid.getHeight());
        row->edit.onClick();
    }

    void editPart(size_t index) {
        editPartDialog(partChoices[index],String(parts[index].type) == "drum",editParts[index],
            [this,index](AuthoredPart choice) { partChoices[index] = std::move(choice); refreshPart(index); });
    }

    void editPartDialog(AuthoredPart part,bool drums,Component& anchor,std::function<void(AuthoredPart)> save,
                        std::function<void()> remove = {}) {
        constexpr auto nameKey = "name";
        constexpr auto roleKey = "role";
        constexpr auto programKey = "program";
        auto* window = new AlertWindow(TRANS("Edit instrument part"),TRANS("Leave the program blank to send no MIDI program change."),
                                      MessageBoxIconType::NoIcon,&anchor);
        window->addTextEditor(nameKey,part.name,TRANS("Track name"));
        window->getTextEditor(nameKey)->setInputRestrictions(64);
        StringArray roles;
        std::vector<int> roleIndices;
        for (size_t i = 0; i < roleNames.size(); ++i) if (drums == (i == 4 || i == 6)) {
            roles.add(TRANS(roleNames[i]));
            roleIndices.push_back(int(i));
        }
        window->addComboBox(roleKey,roles,TRANS("Musical role"));
        window->getComboBoxComponent(roleKey)->setSelectedItemIndex(
            int(std::find(roleIndices.begin(),roleIndices.end(),part.role)-roleIndices.begin()),dontSendNotification);
        window->addTextEditor("custom-role",part.customRole,TRANS("Custom role name (optional)"));
        window->getTextEditor("custom-role")->setInputRestrictions(64);
        window->addTextEditor(programKey,part.program < 0 ? String{} : String(part.program),TRANS("Program number"));
        window->getTextEditor(programKey)->setInputRestrictions(3,"0123456789");
        window->addButton(TRANS("Apply"),1,KeyPress(KeyPress::returnKey));
        window->addButton(TRANS("Cancel"),0,KeyPress(KeyPress::escapeKey));
        if (remove) window->addButton(TRANS("Remove track"),2);
        auto* accept = window->getButton(TRANS("Apply"));
        const auto update = [window,accept] {
            accept->setEnabled(window->getTextEditorContents("name").trim().isNotEmpty()
                && window->getTextEditorContents("program").getIntValue() <= 127);
        };
        window->getTextEditor(nameKey)->onTextChange = update;
        window->getTextEditor(programKey)->onTextChange = update;
        window->enterModalState(true,ModalCallbackFunction::create(
            [safe=SafePointer<GeneratorPanel>(this),window,part=std::move(part),save=std::move(save),
             remove=std::move(remove),roles=std::move(roleIndices)](int accepted) mutable {
                if (!safe || !accepted) return;
                if (accepted == 2) {
                    if (remove) remove();
                    return;
                }
                const auto name = window->getTextEditorContents("name").trim();
                const auto program = window->getTextEditorContents("program");
                const int selected = window->getComboBoxComponent("role")->getSelectedItemIndex();
                if (name.isEmpty() || program.getIntValue() > 127 || !isPositiveAndBelow(selected,int(roles.size()))) return;
                part.name = name;
                part.role = roles[size_t(selected)];
                part.customRole = window->getTextEditorContents("custom-role").trim();
                part.program = program.isEmpty() ? -1 : program.getIntValue();
                save(std::move(part));
            }),true);
    }

    void clearSongCandidates() {
        songIdeas.clear();
        songCandidates.clear(dontSendNotification);
        localSongTake = 0;
    }

    void selectSongCandidate(int id) {
        if (id <= 0 || id > int(songIdeas.size())) return;
        stopListening();
        composition = songIdeas[size_t(id-1)];
        songPreview.load(composition.after);
        layoutSongPreview();
        syncCompositionControls();
    }

    void addSongCandidate(CompositionProposal draft, const String& label) {
        songIdeas.push_back(std::move(draft));
        const int id = int(songIdeas.size());
        songCandidates.addItem(label + " " + String(id),id);
        songCandidates.setSelectedId(id,dontSendNotification);
        selectSongCandidate(id);
    }

    void stopListening() {
        stopTimer();
        if (audition) audition->stop();
        songPreview.setPlayhead({});
        progressionMap.setPlayhead({});
        stopAudition.setEnabled(false);
        if (status.getText() == TRANS("Listening with the built-in GM preview."))
            status.setText(stage == Destination::song ? TRANS("Compare drafts, then apply the one you want.")
                : TRANS("Review the progression and apply it to the chord lane."),dontSendNotification);
    }

    void layoutSongPreview() {
        const int scale = jmax(1,songZoom.getSelectedId());
        const int scrollbar = songView.getScrollBarThickness();
        const int height = jmax(1,songView.getHeight() - (scale > 1 ? scrollbar : 0));
        const int width = jmax(1,songView.getWidth() - (songPreview.minimumHeight() > height ? scrollbar : 0));
        songPreview.setSize(width*scale,jmax(height,songPreview.minimumHeight()));
    }

    void updatePlayhead() {
        const double tick = audition->currentTick();
        if (stage == Destination::song) {
            songPreview.setPlayhead(tick);
            const int x = songPreview.playheadX();
            const auto visible = songView.getViewArea();
            if (x < visible.getX() || x >= visible.getRight()-4)
                songView.setViewPosition(jmax(0,x-visible.getWidth()/5),songView.getViewPositionY());
        } else {
            progressionMap.setPlayhead(1. + tick/ticksPerBar);
            const auto cell = progressionMap.playheadCell();
            if (!cell.isEmpty() && !mapView.getViewArea().contains(cell))
                mapView.setViewPosition(0,jmax(0,cell.getY()-28));
        }
    }

    void timerCallback() override {
        if (!isShowing() || !audition || !audition->isPlaying()) stopListening();
        else updatePlayhead();
    }

    void selectDraft(int index) {
        for (int i = 0; i < int(localChoices.size()); ++i)
            localChoices[size_t(i)].setToggleState(i == index,dontSendNotification);
    }

    void chooseLocal(int index) {
        const auto score = JSON::parse(composition.before.toString());
        for (auto& row : progression)
            row.getDynamicObject()->setProperty("chords",localPattern(score,row,index));
        std::fill(variations.begin(),variations.end(),index);
        if (rebuildProgression()) recordChordDraft(TRANS("Local draft") + " " + String(index + 1),index);
    }

    void recordChordDraft(const String& name, int local = -1) {
        selectDraft(local);
        chordDrafts.push_back({composition.after,variations,local});
        const int id = int(chordDrafts.size());
        chordHistory.addItem(TRANS("Chord drafts") + " " + String(id) + "  /  " + name,id);
        chordHistory.setSelectedId(id,dontSendNotification);
        chordHistory.setEnabled(!composing);
    }

    void loadProgression(const MemoryBlock& score) {
        const int oldIndex = jmax(0,sectionChoice.getSelectedItemIndex());
        progression = chordPatterns(score);
        variations.assign(size_t(progression.size()), 0);
        sectionChoice.clear(dontSendNotification);
        for (const auto& row : progression)
            sectionChoice.addItem(row["name"].toString() + " / " + String(int(row["first"])), sectionChoice.getNumItems() + 1);
        sectionChoice.setSelectedItemIndex(jmin(oldIndex,progression.size() - 1),dontSendNotification);
        showPattern();
    }

    void showPattern() {
        StringArray cells;
        const int index = sectionChoice.getSelectedItemIndex();
        promptGuide.setSection(isPositiveAndBelow(index,progression.size()) ? progression[index]["name"].toString() : String{});
        if (isPositiveAndBelow(index, progression.size()))
            if (const auto* values = progression[index]["chords"].getArray())
                for (const auto& value : *values) cells.add(value.toString());
        pattern.setText(cells.joinIntoString(" "), false);
        progressionMap.bind(progression, index, mapView.getMaximumVisibleWidth());
    }

    bool rebuildProgression() {
        stopListening();
        MemoryBlock bytes;
        const auto result = writeComposition(composition.before, toolObject({{"sections",progression}}), false, bytes,{},{},composition.scope);
        if (result.failed()) {
            status.setText(result.getErrorMessage(), dontSendNotification);
            return false;
        }
        const auto updatedMap = chordPatterns(bytes);
        for (int i = 0; i < progression.size(); ++i)
            progression.getReference(i).getDynamicObject()->setProperty("barCells",updatedMap[i]["barCells"]);
        composition.after = std::move(bytes);
        showPattern();
        status.setText(TRANS("Review the progression and apply it to the chord lane."), dontSendNotification);
        syncCompositionControls();
        return true;
    }

    void syncCompositionControls() {
        for (Component* control : std::array<Component*,8>{&chordsOnly,&wholeSong,&tuneTemplate,&promptGuide,&variation,&updatePattern,&previewTempo,&resetAuditionTempo})
            control->setEnabled(!composing);
        chordHistory.setEnabled(!composing && !chordDrafts.empty());
        busy.setVisible(composing);
        for (auto& button : localChoices) button.setEnabled(!composing);
        brief.setReadOnly(composing);
        const bool canListen = !composing && audition && (composition.after.getSize() > 0 || composition.before.getSize() > 0);
        auditionSection.setEnabled(canListen);
        auditionSong.setEnabled(canListen && (stage != Destination::song || songCandidates.getSelectedId() > 0));
        sectionChoice.setEnabled(!composing);
        pattern.setReadOnly(composing);
        songBrief.setReadOnly(composing);
        localSong.setEnabled(!composing);
        songCandidates.setEnabled(!composing && !songIdeas.empty());
        songPromptGuide.setEnabled(!composing);
        songFocus.setEnabled(!composing);
        songDensity.setEnabled(!composing);
        backToChords.setEnabled(!composing);
        nextToSong.setEnabled(!composing && composition.before.getSize() > 0);
        applyMusic.setEnabled(!composing && composition.after.getSize() > 0
            && (stage == Destination::chords || songCandidates.getSelectedId() > 0));
    }

    void showStage(Destination next) {
        stage = next;
        const bool music = next != Destination::templateOnly;
        for (auto* child : getChildren()) child->setVisible(!music);
        for (auto* child : compositionControls()) child->setVisible(false);
        if (music) {
            applyMusic.setVisible(true);
            previewNotice.setVisible(true);
            auditionSong.setButtonText(next == Destination::song ? TRANS("Listen to draft") : TRANS("Listen song"));
            tuneTemplate.setVisible(next == Destination::chords);
            if (next == Destination::chords) {
                for (auto* child : std::array<Component*,19>{&brief,&chordHistory,&chordsOnly,&promptGuide,&localChoices[0],&localChoices[1],
                    &localChoices[2],&variation,&sectionChoice,&pattern,&updatePattern,&mapView,&auditionSection,&auditionSong,
                    &stopAudition,&previewTempo,&resetAuditionTempo,&nextToSong,&applyMusic}) child->setVisible(true);
                applyMusic.setButtonText(TRANS("Apply chords and close"));
            } else {
                for (auto* child : std::array<Component*,16>{&backToChords,&wholeSong,&songSummary,&songTracks,
                    &songFocus,&songDensity,&songBrief,&songView,&songZoom,&songPromptGuide,&localSong,&songCandidates,
                    &auditionSong,&stopAudition,&previewTempo,&resetAuditionTempo}) child->setVisible(true);
                applyMusic.setButtonText(TRANS("Apply composition and close"));
            }
        }
        status.setVisible(true);
        syncCompositionControls();
        resized();
        repaint();
    }

    template<size_t N>
    static void populate(ComboBox& box, const std::array<const char*,N>& names, const String& caption, const char* id) {
        box.setTitle(caption);
        box.setComponentID(id);
        for (size_t i = 0; i < names.size(); ++i) box.addItem(TRANS(names[i]), int(i + 1));
        box.setSelectedId(1, dontSendNotification);
    }

    void label(Graphics& g, const String& text, Rectangle<int> box, float size, bool strong = false) const {
        g.setColour(strong ? accent : ostfstudio::console::controlText.withAlpha(.81f));
        g.setFont(Font(FontOptions(size + 2.f,strong ? Font::bold : Font::plain)));
        g.drawFittedText(text, box, Justification::centredLeft, 1);
    }

    void drawPanel(Graphics& g, Rectangle<int> box) const {
        g.setColour(background.interpolatedWith(surface,.23f));
        g.fillRoundedRectangle(box.toFloat(),8.f);
        g.setColour(surface.brighter(.12f));
        g.drawRoundedRectangle(box.toFloat().reduced(.5f),8.f,1.f);
    }

    std::array<int, 3> selection() const {
        return {genre.getSelectedId() - 1, mood.getSelectedId() - 1, form.getSelectedId() - 1};
    }

    bool templateCurrent() const { return appliedSelection && *appliedSelection == selection(); }

    void findTemplate() {
        auto* window = new AlertWindow(TRANS("Find a template"),TRANS("Search all genres and song forms."),
                                       MessageBoxIconType::NoIcon,&findForm);
        window->addTextEditor("query",{},TRANS("Genre") + " / " + TRANS("Song form"));
        window->addComboBox("results",{},TRANS("Song form"));
        window->addButton(TRANS("Preview form"),1,KeyPress(KeyPress::returnKey));
        window->addButton(TRANS("Cancel"),0,KeyPress(KeyPress::escapeKey));
        constexpr int formCount = int(genres.front().forms.size());
        auto* input = window->getTextEditor("query");
        auto* results = window->getComboBoxComponent("results");
        auto* preview = window->getButton(TRANS("Preview form"));
        input->onTextChange = [input,results,preview] {
            const auto query = input->getText().trim();
            results->clear(dontSendNotification);
            for (int g = 0; g < int(genres.size()); ++g) {
                const auto& entry = genres[size_t(g)];
                for (int f = 0; f < formCount; ++f) {
                    const auto name = entry.forms[size_t(f)].name;
                    const auto label = TRANS(entry.name) + " / " + TRANS(name);
                    if (query.isEmpty() || label.containsIgnoreCase(query) || (String(entry.name) + " / " + name).containsIgnoreCase(query))
                        results->addItem(label,g * formCount + f + 1);
                }
            }
            results->setSelectedItemIndex(0,dontSendNotification);
            results->setEnabled(results->getNumItems() > 0);
            preview->setEnabled(results->isEnabled());
        };
        input->onTextChange();
        window->enterModalState(true,ModalCallbackFunction::create(
            [safe=SafePointer<GeneratorPanel>(this),results](int accepted) {
                if (!safe || !accepted || results->getSelectedId() == 0) return;
                const int selected = results->getSelectedId() - 1;
                safe->genre.setSelectedId(selected/formCount + 1,dontSendNotification);
                safe->refreshForms();
                safe->form.setSelectedId(selected%formCount + 1,dontSendNotification);
                safe->regenerate();
            }),true);
    }

    void refreshForms() {
        const auto index = genre.getSelectedId() - 1;
        if (listedGenre == index || index < 0) return;
        listedGenre = index;
        form.clear(dontSendNotification);
        for (const auto& pattern : genres[size_t(index)].forms)
            form.addItem(TRANS(pattern.name), form.getNumItems() + 1);
        form.setSelectedId(1, dontSendNotification);
    }

    std::optional<MemoryBlock> buildTemplate() {
        if (!templateCurrent()) return {};
        std::vector<AuthoredSection> plan;
        for (auto* section : sectionRows) plan.push_back(section->section());
        auto songTitle = title.getText().trim();
        if (songTitle.isEmpty()) songTitle = TRANS("New song");
        MemoryBlock bytes;
        const auto result = writeTemplate(songTitle, genre.getSelectedId() - 1, mood.getSelectedId() - 1,
            roundToInt(tempo.getValue()), meter.getSelectedId() - 1, key.getSelectedId() - 1,
            mode.getSelectedId() == 2, plan, selectedParts(), partChoices, bytes,selectedAddedParts());
        if (result.wasOk()) return bytes;
        status.setText(result.getErrorMessage(), dontSendNotification);
        return {};
    }

    bool regenerate() {
        refreshForms();
        const auto choice = selection();
        const auto draft = module->run(choice[0], choice[1], choice[2]);
        if (!draft) {
            appliedSelection.reset();
            updatePreview();
            status.setText(TRANS("The structure template could not be created."), dontSendNotification);
            return false;
        }
        tempo.setValue(draft->bpm, dontSendNotification);
        meter.setSelectedId(draft->meter+1, dontSendNotification);
        key.setSelectedId(draft->key+1, dontSendNotification);
        mode.setSelectedId(draft->minor ? 2 : 1, dontSendNotification);
        auto room = int(OstfpPreview::maxTracks - selectedAddedParts().size());
        for (size_t i = 0; i < partChecks.size(); ++i) {
            const bool selected = room > 0 && std::find(draft->tracks.begin(),draft->tracks.end(),int(i)) != draft->tracks.end();
            partChecks[i].setToggleState(selected,dontSendNotification);
            if (selected) --room;
        }
        sectionRows.clear();
        for (const auto& section : draft->sections) appendSection(section);
        appliedSelection = choice;
        layoutSections();
        viewport.setViewPosition(0,0);
        updatePreview();
        status.setText(TRANS("Form preview updated") + " · " + genre.getText() + " / " + form.getText(), dontSendNotification);
        return true;
    }

    void appendSection(Section section) {
        auto* row = sectionRows.add(new SectionRow(section, sectionRows.size(), [this] { updatePreview(); }));
        sectionGrid.addAndMakeVisible(row);
        row->actions.onClick = [this,row] {
            const int index = sectionRows.indexOf(row);
            PopupMenu menu;
            menu.addItem(1, TRANS("Move section up"), index > 0);
            menu.addItem(2, TRANS("Move section down"), index < sectionRows.size() - 1);
            menu.addItem(3, TRANS("Remove section"), sectionRows.size() > 1);
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&row->actions),
                [safe = SafePointer<GeneratorPanel>(this), anchor = SafePointer<SectionRow>(row)](int item) {
                    if (!safe || !anchor || !item || !safe->templateCurrent()) return;
                    const int at = safe->sectionRows.indexOf(anchor.getComponent());
                    if (item == 1 && at > 0) safe->sectionRows.move(at,at - 1);
                    if (item == 2 && at < safe->sectionRows.size() - 1) safe->sectionRows.move(at,at + 1);
                    if (item == 3 && safe->sectionRows.size() > 1) safe->sectionRows.remove(at);
                    safe->layoutSections();
                    safe->updatePreview();
                });
        };
    }

    void layoutSections() {
        const int width = jmax(1, viewport.getWidth() - viewport.getScrollBarThickness());
        sectionGrid.setSize(width, sectionRows.size() * 34 + 34);
        addSection.setBounds(0,sectionRows.size()*34+3,154,27);
        for (int i = 0; i < sectionRows.size(); ++i) sectionRows[i]->setBounds(0, i * 34, width, 34);
    }

    std::vector<int> selectedParts() const {
        std::vector<int> selected;
        for (size_t i = 0; i < partChecks.size(); ++i)
            if (partChecks[i].getToggleState()) selected.push_back(int(i));
        return selected;
    }

    std::vector<AuthoredPart> selectedAddedParts() const {
        std::vector<AuthoredPart> selected;
        for (auto* row : addedParts)
            if (row->selected.getToggleState()) selected.push_back(row->data);
        return selected;
    }

    void updatePreview() {
        int bar = 1;
        for (auto* row : sectionRows) {
            const int next = bar + row->section().bars;
            row->range.setText(String(bar) + "–" + String(next - 1), dontSendNotification);
            bar = next;
        }
        const auto count = int(selectedParts().size()+selectedAddedParts().size());
        const bool room = count < int(OstfpPreview::maxTracks);
        addTrack.setEnabled(room);
        for (auto& toggle : partChecks) toggle.setEnabled(room || toggle.getToggleState());
        for (auto* row : addedParts)
            row->selected.setEnabled(room || row->selected.getToggleState());
        const auto presetName = appliedSelection
            ? TRANS(genres[size_t((*appliedSelection)[0])].forms[size_t((*appliedSelection)[2])].name) + "   /   "
            : String{};
        summary.setText(presetName + String(bar - 1) + " " + TRANS("bars") + "   /   " + String(count) + " "
            + TRANS("empty tracks"), dontSendNotification);
        const bool current = templateCurrent();
        for (auto* row : sectionRows) row->actions.setEnabled(current);
        addSection.setEnabled(current && sectionRows.size() < maxSections);
        for (auto* action : {&generate,&createChords}) action->setEnabled(!current || count > 0);
    }

    std::shared_ptr<GeneratorModule> module;
    GeneratorLookAndFeel style;
    Colour background, surface, accent;
    TextEditor title;
    ComboBox genre,mood,form,meter,key,mode,sectionChoice;
    Slider tempo, previewTempo;
    double scoreBpm = 120.;
    TextButton resetAuditionTempo{TRANS("Reset tempo")};
    TextButton previewForm{TRANS("Preview form")}, generate{TRANS("Create template only")}, addSection{TRANS("Add section")};
    TextButton findForm{TRANS("Find a template")};
    TextButton createChords{TRANS("Create and plan chords")};
    TextButton useCurrent{TRANS("Use open project")};
    Label status, summary, previewNotice;
    TextEditor brief, pattern;
    ostfstudio::AiGenerationButton chordsOnly{TRANS("Generate chords only")}, wholeSong{TRANS("Generate arrangement with AI")};
    ostfstudio::AiGenerationOverlay busy;
    TextButton backToChords{TRANS("Back to chord progression")}, nextToSong{TRANS("Continue to song draft")};
    TextEditor songBrief;
    TextButton localSong{TRANS("Generate local draft")};
    ComboBox songFocus,songDensity,songCandidates;
    SongPreview songPreview;
    Viewport songView;
    ComboBox songZoom;
    int ticksPerBar = 1;
    PromptIdeas songPromptGuide{true};
    std::vector<CompositionProposal> songIdeas;
    int localSongTake = 0;
    Label songSummary,songTracks;
    TextButton applyMusic{TRANS("Apply music")}, tuneTemplate{TRANS("New template")};
    struct ChordDraft { MemoryBlock score; std::vector<int> variations; int local; };
    std::vector<ChordDraft> chordDrafts;
    ComboBox chordHistory;
    std::array<TextButton,3> localChoices;
    TextButton variation{TRANS("Try variation")}, updatePattern{TRANS("Update section")};
    PromptIdeas promptGuide;
    TextButton auditionSection{TRANS("Listen section")}, auditionSong{TRANS("Listen song")}, stopAudition{TRANS("Stop")};
    Destination stage = Destination::templateOnly;
    bool composing = false;
    Array<var> progression;
    std::vector<int> variations;
    ProgressionMap progressionMap;
    Viewport mapView;
    CompositionProposal composition, priorChordDraft;
    std::unique_ptr<GeneratorAudition> audition;
    std::array<ToggleButton, parts.size()> partChecks;
    std::array<TextButton, parts.size()> editParts;
    std::array<AuthoredPart, parts.size()> partChoices;
    Component partGrid;
    Viewport partList;
    TextButton addTrack{TRANS("Add a track")};
    OwnedArray<AddedPart> addedParts;
    Component sectionGrid;
    Viewport viewport;
    OwnedArray<SectionRow> sectionRows;
    Rectangle<int> settings,preview,columns,partHeading;
    int listedGenre = -1;
    std::optional<std::array<int, 3>> appliedSelection;
};
}

std::unique_ptr<ostfstudio::tools::NativeTool> MainComponent::createProjectGeneratorTool() {
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return {};
    return std::make_unique<GeneratorProcessor>([this,module](AudioProcessor& processor) -> std::unique_ptr<Component> {
        const auto safe = Component::SafePointer<MainComponent>(this);
        auto generation = std::make_shared<decltype(projectGeneration_)>(projectGeneration_);
        const auto current = [safe, generation] { return safe && safe->projectGeneration_ == *generation; };
        const auto canCompose = [safe, current] {
            return current() && safe->project_ && !safe->recordTrack_ && safe->project_->addedClips.empty();
        };
        auto open = [safe, generation, current](Component& panel, GeneratorPanel::BuildTemplate build, Destination destination) {
            auto owner = Component::SafePointer<GeneratorPanel>(dynamic_cast<GeneratorPanel*>(&panel));
            if (!current() || safe->recordTrack_) return;
            auto apply = [safe, generation, current, build = std::move(build), owner, destination](int accepted) {
                if (!accepted || !current() || !owner || safe->recordTrack_) return;
                const auto bytes = build();
                if (!bytes) return;
                auto* window = owner->findParentComponentOfClass<DocumentWindow>();
                auto& slots = safe->laneTools_[0].toolSlots;
                const auto slot = std::find_if(slots.begin(), slots.end(),
                    [window](const auto& entry) { return window && entry->editor.get() == window; });
                if (slot == slots.end()) return;
                // Keep the current tool and editor alive across adoption of the new score.
                auto generator = std::move(*slot);
                slots.erase(slot);
                MemoryInputStream stream(*bytes, false);
                const bool opened = safe->openPreview(stream, {}, true);
                slots.push_back(std::move(generator));
                safe->laneTools_[0].tools.setButtonText(TRANS("Global Tools") + " " + String(int(slots.size())));
                if (!opened) return;
                *generation = safe->projectGeneration_;
                safe->setWorkspaceMode(WorkspaceMode::arrangement);
                safe->markSessionEdited();
                if (destination == Destination::templateOnly) {
                    window->setVisible(false);
                    safe->statusLabel_.setText(TRANS("Template created."), dontSendNotification);
                } else {
                    owner->showComposition(destination, safe->project_->sourceScore);
                    window->toFront(true);
                }
            };
            if (safe->project_) {
                const bool unsaved = safe->sessionEdited_ || safe->savedScore_ != safe->project_->sourceScore;
                const auto message = unsaved
                    ? TRANS("Replace the current project with the template and discard unsaved changes?")
                    : TRANS("Replace the current project with the template?");
                AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon, TRANS(generatorTitle),
                    message, TRANS("Open template"), TRANS("Cancel"), &panel,
                    ModalCallbackFunction::create(std::move(apply)));
            } else MessageManager::callAsync([apply = std::move(apply)] { apply(1); });
        };
        auto compose = [safe, canCompose](String brief, bool wholeSong, const CompositionProposal& draft,
                                         GeneratorPanel::GenerationStatus progress,
                                         std::function<void(CompositionProposal)> reply) {
            if (!canCompose()) {
                reply({{}, {}, TRANS("Finish recording or consolidate added clips before generating music.")});
                return;
            }
            const auto provider = safe->activeAi_;
            if (!provider) {
                reply({{}, {}, TRANS("No AI provider is configured. Connect a provider to generate with AI.")});
                return;
            }
            auto before = safe->project_->sourceScore;
            var score = JSON::parse(before.toString());
            var draftChords;
            if (draft.after.getSize() != 0 && draft.before == before) {
                auto reference = JSON::parse(draft.after.toString())["harmony"]["chords"];
                score["harmony"].getDynamicObject()->setProperty("chords",reference);
                if (wholeSong) draftChords = std::move(reference);
            } else if (wholeSong && draft.after.getSize() != 0) {
                reply({{}, {}, TRANS("The score changed during generation. Generate a new proposal.")});
                return;
            }
            if (stepsInBar(score) == 0 || score["timeline"]["sections"].size() == 0 || score["tracks"].size() == 0) {
                reply({{}, {}, TRANS("The generator needs an open template with sections, tracks and a single meter.")});
                return;
            }
            const auto scope = draft.scope;
            const auto prompt = compositionPrompt(score, brief, wholeSong, scope);
            safe->aiConnectionWorker_.addJob([provider, prompt, wholeSong, draftChords, scope, before = std::move(before),
                                               progress = std::move(progress), reply = std::move(reply)] {
                const auto report = [&](String message) {
                    MessageManager::callAsync([progress,message = std::move(message)] { progress(message); });
                };
                if (!provider->connected()) {
                    MessageManager::callAsync([reply] { reply({{}, {}, TRANS("AI is disconnected. Sign in to your provider and try again.")}); });
                    return;
                }
                report(wholeSong ? TRANS("Connected. Waiting for the MIDI arrangement from AI...")
                                 : TRANS("Connected. Waiting for a chord progression from AI..."));
                var response;
                CompositionProposal proposal{before, {}, {},scope};
                const auto result = provider->request(prompt, compositionSchema, {}, response);
                if (result.wasOk()) report(TRANS("AI response received. Validating the score..."));
                const auto checked = result.wasOk() ? writeComposition(before, response, wholeSong, proposal.after,draftChords,{},scope) : result;
                if (checked.failed()) proposal.error = checked.getErrorMessage();
                MessageManager::callAsync([reply, proposal = std::move(proposal)]() mutable { reply(std::move(proposal)); });
            });
        };
        auto applyMusic = [safe, canCompose](const CompositionProposal& proposal) {
            if (!canCompose() || safe->project_->sourceScore != proposal.before)
                return Result::fail(TRANS("The score changed during generation. Generate a new proposal."));
            const bool playing = safe->transportActive_;
            if (playing) safe->stopTransport();
            const auto result = safe->project_->restoreNoteScore(proposal.after);
            if (result.wasOk()) {
                safe->rememberScoreEdit(proposal.before, "Apply generated music");
                safe->theory_.reset();
                safe->refreshTheory();
            }
            safe->finishNoteEdit(playing);
            return result;
        };
        auto readCurrent = [safe,canCompose]() -> CompositionProposal {
            if (!canCompose())
                return {{},{},TRANS("Open a project and finish recording or consolidate added clips first.")};
            const auto& bytes = safe->project_->sourceScore;
            const auto score = JSON::parse(bytes.toString());
            const auto tracks = score["tracks"];
            const auto sections = score["timeline"]["sections"];
            const int barTicks = stepsInBar(score) * (int(score["ppq"])/4);
            if (barTicks <= 0 || !sections.isArray() || sections.size() == 0 || !tracks.isArray()
                || std::any_of(sections.getArray()->begin(),sections.getArray()->end(),[barTicks](const var& section) {
                    return int(section["start"]) % barTicks != 0 || int(section["duration"]) % barTicks != 0
                        || int(section["duration"]) <= 0;
                })) return {{},{},TRANS("Use a project with one meter and sections aligned to whole bars.")};
            DraftScope scope{true,{}};
            for (size_t i = 0; i < safe->project_->sourceTrackCount(); ++i)
                if (safe->project_->trackKinds[i] == ostfstudio::TrackKind::audio)
                    scope.excludedTracks.add(safe->project_->trackIds[int(i)]);
            for (const auto& track : *tracks.getArray())
                if (acceptsMidi(track,scope)) return {bytes,{},{},std::move(scope)};
            return {{},{},TRANS("The open project has no MIDI tracks for composition.")};
        };
        return std::make_unique<GeneratorPanel>(module, std::move(open), finish(), std::move(compose), std::move(applyMusic),
            &processor, [safe]() -> AudioDeviceManager* { return safe ? &safe->ensureDeviceSettings().devices() : nullptr; },std::move(readCurrent));
    });
}

int checkProjectGenerator(bool expectInstalled) {
    MainComponent studio;
    studio.setSize(1300, 830);
    studio.setVisible(true);
    studio.newProject();
    studio.setWorkspaceMode(MainComponent::WorkspaceMode::arrangement);
    const auto menuNames = studio.getMenuBarNames();
    const auto menuLabels = [&](const String& name) {
        StringArray labels;
        const auto menu = studio.getMenuForIndex(menuNames.indexOf(name),{});
        for (PopupMenu::MenuItemIterator it(menu,true); it.next();) labels.add(it.getItem().text);
        return labels;
    };
    if (menuNames.contains(TRANS("Mode")) || !menuNames.contains(TRANS("Convert"))) return 147;
    const auto files = menuLabels(TRANS("File")), conversions = menuLabels(TRANS("Convert"));
    for (auto* label : {"New project","Open project...","Save as OSTF...","Save as OSTFP..."})
        if (!files.contains(translate(label)) || conversions.contains(translate(label))) return 148;
    for (auto* label : {"Import DAWproject...","Import and transcription","Export DAWproject...",
                        "Export mix as audio...","Save as MIDI (SMF)","Export MusicXML...","Export ChordPro...",
                        "Export Synthesizer V (.svp)","Export VOCALOID (.vsqx)","Export OpenUtau (.ustx)","Print"})
        if (files.contains(translate(label)) || !conversions.contains(translate(label))) return 149;
    if (!menuLabels(TRANS("Edit")).contains(TRANS("Song information..."))
        || !menuLabels(TRANS("Settings")).contains(TRANS("Generation providers..."))
        || files.contains(TRANS("Generation providers..."))) return 150;
    auto& browser = studio.ensurePluginBrowser();
    const auto description = generatorDescription();
    const auto advertised = browser.find(description.createIdentifierString());
    if (advertised.has_value() != expectInstalled) return 13;
    if (!expectInstalled) {
        studio.restoreTools(MainComponent::globalToolOwner, juce::JSON::parse(
            R"([{"class":"ostf-tool:new-project-generator","name":"New Project Generator","enabled":true}])"));
        auto& slot = *studio.laneTools_[0].toolSlots.back();
        studio.openTool(MainComponent::globalToolOwner, slot);
        return slot.processor() || slot.editor || slot.key != "ostf-tool:new-project-generator" ? 14 : 0;
    }
    const auto id = "ostf-tool:" + description.createIdentifierString();
    const juce::DragAndDropTarget::SourceDetails drop(id, &browser, studio.rowOverlay_.getBounds().getCentre());
    studio.itemDragMove(drop);
    if (!studio.globalToolDropHighlight_) return 15;
    studio.itemDropped(drop);
    if (studio.laneTools_[0].toolSlots.size() != 1) return 16;
    const auto& slot = *studio.laneTools_[0].toolSlots.front();
    if (!slot.native || slot.plugin || !slot.editor || slot.key != "ostf-tool:new-project-generator") return 17;
    auto* toolEditor = dynamic_cast<AudioProcessorEditor*>(slot.editor->getContentComponent());
    const auto* constrainer = toolEditor ? toolEditor->getConstrainer() : nullptr;
    if (!constrainer || constrainer->getMaximumWidth() < 10000 || constrainer->getMaximumHeight() < 10000) return 27;
    studio.itemDropped(drop);
    if (studio.laneTools_[0].toolSlots.size() != 1) return 18;
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return generatorModuleFile().existsAsFile() ? 12 : 11;
    const auto shortPop = module->run(0,0,0);
    const auto longPop = module->run(0,0,3);
    const auto chorusPop = module->run(0,0,4);
    const auto jazz = module->run(3,1,0);
    const auto acoustic = module->run(4,4,0);
    if (!shortPop || !longPop || !chorusPop || !jazz || !acoustic || module->run(-1,0,0) || module->run(0,0,int(genres.front().forms.size()))
        || shortPop->sections.front().bars != 4 || longPop->sections.front().bars != 16
        || chorusPop->sections.front().kind != chorus || jazz->meter != 0 || jazz->bpm != 88
        || acoustic->tracks.size() != 3 || !acoustic->minor) return 1;
    for (int i = 0; i < int(genres.size()); ++i) {
        StringArray signatures;
        for (int j = 0; j < int(genres[size_t(i)].forms.size()); ++j) {
            const auto draft = module->run(i,0,j);
            if (!draft) return 28;
            String signature = String(draft->meter) + ":";
            for (const auto& section : draft->sections)
                signature += String(section.kind) + "/" + String(section.bars) + ";";
            if (signatures.contains(signature)) return 29;
            signatures.add(signature);
        }
    }

    var applied;
    bool approve = true;
    Destination selectedDestination = Destination::templateOnly;
    GeneratorPanel panel(module, [&](Component&, GeneratorPanel::BuildTemplate build, Destination destination) {
        selectedDestination = destination;
        if (approve)
            if (const auto bytes = build()) applied = JSON::parse(bytes->toString());
    });
    auto* genre = dynamic_cast<ComboBox*>(panel.findChildWithID("template-genre"));
    auto* generate = dynamic_cast<Button*>(panel.findChildWithID("template-generate"));
    auto* preview = dynamic_cast<Button*>(panel.findChildWithID("template-preview"));
    auto* form = dynamic_cast<ComboBox*>(panel.findChildWithID("template-form"));
    auto* sectionList = dynamic_cast<Viewport*>(panel.findChildWithID("template-sections"));
    auto* addAtEnd = sectionList ? sectionList->getViewedComponent()->findChildWithID("template-add-section") : nullptr;
    auto* partsViewport = dynamic_cast<Viewport*>(panel.findChildWithID("template-tracks"));
    if (!addAtEnd || addAtEnd->getBottom() + 4 > sectionList->getViewedComponent()->getHeight()
        || !partsViewport || !partsViewport->getViewedComponent()->findChildWithID("template-edit-lead")
        || !panel.findChildWithID("template-add-track")) return 103;

    if (!genre || !form || !generate || !preview || !generate->isEnabled()
        || panel.findChildWithID("compose-chords")->isVisible() || panel.findChildWithID("compose-song")->isVisible()) return 2;
    for (const auto& [id,next] : {std::pair{"template-to-chords",Destination::chords},
                                std::pair{"template-generate",Destination::templateOnly}}) {
        auto* button = dynamic_cast<Button*>(panel.findChildWithID(id));
        if (!button || !button->isVisible() || !button->isEnabled()) return 57;
        button->onClick();
        if (!applied.isObject() || selectedDestination != next) return 58;
    }
    applied = var{};
    auto* addSection = dynamic_cast<Button*>(addAtEnd);
    if (!addSection) return 36;
    form->setSelectedId(4, sendNotificationSync);
    if (addSection->isEnabled()) return 36;
    approve = false;
    generate->onClick();
    if (applied.isObject() || addSection->isEnabled()) return 36;
    approve = true;
    generate->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 37;
    form->onChange(); // Deliver a queued notification after applying the current selection.
    if (!addSection->isEnabled()) return 30;
    generate->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 31;
    form->setSelectedId(5, sendNotificationSync);
    if (addSection->isEnabled()) return 32;
    generate->onClick();
    generate->onClick();
    if (applied["timeline"]["sections"][0]["role"] != "chorus") return 33;
    form->setSelectedId(1, sendNotificationSync);
    for (int id = 1; id <= int(genres.size()); ++id) {
        genre->setSelectedId(id, sendNotificationSync);
        for (int pattern = 1; pattern <= form->getNumItems(); ++pattern) {
            form->setSelectedId(pattern, sendNotificationSync);
            applied = var{};
            generate->onClick();
            if (!addSection->isEnabled()) return 3;
            if (!applied.isObject() || applied["harmony"]["chords"].size() != 0
                || applied["tracks"].size() == 0) return 4;
            const auto draft = module->run(id - 1,0,pattern - 1);
            if (!draft) return 34;
            const auto timing = meters[size_t(draft->meter)];
            if (int(applied["timeline"]["meterChanges"][0]["numerator"]) != timing.numerator
                || int(applied["timeline"]["meterChanges"][0]["denominator"]) != timing.denominator
                || int(applied["timeline"]["sections"][0]["duration"]) != draft->sections[0].bars * 4 * 960
                    * timing.numerator / timing.denominator) return 35;
            if (pattern == 1) {
                const auto json = JSON::toString(applied,true);
                const MemoryBlock bytes(json.toRawUTF8(),json.getNumBytesAsUTF8());
                StringArray candidates;
                for (int option = 0; option < 3; ++option) {
                    auto sections = chordPatterns(bytes);
                    for (auto& row : sections)
                        row.getDynamicObject()->setProperty("chords",localPattern(applied,row,option));
                    MemoryBlock checked;
                    const auto request = toolObject({{"sections",sections}});
                    if (writeComposition(bytes,request,false,checked).failed()) return 70;
                    auto signature = JSON::toString(JSON::parse(checked.toString())["harmony"]["chords"],true);
                    if (candidates.contains(signature)) return 71;
                    candidates.add(std::move(signature));
                }
            }
            for (const auto& track : *applied["tracks"].getArray()) {
                const auto clip = track["clips"][0];
                const auto program = clip["midiEvents"][0];
                if (track["clips"].size() != 1 || clip["notes"].size() != 0
                    || clip["midiEvents"].size() != 1 || program["type"] != "programChange"
                    || int(program["start"]) != 0 || !integerIn(program["program"],0,127)
                    || (track["trackType"] == "drum" && int(track["midi"]["channel"]) != 10)) return 5;
            }
        }
    }
    genre->setSelectedId(4, sendNotificationSync);
    if (addSection->isEnabled()) return 6;
    applied = var{};
    preview->onClick();
    if (applied.isObject() || !addSection->isEnabled()) return 38;
    const auto snapshot = [&](const char* variable, Component& target) {
        const auto path = SystemStats::getEnvironmentVariable(variable, {});
        if (path.isEmpty()) return true;
        FileOutputStream image{File(path)};
        return image.openedOk() && image.setPosition(0) && image.truncate().wasOk()
            && PNGImageFormat().writeImageToStream(target.createComponentSnapshot(target.getLocalBounds()), image);
    };
    if (!snapshot("OSTF_GENERATOR_START_PNG", panel)) return 7;
    auto* finder = dynamic_cast<Button*>(panel.findChildWithID("find-template"));
    if (!finder || !finder->isVisible()) return 133;
    finder->onClick();
    auto* searchWindow = dynamic_cast<AlertWindow*>(Component::getCurrentlyModalComponent());
    if (!searchWindow) return 134;
    auto* results = searchWindow->getComboBoxComponent("results");
    auto* query = searchWindow->getTextEditor("query");
    if (!results || !query || results->getNumItems() != int(genres.size() * genres.front().forms.size())) return 135;
    query->setText("Blues",false);
    query->onTextChange();
    if (results->getNumItems() <= 0 || results->getNumItems() >= int(genres.size() * genres.front().forms.size())) return 136;
    query->setText("nonexistent-title-42",false);
    query->onTextChange();
    if (results->getNumItems() != 0 || searchWindow->getButton(TRANS("Preview form"))->isEnabled()) return 137;
    searchWindow->exitModalState(0);
    auto* tempo = dynamic_cast<Slider*>(panel.findChildWithID("template-tempo"));
    auto* drums = dynamic_cast<ToggleButton*>(partsViewport->getViewedComponent()->findChildWithID("template-part-drums"));
    SectionRow* first = nullptr;
    for (auto* child : sectionList->getViewedComponent()->getChildren())
        if (auto* row = dynamic_cast<SectionRow*>(child)) {
            first = row;
            break;
        }
    if (!tempo || !drums || !drums->getToggleState() || !first) return 8;
    first->length.setValue(6, sendNotificationSync);
    tempo->setValue(90, dontSendNotification);
    drums->setToggleState(false, dontSendNotification);
    generate->onClick();
    if (int(applied["timeline"]["tempoChanges"][0]["bpm"]) != 90
        || int(applied["timeline"]["meterChanges"][0]["numerator"]) != 3
        || int(applied["timeline"]["sections"][0]["duration"]) != 6 * 3 * 960
        || int(applied["timeline"]["sections"][1]["start"]) != 6 * 3 * 960
        || applied["tracks"].size() != 4 || applied["song"]["primaryMelodyTrackId"] != "lead") return 9;
    if (!snapshot("OSTF_GENERATOR_PNG", panel)) return 10;
    const auto json = JSON::toString(applied, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    if (!studio.openPreview(stream, {}, true)) return 19;
    const auto before = studio.project_->sourceScore;
    int goToGlobal = 0, sectionOption = 0;
    const auto menu = studio.timelineMenu();
    PopupMenu::MenuItemIterator items(menu);
    while (items.next()) {
        const auto& item = items.getItem();
        if (item.text == TRANS("Go to global timeline")) goToGlobal = item.itemID;
        if (item.text == TRANS("Sections")) sectionOption = item.itemID;
    }
    if (!goToGlobal || !sectionOption) return 125;
    const auto memoIcon = studio.findChildWithID("clip-memo-visibility");
    if (memoIcon != &studio.clipMemoButton_ || studio.clipMemoButton_.getToggleState() != studio.clipMemoVisible_) return 140;
    if (genreIndex("RnB") != genreIndex("R&B / Soul") || genreIndex("Techno") == genreIndex("Trance")) return 141;
    studio.setSize(1300,550);
    const auto mask = studio.timelineLaneMask_;
    auto* preferences = studio.viewPreferences_.getUserSettings();
    constexpr auto lanesPreference = "timelineLanesWithLyrics";
    const bool savedPreference = preferences && preferences->containsKey(lanesPreference);
    const auto savedLanes = savedPreference ? preferences->getValue(lanesPreference) : String{};
    const ScopeGuard restoreLanes{[&] {
        if (!preferences) return;
        if (savedPreference) preferences->setValue(lanesPreference,savedLanes);
        else preferences->removeValue(lanesPreference);
        studio.viewPreferences_.saveIfNeeded();
    }};
    studio.timelineLaneMask_ |= 1u << unsigned(ostfstudio::TimelineLane::section);
    studio.refreshTimelineLanes();
    studio.resized();
    auto& scroll = studio.verticalScroll_;
    scroll.setCurrentRangeStart(scroll.getMaximumRangeLimit(),sendNotificationSync);
    if (scroll.getCurrentRangeStart() <= 0.) return 126;
    studio.menuItemSelected(goToGlobal,0);
    if (scroll.getCurrentRangeStart() != 0.) return 127;
    studio.menuItemSelected(sectionOption,0);
    scroll.setCurrentRangeStart(scroll.getMaximumRangeLimit(),sendNotificationSync);
    studio.menuItemSelected(sectionOption,0);
    if (scroll.getCurrentRangeStart() != 0.) return 128;
    studio.timelineLaneMask_ = mask;
    studio.refreshTimelineLanes();
    studio.setSize(1300,830);
    if (studio.project_->programChanges[0].size() != 1 || studio.project_->programChanges[0][0].program != 80
        || studio.trackControls_[0]->instrumentAssignment.isObject()) return 39;

    studio.showPatch(0,0);
    auto* midiDialog = dynamic_cast<AlertWindow*>(Component::getCurrentlyModalComponent());
    if (!midiDialog) return 59;
    auto* initialProgram = midiDialog->getTextEditor(TRANS("Program number"));
    auto* bank = midiDialog->getTextEditor("Bank MSB (CC 0)");
    if (!initialProgram || initialProgram->getText() != "80" || !bank || bank->getText().isNotEmpty()) return 60;
    midiDialog->exitModalState(0);
    midiDialog->setVisible(false);

    Array<var> chordSections, songSections;
    for (const auto& section : *applied["timeline"]["sections"].getArray()) {
        const auto cycle = Array<var>{"F", "Bb"};
        chordSections.add(toolObject({{"id",section["id"]},{"chords",cycle},{"parts",Array<var>{}}}));
        Array<var> performances;
        for (const auto& track : *applied["tracks"].getArray()) {
            const auto note = toolObject({{"step",0},{"length",4},{"pitch",60},{"velocity",90}});
            performances.add(toolObject({{"id",track["id"]},{"bars",1},{"notes",Array<var>{note}}}));
        }
        songSections.add(toolObject({{"id",section["id"]},{"chords",Array<var>{}},{"parts",performances}}));
    }
    const auto chordsProposal = toolObject({{"sections",chordSections}});
    MemoryBlock chordsBytes, fullBytes, regenerated;
    if (writeComposition(before, chordsProposal, false, chordsBytes).failed()) return 40;
    const auto chordsDocument = JSON::parse(chordsBytes.toString());
    const auto audition = chordAudition(chordsBytes,0,0.);
    const auto auditionSong = chordAudition(chordsBytes,-1,0.);
    if (audition.durationMs != 12000 || auditionSong.durationMs <= audition.durationMs
        || std::none_of(audition.events.begin(),audition.events.end(),[](const auto& event) {
            return event.kind == AuditionEvent::attack && event.part == 1 && event.value == 41;
        })) return 61;
    {
        ostfstudio::HostAudio host;
        AudioDeviceManager device;
        device.addAudioDeviceType(std::make_unique<ostfstudio::DawDeviceType>(host));
        if (device.initialiseWithDefaultDevices(0,2).isNotEmpty()) return 62;
        GeneratorAudition player;
        if (player.play(device,audition).failed() || !player.isPlaying()) return 63;
        AudioBuffer<float> stereo(2,512);
        host.render(stereo,{},host.rate);
        if (stereo.getMagnitude(0,0,512) <= .001f || stereo.getMagnitude(1,0,512) <= .001f) return 64;
        player.stop();
        host.render(stereo,{},host.rate);
        if (stereo.getMagnitude(0,0,512) != 0.f) return 65;
    }
    const auto matches = [](const var& a, const var& b) { return JSON::toString(a, true) == JSON::toString(b, true); };
    if (!matches(chordsDocument["tracks"], applied["tracks"]) || !matches(chordsDocument["timeline"], applied["timeline"])
        || chordsDocument["harmony"]["chords"][0]["label"] != "F") return 41;
    const auto songProposal = toolObject({{"sections",songSections}});
    if (writeComposition(chordsBytes, songProposal, true, fullBytes).failed()) return 42;
    const auto fullDocument = JSON::parse(fullBytes.toString());
    if (!matches(fullDocument["harmony"], chordsDocument["harmony"])
        || fullDocument["tracks"][0]["clips"][1]["notes"].size() != 6
        || !matches(fullDocument["tracks"][0]["clips"][0], chordsDocument["tracks"][0]["clips"][0])
        || studio.project_->restoreNoteScore(fullBytes).failed()) return 43;
    if (writeComposition(fullBytes, songProposal, true, regenerated).failed()
        || JSON::parse(regenerated.toString())["tracks"][0]["clips"].size() != fullDocument["tracks"][0]["clips"].size()
        || studio.project_->restoreNoteScore(before).failed()) return 44;
    if (writeComposition(before, songProposal, false, regenerated).wasOk()) return 45;
    auto directSong = JSON::parse(JSON::toString(songProposal, true));
    for (int i = 0; i < directSong["sections"].size(); ++i)
        directSong["sections"][i].getDynamicObject()->setProperty("chords", chordSections[i]["chords"]);
    if (writeComposition(before, directSong, true, regenerated).failed()) return 46;
    const auto directDocument = JSON::parse(regenerated.toString());
    if (!matches(directDocument["harmony"], chordsDocument["harmony"])
        || directDocument["tracks"][0]["clips"][1]["notes"].size() != 6) return 47;

    auto timedReply = JSON::parse(JSON::toString(chordsProposal,true));
    const auto timedCells = Array<var>{toolObject({{"symbol","Dm7"},{"steps",18}}),
        toolObject({{"symbol","G7"},{"steps",6}}),toolObject({{"symbol","Cmaj7"},{"steps",48}})};
    timedReply["sections"][0].getDynamicObject()->setProperty("chords",timedCells);
    MemoryBlock timedDraft;
    if (writeComposition(before,timedReply,false,timedDraft).failed()) return 87;
    const auto timedScore = JSON::parse(timedDraft.toString());
    const auto timedEvents = timedScore["harmony"]["chords"];
    if (int(timedEvents[0]["duration"]) != 4320 || int(timedEvents[1]["start"]) != 4320
        || int(timedEvents[1]["duration"]) != 1440 || int(timedEvents[2]["duration"]) != 11520) return 88;
    const auto timedMap = chordPatterns(timedDraft);
    if (timedMap[0]["barCells"][1] != "Dm7 / G7" || timedMap[0]["chords"][0] != "Dm7@18") return 89;
    timedReply["sections"][0].getDynamicObject()->setProperty("chords",Array<var>{timedCells[0]});
    if (writeComposition(before,timedReply,false,regenerated).wasOk()) return 90;

    bool didApply = false, rejectApply = false;
    String requestedBrief;
    MemoryBlock requestedDraft, stagedFull, appliedIdea;
    std::function<void(CompositionProposal)> complete;
    std::optional<bool> requested;
    ostfstudio::HostAudio previewHost;
    AudioDeviceManager previewOutput;
    previewOutput.addAudioDeviceType(std::make_unique<ostfstudio::DawDeviceType>(previewHost));
    if (previewOutput.initialiseWithDefaultDevices(0,2).isNotEmpty()) return 72;
    GeneratorProcessor previewOwner(GeneratorProcessor::MakePanel{});
    GeneratorPanel musicPanel(module, {}, ostfstudio::console::finishes[0],
        [&](String text, bool whole, const CompositionProposal& draft, GeneratorPanel::GenerationStatus progress,
            std::function<void(CompositionProposal)> reply) {
            progress("Connected. Waiting for a test response.");
            requestedBrief = std::move(text);
            requested = whole;
            requestedDraft = draft.after;
            complete = std::move(reply);
        },
        [&](const CompositionProposal& proposal) {
            if (rejectApply) return Result::fail("Mock revision error");
            didApply = proposal.before == before;
            appliedIdea = proposal.after;
            return Result::ok();
        }, &previewOwner, [&] { return &previewOutput; });
    musicPanel.showComposition(Destination::chords, before);
    auto* generateChords = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-chords"));
    auto* generateSong = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-song"));
    auto* applyMusic = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-apply"));
    if (!generateChords || !generateSong || !applyMusic || !applyMusic->isEnabled()
        || !generateChords->isVisible() || generateSong->isVisible()) return 48;
    auto* enteredBrief = dynamic_cast<TextEditor*>(musicPanel.findChildWithID("composition-brief"));
    if (!enteredBrief || !enteredBrief->isVisible()) return 66;
    enteredBrief->setText("Use a contrasting bridge.");
    auto* guide = dynamic_cast<PromptIdeas*>(musicPanel.findChildWithID("composition-guide"));
    if (!guide || !guide->isVisible()) return 76;
    auto* promptScroll = dynamic_cast<Viewport*>(guide->getChildComponent(0));
    auto* genreCard = promptScroll ? promptScroll->getViewedComponent()->getChildComponent(0) : nullptr;
    auto* genreTitle = genreCard ? dynamic_cast<Button*>(genreCard->getChildComponent(0)) : nullptr;
    const auto actualGenre = JSON::parse(before.toString())["song"]["genres"][0]["name"].toString();
    if (!genreTitle || genreTitle->getButtonText() != TRANS("Genre") + " / " + genreDisplay(actualGenre)) return 144;
    auto* promptSearch = dynamic_cast<TextEditor*>(guide->findChildWithID("prompt-search"));
    if (!promptSearch || !promptSearch->isVisible()) return 129;
    promptSearch->setText("Metric phrasing",false);
    promptSearch->onTextChange();
    promptSearch->setText({},false);
    promptSearch->onTextChange();
    guide->insert("Hold the tonic.");
    if (!enteredBrief->getText().contains("Hold the tonic.")) return 77;
    enteredBrief->setText("Use a contrasting bridge.");
    const auto localScore = JSON::parse(before.toString());
    const auto localSections = chordPatterns(before);
    const auto firstSection = localSections[0];
    if (localPattern(localScore,firstSection,0) == localPattern(localScore,firstSection,1)
        || localPattern(localScore,firstSection,1) == localPattern(localScore,firstSection,2)) return 67;
    const auto transition = toolObject({{"bars",8},{"role","bridge"}});
    bool localMidBar = false;
    for (int i = 0; i < 3; ++i) {
        const auto spans = readChordSpans(localPattern(localScore,transition,i),8 * 12,12);
        if (!spans) return 138;
        for (const auto& span : *spans) localMidBar |= span.steps % 12 != 0;
    }
    if (!localMidBar) return 139;
    const auto verse = localPattern(localScore,toolObject({{"bars",8},{"role","verse"}}),0);
    if (verse.size() != 8 || verse[0] != verse[1] || (verse[0] == verse[4] && verse[1] == verse[5]
        && verse[2] == verse[6] && verse[3] == verse[7])) return 86;
    for (int i = 1; i <= 3; ++i) {
        auto* option = dynamic_cast<Button*>(musicPanel.findChildWithID("local-progression-" + String(i)));
        if (!option || !option->isVisible()) return 68;
        option->onClick();
        if (!option->getToggleState()) return 69;
    }
    auto* overlay = musicPanel.findChildWithID("generator-ai-busy");
    generateChords->onClick();
    if (requested != false || requestedBrief != "Use a contrasting bridge." || !complete
        || !overlay || !overlay->isVisible() || applyMusic->isEnabled()) return 49;
    if (!snapshot("OSTF_GENERATOR_BUSY_PNG",musicPanel)) return 78;
    complete({before,timedDraft,{}});
    if (overlay->isVisible() || didApply || !applyMusic->isEnabled()) return 79;
    auto* pattern = dynamic_cast<TextEditor*>(musicPanel.findChildWithID("progression-pattern"));
    auto* update = dynamic_cast<Button*>(musicPanel.findChildWithID("progression-update"));
    if (!pattern || !update || !pattern->isVisible()) return 54;
    const auto originalPattern = pattern->getText();
    auto* chordDrafts = dynamic_cast<ComboBox*>(musicPanel.findChildWithID("chord-drafts"));
    if (!chordDrafts || !chordDrafts->isVisible() || chordDrafts->getNumItems() != 5) return 130;
    chordDrafts->setSelectedId(1,sendNotificationSync);
    if (pattern->getText() == originalPattern) return 131;
    chordDrafts->setSelectedId(5,sendNotificationSync);
    if (pattern->getText() != originalPattern) return 132;
    if (originalPattern != "Dm7@18 G7@6 Cmaj7@48") return 91;
    pattern->setText("Cunknown");
    update->onClick();
    if (pattern->getText() != originalPattern || !applyMusic->isEnabled()) return 55;
    pattern->setText("Dm7 Dm7 G7 Cmaj7");
    update->onClick();
    if (pattern->getText() != "Dm7 Dm7 G7 Cmaj7" || !applyMusic->isEnabled()) return 56;
    auto* speed = dynamic_cast<Slider*>(musicPanel.findChildWithID("audition-tempo"));
    if (!speed || speed->getValue() != 90 || chordAudition(chordsBytes,0,180).durationMs != 6000) return 80;
    speed->setValue(180,sendNotificationSync);
    auto* listenButton = dynamic_cast<Button*>(musicPanel.findChildWithID("listen-progression-section"));
    auto* stopButton = dynamic_cast<Button*>(musicPanel.findChildWithID("stop-progression"));
    if (!listenButton || !stopButton || !listenButton->isEnabled() || stopButton->isEnabled()) return 73;
    listenButton->onClick();
    AudioBuffer<float> listening(2,512);
    previewHost.render(listening,{},previewHost.rate);
    if (!stopButton->isEnabled() || listening.getMagnitude(0,0,512) <= .001f) return 74;
    stopButton->onClick();
    previewHost.render(listening,{},previewHost.rate);
    if (stopButton->isEnabled() || listening.getMagnitude(0,0,512) != 0.f) return 75;
    if (!snapshot("OSTF_GENERATOR_MUSIC_PNG", musicPanel)) return 50;
    auto* next = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-next-to-song"));
    if (!next || !next->isVisible() || next->getY() != applyMusic->getY()
        || next->getRight() <= applyMusic->getRight()) return 92;
    next->onClick();
    auto* arrangementNotes = dynamic_cast<TextEditor*>(musicPanel.findChildWithID("song-draft-brief"));
    if (!generateSong->isVisible() || generateChords->isVisible() || applyMusic->isEnabled()
        || overlay->isVisible() || requested != false || !arrangementNotes || !arrangementNotes->isVisible()) return 93;
    auto* songGuide = dynamic_cast<PromptIdeas*>(musicPanel.findChildWithID("song-prompt-guide"));
    auto* localCompose = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-song-local"));
    auto* candidates = dynamic_cast<ComboBox*>(musicPanel.findChildWithID("song-candidates"));
    if (!songGuide || !songGuide->isVisible() || !localCompose || !localCompose->isVisible() || !candidates) return 98;
    songGuide->insert("Keep the drums sparse.");
    if (!arrangementNotes->getText().contains("Keep the drums sparse.")) return 99;
    generateSong->onClick();
    if (!requestedBrief.contains("Keep the drums sparse.") || requested != true || !overlay->isVisible() || requestedDraft.getSize() == 0) return 81;
    const auto chosenChords = JSON::parse(requestedDraft.toString())["harmony"]["chords"];
    if (chosenChords[0]["label"] != "Dm7" || int(chosenChords[0]["duration"]) != 2 * 3 * 960
        || writeComposition(before,songProposal,true,stagedFull,chosenChords).failed()) return 82;
    if (!matches(JSON::parse(stagedFull.toString())["harmony"]["chords"],chosenChords)) return 83;
    complete({before,{}, "Mock provider failure"});
    if (overlay->isVisible() || !generateSong->isVisible() || applyMusic->isEnabled()) return 84;
    generateSong->onClick();
    complete({before,stagedFull,{}});
    auto* back = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-back-to-chords"));
    if (!back || !back->isVisible() || generateChords->isVisible() || !generateSong->isVisible()) return 50;
    back->onClick();
    if (!generateChords->isVisible() || generateSong->isVisible()
        || !pattern->getText().startsWith("Dm7 Dm7 G7 Cmaj7")) return 85;
    next->onClick();
    if (candidates->getNumItems() != 1 || !applyMusic->isEnabled()) return 100;
    localCompose->onClick();
    localCompose->onClick();
    if (candidates->getNumItems() != 3 || candidates->getSelectedId() != 3) return 101;
    auto* listenDraft = dynamic_cast<Button*>(musicPanel.findChildWithID("listen-generator-song"));
    if (!listenDraft || !listenDraft->isVisible() || !listenDraft->isEnabled() || !speed->isVisible()) return 116;
    auto* songWidth = dynamic_cast<ComboBox*>(musicPanel.findChildWithID("song-preview-width"));
    auto* songScroll = dynamic_cast<Viewport*>(musicPanel.findChildWithID("song-preview-scroll"));
    if (!songWidth || !songScroll || !songWidth->isVisible()) return 145;
    const int fitted = songScroll->getViewedComponent()->getWidth();
    songWidth->setSelectedId(2,sendNotificationSync);
    if (songScroll->getViewedComponent()->getWidth() < (fitted-songScroll->getScrollBarThickness())*2) return 146;
    songWidth->setSelectedId(1,sendNotificationSync);
    listenDraft->onClick();
    if (!stopButton->isEnabled()) return 117;
    bool heard = false;
    for (int pass=0;pass<8 && !heard;++pass) {
        previewHost.render(listening,{},previewHost.rate);
        heard = listening.getMagnitude(0,0,512) > .001f && listening.getMagnitude(1,0,512) > .001f;
    }
    if (!heard) return 118;
    speed->setValue(135,sendNotificationSync);
    if (stopButton->isEnabled()) return 119;
    if (!snapshot("OSTF_GENERATOR_DRAFT_PNG",musicPanel)) return 94;
    const auto checkLocal = [&](int take) {
        MemoryBlock result;
        if (writeComposition(before,{},true,result,chosenChords,LocalArrangement{1,2,take}).failed()) return MemoryBlock{};
        return result;
    };
    const auto firstLocal = checkLocal(0), secondLocal = checkLocal(1);
    if (firstLocal.getSize() == 0 || secondLocal.getSize() == 0) return 102;
    const auto local1 = JSON::parse(firstLocal.toString());
    const auto local2 = JSON::parse(secondLocal.toString());
    const auto localNotes = local1["tracks"][0]["clips"][1]["notes"];
    if (localNotes.size() == 0 || !matches(local1["harmony"]["chords"],chosenChords)
        || matches(localNotes,local2["tracks"][0]["clips"][1]["notes"])) return 102;
    candidates->setSelectedId(1,sendNotificationSync);
    DocumentWindow testWindow("Generator test",Colours::black,DocumentWindow::closeButton,false);
    testWindow.setContentNonOwned(&musicPanel,false);
    testWindow.setVisible(true);
    applyMusic->onClick();
    if (!didApply || appliedIdea != stagedFull || applyMusic->isEnabled() || testWindow.isVisible()) return 51;
    auto* newTemplate = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-new-template"));
    if (!newTemplate || newTemplate->isVisible() || generateChords->isVisible() || !generateSong->isVisible()) return 52;
    back->onClick();
    pattern->setText("Dm7@18 G7@6 Cmaj7@48");
    update->onClick();
    testWindow.setVisible(true);
    rejectApply = true;
    if (!applyMusic->isEnabled()) return 95;
    applyMusic->onClick();
    if (!testWindow.isVisible() || !applyMusic->isEnabled()) return 96;
    rejectApply = false;
    applyMusic->onClick();
    if (testWindow.isVisible()) return 97;
    testWindow.clearContentComponent();
    newTemplate->onClick();
    if (generateChords->isVisible() || generateSong->isVisible()
        || !musicPanel.findChildWithID("template-generate")->isVisible()
        || musicPanel.findChildWithID("template-to-song")) return 53;

    std::array<AuthoredPart,parts.size()> custom;
    for (size_t i = 0; i < custom.size(); ++i) custom[i] = {parts[i].name,int(i),programs[i]};
    custom[0] = {"Custom sequence",9,86};
    const std::vector<AuthoredSection> customForm{{intro,4,"Start"},{chorus,4,"End"}};
    MemoryBlock customBytes;
    if (writeTemplate("Rhythm proof",1,3,110,1,0,false,customForm,{0,4,6},custom,customBytes).failed()) return 104;
    const auto authored = JSON::parse(customBytes.toString());
    const auto lead = authored["tracks"][0];
    if (lead["name"] != "Custom sequence" || lead["role"] != "arpeggio" || int(lead["clips"][0]["midiEvents"][0]["program"]) != 86) return 105;
    auto plan = chordPatterns(customBytes);
    for (auto& row : plan) row.getDynamicObject()->setProperty("chords",localPattern(authored,row,0));
    MemoryBlock harmonyBytes, rhythmBytes;
    if (writeComposition(customBytes,toolObject({{"sections",plan}}),false,harmonyBytes).failed()
        || writeComposition(harmonyBytes,{},true,rhythmBytes,{},LocalArrangement{1,2,1}).failed()) return 106;
    const auto midiHit = toolObject({{"step",0},{"length",2},{"pitch",42},{"velocity",85}});
    const auto phrase = [&](const char* id) {
        return toolObject({{"id",id},{"bars",1},{"notes",Array<var>{midiHit}}});
    };
    const auto aiParts = Array<var>{phrase("lead"),phrase("drums"),phrase("percussion")};
    const auto aiSection = [&](const char* id) {
        return toolObject({{"id",id},{"chords",Array<var>{}},{"parts",aiParts}});
    };
    MemoryBlock aiRhythm;
    if (writeComposition(harmonyBytes,toolObject({{"sections",Array<var>{aiSection("section-1"),aiSection("section-2")}}}),
                         true,aiRhythm).failed()) return 114;
    const auto aiScore = JSON::parse(aiRhythm.toString());
    if (aiScore["tracks"][1]["clips"][1]["notes"][0]["soundSlotId"].toString().isEmpty()) return 115;
    MemoryBlock extraBytes;
    const std::vector<AuthoredPart> extra{{"First overdub",2,24,"first-overdub",false,"Muted strums"},
                                          {"Second overdub",6,0,"second-overdub",true,{}}};
    if (writeTemplate("Added tracks",1,3,110,1,0,false,customForm,{0,4,6},custom,extraBytes,extra).failed()) return 121;
    const auto extraTracks = JSON::parse(extraBytes.toString())["tracks"];
    if (extraTracks.size() != 5 || extraTracks[3]["role"] != "Muted strums"
        || extraTracks[3]["id"] != "first-overdub" || extraTracks[4]["trackType"] != "drum"
        || int(extraTracks[4]["midi"]["channel"]) != 10) return 122;
    const auto rhythmScore = JSON::parse(rhythmBytes.toString());
    const auto drumTrack = rhythmScore["tracks"][1];
    const auto perc = rhythmScore["tracks"][2];
    const auto slow = songAudition(rhythmBytes,110.), fast = songAudition(rhythmBytes,220.);
    if (std::abs(slow.durationMs - 2 * fast.durationMs) > 1 || slow.events.size() != fast.events.size()
        || slow.drums != std::vector<bool>{false,true,true}
        || std::none_of(slow.events.begin(),slow.events.end(),[](const auto& e) {
            return e.kind == AuditionEvent::program && e.part == 0 && e.value == 86;
        }) || std::none_of(slow.events.begin(),slow.events.end(),[](const auto& e) {
            return e.kind == AuditionEvent::attack && e.part == 1 && e.value == 36;
        })) return 120;
    auto tempoChange = JSON::parse(rhythmBytes.toString());
    tempoChange["timeline"].getDynamicObject()->setProperty("tempoChanges",Array<var>{
        toolObject({{"at",0},{"bpm",120}}),toolObject({{"at",3840},{"bpm",60}})});
    auto firstClip = tempoChange["tracks"][0]["clips"][1];
    auto notesAroundChange = *firstClip["notes"].getArray();
    for (int offset = -1; offset <= 1; ++offset)
        notesAroundChange.add(toolObject({{"start",3840+offset},{"duration",5},{"pitch",120+offset},{"velocity",72}}));
    firstClip.getDynamicObject()->setProperty("notes",notesAroundChange);
    const auto tempoDocument = JSON::toString(tempoChange,true);
    const MemoryBlock changeBytes(tempoDocument.toRawUTF8(),tempoDocument.getNumBytesAsUTF8());
    const auto mapped = songAudition(changeBytes,120.);
    if (mapped.durationMs != 30000 || songAudition(changeBytes,180.).durationMs != 20000) return 123;
    const auto spedUp = songAudition(changeBytes,180.);
    if (std::abs(mapped.tickAt(1.5) - spedUp.tickAt(1.)) > .001
        || std::abs(mapped.tickAt(6.) - 8. * 960.) > .001
        || mapped.tickAt(31.) != mapped.lastTick) return 142;
    const auto secondSection = chordAudition(chordsBytes,1,90.);
    if (secondSection.firstTick == 0 || secondSection.tickAt(0.) != secondSection.firstTick
        || secondSection.tickAt(.5) <= secondSection.firstTick) return 143;
    const std::array expected{2.-1./1920.,2.,2.+1./960.};
    for (size_t i=0;i<expected.size();++i)
        if (std::none_of(mapped.events.begin(),mapped.events.end(),[&,i](const auto& event) {
            return event.kind == AuditionEvent::attack && event.part == 0 && event.value == 119+int(i)
                && std::abs(event.seconds-expected[i]) < 1.e-8;
        })) return 124;
    const auto firstHit = drumTrack["clips"][1]["notes"][0];
    const auto firstPercussion = perc["clips"][1]["notes"][0];
    if (firstHit["soundSlotId"].toString().isEmpty() || !firstHit["pitch"].isVoid()
        || firstPercussion["soundSlotId"].toString().isEmpty()) return 107;
    auto preserved = JSON::parse(rhythmBytes.toString());
    auto preservedDrums = preserved["tracks"][1]["clips"];
    preservedDrums.getArray()->remove(2);
    auto* legacy = preservedDrums[1]["notes"][0].getDynamicObject();
    legacy->removeProperty("soundSlotId");
    legacy->setProperty("pitch",36);
    const auto savedClip = JSON::toString(preservedDrums[1],true);
    const auto preservedText = JSON::toString(preserved,true);
    const MemoryBlock preservedBytes(preservedText.toRawUTF8(),preservedText.getNumBytesAsUTF8());
    MemoryInputStream drumInput(preservedBytes,false);
    std::unique_ptr<OstfpPreview> drumView;
    if (ostfstudio::readOstfPreview(drumInput,drumView).failed() || drumView->drumNotes[1].empty()
        || drumView->pitchedNotes[1].size() != 0 || drumView->drumNotes[2].empty()) return 108;
    GeneratorPanel existingPanel(module,{},ostfstudio::console::finishes[0],{},{},nullptr,{},
        [&] { return CompositionProposal{preservedBytes,{},{},DraftScope{true,{"lead"}}}; });
    auto* useExisting = dynamic_cast<Button*>(existingPanel.findChildWithID("template-from-current"));
    if (!useExisting || !useExisting->isEnabled()) return 109;
    useExisting->onClick();
    auto* currentLocal = dynamic_cast<Button*>(existingPanel.findChildWithID("compose-song-local"));
    auto* existingCandidates = dynamic_cast<ComboBox*>(existingPanel.findChildWithID("song-candidates"));
    if (!currentLocal || !currentLocal->isVisible() || !existingCandidates
        || existingPanel.findChildWithID("template-generate")->isVisible()) return 110;
    currentLocal->onClick();
    if (existingCandidates->getNumItems() != 1) return 111;
    MemoryBlock completed;
    if (writeComposition(preservedBytes,{},true,completed,{},LocalArrangement{1,2,0},DraftScope{true,{"lead"}}).failed()) return 112;
    const auto composed = JSON::parse(completed.toString());
    if (JSON::toString(composed["tracks"][1]["clips"][1],true) != savedClip
        || composed["tracks"][1]["clips"].size() != 3
        || !matches(composed["tracks"][0],preserved["tracks"][0])
        || !matches(composed["harmony"],preserved["harmony"])) return 113;

    auto& editor = studio.globalEditor_;
    const auto lane = ostfstudio::TimelineLane::chord;
    editor.commit = [&](Array<var> oldEvents, Array<var> newEvents) {
        studio.applyGlobalChange(lane, oldEvents, newEvents);
    };
    editor.bind(applied, lane, 0, *studio.project_, true);
    TextEditor* chord = nullptr;
    TextButton* apply = nullptr;
    for (auto* child : editor.getChildren()) {
        if (child->getTitle() == TRANS("Chord"))
            if (auto* field = dynamic_cast<TextEditor*>(child)) chord = field;
        if (child->getTitle() == TRANS("Apply")) apply = dynamic_cast<TextButton*>(child);
    }
    if (!chord || !apply || !apply->isEnabled()) return 21;
    chord->setText("Fmaj7", false);
    apply->onClick();
    const auto edited = JSON::parse(studio.project_->sourceScore.toString());
    if (edited["harmony"]["chords"].size() != 1 || edited["harmony"]["chords"][0]["label"] != "Fmaj7"
        || edited["tracks"][0]["clips"][0]["notes"].size() != 0) return 22;
    return 0;
}
