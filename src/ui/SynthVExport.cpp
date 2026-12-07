#include "ui/SynthVExport.h"
#include "../LyricAlignment.h"
#include "ui/OstfpPreview.h"
#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

namespace ostfstudio {
namespace {
using namespace juce;
using List = Array<var>;
using Tick = juce::int64;
constexpr Tick blicksPerQuarter = 705600000;
constexpr int svpVersion = 113;

var object(std::initializer_list<std::pair<const char*, var>> fields = {}) {
    auto result = std::make_unique<DynamicObject>();
    for (const auto& [key, value] : fields) result->setProperty(key, value);
    return var(result.release());
}

const List& entries(const var& value) {
    static const List empty;
    return value.isArray() ? *value.getArray() : empty;
}

// Convert absolute endpoints independently, so adjacent notes still meet at any PPQ.
Tick rescaleTick(Tick tick, Tick ppq, Tick unitsPerQuarter) {
    const Tick whole = tick / ppq;
    const Tick fraction = ((tick % ppq) * unitsPerQuarter + ppq / 2) / ppq;
    if (tick < 0 || whole > (std::numeric_limits<Tick>::max() - fraction) / unitsPerQuarter)
        throw std::range_error("Song timing exceeds the export range.");
    return whole * unitsPerQuarter + fraction;
}

struct LyricLinks {
    std::map<String, std::set<String>> owners;
    std::map<std::pair<String,String>, String> words; // Voice and note IDs. Empty voice is an unscoped alignment.
    explicit LyricLinks(const var& score, const OstfpPreview& song) {
        std::map<String, String> units;
        LyricStarts unitStarts, onsets;
        for (const auto& unit : entries(score["lyrics"]["units"])) {
            if (unit.hasProperty("start")) unitStarts.emplace(unit["id"].toString(),Tick(unit["start"]));
            auto word = unit["text"].toString().trim();
            if (word.isEmpty()) word = unit["pronunciation"].toString().trim();
            units[unit["id"].toString()] = word;
        }
        std::set<String> active;
        for (const auto& track : song.pitchedNotes)
            for (const auto& note : track) {
                onsets.emplace(note.id,note.startTick);
                if (note.enabled) active.insert(note.id);
            }
        for (const auto& link : entries(score["lyrics"]["alignments"])) {
            const auto voice = link["voiceId"].toString();
            const auto ids = lyricIdsInTimeOrder(entries(link["noteIds"]),onsets);
            const auto unitIds = lyricIdsInTimeOrder(entries(link["unitIds"]),unitStarts);
            std::vector<String> ordered;
            for (size_t i = 0; i < ids.size(); ++i) {
                const auto& id = ids[i];
                if (voice.isNotEmpty()) owners[id].insert(voice);
                if (!active.contains(id)) continue;
                if (ids.size() == unitIds.size()) words[{voice,id}] += units[unitIds[i]];
                else ordered.push_back(id);
            }
            if (!ordered.empty()) {
                for (const auto& unit : unitIds) words[{voice,ordered.front()}] += units[unit];
                for (size_t i = 1; i < ordered.size(); ++i) words[{voice,ordered[i]}] += "-";
            }
        }
        for (const auto& track : entries(score["tracks"]))
            for (const auto& clip : entries(track["clips"]))
                for (const auto& perf : entries(clip["vocalPerformances"]))
                    for (const auto& id : entries(perf["noteIds"])) owners[id.toString()].insert(perf["voiceId"].toString());
    }
    String lyric(const String& voice, const String& note, const String& fallback) const {
        auto it = words.find({voice,note});
        if (it == words.end()) it = words.find({{},note});
        return it != words.end() && it->second.isNotEmpty() ? it->second : fallback;
    }
};

struct Part {
    String id, name, defaultLyric;
    bool lead;
    std::vector<const PitchedNote*> notes;
};

struct VocalNote {
    Tick start, end;
    int pitch, velocity;
    String lyric;
};
struct VocalLine {
    String name;
    bool lead;
    std::vector<VocalNote> notes;
};

void appendLines(std::vector<VocalLine>& tracks, const Part& part, const LyricLinks& links) {
    std::vector<VocalLine> lines;
    for (const auto* note : part.notes) {
        auto line = std::find_if(lines.begin(), lines.end(), [&](const auto& candidate) {
            return candidate.notes.back().end <= note->startTick;
        });
        if (line == lines.end()) {
            const auto name = lines.empty() ? part.name : part.name + " " + String(int(lines.size() + 1));
            line = lines.emplace(lines.end(), VocalLine{name, part.lead, {}});
        }
        line->notes.push_back({note->startTick, note->endTick, note->pitch, note->velocity.value_or(64),
                              links.lyric(part.id, note->id, part.defaultLyric)});
    }
    for (auto& line : lines) tracks.push_back(std::move(line));
}

List synthVTracks(const std::vector<VocalLine>& lines, Tick ppq) {
    List tracks;
    for (const auto& line : lines) {
        List notes;
        for (const auto& note : line.notes) {
            const auto start = rescaleTick(note.start, ppq, blicksPerQuarter);
            const auto end = rescaleTick(note.end, ppq, blicksPerQuarter);
            if (end <= start) throw std::range_error("A note is shorter than the SVP time resolution.");
            notes.add(object({{"onset",start},{"duration",end-start},{"pitch",note.pitch},
                              {"lyrics",note.lyric},{"phonemes",""},{"attributes",object()}}));
        }
        const auto uuid = Uuid().toDashedString();
        const auto group = object({{"name","main"},{"uuid",uuid},{"parameters",object()},{"notes",std::move(notes)}});
        const auto ref = object({{"groupID",uuid},{"blickOffset",0},{"pitchOffset",0},{"isInstrumental",false},
                                 {"database",object({{"name",""},{"language",""},{"phoneset",""}})},{"dictionary",""},{"voice",object()}});
        tracks.add(object({{"name",line.name},{"dispOrder",tracks.size()},{"dispColor",line.lead ? "ff4abbb0" : "ff987db8"},
                           {"renderEnabled",true},{"mixer",object({{"gainDecibel",0},{"pan",0},{"mute",false},{"solo",false},{"display",true}})},
                           {"mainGroup",group},{"mainRef",ref},{"groups",List{}}}));
    }
    return tracks;
}

std::vector<VocalLine> vocalTracks(const OstfpPreview& song, const var& score, SynthVParts selection) {
    const LyricLinks links(score,song);
    std::vector<VocalLine> tracks;
    for (size_t i = 0; i < song.sourceTrackCount(); ++i) {
        if (song.trackKinds[i] != TrackKind::pitched) continue;
        const auto track = score["tracks"][int(i)];
        const auto trackId = song.trackIds[int(i)], name = String::fromUTF8(song.trackLanes[i].label);
        const bool primary = song.primaryMelodyTrack == i;
        std::vector<Part> parts;
        for (const auto& v : entries(score["lyrics"]["voices"])) {
            if (v["trackId"] != trackId) continue;
            const auto role = v["role"].toString().toLowerCase();
            const bool lead = ((primary || !song.primaryMelodyTrack) && (role == "lead" || role == "melody"))
                           || (primary && role.isEmpty() && parts.empty());
            parts.push_back({v["id"].toString(),v.getProperty("name",name).toString(),
                             v["vocalProfile"]["deliveryMode"] == "hum" ? "m" : "la",lead,{}});
        }
        const auto role = track["role"].toString().toLowerCase();
        const bool trackVocal = primary || song.mixerGroups[i] == MixerTrackGroup::vocal
                             || song.declaredVocalTrackIds.contains(trackId) || song.lyricTrackIds.contains(trackId)
                             || role == "chorus" || role == "backing" || role == "backing vocal";
        if (parts.empty() && trackVocal) parts.push_back({{},name,"la",primary,{}});
        if (parts.empty()) continue;
        if (parts.size() == 1 && primary) parts.front().lead = true;
        const size_t voiceCount = parts.size();
        for (const auto& note : song.pitchedNotes[i]) {
            if (!note.enabled || note.fixedTrigger) continue;
            const auto owners = links.owners.find(note.id);
            if (owners == links.owners.end()) {
                if (voiceCount == 1) parts.front().notes.push_back(&note);
                else if (trackVocal) {
                    // Unassigned notes on a shared core track have no declared singer.
                    if (parts.size() == voiceCount) parts.push_back({{},name,"la",primary,{}});
                    parts.back().notes.push_back(&note);
                }
            } else {
                for (auto& part : parts) if (owners->second.contains(part.id)) part.notes.push_back(&note);
            }
        }
        for (auto& part : parts) {
            if (selection != SynthVParts::all && part.lead != (selection == SynthVParts::lead)) continue;
            std::stable_sort(part.notes.begin(), part.notes.end(), [](auto a, auto b) { return a->startTick < b->startTick; });
            appendLines(tracks,part,links);
        }
    }
    return tracks;
}
}

juce::Result writeSynthV(const OstfpPreview& song, SynthVParts selection, juce::OutputStream& out) try {
    if (song.ppq <= 0 || song.ppq > std::numeric_limits<int>::max() || song.ticksPerBar <= 0)
        return juce::Result::fail("Invalid song timing for SVP export.");
    const auto lines = vocalTracks(song,juce::JSON::parse(song.sourceScore.toString()),selection);
    if (lines.empty()) return juce::Result::fail("No enabled vocal notes in the selected parts.");
    List tempos, meters;
    std::optional<std::int64_t> at = 0;
    while (at) {
        tempos.add(object({{"position",rescaleTick(*at,song.ppq,blicksPerQuarter)},{"bpm",song.clock.bpmAt(*at)}}));
        at = song.clock.nextChangeAfter(*at);
    }
    for (const auto& meter : song.meters)
        meters.add(object({{"index",meter.firstBar - 1},{"numerator",meter.numerator},{"denominator",meter.denominator}}));
    const auto document = object({{"version",svpVersion},{"time",object({{"meter",meters},{"tempo",tempos}})},
                                  {"tracks",synthVTracks(lines,song.ppq)},{"library",List{}},{"renderConfig",object({{"destination","./"},{"filename",juce::File::createLegalFileName(song.title)},
                                   {"numChannels",1},{"bitDepth",16},{"sampleRate",44100},{"aspirationFormat","noAspiration"},{"exportMixDown",true}})}});
    const auto json = juce::JSON::toString(document,true);
    // The version 1 project stream is UTF-8 with a terminating NUL.
    return out.write(json.toRawUTF8(),json.getNumBytesAsUTF8() + 1) ? juce::Result::ok() : juce::Result::fail("Could not write the SVP file.");
} catch (const std::range_error& error) { return juce::Result::fail(error.what()); }
namespace {
constexpr int vocalPpq = 480;

int vocalTick(Tick tick, Tick ppq) {
    const auto value = rescaleTick(tick, ppq, vocalPpq);
    if (value > std::numeric_limits<int>::max()) throw std::range_error("Song timing exceeds the export range.");
    return int(value);
}

void addXmlText(XmlElement& xml, const String& key, const String& value) {
    xml.createNewChildElement(key)->addTextElement(value);
}

void addXmlNumbers(XmlElement& xml, std::initializer_list<std::pair<const char*, int>> values) {
    for (const auto& [key, value] : values) addXmlText(xml, key, String(value));
}

void addVocalStyle(XmlElement& node) {
    for (const auto& [id, value] : std::initializer_list<std::pair<const char*, int>>{{"accent", 50}, {"bendDep", 8}, {"bendLen", 0},
            {"decay", 50}, {"fallPort", 0}, {"opening", 127}, {"risePort", 0}}) {
        auto* parameter = node.createNewChildElement("v");
        parameter->setAttribute("id", id);
        parameter->addTextElement(String(value));
    }
}

Result writeVsqx(const OstfpPreview& song, const std::vector<VocalLine>& lines, OutputStream& out) {
    if (lines.size() > 16) return Result::fail("VSQX supports up to 16 vocal tracks. Export fewer parts.");
    XmlElement xml("vsq4");
    xml.setAttribute("xmlns", "http://www.yamaha.co.jp/vocaloid/schema/vsq4/");
    addXmlText(xml, "vender", "OSTF Studio");
    addXmlText(xml, "version", "4.0.0.3");
    auto& voice = *xml.createNewChildElement("vVoiceTable")->createNewChildElement("vVoice");
    addXmlNumbers(voice, {{"bs",0},{"pc",0}});
    addXmlText(voice, "id", "0000000000000000");
    addXmlText(voice, "name", "Select a voice");
    addXmlNumbers(*voice.createNewChildElement("vPrm"), {{"bre",0},{"bri",0},{"cle",0},{"gen",0},{"ope",0}});
    auto& mixer = *xml.createNewChildElement("mixer");
    addXmlNumbers(*mixer.createNewChildElement("masterUnit"), {{"oDev",0},{"rLvl",0},{"vol",0}});
    for (int i = 0; i < int(lines.size()); ++i)
        addXmlNumbers(*mixer.createNewChildElement("vsUnit"), {{"tNo",i},{"iGin",0},{"sLvl",0},{"sEnable",0},
                                                              {"m",0},{"s",0},{"pan",64},{"vol",0}});
    addXmlNumbers(*mixer.createNewChildElement("monoUnit"), {{"iGin",0},{"sLvl",0},{"sEnable",0},
                                                            {"m",0},{"s",0},{"pan",64},{"vol",0}});
    addXmlNumbers(*mixer.createNewChildElement("stUnit"), {{"iGin",0},{"m",0},{"s",0},{"vol",0}});
    auto& master = *xml.createNewChildElement("masterTrack");
    addXmlText(master, "seqName", song.title);
    addXmlText(master, "comment", {});
    constexpr int preMeasures = 1;
    addXmlNumbers(master, {{"resolution",vocalPpq},{"preMeasure",preMeasures}});
    const auto& meter = song.meters.front();
    const auto leadIn = preMeasures * vocalPpq * 4 * meter.numerator / meter.denominator;
    const auto absoluteTick = [&](Tick tick) {
        const auto position = vocalTick(tick, song.ppq);
        if (position > std::numeric_limits<int>::max() - leadIn)
            throw std::range_error("Song timing exceeds the VSQX range.");
        return position + leadIn;
    };
    for (const auto& change : song.meters)
        addXmlNumbers(*master.createNewChildElement("timeSig"),
                      {{"m",change.firstBar == 1 ? 0 : int(change.firstBar - 1 + preMeasures)},
                       {"nu",change.numerator},{"de",change.denominator}});
    for (std::optional<std::int64_t> at = 0; at; at = song.clock.nextChangeAfter(*at))
        addXmlNumbers(*master.createNewChildElement("tempo"),
                      {{"t",*at == 0 ? 0 : absoluteTick(*at)},{"v",roundToInt(song.clock.bpmAt(*at) * 100)}});
    for (int i = 0; i < int(lines.size()); ++i) {
        const auto& line = lines[size_t(i)];
        auto& track = *xml.createNewChildElement("vsTrack");
        addXmlNumbers(track, {{"tNo",i}});
        addXmlText(track, "name", line.name);
        addXmlText(track, "comment", {});
        auto& part = *track.createNewChildElement("vsPart");
        addXmlNumbers(part, {{"t",leadIn},{"playTime",vocalTick(line.notes.back().end,song.ppq)}});
        addXmlText(part, "name", line.name);
        addXmlText(part, "comment", {});
        auto& style = *part.createNewChildElement("sPlug");
        addXmlText(style, "id", "ACA9C502-A04B-42b5-B2EB-5CEA36D16FCE");
        addXmlText(style, "name", "VOCALOID2 Compatible Style");
        addXmlText(style, "version", "3.0.0.1");
        addVocalStyle(*part.createNewChildElement("pStyle"));
        addXmlNumbers(*part.createNewChildElement("singer"), {{"t",0},{"bs",0},{"pc",0}});
        for (const auto& note : line.notes) {
            const int start = vocalTick(note.start, song.ppq), end = vocalTick(note.end, song.ppq);
            if (end <= start) return Result::fail("A note is shorter than the VSQX time resolution.");
            auto& n = *part.createNewChildElement("note");
            addXmlNumbers(n, {{"t",start},{"dur",end-start},{"n",note.pitch},{"v",note.velocity}});
            addXmlText(n, "y", note.lyric);
            addXmlText(n, "p", "a");
            addVocalStyle(*n.createNewChildElement("nStyle"));
        }
        addXmlNumbers(part, {{"plane",0}});
    }
    xml.createNewChildElement("monoTrack");
    xml.createNewChildElement("stTrack");
    return out.writeText(xml.toString(), false, false, "\n") ? Result::ok() : Result::fail("Could not write VSQX.");
}

Result writeUstx(const OstfpPreview& song, const std::vector<VocalLine>& lines, OutputStream& out) {
    List tempos, meters, tracks, parts;
    for (std::optional<std::int64_t> at = 0; at; at = song.clock.nextChangeAfter(*at))
        tempos.add(object({{"position",vocalTick(*at,song.ppq)},{"bpm",song.clock.bpmAt(*at)}}));
    for (const auto& meter : song.meters)
        meters.add(object({{"bar_position",meter.firstBar-1},{"beat_per_bar",meter.numerator},{"beat_unit",meter.denominator}}));
    for (const auto& line : lines) {
        List notes;
        for (const auto& note : line.notes) {
            const int start = vocalTick(note.start,song.ppq), end = vocalTick(note.end,song.ppq);
            if (end <= start) return Result::fail("A note is shorter than the USTX time resolution.");
            notes.add(object({{"position",start},{"duration",end-start},{"tone",note.pitch},{"lyric",note.lyric}}));
        }
        parts.add(object({{"track_no",tracks.size()},{"position",0},{"duration",vocalTick(line.notes.back().end,song.ppq)},
                          {"name",line.name},{"notes",notes},{"curves",List{}}}));
        tracks.add(object({{"track_name",line.name},{"track_color",line.lead ? "Blue" : "Purple"},{"singer",""},{"phonemizer",""}}));
    }
    // YAML 1.2 accepts JSON flow values. The top-level key is plain for OpenUtau's format detection.
    const auto project = object({{"ustx_version","0.6"},{"name",song.title},{"resolution",vocalPpq},
                                 {"time_signature",meters},{"tempos",tempos},{"tracks",tracks},{"voice_parts",parts},{"wave_parts",List{}}});
    for (const auto& field : project.getDynamicObject()->getProperties())
        if (!out.writeText(field.name.toString() + ": " + JSON::toString(field.value,true) + "\n",false,false,"\n"))
            return Result::fail("Could not write USTX.");
    return Result::ok();
}
}

juce::Result writeVocalProject(const OstfpPreview& song, SynthVParts selection, VocalProjectFormat format,
                              juce::OutputStream& out) try {
    if (song.ppq <= 0 || song.ppq > std::numeric_limits<int>::max() || song.ticksPerBar <= 0 || song.meters.empty())
        return juce::Result::fail("Invalid song timing for vocal export.");
    const auto lines = vocalTracks(song,juce::JSON::parse(song.sourceScore.toString()),selection);
    if (lines.empty()) return juce::Result::fail("No enabled vocal notes in the selected parts.");
    return format == VocalProjectFormat::vsqx ? writeVsqx(song,lines,out) : writeUstx(song,lines,out);
} catch (const std::range_error& error) { return juce::Result::fail(error.what()); }

}
