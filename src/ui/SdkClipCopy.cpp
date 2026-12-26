#include "ui/SdkScoreOverview.h"
#include "ui/OstfpPreview.h"
#include "ui/ScoreImportData.h"
#include "ostf/ostfp_manifest_json.hpp"

namespace ostfstudio {
namespace {
using scoreimport::List;
using scoreimport::obj;

juce::var fields(const juce::var& source, std::initializer_list<const char*> keys) {
    auto result = obj({});
    for (const auto* key : keys)
        if (source.hasProperty(key)) result.getDynamicObject()->setProperty(key, source[key]);
    return result;
}

// A scale scoped only to discarded notes or clips must not become a global scale.
List selectedScales(const juce::var& harmony, const juce::var& track, const juce::var& clip,
                    const std::set<juce::String>& notes) {
    List result;
    if (const auto* scales = harmony["scales"].getArray()) for (const auto& scale : *scales) {
        const auto* targets = scale["targets"].getArray();
        if (!targets || targets->isEmpty()) { result.add(scale); continue; }
        List retained;
        for (const auto& target : *targets) {
            const auto kind = target["type"].toString();
            if (kind == "section" || kind == "chord" || (kind == "track" && target["id"] == track["id"])
                || (kind == "clip" && target["id"] == clip["id"]) || (kind == "note" && notes.contains(target["id"].toString())))
                retained.add(target);
        }
        if (!retained.isEmpty()) {
            auto copy = scale.clone();
            copy.getDynamicObject()->setProperty("targets", retained);
            result.add(copy);
        }
    }
    return result;
}

juce::Result projectSdkClip(const SdkScoreInspection& inspection, size_t trackIndex, size_t clipIndex,
                            std::unique_ptr<OstfpPreview>& preview) {
    if (!inspection.score || !canCopySdkClip(*inspection.score, trackIndex, clipIndex))
        return juce::Result::fail(TRANS("Select one clip with pitched notes."));
    const auto& bytes = inspection.scoreBytes;
    if (bytes.empty() || bytes.size() > 4 * 1024 * 1024) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const auto document = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes.data()), int(bytes.size())));
    const auto track = document["tracks"][int(trackIndex)];
    const auto clip = track["clips"][int(clipIndex)];
    const auto& selected = inspection.score->tracks[trackIndex];
    if (track["id"].toString().toStdString() != selected.id || clip["id"].toString().toStdString() != selected.clips[clipIndex].id
        || !clip["notes"].isArray()) return juce::Result::fail("SDK.INVALID_STRUCTURE");

    std::set<juce::String> noteIds;
    for (const auto& note : *clip["notes"].getArray()) noteIds.insert(note["id"].toString());
    if (const auto* events = clip["midiEvents"].getArray()) for (const auto& event : *events)
        if (event.hasProperty("targetNoteId") && !noteIds.contains(event["targetNoteId"].toString()))
            return juce::Result::fail(TRANS("A MIDI event refers to a note outside this clip."));

    const auto playable = fields(clip, {"id", "name", "localizedNames", "start", "duration", "notes", "midiEvents"});
    auto part = fields(track, {"id", "name", "midi"});
    part.getDynamicObject()->setProperty("trackType", "melodic");
    part.getDynamicObject()->setProperty("clips", List{playable});
    const auto timeline = fields(document["timeline"], {"duration", "barOrigin", "sections", "meterChanges", "tempoChanges", "keyChanges"});
    auto song = fields(document["song"], {"title", "key", "scale"});
    const auto harmony = obj({{"chords", document["harmony"]["chords"]},
                              {"scales", selectedScales(document["harmony"], track, clip, noteIds)}});
    auto score = obj({{"format", "OSTF"}, {"version", "5.2.0"}, {"ppq", document["ppq"]},
                      {"song", song}, {"timeline", timeline}, {"harmony", harmony}, {"tracks", List{part}},
                      {"soundSlots", List{}}, {"resources", List{}},
                      {"lyrics", obj({{"documents", List{}}, {"phrases", List{}}, {"units", List{}}, {"alignments", List{}}})}});
    if (document.hasProperty("midi")) score.getDynamicObject()->setProperty("midi", document["midi"]);

    const auto json = juce::JSON::toString(score, false, 16);
    juce::MemoryInputStream input(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    return readOstfPreview(input, preview);
}
}

juce::Result saveSdkClipCopy(const juce::File& destination, const juce::File& source,
                            const SdkScoreInspection& inspection, size_t trackIndex, size_t clipIndex) {
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    std::unique_ptr<OstfpPreview> preview;
    if (auto status = projectSdkClip(inspection, trackIndex, clipIndex, preview); status.failed()) return status;
    const auto* start = static_cast<const std::uint8_t*>(preview->sourceScore.getData());
    return saveInspectedScore(destination, {start, start + preview->sourceScore.getSize()});
}

juce::Result placeSdkClip(const SdkScoreInspection& inspection, size_t track, size_t clip,
                          OstfpPreview& song, size_t destination, juce::int64 tick, juce::MemoryBlock& before) {
    std::unique_ptr<OstfpPreview> preview;
    if (auto result = projectSdkClip(inspection, track, clip, preview); result.failed()) return result;
    auto payload = preview->copyMidiClip(0, inspection.score->tracks[track].clips[clip].id);
    if (!payload.data.isObject()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (preview->ppq != song.ppq) {
        // Both timebases and all fields below have passed the editable reader.
        const auto scaleTick = [&](juce::var item, const char* key) {
            const auto value = static_cast<juce::int64>(item[key]);
            if (value > 0x0fffffff || value < -0x0fffffff) return false;
            const auto scaled = value * song.ppq;
            if (scaled % preview->ppq != 0) return false;
            item.getDynamicObject()->setProperty(key, scaled / preview->ppq);
            return true;
        };
        const auto gridError = juce::Result::fail(TRANS("The destination grid cannot represent this clip's exact timing."));
        if (!scaleTick(payload.data, "duration")) return gridError;
        for (const auto* key : {"notes", "midiEvents"})
            if (auto* items = payload.data[key].getArray()) for (const auto& item : *items)
                if (!scaleTick(item, "start") || (item.hasProperty("duration") && !scaleTick(item, "duration"))) return gridError;
    }
    return song.placeMidiClip(payload, destination, tick, std::nullopt, {}, before);
}
}
