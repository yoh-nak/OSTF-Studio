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
}

juce::Result saveSdkClipCopy(const juce::File& destination, const juce::File& source,
                            const SdkScoreInspection& inspection, size_t trackIndex, size_t clipIndex) {
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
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
    std::unique_ptr<OstfpPreview> preview;
    if (auto status = readOstfPreview(input, preview); status.failed()) return status;
    const auto* start = reinterpret_cast<const std::uint8_t*>(json.toRawUTF8());
    return saveInspectedScore(destination, {start, start + json.getNumBytesAsUTF8()});
}
}
