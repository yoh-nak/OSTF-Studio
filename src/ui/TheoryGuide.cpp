#include "../../third_party/ostf-sdk/theory/timeline.hpp"
#include "ui/TheoryGuide.h"
#include <algorithm>
#include <map>

namespace ostfstudio {
int TheoryGuide::Fit::percent() const {
    // The global lane combines several tracks. Keep Studio's wider accumulator
    // when their combined weight exceeds the SDK's exact tick range.
    if (total > double(ostf::theory::max_tick))
        return juce::roundToInt(100 * inside / total);
    return ostf::theory::Fit{static_cast<Tick>(inside), static_cast<Tick>(total)}.percent();
}

TheoryGuide::Fit TheoryGuide::noteWeight(int mask, int pitch, Tick duration) {
    if (!mask || duration <= 0) return {};
    if (duration > ostf::theory::max_tick)
        return {TheoryGuide::contains(mask, pitch) ? double(duration) : 0.0, double(duration)};
    ostf::theory::Fit weight;
    weight.add(unsigned(mask), pitch, duration);
    return {double(weight.inside), double(weight.total)};
}

namespace {
int pitchClass(const juce::var& value) {
    auto step = value["step"].toString();
    constexpr int semitones[] {0, 2, 4, 5, 7, 9, 11};
    const int index = juce::String("CDEFGAB").indexOf(step);
    if (step.length() != 1 || index < 0) return -1;
    const int alter = static_cast<int>(value["alter"]) % 12;
    return (semitones[index] + alter + 12) % 12;
}
int pitchMask(const juce::var& value, const char* rootField) {
    const int root = pitchClass(value[rootField]);
    const auto intervals = value["intervals"];
    int mask = 0;
    if (root >= 0 && intervals.isArray())
        for (const auto& interval : *intervals.getArray())
            mask |= 1 << ((root + static_cast<int>(interval) % 12 + 12) % 12);
    return mask;
}
template<class Visitor> void each(const juce::var& items, Visitor visit) {
    if (items.isArray()) for (const auto& item : *items.getArray()) visit(item);
}
int combine(int a, int b) { return a == -1 || a == b ? b : -2; }
}

int TheoryGuide::chordToneMask(const juce::var& chord) {
    const int tones = pitchMask(chord, "root"), bass = pitchClass(chord["bass"]);
    return tones && bass >= 0 ? tones | (1 << bass) : tones;
}

TheoryGuide::TheoryGuide(const juce::var& score, Tick end) {
    enum Kind { chord, scale, section };
    struct Edge { Kind kind; int index; bool start; };
    std::map<Tick, std::vector<Edge>> edges;
    edges[0]; edges[end];
    auto span = [&](const juce::var& event, Kind kind, int index) {
        const auto start = static_cast<Tick>(event["start"]), length = static_cast<Tick>(event["duration"]);
        if (start < 0 || start >= end || length <= 0) return;
        edges[start].push_back({kind, index, true});
        edges[start + std::min(length, end - start)].push_back({kind, index, false});
    };
    const auto harmony = score["harmony"], timeline = score["timeline"], song = score["song"];
    each(harmony["chords"], [&](const auto& entry) {
        span(entry, chord, static_cast<int>(chords.size()));
        const auto intervals = pitchMask(entry, "root");
        const auto mask = chordToneMask(entry);
        int extensions = 0;
        const int root = pitchClass(entry["root"]);
        each(entry["intervals"], [&](const auto& interval) {
            if (root >= 0 && int(interval) >= 12) extensions |= 1 << ((root + int(interval) % 12) % 12);
        });
        chords.push_back({entry["id"].toString(), entry["label"].toString(), pitchClass(entry["root"]), intervals, mask, extensions});
    });
    std::vector<juce::String> sectionIds;
    each(timeline["sections"], [&](const auto& entry) {
        span(entry, section, static_cast<int>(sectionIds.size()));
        sectionIds.push_back(entry["id"].toString());
    });
    auto addScale = [&](const juce::var& definition, const juce::var& range, const juce::String& track) {
        Scale s {definition.getProperty("label", definition["id"]).toString(), pitchMask(definition, "tonic"), pitchClass(definition["tonic"])};
        if (track.isNotEmpty()) {
            s.name = track + " / " + (s.name.isNotEmpty() ? s.name : range["id"].toString());
            s.targets.push_back({"track", track});
        }
        each(definition["targets"], [&](const auto& target) {
            s.targets.push_back({target["type"].toString(), target["id"].toString()});
        });
        const auto index = static_cast<int>(scales.size());
        scales.push_back(std::move(s));
        if (range.isObject()) span(range, scale, index);
        return index;
    };
    if (song["scale"].isObject()) songScale = addScale(song["scale"], {}, {});
    each(harmony["scales"], [&](const auto& entry) {
        const auto start = static_cast<Tick>(entry["start"]), length = static_cast<Tick>(entry["duration"]);
        if (start < 0 || start >= end || length <= 0 || length > end - start) return;
        addScale(entry, entry, {});
        ++timedScaleCount;
    });
    each(score["tracks"], [&](const auto& track) {
        const auto id = track["id"].toString();
        trackIds.push_back(id);
        auto& disabled = disabledClips.emplace_back();
        each(track["clips"], [&](const auto& clip) {
            if (!bool(clip.getProperty("enabled", true))) disabled.insert(clip["id"].toString());
        });
        each(track["directions"], [&](const auto& dir) {
            const auto source = dir["parameters"]["pitchSource"];
            if (dir["type"].toString() == "improvisation" && source["type"].toString() == "explicitScale")
                addScale(source["scale"], dir, id);
        });
    });
    std::map<Tick, int> keyAt;
    auto addKey = [&](Tick at, const juce::var& k) {
        if (at < 0 || at >= end) return;
        edges[at];
        keyAt[at] = static_cast<int>(keys.size());
        keys.push_back({k["state"].toString() == "tonal" ? pitchClass(k["tonic"]) : -1, k["mode"].toString()});
    };
    addKey(0, song["key"]);
    each(timeline["keyChanges"], [&](const auto& e) { addKey(static_cast<Tick>(e["at"]), e["key"]); });
    std::array<std::set<int>, 3> active;
    int key = -1;
    for (auto it = edges.begin(); it != edges.end(); ++it) {
        for (auto edge : it->second) {
            if (edge.start) active[edge.kind].insert(edge.index);
            else active[edge.kind].erase(edge.index);
        }
        if (auto k = keyAt.find(it->first); k != keyAt.end()) key = k->second;
        const auto next = std::next(it);
        if (next == edges.end()) break;
        Cell c {it->first, next->first, active[chord].size() == 1 ? *active[chord].begin() : -1, key};
        c.scales.assign(active[scale].begin(), active[scale].end());
        for (int i : active[section]) c.sections.push_back(sectionIds[i]);
        cells.push_back(std::move(c));
    }
    buildFunctions();
}

void TheoryGuide::buildFunctions() {
    for (const auto& c : cells) {
        if (c.chord < 0) continue;
        if (!functions.empty() && functions.back().end == c.start && functions.back().chord == c.chord && functions.back().key == c.key) {
            functions.back().end = c.end;
            continue;
        }
        functions.push_back({c.start, c.end, c.chord, c.key, {}, {}});
    }
    using namespace ostf::theory;
    std::vector<Segment> segments;
    for (const auto& f : functions) {
        const auto& h = chords[f.chord];
        ostf::theory::Key binding{-1, Mode::unknown, f.key};
        if (f.key >= 0) {
            const auto& key = keys[f.key];
            binding.root = key.root;
            if (key.root >= 0 && h.root >= 0)
                binding.mode = key.mode == "major" ? Mode::major : key.mode == "minor" ? Mode::minor : Mode::unknown;
        }
        segments.push_back({{f.start, f.end}, {h.root, unsigned(h.intervals), unsigned(h.extensions),
                                                unsigned(h.mask & ~h.intervals)}, binding});
    }
    const auto analysis = ostf::theory::functions(segments);
    for (size_t i = 0; i < functions.size(); ++i) {
        functions[i].degree = juce::String::fromUTF8(analysis.rows[i].degree.c_str());
        functions[i].function = juce::String::fromUTF8(analysis.rows[i].name.c_str());
    }
    for (const auto& phrase : analysis.phrases)
        progressions.push_back({phrase.span.start, phrase.span.end, juce::String::fromUTF8(phrase.label.c_str())});
}

const char* TheoryGuide::interval(int pitch, int root) {
    return ostf::theory::interval(pitch, root);
}

TheoryGuide::Tone TheoryGuide::tone(int pitch, const Chord* chord, int scaleMask) {
    ostf::theory::Chord harmony{};
    if (chord) harmony = {chord->root, unsigned(chord->intervals), unsigned(chord->extensions),
                          unsigned(chord->mask & ~chord->intervals)};
    constexpr Tone tones[]{Tone::unknown, Tone::root, Tone::guide, Tone::fifth, Tone::chord,
                           Tone::tension, Tone::avoid, Tone::scale, Tone::outside};
    return tones[size_t(ostf::theory::role(pitch, harmony, unsigned(scaleMask)))];
}

int TheoryGuide::scaleForNote(const TrackCell& cell, const PitchedNote& note) const {
    int index = cell.backgroundScale;
    for (auto i : cell.noteScoped)
        for (const auto& target : scales[i].targets)
            if ((target.type == "note" && target.id == note.id) || (target.type == "clip" && target.id == note.clipId)) {
                index = combine(index == songScale ? -1 : index, i);
                break;
            }
    return index;
}

std::vector<TheoryGuide::TrackCell> TheoryGuide::analyse(std::size_t track, const std::vector<PitchedNote>& notes,
                                                        int reference, ClipFits* clips, RegionFits* regions, bool includeInactiveClips) const {
    if (clips) clips->clear();
    if (regions) {
        regions->chords.assign(chords.size(), {});
        regions->scales.assign(timedScaleCount ? timedScaleCount : int(songScale >= 0), {});
    }
    std::vector<TrackCell> result(cells.size());
    const auto id = track < trackIds.size() ? trackIds[track] : juce::String{};
    std::set<juce::String> noteIds, clipIds;
    const bool scoped = std::any_of(scales.begin(), scales.end(), [](const auto& scale) {
        return std::any_of(scale.targets.begin(), scale.targets.end(), [](const auto& t) { return t.type == "clip" || t.type == "note"; });
    });
    if (scoped) for (const auto& note : notes) {
        noteIds.insert(note.id);
        clipIds.insert(note.clipId);
    }
    std::size_t chordBegin = 0;
    for (std::size_t j = 0; j < cells.size(); ++j) {
        const auto& c = cells[j];
        auto& dest = result[j];
        if (j && cells[j - 1].chord != c.chord) chordBegin = j;
        dest.chordBegin = chordBegin;
        for (auto i : c.scales) {
            if (reference >= 0 && reference != i) continue;
            const auto& targets = scales[i].targets;
            bool whole = targets.empty(), individual = false;
            for (const auto& t : targets) {
                whole |= (t.type == "track" && t.id == id)
                      || (t.type == "chord" && c.chord >= 0 && t.id == chords[c.chord].id)
                      || (t.type == "section" && std::find(c.sections.begin(), c.sections.end(), t.id) != c.sections.end());
                individual |= (t.type == "note" && noteIds.contains(t.id)) || (t.type == "clip" && clipIds.contains(t.id));
            }
            if (whole) dest.backgroundScale = combine(dest.backgroundScale, i);
            else if (individual) dest.noteScoped.push_back(i);
        }
        if (dest.backgroundScale == -1 && (reference < 0 || reference == songScale)) dest.backgroundScale = songScale;
    }
    for (const auto& n : notes) {
        if (!n.enabled || n.fixedTrigger || n.pitch < 0 || n.pitch > 127
            || (!includeInactiveClips && track < disabledClips.size() && disabledClips[track].contains(n.clipId))) continue;
        auto* sourceClip = clips && n.clipId.isNotEmpty() ? &(*clips)[n.clipId] : nullptr;
        for (auto i = firstCell(double(n.startTick)); i < cells.size() && cells[i].start < n.endTick; ++i) {
            const auto& c = cells[i];
            auto* intervals = sourceClip;
            if (!intervals && clips && track >= trackIds.size() && c.chord >= 0)
                intervals = &(*clips)[chords[size_t(c.chord)].id];
            auto* clip = intervals ? &(*intervals)[result[i].chordBegin] : nullptr;
            const auto length = std::min(n.endTick, c.end) - std::max(n.startTick, c.start);
            if (const int mask = chordMask(c)) {
                const auto weight = noteWeight(mask, n.pitch, length);
                result[i].chord.add(weight);
                if (regions) regions->chords[size_t(c.chord)].add(weight);
                if (clip) clip->chord.add(weight);
            }
            const auto scale = scaleForNote(result[i], n);
            if (regions) {
                // Each scale on the global lane is evaluated in its own right, including overlapping events.
                auto addScaleFit = [&](int index, int region) {
                    const auto& s = scales[size_t(index)];
                    if (!s.mask) return;
                    const bool applies = s.targets.empty() || std::any_of(s.targets.begin(), s.targets.end(), [&](const auto& target) {
                        return (target.type == "track" && target.id == id) || (target.type == "clip" && target.id == n.clipId)
                            || (target.type == "note" && target.id == n.id)
                            || (target.type == "chord" && c.chord >= 0 && target.id == chords[size_t(c.chord)].id)
                            || (target.type == "section" && std::find(c.sections.begin(), c.sections.end(), target.id) != c.sections.end());
                    });
                    if (applies) regions->scales[size_t(region)].add(noteWeight(s.mask, n.pitch, length));
                };
                if (timedScaleCount == 0 && songScale >= 0) addScaleFit(songScale, 0);
                for (int index : c.scales) {
                    const int region = index - int(songScale >= 0);
                    if (juce::isPositiveAndBelow(region, timedScaleCount)) addScaleFit(index, region);
                }
            }
            if (scale >= 0 && scales[scale].mask) {
                const auto weight = noteWeight(scales[scale].mask, n.pitch, length);
                result[i].scale.add(weight);
                if (clip) clip->scale.add(weight);
            }
        }
    }
    // A scale or key boundary can split a cell inside a chord. The chord lane
    // always reports the complete chord's denominator, independently of that split.
    for (std::size_t first = 0; first < cells.size();) {
        auto end = first + 1;
        Fit total = result[first].chord;
        while (end < cells.size() && cells[end].chord == cells[first].chord) {
            total.add(result[end].chord);
            ++end;
        }
        for (auto i = first; i < end; ++i) {
            result[i].localChord = result[i].chord;
            result[i].chord = total;
            result[i].chordEnd = end;
        }
        first = end;
    }
    return result;
}
}
