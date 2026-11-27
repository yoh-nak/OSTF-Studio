#include "ui/ScoreImportData.h"
#include "ui/OstfpPreview.h"

namespace ostfstudio::scoreimport {
juce::Result buildImportScore(const juce::File &source, ImportSong &song, const List &chordEvents,
                              std::unique_ptr<OstfpPreview> &project) {
    if (song.beats < 1 || song.beatType < 1 || (static_cast<Tick>(song.ppq) * 4 * song.beats) % song.beatType != 0)
        return juce::Result::fail(juce::translate("This meter cannot be represented on the current grid."));
    const Tick bar = static_cast<Tick>(song.ppq) * 4 * song.beats / song.beatType;
    if (song.length <= 0 || bar <= 0 || (song.length - 1) / bar >= std::numeric_limits<Tick>::max() / bar)
        return juce::Result::fail(juce::translate("The score exceeds the supported timeline range."));
    const Tick duration = song.exactLength ? song.length : ((song.length - 1) / bar + 1) * bar;
    List tracks, slots, tempos, meters;
    for (const auto &[at, m] : song.meters)
        if (at < duration)
            meters.add(obj({{"at", at}, {"numerator", m.first}, {"denominator", m.second}}));
    for (auto &p : song.parts) {
        auto id = "track-" + juce::String(tracks.size() + 1);
        List clips = p.clips;
        if (!p.notes.isEmpty() || !p.midiEvents.isEmpty()) {
            auto clip = obj({{"id", id + "-clip"}, {"start", 0}, {"duration", duration}, {"notes", p.notes}});
            if (!p.midiEvents.isEmpty())
                clip.getDynamicObject()->setProperty("midiEvents", p.midiEvents);
            clips.add(clip);
        }
        tracks.add(obj({{"id", id},
                        {"name", p.name},
                        {"trackType", p.channel == 10 ? "drum" : "melodic"},
                        {"midi", p.multichannel ? obj({{"mode", "multiChannel"}})
                                                : obj({{"mode", "singleChannel"}, {"channel", p.channel}})},
                        {"clips", clips}}));
        if (p.role.isNotEmpty())
            tracks.getReference(tracks.size() - 1).getDynamicObject()->setProperty("role", p.role);
    }
    for (int pitch : song.drums)
        slots.add(obj({{"id", "gm-" + juce::String(pitch)},
                       {"name", "GM " + juce::String(pitch)},
                       {"midiMapping", obj({{"standard", "gm1"}, {"note", pitch}})}}));
    for (const auto &[at, bpm] : song.tempos)
        if (at < duration)
            tempos.add(obj({{"at", at}, {"bpm", bpm}}));
    List sections;
    auto markers = song.markers;
    if (!markers.count(0))
        markers[0] = source.getFileNameWithoutExtension();
    for (auto it = markers.begin(); it != markers.end() && it->first < duration; ++it) {
        const auto next = std::next(it);
        const Tick end = next == markers.end() ? duration : std::min(duration, next->first);
        sections.add(obj({{"id", "section-" + juce::String(sections.size() + 1)},
                          {"name", it->second},
                          {"start", it->first},
                          {"duration", end - it->first}}));
    }
    auto score = obj(
        {{"format", "OSTF"},
         {"version", "5.2.0"},
         {"ppq", song.ppq},
         {"song", obj({{"title", song.title.isNotEmpty() ? song.title : source.getFileNameWithoutExtension()}})},
         {"timeline",
          obj({{"duration", duration}, {"sections", sections}, {"meterChanges", meters}, {"tempoChanges", tempos}})},
         {"harmony", obj({{"chords", chordEvents}, {"scales", List{}}})},
         {"tracks", tracks},
         {"soundSlots", slots},
         {"lyrics", obj({{"documents", song.documents},
                         {"phrases", song.phrases},
                         {"units", song.units},
                         {"alignments", song.alignments}})},
         {"resources", List{}}});
    List keyChanges;
    for (const auto &[at, key] : song.keys) {
        if (at == 0)
            score["song"].getDynamicObject()->setProperty("key", key);
        else if (at < duration)
            keyChanges.add(obj({{"id", "key-" + juce::String(at)}, {"at", at}, {"key", key}}));
    }
    if (!keyChanges.isEmpty())
        score["timeline"].getDynamicObject()->setProperty("keyChanges", keyChanges);
    const auto json = juce::JSON::toString(score, true);
    juce::MemoryInputStream input(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    return readOstfPreview(input, project);
}
} // namespace ostfstudio::scoreimport
