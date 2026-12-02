#pragma once
#include "EnglishLyrics.h"
#include "../../LyricAlignment.h"
#include "../../core/TempoMap.h"
#include <map>
#include <string_view>
#include <vector>

namespace ostfstudio::singing {
using Lyrics = std::map<juce::String, std::vector<Phone>>;
using LyricLabels = std::map<juce::String, juce::String>;
using LyricLabel = std::array<char, 97>;

inline LyricLabel lyricLabel(const juce::String& text) {
    LyricLabel label{};
    text.substring(0, 24).copyToUTF8(label.data(), label.size());
    return label;
}

// Internal Studio-to-Singer display packet. UTF-8 bytes use two MIDI-safe nibbles.
inline juce::MidiMessage singerLyricMessage(int channel, int key, const juce::String& text) {
    const auto label = lyricLabel(text);
    std::array<juce::uint8, 6 + 2 * (LyricLabel{}.size() - 1)> data{
        0x7d,'O','S','L',juce::uint8(channel - 1),juce::uint8(key)};
    int length = 6;
    for (const auto character : label) {
        if (!character) break;
        const auto byte = juce::uint8(character);
        data[size_t(length++)] = byte >> 4;
        data[size_t(length++)] = byte & 15;
    }
    return juce::MidiMessage::createSysExMessage(data.data(), length);
}

inline bool isSingerLyric(const juce::uint8* data, int size) {
    return size >= 6 && size <= 6 + 2 * int(LyricLabel{}.size() - 1) && (size - 6) % 2 == 0
        && data[0] == 0x7d && data[1] == 'O' && data[2] == 'S' && data[3] == 'L' && data[4] < 16 && data[5] < 128
        && std::all_of(data + 6, data + size, [](auto n) { return n <= 15; });
}

inline LyricLabel readSingerLyric(const juce::uint8* data, int size) {
    LyricLabel text{};
    for (int i = 6; i < size; i += 2)
        text[size_t((i - 6) / 2)] = static_cast<char>((data[i] << 4) | data[i + 1]);
    return text;
}
inline const juce::Array<juce::var>& items(const juce::var& v) {
    static const juce::Array<juce::var> empty;
    return v.isArray() ? *v.getArray() : empty;
}
// Carry the last sung nucleus through a melisma. Release consonants and the
// written offglide on the final note, even when pitches change in between.
inline void appendMelisma(Lyrics& lyrics, const std::vector<Phone>& phones,
                          const juce::Array<juce::var>& ids, const std::map<juce::String,juce::int64>& starts) {
    auto nucleus = std::find_if(phones.rbegin(), phones.rend(), [](const Phone& p) {
        if (p.english) return (p.english & 63) <= 15;
        return p.onset != closure && p.onset != moraN && p.onset != lengthMark
            && p.vowelTiming != VowelTiming::support && p.vowelTiming != VowelTiming::offglide;
    });
    const auto notes = lyricIdsInTimeOrder(ids,starts);

    if (nucleus == phones.rend()) {
        // A standalone length mark is resolved against the previous sung note below.
        for (const auto& id : notes) lyrics[id].insert(lyrics[id].end(),phones.begin(),phones.end());
        return;
    }
    const auto tail = nucleus.base();
    Phone held = *nucleus;
    held.onset = vowelOnly;
    held.glide = 0;
    for (size_t i=0; i<notes.size(); ++i) {
        auto& dest = lyrics[notes[i]];
        if (i==0) dest.insert(dest.end(),phones.begin(),tail-1);
        auto body = i==0 ? *nucleus : held;
        // A dictionary diphthong carries its glide internally. Sing just its
        // opening vowel until the last note, which supplies the full release.
        if (i+1<notes.size() && body.english) {
            const int en = body.english & 63;
            if (en==5 || en==6 || en==9 || en==12 || en==13) {
                const int opening = en==9 ? 7 : en==12 || en==13 ? 4 : 1;
                body.english = (body.english & 64) | opening;
            }
        }
        dest.push_back(body);
        if (i+1==notes.size()) dest.insert(dest.end(),tail,phones.end());
    }
}
struct WrittenGesture {
    juce::int64 start, end;
    int strength;
};
using GestureRanges = std::map<std::pair<juce::String,Delivery>, WrittenGesture>;
inline Lyrics lyricsFor(const juce::var& score, GestureRanges* ranges = nullptr, LyricLabels* labels = nullptr) {
    Lyrics lyrics;
    Lyrics readings;
    LyricLabels written;
    LyricStarts unitStarts;
    std::map<juce::String, std::vector<juce::var>> phraseUnits;
    for (const auto& unit : items(score["lyrics"]["units"])) {
        if (unit.hasProperty("start")) unitStarts.emplace(unit["id"].toString(),juce::int64(unit["start"]));
        auto reading = unit["pronunciation"].toString().trim();
        const auto id = unit["id"].toString();
        const auto text = unit["text"].toString().trim();
        auto phones = sungReading(text, reading);
        if (labels && !phones.empty()) written.emplace(id, text.isNotEmpty() ? text : reading);
        readings[id] = std::move(phones);
        phraseUnits[unit["phraseId"].toString()].push_back(unit);
    }
    // A word such as "city" can be written across the note units "ci" and "ty".
    // Derive the syllables from the whole word when its spelling matches the units.
    for (const auto& phrase : items(score["lyrics"]["phrases"])) {
        const auto& units = phraseUnits[phrase["id"].toString()];
        size_t pos = 0;
        for (const auto& token : juce::StringArray::fromTokens(phrase["text"].toString(), " \t\r\n,.;:!?", {})) {
            const auto word = englishLyricWord(token);
            if (word.isEmpty()) continue;
            juce::String joined;
            const auto begin = pos;
            while (pos < units.size() && joined.length() < word.length()) {
                const auto& unit = units[pos++];
                joined += englishLyricWord(unit["text"].toString());
            }
            if (joined != word) break;
            if (pos - begin < 2 || !word.containsOnly("abcdefghijklmnopqrstuvwxyz'-")) continue;
            std::vector<Phone> pronunciation;
            if (!englishWord(word, pronunciation)) continue;
            const auto starts = englishSyllableBoundaries(pronunciation);
            if (starts.size() != pos - begin + 1) continue;
            std::vector<std::vector<Phone>> syllables(pos - begin);
            bool matched = true;
            for (size_t i = 0; i < syllables.size(); ++i) {
                const auto reading = units[begin+i]["pronunciation"].toString().trim();
                if (reading.isEmpty()) {
                    syllables[i].assign(pronunciation.begin()+starts[i], pronunciation.begin()+starts[i+1]);
                    continue;
                }
                const auto kana = lyricPhones(reading);
                size_t next = 0;
                if (!isKatakanaReading(reading)
                    || !matchSungSyllable(pronunciation, starts[i], starts[i+1], kana, next, syllables[i], false)
                    || next != kana.size()) { matched = false; break; }
            }
            if (matched)
                for (size_t i = 0; i < syllables.size(); ++i)
                    readings[units[begin+i]["id"].toString()] = std::move(syllables[i]);
        }
    }
    std::map<juce::String,juce::int64> noteStarts;
    const auto& alignments = items(score["lyrics"]["alignments"]);
    if (std::any_of(alignments.begin(),alignments.end(),[](const auto& a){return a["noteIds"].size()>1;}))
        for (const auto& track : items(score["tracks"]))
            for (const auto& clip : items(track["clips"]))
                for (const auto& note : items(clip["notes"]))
                    noteStarts.emplace(note["id"].toString(),juce::int64(clip["start"])+juce::int64(note["start"]));
    for (const auto& alignment : alignments) {
        const auto& ids = items(alignment["noteIds"]);
        const auto& units = items(alignment["unitIds"]);
        if (ids.size() > 1 && ids.size() == units.size()) {
            const auto notes = lyricIdsInTimeOrder(ids,noteStarts);
            const auto syllables = lyricIdsInTimeOrder(units,unitStarts);
            for (size_t i = 0; i < notes.size(); ++i) {
                const auto src = readings.find(syllables[i]);
                if (src == readings.end()) continue;
                if (labels) if (const auto label = written.find(syllables[i]); label != written.end())
                    (*labels)[notes[i]] += label->second;
                auto& dest = lyrics[notes[i]];
                dest.insert(dest.end(),src->second.begin(),src->second.end());
            }
            continue;
        }
        std::vector<Phone> phones;
        for (const auto& id : items(alignment["unitIds"])) {
            const auto found = readings.find(id.toString());
            if (found == readings.end()) continue;
            const auto& next = found->second;
            phones.insert(phones.end(), next.begin(), next.end());
        }
        if (phones.empty()) continue;
        if (labels) {
            juce::String text;
            for (const auto& unit : items(alignment["unitIds"]))
                if (const auto entry = written.find(unit.toString()); entry != written.end()) text += entry->second;
            for (const auto& id : ids) (*labels)[id.toString()] += text;
        }
        if (alignment["unitIds"].size()==1 && ids.size()>1) {
            appendMelisma(lyrics,phones,ids,noteStarts);
            continue;
        }
        for (const auto& id : ids) {
            auto& dest = lyrics[id.toString()];
            dest.insert(dest.end(), phones.begin(), phones.end());
        }
    }
    for (const auto& track : items(score["tracks"])) {
        struct LyricNote { juce::String id; double duration; };
        std::multimap<double, LyricNote> ordered;
        for (const auto& clip : items(track["clips"])) {
            if (!bool(clip.getProperty("enabled", true))) continue;
            for (const auto& note : items(clip["notes"]))
                if (bool(note.getProperty("enabled", true)))
                    ordered.emplace(double(clip["start"]) + double(note["start"]),
                                    LyricNote{note["id"].toString(), double(note["duration"])});
            for (const auto& perf : items(clip["vocalPerformances"]))
                for (const auto& tech : items(perf["techniques"])) {
                    const auto id = tech["targetNoteId"].toString();
                    const auto kind = tech["kind"].toString();
                    const auto delivery = kind == "vibrato" ? vibrato : kind == "scoop" ? scoop
                        : kind == "fall" ? fall : kind == "accent" ? attackAccent : plain;
                    if (id.isEmpty() || delivery == plain) continue;
                    const int strength = juce::jlimit(0, 127, juce::roundToInt(double(tech.getProperty("intensity", 0.5)) * 127));
                    if (ranges) {
                        const auto key = std::pair{id, delivery};
                        ranges->erase(key);
                        const juce::int64 base = clip["start"], offset = tech["start"], length = tech["duration"];
                        constexpr auto limit = std::numeric_limits<juce::int64>::max();
                        if (base >= 0 && tech.hasProperty("start") && length > 0
                            && offset <= limit - base && base + offset <= limit - length)
                            ranges->emplace(key, WrittenGesture{base + offset, base + offset + length, strength});
                    }
                    auto& phones = lyrics[id];
                    if (phones.empty()) phones.push_back({});
                    for (auto& phone : phones) {
                        if (delivery != fall || &phone == &phones.back())
                            phone.setDelivery(delivery, strength);
                    }
                }
        }
        int lastVowel = 0;
        Onset heldOnset = vowelOnly;
        Phone* previous = nullptr;
        double soundingUntil = -1.;
        for (auto it = ordered.begin(); it != ordered.end(); ++it) {
            const auto& [time, note] = *it;
            const auto next = std::next(it);
            const bool isolated = time >= soundingUntil && (next == ordered.end() || next->first != time);
            if (!isolated || time != soundingUntil) previous = nullptr;
            soundingUntil = std::max(soundingUntil, time + note.duration);
            if (auto found = lyrics.find(note.id); found != lyrics.end() && !found->second.empty()) {
                for (auto& phone : found->second) {
                    // Keep the closure's mora timing. Reuse the active singer's isolated
                    // S/SH attack for っさ and っし, including across touching notes.
                    if (previous && previous->onset == closure && !previous->english && !phone.english) {
                        if (phone.onset == sibilant || phone.onset == sh) {
                            previous->english = phone.onset == sibilant ? 31 : 32;
                            previous->vowel = phone.vowel;
                        }
                    }
                    previous = &phone;
                    if (phone.onset == lengthMark) { phone.onset = heldOnset; phone.vowel = lastVowel; }
                    if (phone.onset != closure) {
                        heldOnset = phone.onset == moraN ? moraN : vowelOnly;
                        lastVowel = phone.vowel;
                    }
                }
                if (!isolated) previous = nullptr;
            } else previous = nullptr;
        }
    }
    return lyrics;
}

// Studio-private non-commercial SysEx. Accept the earlier two-field articulation as well.
constexpr int windowedPhoneBytes = 46; // 27 articulation bytes, one release mask, three start/end pairs.
inline void writeSingerTime(juce::uint8* data, int ms) {
    data[0] = juce::uint8(ms & 127);
    data[1] = juce::uint8((ms >> 7) & 127);
    data[2] = juce::uint8((ms >> 14) & 127);
}
inline int readSingerTime(const juce::uint8* data) { return data[0] + (data[1] << 7) + (data[2] << 14); }
inline juce::MidiMessage phoneMessage(int ch, int key, Phone phone, double duration = 0.) {
    const int ms = std::clamp(juce::roundToInt(duration * 1000), 0, 16383);
    juce::uint8 data[windowedPhoneBytes]{0x7d, 'O', 'S', 'V', juce::uint8(ch - 1), juce::uint8(key),
        juce::uint8(phone.vowel), juce::uint8(phone.onset), juce::uint8(phone.glide),
        juce::uint8(phone.delivery), juce::uint8(phone.intensity), juce::uint8(phone.english),
        juce::uint8(ms & 127), juce::uint8(ms >> 7),
        juce::uint8(phone.vibratoStartMs & 127), juce::uint8((phone.vibratoStartMs >> 7) & 127), juce::uint8(phone.vibratoStartMs >> 14),
        juce::uint8(phone.vibratoEndMs & 127), juce::uint8((phone.vibratoEndMs >> 7) & 127), juce::uint8(phone.vibratoEndMs >> 14),
        0,0,0, phone.additionalStrength[0], phone.additionalStrength[1], phone.additionalStrength[2], phone.additionalStrength[3]};
    const bool layered = phone.additionalStrength != std::array<juce::uint8,4>{};
    int size = layered ? 27 : phone.vibratoEndMs ? 20 : ms ? 14 : phone.english ? 12 : 11;
    for (size_t i = 0; i < phone.windows.size(); ++i) {
        const auto& window = phone.windows[i];
        if (window.endMs <= window.startMs) continue;
        size = windowedPhoneBytes;
        if (window.reachesNoteEnd) data[27] |= juce::uint8(1u << i);
        writeSingerTime(data + 28 + 6*i, window.startMs);
        writeSingerTime(data + 31 + 6*i, window.endMs);
    }
    return juce::MidiMessage::createSysExMessage(data, size);
}
inline bool isPhoneData(const juce::uint8* p, int size) {
    if (size != 8 && size != 11 && size != 12 && size != 14 && size != 20 && size != 23 && size != 27 && size != windowedPhoneBytes) return false;
    return p[0] == 0x7d && p[1] == 'O' && p[2] == 'S' && p[3] == 'V' && p[4] < 16 && p[5] < 128 && p[6] < 5
        && (size < 12 || (size >= 14 && p[11] == 0) || ((p[11] & 63) >= 1 && (p[11] & 63) <= 39))
        && (size == 8 ? p[7] < 4 : p[7] < onsetCount && p[8] <= 2 && p[9] <= attackAccent && p[10] <= 127);
}

inline bool isPhone(const juce::MidiMessage& m) {
    return m.isSysEx() && isPhoneData(m.getSysExData(), m.getSysExDataSize());
}

// Older installed Singers receive the original articulation at the same sample.
inline void addSingerPhone(juce::MidiBuffer& midi, const juce::MidiMessage& message, int sample) {
    if (message.getSysExDataSize() >= 20)
        midi.addEvent(juce::MidiMessage::createSysExMessage(message.getSysExData(), 14), sample);
    midi.addEvent(message, sample);
}
struct Syllable {
    double start, end;
    int key, velocity;
    Phone phone;
    bool continuesNote = false;
    double noteStart = -1.; // Beats, for chasing the expression clock on transport jumps.
    LyricLabel label{};
};
struct BreathEvent {
    juce::int64 start, end; // absolute score ticks
    double intensity;
    bool inhale;
};

struct VoiceInterval {
    juce::int64 start, end;
    juce::String noteId; // Empty for breaths and other occupied intervals.
};

struct AuthoredOnset {
    juce::int64 ticks = 0; // Positive to the vowel inside the note, negative to a pre-beat consonant.
    int onset = -1, vowel = -1;
};
using AuthoredOnsets = std::map<juce::String, AuthoredOnset>;

// Read only a contiguous IPA consonant and nucleus covering one aligned note.
// Any more detailed transcription reserves that note from automatic anticipation.
inline AuthoredOnsets readAuthoredOnsets(const juce::var& score) {
    using Unit = std::pair<juce::String, juce::String>; // voice, unit
    std::map<Unit, juce::StringArray> aligned;
    for (const auto& track : items(score["tracks"])) for (const auto& clip : items(track["clips"])) {
        if (!bool(clip.getProperty("enabled", true))) continue;
        for (const auto& perf : items(clip["vocalPerformances"]))
            for (const auto& ph : items(perf["phonemeEvents"]))
                aligned.try_emplace({perf["voiceId"].toString(), ph["unitId"].toString()});
    }
    if (aligned.empty()) return {};
    for (const auto& a : items(score["lyrics"]["alignments"]))
        for (const auto& unit : items(a["unitIds"])) {
            const auto ref = aligned.find({a["voiceId"].toString(), unit.toString()});
            if (ref != aligned.end())
                for (const auto& id : items(a["noteIds"])) ref->second.addIfNotAlreadyThere(id.toString());
        }
    AuthoredOnsets result;
    for (const auto& track : items(score["tracks"])) for (const auto& clip : items(track["clips"])) {
        if (items(clip["vocalPerformances"]).isEmpty() || !bool(clip.getProperty("enabled", true))) continue;
        std::map<juce::String, juce::var> notes;
        for (const auto& n : items(clip["notes"])) notes.emplace(n["id"].toString(), n);
        for (const auto& perf : items(clip["vocalPerformances"])) {
            std::map<juce::String, std::vector<juce::var>> byNote;
            for (const auto& ph : items(perf["phonemeEvents"])) {
                const auto ref = aligned.find({perf["voiceId"].toString(), ph["unitId"].toString()});
                if (ref == aligned.end()) continue;
                const auto target = ph["noteId"].toString();
                for (const auto& id : ref->second)
                    if ((target.isEmpty() || id == target) && notes.count(id)
                        && (items(perf["noteIds"]).isEmpty() || items(perf["noteIds"]).contains(juce::var(id))))
                        byNote[id].push_back(ph);
            }
            for (auto& [id, events] : byNote) {
                auto [it, unique] = result.emplace(id, AuthoredOnset{});
                if (!unique) { it->second = {}; continue; }
                if (events.size() != 2) continue;
                if (juce::int64(events[1]["start"]) < juce::int64(events[0]["start"])) std::swap(events[0], events[1]);
                const auto& c = events.front();
                const auto& v = events.back();
                const auto& note = notes.at(id);
                const juce::int64 start = note["start"], duration = note["duration"];
                const juce::int64 vowelStart = v["start"], length = c["duration"];
                if (start < 0 || duration <= 0 || length <= 0 || c["unitId"] != v["unitId"]
                    || c["alphabet"] != "ipa" || v["alphabet"] != "ipa") continue;
                const juce::int64 attack = c["start"], sustain = v["duration"];
                const bool onBeat = attack == start && vowelStart > start && vowelStart - start == length
                    && duration > length && sustain == duration - length;
                const bool beforeBeat = attack == start - length && vowelStart == start && sustain == duration;
                if (!onBeat && !beforeBeat) continue;
                const auto cSymbol = c["symbol"].toString(), vSymbol = v["symbol"].toString();
                const int onset = cSymbol == "s" ? sibilant :
                    (cSymbol == juce::String::fromUTF8("\xc9\x95") || cSymbol == juce::String::fromUTF8("\xca\x83")) ? sh : -1;
                const int vowel = vSymbol == juce::String::fromUTF8("\xc9\xaf") ? 2 :
                    vSymbol.length() == 1 ? juce::String("aiueo").indexOf(vSymbol) : -1;
                if (onset >= 0 && vowel >= 0) it->second = {beforeBeat ? -length : length, onset, vowel};
            }
        }
    }
    return result;
}

// Give phrase-initial Japanese sibilants room in the rest. The vowel,
// dynamics and the written note end stay on the original musical grid.
inline std::map<juce::String, double> sibilantPickups(std::vector<VoiceInterval> intervals,
                                                      const Lyrics& lyrics, const TempoMap& clock,
                                                      const AuthoredOnsets& authored) {
    std::stable_sort(intervals.begin(), intervals.end(), [](const auto& a, const auto& b) { return a.start < b.start; });
    std::map<juce::String, double> starts;
    juce::int64 occupiedUntil = 0;
    for (size_t i = 0; i < intervals.size(); ++i) {
        const auto& span = intervals[i];
        const bool simultaneous = i + 1 < intervals.size() && intervals[i + 1].start == span.start;
        const double beat = clock.secondsAt(span.start);
        const double first = std::max(beat - .065, occupiedUntil ? clock.secondsAt(occupiedUntil) + .044 : 0.);
        const auto entry = lyrics.find(span.noteId);
        if (!simultaneous && entry != lyrics.end() && !entry->second.empty()) {
            const auto& phone = entry->second.front();
            if (!phone.english && !phone.glide && (phone.onset == sibilant || phone.onset == sh)) {
                const auto timing = authored.find(span.noteId);
                if (timing == authored.end()) {
                    if (beat - first >= .030) starts.emplace(span.noteId, first);
                } else if (entry->second.size() == 1 && timing->second.ticks < 0
                           && phone.onset == timing->second.onset && phone.vowel == timing->second.vowel
                           && span.start >= 0 && span.start + timing->second.ticks >= occupiedUntil) {
                    const double attack = clock.secondsAt(span.start + timing->second.ticks);
                    if (beat - attack >= .001) starts.emplace(span.noteId, attack);
                }
            }
        }
        occupiedUntil = std::max(occupiedUntil, span.end);
    }
    return starts;
}

inline Phone pickupConsonant(const Phone& syllable) {
    Phone prefix{syllable.vowel, syllable.onset};
    prefix.english = syllable.onset == sh ? 32 : 31; // Existing isolated S/SH articulation.
    return prefix;
}

struct NoteArticulation {
    std::vector<Phone> phones;
    std::vector<double> edges;
};

inline NoteArticulation noteArticulation(std::vector<Phone> phones, const juce::String& id,
                                         juce::int64 start, juce::int64 end, const TempoMap& clock,
                                         const AuthoredOnsets& authored, const GestureRanges& ranges) {
    const double first = clock.secondsAt(start), seconds = clock.secondsAt(end) - first;
    auto ms = [&](juce::int64 tick) {
        const double offset = clock.secondsAt(std::clamp(tick, start, end)) - first;
        return juce::roundToInt(std::clamp(offset * 1000., 0., 2097151.));
    };
    for (auto it = ranges.lower_bound({id,vibrato}); it != ranges.end() && it->first.first == id; ++it) {
        const auto kind = it->first.second;
        const auto [begin, finish, strength] = it->second;
        if (begin <= start && finish >= end) continue;
        const int from = ms(begin), to = ms(finish);
        for (auto& phone : phones) {
            if (to <= from) {
                if (phone.delivery == kind) phone.intensity = 0;
                phone.additionalStrength[kind-1] = 0;
            } else if (kind == vibrato) {
                phone.vibratoStartMs = from;
                phone.vibratoEndMs = to;
            } else {
                // A partial fall can precede the final mora in a multi-mora word.
                if (kind == fall && phone.strengthFor(kind) != strength) phone.setDelivery(kind,strength);
                phone.windows[kind-scoop] = {from, to, finish >= end};
            }
        }
    }
    const auto it = authored.find(id);
    if (phones.size() == 1 && it != authored.end() && it->second.ticks > 0
        && it->second.ticks < end - start && seconds > 0.) {
        auto vowel = phones.front();
        if (!vowel.english && !vowel.glide && vowel.onset == it->second.onset && vowel.vowel == it->second.vowel) {
            auto consonant = pickupConsonant(vowel);
            // An explicitly timed s/sh inside the note carries its amplitude accent.
            // Pre-beat pickups are outside the note and remain unaccented.
            if (const int accent = vowel.strengthFor(attackAccent)) {
                consonant.setDelivery(attackAccent, accent);
                consonant.windows[attackAccent-scoop] = vowel.windowFor(attackAccent);
            }
            vowel.onset = vowelOnly;
            const double split = (clock.secondsAt(start + it->second.ticks) - first) / seconds;
            return {{consonant, vowel}, {0., split, 1.}};
        }
    }
    auto edges = articulationPositions(phones, seconds);
    return {std::move(phones), std::move(edges)};
}

template <typename IncludePerformance>
inline std::vector<BreathEvent> readBreaths(const juce::var& track, IncludePerformance include) {
    std::vector<BreathEvent> result;
    for (const auto& clip : items(track["clips"])) {
        if (!bool(clip.getProperty("enabled", true))) continue;
        const auto base = juce::int64(clip["start"]);
        if (base < 0) continue;
        for (const auto& performance : items(clip["vocalPerformances"])) {
            const auto& markers = items(performance["breathEvents"]);
            if (markers.isEmpty() || !include(clip, performance)) continue;
            for (const auto& marker : markers) {
                const auto offset = juce::int64(marker["start"]), length = juce::int64(marker["duration"]);
                const auto kind = marker["kind"].toString();
                const double strength = double(marker.getProperty("intensity", .5));
                constexpr auto limit = std::numeric_limits<juce::int64>::max();
                if ((kind != "inhale" && kind != "exhale") || !(strength > 0) || length <= 0 || offset > limit-base) continue;
                const auto first = base+offset;
                if (first > limit-length || first+length <= 0) continue;
                result.push_back({std::max<juce::int64>(0,first),first+length,std::min(1.,strength),kind=="inhale"});
            }
        }
    }
    std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.start < b.start;});
    return result;
}

// Studio-private articulation, scheduled only for the Formant Singer instrument.
inline juce::MidiMessage breathMessage(int channel, const BreathEvent& event, double seconds) {
    const auto ms = static_cast<unsigned>(std::clamp(seconds * 1000. + .5, 1., 268435455.));
    const juce::uint8 data[]{0x7d,'O','S','B',juce::uint8(channel-1),juce::uint8(event.inhale),
        juce::uint8(juce::roundToInt(event.intensity*127)),juce::uint8(ms&127),juce::uint8((ms>>7)&127),
        juce::uint8((ms>>14)&127),juce::uint8((ms>>21)&127)};
    return juce::MidiMessage::createSysExMessage(data,11);
}
struct Part {
    juce::String name;
    std::vector<Syllable> syllables;
    juce::int64 ppq;
    std::vector<BreathEvent> breaths;
};
inline std::vector<Part> readParts(const juce::var& song, TempoMap* playbackClock = nullptr) {
    const auto ppq = juce::int64(song["ppq"]);
    std::vector<Part> parts;
    if (song["format"] != "OSTF" || !(ppq > 0))
        return parts;
    GestureRanges ranges;
    LyricLabels labels;
    const auto lyrics = lyricsFor(song, &ranges, &labels);
    const auto authored = readAuthoredOnsets(song);
    const auto& tempos = items(song["timeline"]["tempoChanges"]);
    TempoMap clock(ppq);
    for (const auto& tempo : tempos) {
        const auto tick = juce::int64(tempo["at"]);
        if (clock.empty() && tick > 0) clock.append(0,120.);
        clock.append(tick,double(tempo["bpm"]));
    }
    if (clock.empty()) clock.append(0,120.);
    for (const auto& track : items(song["tracks"])) {
        if (track["trackType"] == "drum")
            continue;
        Part part{track["name"].toString(), {}, ppq, readBreaths(track, [](const auto& clip,const auto& perf) {
            const auto& targets = items(perf["noteIds"]);
            if (targets.isEmpty()) return true;
            for (const auto& note : items(clip["notes"]))
                if (bool(note.getProperty("enabled",true)) && targets.contains(note["id"])) return true;
            return false;
        })};
        std::vector<VoiceInterval> occupied;
        std::vector<std::pair<size_t, juce::String>> firstSyllables;
        for (const auto& breath : part.breaths) occupied.push_back({breath.start, breath.end, {}});
        for (const auto& clip : items(track["clips"])) {
            if (!bool(clip.getProperty("enabled", true)))
                continue;
            for (const auto& n : items(clip["notes"])) {
                if (n["pitch"].isVoid() || !bool(n.getProperty("enabled", true)))
                    continue;
                const auto clipStart = juce::int64(clip["start"]), offset = juce::int64(n["start"]),
                           duration = juce::int64(n["duration"]);
                const auto key = int(n["pitch"]), vel = std::clamp(int(n.getProperty("velocity", 92)), 0, 127);
                if (clipStart < 0 || offset < 0 || duration <= 0 || key < 0 || key > 127
                    || clipStart > std::numeric_limits<juce::int64>::max() - offset
                    || clipStart + offset > std::numeric_limits<juce::int64>::max() - duration)
                    continue;
                const auto start = clipStart + offset, end = start + duration;
                const auto id = n["id"].toString();
                occupied.push_back({start, end, id});
                const auto first = double(start) / ppq, last = double(end) / ppq;
                const auto entry = lyrics.find(n["id"].toString());
                if (entry == lyrics.end()) {
                    part.syllables.push_back({first, last, key, vel, {}});
                    continue;
                }
                const auto [phones, edges] = noteArticulation(entry->second, id, start, end, clock, authored, ranges);
                if (!phones.empty()) firstSyllables.emplace_back(part.syllables.size(), id);
                const auto startSeconds = clock.secondsAt(start), seconds = clock.secondsAt(end) - startSeconds;
                const auto label = labels.find(id);
                const auto display = label == labels.end() ? LyricLabel{} : lyricLabel(label->second);
                double from = first;
                for (size_t i = 0; i < phones.size(); ++i) {
                    const double to = i + 1 == phones.size() ? last : clock.tickAt(startSeconds + seconds * edges[i + 1]) / ppq;
                    part.syllables.push_back({from, to, key, vel, phones[i], i > 0, first, display});
                    from = to;
                }
            }
        }
        const auto pickups = sibilantPickups(std::move(occupied), lyrics, clock, authored);
        for (const auto& [index, id] : firstSyllables) {
            const auto pickup = pickups.find(id);
            if (pickup == pickups.end()) continue;
            auto& vowel = part.syllables[index];
            Syllable prefix{clock.tickAt(pickup->second) / ppq, vowel.start, vowel.key,
                            vowel.velocity, pickupConsonant(vowel.phone), false, -1., vowel.label};
            vowel.phone.onset = vowelOnly;
            part.syllables.push_back(prefix);
        }
        std::stable_sort(part.syllables.begin(), part.syllables.end(),
                         [](auto& a, auto& b) { return a.start < b.start; });
        if (!part.syllables.empty() || !part.breaths.empty())
            parts.push_back(std::move(part));
    }
    // Preserve the part indices saved by versions which skipped breath-only tracks.
    std::stable_partition(parts.begin(), parts.end(), [](const Part& p) { return !p.syllables.empty(); });
    if (playbackClock) *playbackClock = std::move(clock);
    return parts;
}
} // namespace ostfstudio::singing
