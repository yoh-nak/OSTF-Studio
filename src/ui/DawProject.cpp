#include "ui/DawProject.h"
#include "ui/ScoreImportData.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "ui/AudioRegionPlayback.h"
#include "app/StudioVersion.h"
#include <locale>
#include <sstream>
#include <cmath>
#include <stdexcept>

namespace ostfstudio {
namespace {
using namespace scoreimport;
using Xml = juce::XmlElement;
using String = juce::String;
constexpr int xmlLimit = 4 * 1024 * 1024, wavLimit = 16 * 1024 * 1024;
constexpr int mediaBudget = 64 * 1024 * 1024;
constexpr Tick tickLimit = 0x0fffffff;
void require(bool ok, const String &message) {
    if (!ok)
        throw std::runtime_error(message.toStdString());
}
double number(const Xml &node, const char *attribute, double fallback = 0) {
    if (!node.hasAttribute(attribute))
        return fallback;
    const auto text = node.getStringAttribute(attribute).trim().toStdString();
    double value{};
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    input >> std::noskipws >> value;
    require(!input.fail() && input.eof() && std::isfinite(value),
            "Invalid DAWproject number: " + node.getTagName() + "/" + attribute);
    return value;
}
bool secondsUnit(const Xml &x, const char *attribute, bool inherited) {
    const auto s = x.getStringAttribute(attribute);
    require(s.isEmpty() || s == "seconds" || s == "beats", "Unknown DAWproject time unit: " + s);
    return s.isEmpty() ? inherited : s == "seconds";
}
Tick rounded(double n) {
    require(std::isfinite(n) && std::abs(n) <= tickLimit, "DAWproject exceeds the timeline limit.");
    return std::llround(n);
}
void warning(juce::StringArray &warnings, const char *message) {
    warnings.addIfNotAlreadyThere(juce::translate(message));
}
const List &items(const juce::var &x) {
    static const List empty;
    return x.isArray() ? *x.getArray() : empty;
}
struct Wave {
    RegionAudioBytes bytes;
    Tick frames;
    int rate, channels;
};
Wave wave(RegionAudioBytes bytes) {
    auto stream = std::make_unique<juce::MemoryInputStream>(bytes.read(), false);
    std::unique_ptr<juce::AudioFormatReader> r(juce::WavAudioFormat{}.createReaderFor(stream.release(), true));
    require(r && r->lengthInSamples > 0 && r->lengthInSamples <= 8 * 1024 * 1024 && r->numChannels >= 1 &&
                r->numChannels <= 2 && r->sampleRate >= 1 && r->sampleRate <= 768000,
            "Unsupported WAV audio in DAWproject.");
    return {std::move(bytes), r->lengthInSamples, int(r->sampleRate), int(r->numChannels)};
}
struct Reader {
    juce::ZipFile zip;
    juce::StringArray &warnings;
    std::map<String, int> members;
    std::map<String, size_t> tracks;
    std::map<String, const Xml *> ids;
    std::map<String, Wave> waves;
    std::vector<ProjectAudio> audio;
    std::vector<bool> audioTracks;
    std::vector<String> colours;
    std::map<String, size_t> panParameters;
    std::map<size_t, PanEnvelope> pans;
    SessionMix mix;
    ImportSong song;
    TempoMap clock{960};
    int bytesRead = 0, clips = 0, visits = 0;
    Reader(juce::InputStream &s, juce::StringArray &w) : zip(s), warnings(w) {
        require(zip.getNumEntries() > 0 && zip.getNumEntries() <= 8192, "Invalid DAWproject ZIP directory.");
        for (int i = 0; i < zip.getNumEntries(); ++i)
            require(members.emplace(zip.getEntry(i)->filename, i).second, "Duplicate DAWproject ZIP member.");
        song.ppq = 960;
        song.exactLength = true;
    }
    juce::MemoryBlock member(const String &path, int limit) {
        auto it = members.find(path);
        require(it != members.end(), "Missing DAWproject member: " + path);
        const auto size = zip.getEntry(it->second)->uncompressedSize;
        require(size > 0 && size <= limit, "DAWproject member exceeds Studio limits: " + path);
        std::unique_ptr<juce::InputStream> stream(zip.createStreamForEntry(it->second));
        juce::MemoryBlock data;
        require(stream && stream->readIntoMemoryBlock(data, size) == size && stream->isExhausted(),
                "Could not read DAWproject member: " + path);
        return data;
    }
    std::unique_ptr<Xml> xml(const String &path) {
        auto data = member(path, xmlLimit);
        const auto s = String::fromUTF8(static_cast<const char *>(data.getData()), int(data.getSize()));
        require(!s.containsIgnoreCase("<!DOCTYPE"), "Unsupported XML document type declaration.");
        auto x = juce::parseXML(s);
        require(x != nullptr, "Invalid DAWproject XML: " + path);
        return x;
    }
    Tick advance(Tick origin, double value, bool seconds) const {
        return rounded(seconds ? clock.tickAt(clock.secondsAt(origin) + value) : double(origin) + value * song.ppq);
    }
    void transport(const Xml &project, const Xml &arrangement) {
        if (auto *t = project.getChildByName("Transport")) {
            if (auto *v = t->getChildByName("Tempo"))
                song.tempos[0] = number(*v, "value", 120);
            if (auto *v = t->getChildByName("TimeSignature"))
                song.meters[0] = meter(*v);
        }
        if (auto *a = arrangement.getChildByName("TempoAutomation")) {
            const bool seconds = secondsUnit(*a, "timeUnit", false);
            double lastTime = 0, beat = 0, bpm = song.tempos[0];
            for (auto *p : a->getChildWithTagNameIterator("RealPoint")) {
                const double time = number(*p, "time");
                require(time >= lastTime, "Unordered DAWproject tempo points.");
                beat += seconds ? (time - lastTime) * bpm / 60.0 : time - lastTime;
                bpm = number(*p, "value");
                song.tempos[rounded(beat * song.ppq)] = bpm;
                lastTime = time;
                if (p->getStringAttribute("interpolation", "hold") != "hold")
                    warning(warnings, "Tempo ramps were converted to step changes.");
            }
        }
        for (const auto &[tick, bpm] : song.tempos) {
            require(clock.append(tick, bpm), "Invalid DAWproject tempo.");
            song.length = std::max(song.length, tick + 1);
        }
        if (auto *a = arrangement.getChildByName("TimeSignatureAutomation"))
            for (auto *p : a->getChildWithTagNameIterator("TimeSignaturePoint")) {
                const Tick at = advance(0, number(*p, "time"), secondsUnit(*a, "timeUnit", false));
                require(at >= 0, "Negative meter position.");
                song.meters[at] = meter(*p);
                song.length = std::max(song.length, at + 1);
            }
        std::tie(song.beats, song.beatType) = song.meters.at(0);
        if (auto *a = arrangement.getChildByName("Markers"))
            for (auto *p : a->getChildWithTagNameIterator("Marker")) {
                const Tick at = advance(0, number(*p, "time"), secondsUnit(*a, "timeUnit", false));
                if (at >= 0) {
                    song.markers[at] = p->getStringAttribute("name", "Marker");
                    song.length = std::max(song.length, at + 1);
                }
            }
    }
    static std::pair<int, int> meter(const Xml &n) {
        const int a = n.getIntAttribute("numerator", 4), b = n.getIntAttribute("denominator", 4);
        require(a >= 1 && a <= 128 && b >= 1 && b <= 128 && (b & (b - 1)) == 0, "Invalid DAWproject meter.");
        return {a, b};
    }
    void indexIds(const Xml &node, int depth) {
        require(depth < 64 && ++visits <= 240000, "DAWproject XML is too large or deeply nested.");
        if (node.hasAttribute("id"))
            require(ids.emplace(node.getStringAttribute("id"), &node).second, "Duplicate DAWproject ID.");
        for (auto *child : node.getChildIterator())
            indexIds(*child, depth + 1);
    }
    void structure(const Xml &parent) {
        for (auto *t : parent.getChildWithTagNameIterator("Track")) {
            const auto *c = t->getChildByName("Channel");
            const auto role = c ? c->getStringAttribute("role", "regular") : String("regular");
            const auto content = t->getStringAttribute("contentType");
            if (role == "regular" && !content.contains("tracks")) {
                const auto idx = song.parts.size();
                require(idx < OstfpPreview::maxTracks, "DAWproject exceeds the fifteen source-track limit.");
                const auto id = t->getStringAttribute("id");
                require(id.isNotEmpty() && tracks.emplace(id, idx).second, "Missing or duplicate track ID.");
                Part part;
                part.name = t->getStringAttribute("name", id);
                song.parts.push_back(std::move(part));
                audioTracks.push_back(content.trim() == "audio");
                colours.push_back(t->getStringAttribute("color"));
                auto &strip = mix.tracks.emplace_back();
                if (c) {
                    strip.soloed = c->getBoolAttribute("solo");
                    if (auto *v = c->getChildByName("Mute"))
                        strip.muted = v->getBoolAttribute("value");
                    if (auto *v = c->getChildByName("Pan")) {
                        strip.pan = float(std::clamp(2 * number(*v, "value", 0.5) - 1, -1., 1.));
                        if (v->hasAttribute("id"))
                            panParameters.emplace(v->getStringAttribute("id"), idx);
                    }
                    if (auto *v = c->getChildByName("Volume"))
                        strip.volumeDb = v->getStringAttribute("unit") == "decibel"
                                             ? number(*v, "value")
                                             : juce::Decibels::gainToDecibels(number(*v, "value", 1), -100.);
                }
            } else if (role == "master" && c) {
                if (auto *v = c->getChildByName("Mute"))
                    mix.routing.outputMuted[0] = v->getBoolAttribute("value");
                if (auto *v = c->getChildByName("Volume"))
                    mix.routing.masterDb = v->getStringAttribute("unit") == "decibel"
                                               ? number(*v, "value")
                                               : juce::Decibels::gainToDecibels(number(*v, "value", 1), -100.);
            } else
                warning(warnings, "Groups, buses and sends are not transferred.");
            if (c && ((c->getChildByName("Devices") && c->getChildByName("Devices")->getNumChildElements()) ||
                      c->getChildByName("Sends")))
                warning(warnings, "Device chains and sends are not transferred.");
            structure(*t);
        }
    }
    const Wave &readWave(const Xml &n, String &path) {
        auto *f = n.getChildByName("File");
        require(f && !f->getBoolAttribute("external"), "Embed audio in the source DAW before importing.");
        path = f->getStringAttribute("path");
        if (auto it = waves.find(path); it != waves.end())
            return it->second;
        auto bytes = member(path, std::min(wavLimit, mediaBudget - bytesRead));
        if (!path.endsWithIgnoreCase(".wav") && !path.endsWithIgnoreCase(".wave")) {
            require(path.endsWithIgnoreCase(".flac") || path.endsWithIgnoreCase(".aif") ||
                        path.endsWithIgnoreCase(".aiff"),
                    "Unsupported embedded audio format: " + path);
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            auto input = std::make_unique<juce::MemoryInputStream>(bytes, false);
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::move(input)));
            require(reader && reader->numChannels >= 1 && reader->numChannels <= 2 && reader->sampleRate >= 1 &&
                        reader->sampleRate <= 768000 && reader->lengthInSamples > 0,
                    "Unsupported audio format in DAWproject: " + path);
            const int bits = reader->bitsPerSample <= 16 ? 16 : reader->bitsPerSample <= 24 ? 24 : 32;
            const auto budget = std::min(wavLimit, mediaBudget - bytesRead);
            require(reader->lengthInSamples <= (budget - 4096) / (int(reader->numChannels) * bits / 8),
                    "Decoded audio exceeds Studio's WAV size limit: " + path);
            juce::MemoryBlock decoded;
            std::unique_ptr<juce::OutputStream> output = std::make_unique<juce::MemoryOutputStream>(decoded, false);
            auto writer = juce::WavAudioFormat{}.createWriterFor(output, juce::AudioFormatWriterOptions{}
                                                                             .withSampleRate(reader->sampleRate)
                                                                             .withNumChannels(reader->numChannels)
                                                                             .withBitsPerSample(bits));
            require(writer && writer->writeFromAudioReader(*reader, 0, reader->lengthInSamples),
                    "Could not convert embedded audio to WAV: " + path);
            writer.reset();
            bytes = std::move(decoded);
        }
        require(bytes.getSize() <= size_t(mediaBudget - bytesRead), "Embedded audio exceeds Studio's package limit.");
        bytesRead += int(bytes.getSize());
        return waves.emplace(path, wave(std::move(bytes))).first->second;
    }
    struct Window {
        Tick origin = 0, start = 0, end = tickLimit;
        bool seconds = false, enabled = true;
        String name;
        double audioOriginSeconds = 0;
    };
    void notes(const Xml &n, size_t track, const Window &w) {
        List out;
        for (auto *e : n.getChildWithTagNameIterator("Note")) {
            require(++visits <= 240000, "DAWproject note expansion exceeds the import limit.");
            const auto at = number(*e, "time"), length = number(*e, "duration");
            require(length > 0, "Invalid DAWproject note length.");
            const auto start = std::max(w.start, advance(w.origin, at, w.seconds));
            const auto end = std::min(w.end, advance(w.origin, at + length, w.seconds));
            if (end <= start)
                continue;
            const int key = e->getIntAttribute("key", -1), ch = e->getIntAttribute("channel", -1);
            require(key >= 0 && key <= 127 && ch >= 0 && ch < 16 && ++song.count <= 60000,
                    "Invalid DAWproject note or too many notes.");
            auto note = obj(
                {{"id", "n-" + String(song.count)},
                 {"start", start - w.start},
                 {"duration", end - start},
                 {"pitch", key},
                 {"channel", ch + 1},
                 {"velocity", std::clamp(juce::roundToInt(127 * std::clamp(number(*e, "vel", 1), 0., 1.)), 1, 127)}});
            if (e->hasAttribute("rel"))
                note.getDynamicObject()->setProperty("releaseVelocity",
                                                     juce::roundToInt(127 * std::clamp(number(*e, "rel"), 0., 1.)));
            if (e->getNumChildElements())
                warning(warnings, "Some automation or note expressions could not be transferred.");
            out.add(note);
        }
        auto clip = obj({{"id", "clip-" + String(++clips)},
                         {"start", w.start},
                         {"duration", w.end - w.start},
                         {"notes", out},
                         {"enabled", w.enabled}});
        if (w.name.isNotEmpty())
            clip.getDynamicObject()->setProperty("name", w.name);
        song.parts.at(track).clips.add(clip);
    }
    void media(const Xml &n, size_t track, const Window &w, const Xml *warps) {
        String path;
        const auto &src = readWave(n, path);
        ProjectAudio a{track, {}, {}, src.bytes, w.start, w.end - w.start};
        // Use a stable asset name even when the same file is played by several clips.
        a.path = "dawproject-" + String::toHexString(path.hashCode64()) + "-" +
                 path.fromLastOccurrenceOf("/", false, false)
                     .upToLastOccurrenceOf(".", false, false)
                     .retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")
                     .substring(0, 64) +
                 ".wav";
        a.sampleRate = src.rate;
        a.channels = src.channels;
        a.assetFrames = src.frames;
        a.muted = !w.enabled;
        auto sourceSeconds = [&](Tick at) { return clock.secondsAt(at) - w.audioOriginSeconds; };
        double from = sourceSeconds(w.start), to = sourceSeconds(w.end);
        if (warps) {
            require(secondsUnit(*warps, "contentTimeUnit", true), "Warp source must use seconds.");
            std::vector<std::pair<Tick, double>> points;
            for (auto *p : warps->getChildWithTagNameIterator("Warp")) {
                auto at = advance(w.origin, number(*p, "time"), w.seconds);
                auto source = number(*p, "contentTime");
                require(points.empty() || (points.back().first < at && points.back().second < source),
                        "Invalid warp order.");
                points.emplace_back(at, source);
            }
            require(points.size() >= 2 && points.front().first <= w.start && points.back().first >= w.end - 1,
                    "Warp points must span the audio clip.");
            auto interpolate = [&](Tick at) {
                auto it = std::upper_bound(points.begin(), points.end(), std::pair<Tick, double>{at, 1e100});
                if (it == points.begin())
                    return it->second;
                if (it == points.end())
                    return points.back().second;
                auto [t, s] = *std::prev(it);
                return s + (it->second - s) * double(at - t) / double(it->first - t);
            };
            from = interpolate(w.start);
            to = interpolate(w.end);
            require(to > from, "Empty audio warp.");
            a.timing.cycleTicks = a.durationTicks;
            a.timing.preservePitch = n.getStringAttribute("algorithm") == "stretch";
            for (auto [at, s] : points)
                if (at > w.start && at < w.end)
                    a.timing.markers.push_back({double(at - w.start) / a.durationTicks, (s - from) / (to - from)});
        }
        a.startFrame = std::clamp<Tick>(std::llround(std::clamp(from, 0., double(src.frames) / src.rate) * src.rate), 0,
                                        src.frames);
        const Tick endFrame = std::llround(std::clamp(to, 0., double(src.frames) / src.rate) * src.rate);
        a.frameCount = endFrame - a.startFrame;
        if (!warps && from < 0)
            a.timing.leadingTicks =
                std::clamp<Tick>(rounded(clock.tickAt(w.audioOriginSeconds)) - w.start, 0, a.durationTicks);
        require(a.frameCount > 0 && a.timing.valid(), "Invalid audio source range in DAWproject.");
        require(audio.size() < OstfpPreview::maxAudioRegions, "Too many audio regions.");
        audio.push_back(std::move(a));
        audioTracks[track] = true;
    }
    void readPoints(const Xml &n, const Window &w) {
        const auto *target = n.getChildByName("Target");
        auto it = panParameters.find(target ? target->getStringAttribute("parameter") : String{});
        if (it == panParameters.end() || w.end != tickLimit || pans.contains(it->second)) {
            warning(warnings, "Some automation or note expressions could not be transferred.");
            return;
        }
        PanEnvelope env;
        env.id = "pan-" + String(int(it->second) + 1);
        for (auto *p : n.getChildWithTagNameIterator("RealPoint")) {
            const auto tick = advance(w.origin, number(*p, "time"), w.seconds);
            const auto value = number(*p, "value");
            require(value >= 0 && value <= 1 && tick >= 0 && (env.points.empty() || tick > env.points.back().tick),
                    "Invalid pan automation.");
            const bool linear = p->getStringAttribute("interpolation", "linear") != "hold";
            if (!env.points.empty() && env.linear != linear) {
                warning(warnings, "Mixed pan interpolation was converted to linear.");
                env.linear = true;
            } else if (env.points.empty())
                env.linear = linear;
            env.points.push_back({tick, 2 * value - 1});
            song.length = std::max(song.length, tick + 1);
        }
        if (!env.points.empty())
            pans.emplace(it->second, std::move(env));
    }
    void timeline(const Xml &n, int track, Window w, int depth) {
        require(depth < 48 && ++visits <= 240000, "DAWproject arrangement exceeds the import limit.");
        w.seconds = secondsUnit(n, "timeUnit", w.seconds);
        if (n.hasAttribute("track")) {
            auto it = tracks.find(n.getStringAttribute("track"));
            if (it == tracks.end() && !n.hasTagName("Lanes"))
                return;
            track = it == tracks.end() ? -1 : int(it->second);
        }
        if (n.hasTagName("Lanes") || n.hasTagName("Clips")) {
            for (auto *c : n.getChildIterator())
                timeline(*c, track, w, depth + 1);
        } else if (n.hasTagName("Clip")) {
            Tick start = advance(w.origin, number(n, "time"), w.seconds);
            const double play = number(n, "playStart");
            const bool seconds = secondsUnit(n, "contentTimeUnit", w.seconds);
            Tick end;
            if (n.hasAttribute("duration"))
                end = advance(w.origin, number(n, "time") + number(n, "duration"), w.seconds);
            else if (n.hasAttribute("playStop"))
                end = advance(start, number(n, "playStop") - play, seconds);
            else
                throw std::runtime_error("A DAWproject clip requires duration or playStop.");
            const Tick limit = std::min(w.end, end);
            if (limit <= std::max(start, w.start))
                return;
            song.length = std::max(song.length, limit);
            const Xml *content = n.getFirstChildElement();
            if (n.hasAttribute("reference")) {
                const auto target = ids.find(n.getStringAttribute("reference"));
                require(!content && target != ids.end(), "Invalid DAWproject clip reference.");
                content = target->second;
                require(content->hasTagName("Notes") || content->hasTagName("Clips") || content->hasTagName("Lanes") ||
                            content->hasTagName("Audio") || content->hasTagName("Warps"),
                        "Unsupported DAWproject clip reference.");
            }
            if (!content)
                return;
            const double loopEnd = number(n, "loopEnd"), loopStart = number(n, "loopStart");
            const Tick clipStart = start;
            double offset = play;
            const bool loop = n.hasAttribute("loopEnd") && loopEnd > loopStart;
            Tick contentEnd = limit;
            if (!loop && n.hasAttribute("playStop"))
                contentEnd = std::min(limit, advance(start, number(n, "playStop") - play, seconds));
            if (contentEnd <= std::max(start, w.start))
                return;
            do {
                if (loop && offset >= loopEnd)
                    offset = loopStart + std::fmod(offset - loopStart, loopEnd - loopStart);
                const Tick stop = loop ? std::min(contentEnd, advance(start, loopEnd - offset, seconds)) : contentEnd;
                require(stop > start && ++visits <= 240000, "DAWproject loop is too short or too large.");
                if (stop > w.start) {
                    Window part{advance(start, -offset, seconds),
                                std::max(start, w.start),
                                stop,
                                seconds,
                                w.enabled && n.getBoolAttribute("enable", true),
                                n.getStringAttribute("name", w.name)};
                    part.audioOriginSeconds = seconds ? clock.secondsAt(start) - offset : clock.secondsAt(part.origin);
                    const auto firstAudio = audio.size();
                    timeline(*content, track, part, depth + 1);
                    const bool fadeSeconds = secondsUnit(n, "fadeTimeUnit", w.seconds);
                    for (size_t i = firstAudio; i < audio.size(); ++i) {
                        if (audio[i].startTick == clipStart)
                            audio[i].fadeInTicks =
                                std::max(audio[i].fadeInTicks,
                                         std::clamp<Tick>(advance(start, number(n, "fadeInTime"), fadeSeconds) - start,
                                                          0, audio[i].durationTicks));
                        if (audio[i].startTick + audio[i].durationTicks == end)
                            audio[i].fadeOutTicks =
                                std::max(audio[i].fadeOutTicks,
                                         std::clamp<Tick>(end - advance(end, -number(n, "fadeOutTime"), fadeSeconds), 0,
                                                          audio[i].durationTicks));
                    }
                }
                start = stop;
                offset = loopStart;
            } while (start < contentEnd);
        } else if (n.hasTagName("Points")) {
            readPoints(n, w);
        } else if (track >= 0 && n.hasTagName("Notes")) {
            if (w.end == tickLimit) {
                w.end = w.start + 1;
                for (auto *e : n.getChildWithTagNameIterator("Note"))
                    w.end = std::max(w.end, advance(w.origin, number(*e, "time") + number(*e, "duration"), w.seconds));
                song.length = std::max(song.length, w.end);
            }
            notes(n, size_t(track), w);
        } else if (track >= 0 && (n.hasTagName("Audio") || n.hasTagName("Warps"))) {
            auto *sound = n.hasTagName("Audio") ? &n : n.getChildByName("Audio");
            require(sound && w.end != tickLimit, "Audio requires a bounded clip and embedded media.");
            media(*sound, size_t(track), w, n.hasTagName("Warps") ? &n : nullptr);
        } else
            warning(warnings, "Some automation or note expressions could not be transferred.");
    }
    void read(const String &name, std::unique_ptr<OstfpPreview> &result) {
        auto project = xml("project.xml");
        require(project->hasTagName("Project") && project->getStringAttribute("version") == "1.0",
                "Expected DAWproject version 1.0.");
        auto *arrangement = project->getChildByName("Arrangement");
        auto *layout = project->getChildByName("Structure");
        require(arrangement && layout, "DAWproject has no track arrangement.");
        if (members.count("metadata.xml")) {
            auto meta = xml("metadata.xml");
            if (auto *t = meta->getChildByName("Title"))
                song.title = t->getAllSubText().trim();
        }
        auto file = juce::File::getCurrentWorkingDirectory().getChildFile(juce::File::createLegalFileName(name));
        indexIds(*project, 0);
        transport(*project, *arrangement);
        structure(*layout);
        require(!tracks.empty(), "No source tracks in DAWproject.");
        if (auto *lanes = arrangement->getChildByName("Lanes"))
            timeline(*lanes, -1, {}, 0);
        if (auto *scenes = project->getChildByName("Scenes"); scenes && scenes->getNumChildElements())
            warning(warnings, "Launcher scenes are not transferred.");
        for (size_t i = 0; i < audioTracks.size(); ++i) {
            require(!audioTracks[i] || song.parts[i].clips.isEmpty(),
                    "Split hybrid audio/note tracks before importing.");
            auto &part = song.parts[i];
            int channel = 0;
            bool drums = true;
            for (const auto &clip : part.clips)
                for (const auto &note : items(clip["notes"])) {
                    if (!channel)
                        channel = int(note["channel"]);
                    else if (channel != int(note["channel"]))
                        part.multichannel = true;
                    drums &= int(note["channel"]) == 10;
                }
            part.channel = channel && (drums || channel != 10) ? channel : 1;
            if (part.channel == 10)
                for (auto &clip : part.clips)
                    for (auto &n : *clip.getProperty("notes", {}).getArray()) {
                        int pitch = int(n["pitch"]);
                        song.drums.insert(pitch);
                        n.getDynamicObject()->removeProperty("pitch");
                        n.getDynamicObject()->setProperty("soundSlotId", "gm-" + String(pitch));
                    }
        }
        std::unique_ptr<OstfpPreview> draft;
        auto r = buildImportScore(file, song, {}, draft);
        require(r.wasOk(), r.getErrorMessage());
        for (size_t i = 0; i < audioTracks.size(); ++i) {
            if (audioTracks[i])
                draft->trackKinds[i] = TrackKind::audio;
            if (colours[i].length() == 7 && colours[i].startsWithChar('#') &&
                colours[i].substring(1).containsOnly("0123456789abcdefABCDEF")) {
                juce::MemoryBlock previous;
                auto result = draft->setTrackColour(i, juce::uint32(colours[i].substring(1).getHexValue32()), previous);
                require(result.wasOk(), result.getErrorMessage());
            }
        }
        for (auto &[i, env] : pans)
            draft->panAutomation[draft->trackIds[int(i)]] = std::move(env);
        mix.audioTracks = audioTracks;
        for (const auto &p : song.parts)
            mix.midiRoutes.push_back({p.channel, {}});
        draft->savedMix = std::move(mix);
        draft->audio = std::move(audio);
        result = std::move(draft);
    }
};

struct Writer {
    const OstfpPreview &project;
    const SessionMix &mix;
    juce::StringArray &warnings;
    juce::ZipFile::Builder zip;
    Xml root{"Project"}, metadata{"MetaData"};
    std::map<String, String> mediaPaths;
    int totalBytes = 0;
    Tick lastClipEnd = 0;
    double beat(Tick tick) const {
        return double(tick) / double(project.ppq);
    }
    static void addXml(juce::ZipFile::Builder &zip, const Xml &x, const char *path) {
        auto text = x.toString();
        zip.addEntry(std::make_unique<juce::MemoryInputStream>(text.toRawUTF8(), text.getNumBytesAsUTF8(), true), 6,
                     path, juce::Time::getCurrentTime());
    }
    Xml *clip(Xml &list, Tick at, Tick length, const String &name) {
        require(at >= 0 && length > 0, "Invalid clip position for DAWproject.");
        lastClipEnd = std::max(lastClipEnd, at + length);
        auto *c = list.createNewChildElement("Clip");
        c->setAttribute("time", beat(at));
        c->setAttribute("duration", beat(length));
        if (name.isNotEmpty())
            c->setAttribute("name", name);
        return c;
    }
    static void parameter(Xml &channel, const char *tag, const char *unit, double value) {
        auto *p = channel.createNewChildElement(tag);
        p->setAttribute("unit", unit);
        p->setAttribute("value", value);
    }
    void waveClip(Xml &list, const ProjectAudio &region) {
        RegionAudioBytes bytes = region.embedded;
        if (bytes.isEmpty()) {
            require(region.localFile.existsAsFile() && region.localFile.getSize() <= wavLimit &&
                        region.localFile.loadFileAsData(bytes.writable()),
                    "Cannot embed WAV: " + region.path);
        }
        require(bytes.getSize() <= wavLimit, "WAV exceeds Studio's per-file limit.");
        if (region.sha256.isNotEmpty())
            require(juce::SHA256(bytes.read()).toHexString() == region.sha256,
                    "WAV differs from the saved project: " + region.path);
        auto src = wave(bytes);
        const auto duration = region.durationTicks > 0
                                  ? region.durationTicks
                                  : rounded(project.clock.tickAt(project.clock.secondsAt(region.startTick) +
                                                                 double(src.frames - region.startFrame) / src.rate)) -
                                        region.startTick;
        auto *c = clip(list, region.startTick, duration, region.path.fromLastOccurrenceOf("/", false, false));
        auto startFrame = region.startFrame;
        const auto frames = region.frameCount > 0 ? region.frameCount : src.frames - startFrame;
        require(startFrame >= 0 && frames > 0 && frames <= src.frames - startFrame, "Invalid WAV source trim.");
        const auto &t = region.timing;
        // Bake edits which depend on Studio's sample mapping. Native clips retain their original WAV bytes.
        const auto start = std::llround(project.clock.secondsAt(region.startTick) * src.rate);
        const auto end = std::llround(project.clock.secondsAt(region.startTick + duration) * src.rate);
        const bool bake = t.loop || t.cycleTicks || t.leadingTicks || t.phaseOffset || t.sourceLimitTicks ||
                          !t.pitches.empty() || region.gainDb != 0 ||
                          (frames < end - start && startFrame + frames < src.frames);
        if (bake) {
            require(end <= INT_MAX && end > start && end - start <= (wavLimit - 4096) / (src.channels * 3),
                    "Edited WAV exceeds Studio's render limit.");
            AudioRegionPlayback player;
            auto res = player.load(region, project.clock, src.rate, int(end));
            require(res.wasOk(), res.getErrorMessage());
            juce::MemoryBlock data;
            std::unique_ptr<juce::OutputStream> output = std::make_unique<juce::MemoryOutputStream>(data, false);
            auto writer = juce::WavAudioFormat{}.createWriterFor(output, juce::AudioFormatWriterOptions{}
                                                                             .withSampleRate(src.rate)
                                                                             .withNumChannels(src.channels)
                                                                             .withBitsPerSample(24));
            require(writer != nullptr, "Could not create rendered WAV.");
            // mixInto applies the region fades and gain together with the pitch/warp mapping.
            juce::AudioBuffer<float> block(2, 2048);
            for (auto at = start; at < end; at += block.getNumSamples()) {
                const int count = int(std::min<long long>(block.getNumSamples(), end - at));
                block.clear();
                player.mixInto(block, count, double(at), 1., src.rate, project.clock);
                require(writer->writeFromAudioSampleBuffer(block, 0, count), "Could not render edited WAV.");
            }
            writer.reset();
            src = wave(std::move(data));
            startFrame = 0;
            warning(warnings, "Edited audio was rendered into embedded WAV clips.");
        } else {
            c->setAttribute("fadeTimeUnit", "beats");
            c->setAttribute("fadeInTime", beat(region.fadeInTicks));
            c->setAttribute("fadeOutTime", beat(region.fadeOutTicks));
        }
        const auto digest = juce::SHA256(src.bytes.read()).toHexString();
        auto [it, fresh] = mediaPaths.emplace(digest, "audio/" + digest + ".wav");
        if (fresh) {
            require(src.bytes.getSize() <= size_t(mediaBudget - totalBytes),
                    "Embedded audio exceeds Studio's package limit.");
            totalBytes += int(src.bytes.getSize());
            zip.addEntry(std::make_unique<juce::MemoryInputStream>(src.bytes.read(), true), 0, it->second,
                         juce::Time::getCurrentTime());
        }
        c->setAttribute("contentTimeUnit", "seconds");
        c->setAttribute("playStart", double(startFrame) / src.rate);
        c->setAttribute("enable", region.muted ? "false" : "true");
        auto *a = c->createNewChildElement("Audio");
        a->setAttribute("channels", src.channels);
        a->setAttribute("sampleRate", src.rate);
        a->setAttribute("duration", double(src.frames) / src.rate);
        a->createNewChildElement("File")->setAttribute("path", it->second);
    }
    void run(juce::OutputStream &output) {
        juce::MemoryOutputStream snapshot;
        auto r = writeOstfPreview(project, snapshot);
        require(r.wasOk(), r.getErrorMessage());
        const auto score = juce::JSON::parse(snapshot.toUTF8());
        const auto count = project.sourceTrackCount();
        require(count > 0 && count <= OstfpPreview::maxTracks, "DAWproject export requires at least one source track.");
        metadata.createNewChildElement("Title")->addTextElement(project.title);
        root.setAttribute("version", "1.0");
        auto *app = root.createNewChildElement("Application");
        app->setAttribute("name", "OSTF Studio");
        app->setAttribute("version", displayVersion());
        auto *transport = root.createNewChildElement("Transport");
        parameter(*transport, "Tempo", "bpm", project.clock.bpmAt(0));
        transport->getChildByName("Tempo")->setAttribute("id", "tempo");
        auto *meter = transport->createNewChildElement("TimeSignature");
        meter->setAttribute("id", "meter");
        meter->setAttribute("numerator", project.meterBeats);
        meter->setAttribute("denominator", project.beatUnit);
        auto *layout = root.createNewChildElement("Structure");
        auto *arrangement = root.createNewChildElement("Arrangement");
        auto *lanes = arrangement->createNewChildElement("Lanes");
        lanes->setAttribute("timeUnit", "beats");
        std::map<String, int> pitches;
        for (auto &slot : items(score["soundSlots"]))
            if (slot["midiMapping"].hasProperty("note"))
                pitches[slot["id"].toString()] = int(slot["midiMapping"]["note"]);
        Xml *firstList = nullptr;
        for (size_t i = 0; i < count; ++i) {
            auto *tr = layout->createNewChildElement("Track");
            const String id = "track" + String(int(i) + 1);
            tr->setAttribute("id", id);
            tr->setAttribute("name", project.trackLanes[i].label);
            tr->setAttribute("color",
                             "#" + String::toHexString(int(project.trackColour(i) & 0xffffff)).paddedLeft('0', 6));
            tr->setAttribute("contentType", project.trackKinds[i] == TrackKind::audio ? "audio" : "notes");
            auto *channel = tr->createNewChildElement("Channel");
            const auto strip = i < mix.tracks.size() ? mix.tracks[i] : ChannelMix{};
            channel->setAttribute("role", "regular");
            channel->setAttribute("destination", "master");
            channel->setAttribute("audioChannels", 2);
            channel->setAttribute("solo", strip.soloed ? "true" : "false");
            channel->createNewChildElement("Mute")->setAttribute("value", strip.muted ? "true" : "false");
            parameter(*channel, "Pan", "normalized", (1. + strip.pan) / 2);
            parameter(*channel, "Volume", "linear", juce::Decibels::decibelsToGain(strip.volumeDb, -100.));
            auto *lane = lanes->createNewChildElement("Lanes");
            lane->setAttribute("track", id);
            auto *list = lane->createNewChildElement("Clips");
            if (!firstList)
                firstList = list;
            const auto panId = "pan" + String(int(i) + 1);
            channel->getChildByName("Pan")->setAttribute("id", panId);
            if (auto env = project.panAutomation.find(project.trackIds[int(i)]);
                env != project.panAutomation.end() && !env->second.points.empty()) {
                auto *a = lane->createNewChildElement("Points");
                a->setAttribute("unit", "normalized");
                a->setAttribute("timeUnit", "beats");
                a->createNewChildElement("Target")->setAttribute("parameter", panId);
                for (const auto &point : env->second.points) {
                    auto *p = a->createNewChildElement("RealPoint");
                    p->setAttribute("time", beat(point.tick));
                    p->setAttribute("value", (point.value + 1) / 2);
                    p->setAttribute("interpolation", env->second.linear ? "linear" : "hold");
                }
            }
            const auto track = int(i) < score["tracks"].size() ? score["tracks"][int(i)] : juce::var{};
            for (auto &source : items(track["clips"])) {
                const Tick at = source["start"], length = source["duration"];
                const auto cid = source["id"].toString();
                auto *c = clip(*list, at, length, source["name"].toString());
                c->setAttribute("enable", bool(source.getProperty("enabled", true)) ? "true" : "false");
                const Tick loop = score["extensions"]["org.ostf.studio.midi-loops"]["data"].getProperty(cid, 0);
                if (loop > 0) {
                    c->setAttribute("loopStart", 0);
                    c->setAttribute("loopEnd", beat(loop));
                }
                auto *notes = c->createNewChildElement("Notes");
                int ch = i < mix.midiRoutes.size() ? mix.midiRoutes[i].channel : project.sourceMidiChannels[i];
                for (auto &n : items(source["notes"])) {
                    if (!bool(n.getProperty("enabled", true)))
                        continue;
                    int key = int(n["pitch"]);
                    if (!n.hasProperty("pitch")) {
                        auto it = pitches.find(n["soundSlotId"].toString());
                        if (it == pitches.end()) {
                            warning(warnings, "Unmapped drum hits were omitted.");
                            continue;
                        }
                        key = it->second;
                    }
                    auto *note = notes->createNewChildElement("Note");
                    note->setAttribute("time", beat(n["start"]));
                    note->setAttribute("duration", beat(n["duration"]));
                    note->setAttribute("key", key);
                    note->setAttribute("channel", std::clamp(int(n.getProperty("channel", ch)), 1, 16) - 1);
                    note->setAttribute("vel", double(n.getProperty("velocity", 92)) / 127.);
                    if (n.hasProperty("releaseVelocity"))
                        note->setAttribute("rel", double(n["releaseVelocity"]) / 127.);
                }
                if (!items(source["midiEvents"]).isEmpty() || !items(source["vocalPerformances"]).isEmpty())
                    warning(warnings, "Some automation or note expressions could not be transferred.");
            }
            for (const auto &region : project.audio)
                if (region.track == i)
                    waveClip(*list, region);
        }
        // A content-free interval retains an intentionally silent tail on the arrangement.
        if (lastClipEnd < project.durationTicks)
            clip(*firstList, lastClipEnd, project.durationTicks - lastClipEnd, {});
        auto *master = layout->createNewChildElement("Track");
        master->setAttribute("name", "Master");
        auto *bus = master->createNewChildElement("Channel");
        bus->setAttribute("role", "master");
        bus->setAttribute("id", "master");
        bus->createNewChildElement("Mute")->setAttribute("value", mix.routing.outputMuted[0] ? "true" : "false");
        parameter(*bus, "Volume", "linear", juce::Decibels::decibelsToGain(mix.routing.masterDb, -100.));
        auto *markers = arrangement->createNewChildElement("Markers");
        markers->setAttribute("timeUnit", "beats");
        for (const auto &s : items(score["timeline"]["sections"])) {
            auto *m = markers->createNewChildElement("Marker");
            m->setAttribute("time", beat(s["start"]));
            m->setAttribute("name", s["name"].toString());
        }
        auto automation = [&](const char *tag, const char *target) {
            auto *a = arrangement->createNewChildElement(tag);
            a->setAttribute("timeUnit", "beats");
            a->createNewChildElement("Target")->setAttribute("parameter", target);
            return a;
        };
        if (project.clock.nextChangeAfter(0)) {
            auto *a = automation("TempoAutomation", "tempo");
            a->setAttribute("unit", "bpm");
            for (std::optional<std::int64_t> at = 0; at; at = project.clock.nextChangeAfter(*at)) {
                auto *p = a->createNewChildElement("RealPoint");
                p->setAttribute("time", beat(*at));
                p->setAttribute("value", project.clock.bpmAt(*at));
                p->setAttribute("interpolation", "hold");
            }
        }
        if (project.meters.size() > 1) {
            auto *a = automation("TimeSignatureAutomation", "meter");
            for (auto &m : project.meters) {
                auto *p = a->createNewChildElement("TimeSignaturePoint");
                p->setAttribute("time", beat(m.tick));
                p->setAttribute("numerator", m.numerator);
                p->setAttribute("denominator", m.denominator);
            }
        }
        warning(warnings, "Keep the OSTFP for instruments, effects, takes, lyrics and harmony editing.");
        require(root.toString().getNumBytesAsUTF8() <= xmlLimit,
                "DAWproject arrangement exceeds the XML exchange limit.");
        addXml(zip, root, "project.xml");
        addXml(zip, metadata, "metadata.xml");
        require(zip.writeToStream(output, nullptr), "Could not write DAWproject archive.");
    }
};
} // namespace

juce::Result readDawProject(juce::InputStream &input, const juce::String &filename,
                            std::unique_ptr<OstfpPreview> &result, juce::StringArray &warnings) {
    try {
        Reader reader(input, warnings);
        reader.read(filename, result);
        return juce::Result::ok();
    } catch (const std::exception &e) {
        return juce::Result::fail(juce::String::fromUTF8(e.what()));
    }
}
juce::Result writeDawProject(const OstfpPreview &source, const SessionMix &mix, juce::OutputStream &output,
                             juce::StringArray &warnings) {
    try {
        Writer writer{source, mix, warnings};
        writer.run(output);
        return juce::Result::ok();
    } catch (const std::exception &e) {
        return juce::Result::fail(juce::String::fromUTF8(e.what()));
    }
}
} // namespace ostfstudio
