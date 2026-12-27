#include "ui/AudioModelPitches.h"
#include "ui/AudioPitchAnalysis.h"
#include "ui/GlobalTimelineEdit.h"
#include "ui/OstfpPreview.h"
#include "ui/SdkScoreOverview.h"
#include "ui/SdkPerformanceTools.h"
#include "ui/SdkLite.h"
#include "ui/SdkExchange.h"
#include "ui/SdkProjectHistory.h"
#include "ui/SdkEntryMidi.h"
#include "ostf/ostfp_stored_zip.hpp"
#include "ostf/ostfp_manifest_json.hpp"
#include "ui/AudioRegionEdits.h"
#include "StockEffects.h"
#include "ui/SongMidi.h"
#include "ui/StudioLanguage.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include <algorithm>
#include <iostream>
#include <map>
#include <string_view>

static int checkGallery(const juce::File& directory) {
    for (bool packed : {false, true}) {
        juce::FileInputStream input(directory.getChildFile(packed ? "blue-hour-waltz-shared-gm.ostfp" : "blue-hour-waltz-shared-gm.ostf"));
        std::unique_ptr<ostfstudio::OstfpPreview> shared;
        auto opened = packed ? ostfstudio::readOstfpPreview(input, shared) : ostfstudio::readOstfPreview(input, shared);
        if (opened.failed() || !shared->savedMix || shared->sourceTrackCount() != 7) return 94;
        const auto& mix = *shared->savedMix;
        const int owner = shared->trackIds.indexOf("keys");
        if (owner < 0) return 95;
        juce::MemoryBlock beforeColour;
        if(shared->setTrackColour(size_t(owner),0xff7351a0,beforeColour).failed() || beforeColour.isEmpty())return 151;
        juce::MemoryOutputStream written;
        auto saved = packed ? ostfstudio::writeOstfpPreview(*shared, mix, written) : ostfstudio::writeOstfPreview(*shared, mix, written);
        if (saved.failed()) return 96;
        juce::MemoryInputStream bytes(written.getData(), written.getDataSize(), false);
        std::unique_ptr<ostfstudio::OstfpPreview> reopened;
        auto again = packed ? ostfstudio::readOstfpPreview(bytes, reopened) : ostfstudio::readOstfPreview(bytes, reopened);
        if (again.failed() || !reopened->savedMix) return 97;
        if(reopened->trackColour(size_t(owner))!=0xff7351a0) return 152;
        for (const auto* song : {shared.get(), reopened.get()}) {
            const auto& session = *song->savedMix;
            for (size_t i = 0; i < song->sourceTrackCount(); ++i) {
                const auto& route = session.midiRoutes[i];
                if (route.channel != song->sourceMidiChannels[i]) return 98;
                if (i == size_t(owner)) {
                    if (route.destination || session.instruments[i]["name"].toString() != "OSTF GM Sound Module") return 98;
                } else if (route.destination != size_t(owner) || session.instruments[i].isObject()) return 98;
            }
        }
        // Two instances of the very same VST3 retain independent destinations.
        auto twoGroups = mix;
        const size_t second = owner == 0 ? 1 : 0;
        const size_t member = 6;
        twoGroups.instruments[second] = mix.instruments[size_t(owner)];
        twoGroups.midiRoutes[second].destination.reset();
        twoGroups.midiRoutes[member].destination = second;
        juce::MemoryOutputStream two;
        if ((packed ? ostfstudio::writeOstfpPreview(*shared, twoGroups, two) : ostfstudio::writeOstfPreview(*shared, twoGroups, two)).failed()) return 130;
        juce::MemoryInputStream inputTwo(two.getData(), two.getDataSize(), false);
        std::unique_ptr<ostfstudio::OstfpPreview> restored;
        if ((packed ? ostfstudio::readOstfpPreview(inputTwo, restored) : ostfstudio::readOstfPreview(inputTwo, restored)).failed()
            || !restored->savedMix || restored->savedMix->midiRoutes[member].destination != second
            || restored->savedMix->midiRoutes[second].destination || restored->savedMix->midiRoutes[size_t(owner)].destination
            || restored->savedMix->instruments[second]["name"] != mix.instruments[size_t(owner)]["name"]) return 131;
        const auto bass = shared->trackIds.indexOf("bass");
        juce::MemoryBlock before;
        if (bass < 0 || shared->setPatchAt(bass, 0, 15, {-1,-1,35}, before, true).failed()
            || shared->programChanges[bass].size() != 1 || shared->programChanges[bass].front().program != 35) return 99;
    }
    const auto templateFile = directory.getParentDirectory().getParentDirectory().getChildFile("assets/NewProject.ostf");
    juce::FileInputStream templateStream(templateFile);
    std::unique_ptr<ostfstudio::OstfpPreview> fresh;
    const auto opened = ostfstudio::readOstfPreview(templateStream, fresh);
    if (opened.failed() || !fresh->trackLanes.empty() || fresh->previewBpm != 120 || fresh->bars.endBar != 33) {
        std::cerr << "Unexpected blank template: " << templateFile.getFullPathName() << " " << opened.getErrorMessage() << '\n';
        return 2;
    }
    for (bool package : {false, true}) {
        juce::MemoryOutputStream written;
        const ostfstudio::SessionMix defaultMix;
        const auto save = package ? ostfstudio::writeOstfpPreview(*fresh, defaultMix, written)
                                  : ostfstudio::writeOstfPreview(*fresh, defaultMix, written);
        juce::MemoryInputStream input(written.getData(), written.getDataSize(), false);
        std::unique_ptr<ostfstudio::OstfpPreview> reopened;
        const auto read = package ? ostfstudio::readOstfpPreview(input, reopened)
                                  : ostfstudio::readOstfPreview(input, reopened);
        if (save.failed() || read.failed() || !reopened->trackLanes.empty() || reopened->title != fresh->title) {
            std::cerr << (package ? "OSTFP" : "OSTF") << " blank round trip: "
                      << save.getErrorMessage() << " / " << read.getErrorMessage() << '\n';
            return 2;
        }
    }
    {
        using Project = ostfstudio::OstfpPreview;
        std::unique_ptr<Project> midi;
        if (fresh->editTracks(ostfstudio::TrackKind::pitched, {}, midi).failed()
            || !midi->addSessionClip(0, "Loop test", {{60, 180, 62, 81}})) return 80;
        const juce::String id(midi->trackLanes[0].regions.back().clipId);
        juce::MemoryBlock before;
        auto edit = [&](const juce::String& clip, Project::MidiClipEdit action, juce::int64 tick) {
            const auto result = midi->editMidiClip(0, clip, action, tick, before);
            if (result.failed()) std::cerr << result.getErrorMessage() << '\n';
            return result.wasOk();
        };
        if (!edit(id, Project::MidiClipEdit::split, 120) || midi->pitchedNotes[0].size() != 2) return 81;
        const auto& halves = midi->pitchedNotes[0];
        if (halves[0].endTick != 120 || halves[1].startTick != 120 || halves[1].endTick != 180) return 82;
        if (!edit(id, Project::MidiClipEdit::toggleLoop, 0) || !edit(id, Project::MidiClipEdit::resizeLoop, 210)
            || !edit(id, Project::MidiClipEdit::resizeLoop, 240)) return 83;
        auto match = std::find_if(midi->pitchedNotes[0].begin(), midi->pitchedNotes[0].end(),
            [](const auto& n) { return n.startTick == 180 && n.endTick == 240 && n.pitch == 62; });
        if (match == midi->pitchedNotes[0].end()) return 84;
        if (midi->restoreNoteScore(before).failed() || midi->trackLanes[0].regions[0].loopTicks != 120) return 85;
        const auto vocalId = midi->pitchedNotes[0].front().id;
        ostfstudio::VocalNote lyric{juce::String::fromUTF8("空"), juce::String::fromUTF8("そら"), "scoop", .4};
        for (auto kind : {"fall","accent"}) {
            lyric.technique=kind;
            if (midi->editVocalNote(0,vocalId,lyric,before).failed()) return 93;
            const auto& projected=midi->vocalNotes.at(vocalId);
            if (projected.technique!=kind || projected.intensity!=lyric.intensity
                || projected.text!=lyric.text || projected.pronunciation!=lyric.pronunciation) return 93;
        }
        lyric.technique="scoop";
        const auto result = midi->editVocalNote(0, vocalId, lyric, before);
        if (result.failed() || !midi->lyricTrackIds.contains(midi->trackIds[0])
            || midi->vocalNotes.at(vocalId).pronunciation != lyric.pronunciation) {
            std::cerr << "First sung note: " << result.getErrorMessage() << '\n';
            return 92;
        }
    }
    struct Expectation { const char* file; int bars; int tracks; double bpm; };
    constexpr Expectation cases[] {
        {"neon-platforms.ostfp", 76, 8, 106.0},
        {"blue-hour-waltz.ostfp", 128, 7, 132.0},
        {"relay-circuit.ostfp", 96, 12, 128.0},
        {"paper-lantern-replies.ostfp", 56, 9, 78.0},
        {"offset-bridges.ostfp", 80, 8, 0.0},
        {"copper-mile.ostfp", 64, 7, 0.0},
        {"first-light-vector.ostfp", 96, 11, 138.0},
    };
    for (const auto& expected : cases) {
        juce::FileInputStream input(directory.getChildFile(expected.file));
        std::unique_ptr<ostfstudio::OstfpPreview> project;
        const auto result = ostfstudio::readOstfpPreview(input, project);
        const bool matches = result.wasOk() && project->bars.endBar == expected.bars + 1
              && project->sourceTrackCount() == static_cast<std::size_t>(expected.tracks)
              && project->chordVoicingTrack == static_cast<std::size_t>(expected.tracks)
              && project->previewBpm == expected.bpm && !project->pitchedNotes.front().empty()
              && project->chordVoicings > 0
              && std::count_if(project->trackLanes.begin(), project->trackLanes.end(),
                               [](const auto& lane) { return lane.regions.size() < 2; }) == static_cast<int>(project->audio.size());
        if (!matches) {
            std::cerr << expected.file << ": unexpected preview result: " << result.getErrorMessage() << '\n';
            return 1;
        }
        if (juce::String(expected.file) == "blue-hour-waltz.ostfp") {
            using ostfstudio::TimelineLane;
            const auto scaleLane = [&] {
                return std::find_if(project->globalLanes.begin(), project->globalLanes.end(),
                                    [](const auto& lane){return lane.kind==TimelineLane::scale;});
            };
            const auto lane = scaleLane();
            if (lane==project->globalLanes.end() || lane==project->globalLanes.begin()
                || std::next(lane)==project->globalLanes.end() || std::prev(lane)->kind!=TimelineLane::key
                || std::next(lane)->kind!=TimelineLane::meter || !lane->regions.empty()) return 131;
            const auto bar=project->ticksPerBar;
            {
                const auto originalBytes=project->sourceScore;
                const auto duration=project->durationTicks;
                auto old=juce::JSON::parse(originalBytes.toString());
                const auto at=juce::int64(old["timeline"]["sections"][1]["start"]);
                juce::MemoryBlock undo;
                const auto inserted=project->insertBars(at,2,undo);
                if(inserted.failed()){std::cerr<<"Insert bars: "<<inserted.getErrorMessage()<<'\n';return 183;}
                auto moved=juce::JSON::parse(project->sourceScore.toString());
                if(project->durationTicks!=duration+2*bar || juce::int64(moved["timeline"]["sections"][1]["start"])!=at+2*bar
                    || juce::int64(moved["timeline"]["sections"][0]["duration"])!=at+2*bar
                    || undo!=originalBytes || project->restoreNoteScore(undo).failed())return 184;
            }
            {
                const auto initial = project->sourceScore;
                const auto tracks = juce::JSON::parse(initial.toString())["tracks"];
                std::set<std::pair<size_t, juce::String>> group;
                juce::int64 last = 0;
                for (int i = 0; i < tracks.size(); ++i) if (const auto* clips = tracks[i]["clips"].getArray()) {
                    for (const auto& clip : *clips) {
                        group.emplace(size_t(i), clip["id"].toString());
                        last = std::max(last, juce::int64(clip["start"]) + juce::int64(clip["duration"]));
                    }
                }
                juce::MemoryBlock undo;
                const auto shifted = project->moveArrangementClips(group, bar, last + bar, undo);
                if (group.size() < 2 || shifted.failed()) {
                    std::cerr << "Group move (" << group.size() << " clips): " << shifted.getErrorMessage() << '\n';
                    return 188;
                }
                const auto updated = juce::JSON::parse(project->sourceScore.toString())["tracks"];
                for (int i = 0; i < tracks.size(); ++i) for (int j = 0; j < tracks[i]["clips"].size(); ++j) {
                    const auto old = tracks[i]["clips"][j], now = updated[i]["clips"][j];
                    if (old["id"] != now["id"] || juce::int64(now["start"]) != juce::int64(old["start"]) + bar) return 189;
                }
                const auto beforeGroup = juce::JSON::parse(initial.toString())["takeGroups"][0];
                const auto newGroup = juce::JSON::parse(project->sourceScore.toString())["takeGroups"][0];
                if (newGroup["activeCompId"] != beforeGroup["activeCompId"]
                    || juce::int64(newGroup["startTick"]) != juce::int64(beforeGroup["startTick"]) + bar) return 191;
                const auto after = project->sourceScore;
                group.emplace(0, "missing-clip");
                juce::MemoryBlock unused;
                if (project->moveArrangementClips(group, bar, last + 2 * bar, unused).wasOk()
                    || project->sourceScore != after || project->restoreNoteScore(undo).failed() || undo != initial) return 190;
            }
            auto source=juce::JSON::parse(project->sourceScore.toString());
            auto range=ostfstudio::emptyScaleRange(source,bar+1,bar,project->durationTicks);
            if (range!=juce::Range<juce::int64>(bar,2*bar)) return 132;
            auto scale=juce::JSON::parse(R"({"id":"dorian-test","tonic":{"step":"D","alter":0},"intervals":[0,2,3,5,7,9,10]})");
            scale.getDynamicObject()->setProperty("start",bar+120);
            scale.getDynamicObject()->setProperty("duration",bar-240);
            juce::MemoryBlock before;
            if (project->changeGlobalEvents(TimelineLane::scale,{}, {scale},before).failed()
                || project->contextAt(TimelineLane::scale,bar+120)!="dorian-test") return 133;
            source=juce::JSON::parse(project->sourceScore.toString());
            {
                auto linked=source.clone();
                auto track=linked["tracks"][0];
                auto direction=juce::JSON::parse(R"({"id":"reference-split","type":"improvisation","parameters":{"pitchSource":{"type":"harmonyScales","scaleIds":["dorian-test"]},"adherence":"preferred"}})");
                direction.getDynamicObject()->setProperty("start",scale["start"]);
                direction.getDynamicObject()->setProperty("duration",scale["duration"]);
                auto dirs=track.getProperty("directions",juce::Array<juce::var>{}).clone();
                dirs.getArray()->add(direction);
                track.getDynamicObject()->setProperty("directions",dirs);
                const auto text=juce::JSON::toString(linked);
                juce::MemoryInputStream stream(text.toRawUTF8(),text.getNumBytesAsUTF8(),false);
                std::unique_ptr<ostfstudio::OstfpPreview> edited;
                if(ostfstudio::readOstfPreview(stream,edited).failed())return 175;
                juce::Array<juce::var> removed,pieces;
                juce::MemoryBlock snapshot;
                if(ostfstudio::globalBoundaryEdit(linked,TimelineLane::scale,bar+240,edited->durationTicks,true,false,removed,pieces).failed()
                    || edited->changeGlobalEvents(TimelineLane::scale,removed,pieces,snapshot).failed())return 176;
                auto result=juce::JSON::parse(edited->sourceScore.toString());
                auto saved=result["tracks"][0]["directions"];
                auto ids=saved[saved.size()-1]["parameters"]["pitchSource"]["scaleIds"];
                if(ids.size()!=2 || ids[0]!=scale["id"] || ids[1]!=pieces[1]["id"])return 177;
                removed.clear(); pieces.clear();
                if (ostfstudio::snapGlobalTick(TimelineLane::meter,1640,0,480,3,4)!=1440 ||
                    ostfstudio::snapGlobalTick(TimelineLane::chord,1640,0,480,3,4)!=1680 ||
                    ostfstudio::moveGlobalBoundary(result,TimelineLane::scale,bar+240,bar+480,edited->durationTicks,removed,pieces).failed()
                    || pieces.size()!=2 || pieces[0]["id"]!=ids[0] || pieces[1]["id"]!=ids[1]
                    || juce::int64(pieces[0]["start"])+juce::int64(pieces[0]["duration"])!=juce::int64(pieces[1]["start"])
                    || edited->changeGlobalEvents(TimelineLane::scale,removed,pieces,snapshot).failed())return 182;
            }
            auto songScale=scale.clone();
            songScale.getDynamicObject()->removeProperty("start");
            songScale.getDynamicObject()->removeProperty("duration");
            songScale.getDynamicObject()->setProperty("id","reference-scale");
            source["song"].getDynamicObject()->setProperty("scale",songScale);
            const auto withDefault=juce::JSON::toString(source);
            juce::MemoryInputStream input(withDefault.toRawUTF8(),withDefault.getNumBytesAsUTF8(),false);
            std::unique_ptr<ostfstudio::OstfpPreview> inherited;
            if (ostfstudio::readOstfPreview(input,inherited).failed()) return 135;
            const auto row=std::find_if(inherited->globalLanes.begin(),inherited->globalLanes.end(),
                [](const auto& item){return item.kind==TimelineLane::scale;});
            if (row==inherited->globalLanes.end() || row->regions.size()!=3
                || juce::String(row->regions.front().label)!="reference-scale" || juce::String(row->regions.back().label)!="reference-scale"
                || inherited->contextAt(TimelineLane::scale,bar+120)!="dorian-test") return 136;
            const auto verifyBoundary = [&](bool split, bool keepRight) {
                juce::Array<juce::var> removed,added;
                juce::MemoryBlock undo;
                if (ostfstudio::globalBoundaryEdit(source,TimelineLane::scale,bar,inherited->durationTicks,
                        split,keepRight,removed,added).failed()
                    || inherited->changeGlobalEvents(TimelineLane::scale,removed,added,undo).failed()) return false;
                const auto beforeOverride=inherited->contextAt(TimelineLane::scale,bar);
                const auto duringOverride=inherited->contextAt(TimelineLane::scale,bar+120);
                return beforeOverride==(keepRight?"dorian-test":"reference-scale")
                    && duringOverride==((split||keepRight)?"dorian-test":"reference-scale")
                    && inherited->restoreNoteScore(undo).wasOk();
            };
            if (!verifyBoundary(true,false) || !verifyBoundary(false,false) || !verifyBoundary(false,true)) return 137;
            if (ostfstudio::emptyScaleRange(source,bar+119,bar,project->durationTicks)!=juce::Range<juce::int64>(bar,bar+120)
                || !ostfstudio::emptyScaleRange(source,bar+120,bar,project->durationTicks).isEmpty()
                || ostfstudio::emptyScaleRange(source,2*bar-120,bar,project->durationTicks)!=juce::Range<juce::int64>(2*bar-120,2*bar)
                || project->restoreNoteScore(before).failed() || scaleLane()==project->globalLanes.end()
                || !scaleLane()->regions.empty()) return 134;
        }
        if (std::string_view(expected.file) == "paper-lantern-replies.ostfp") {
            if (project->lyricTrackIds.size()!=2 || project->vocalNotes.size()!=204 || project->primaryMelodyTrack!=0) return 86;
            const auto harmony = std::find_if(project->globalLanes.begin(), project->globalLanes.end(),
                [](const auto& lane) { return lane.kind == ostfstudio::TimelineLane::chord; });
            if (harmony == project->globalLanes.end()) return 91;
            const auto matchesChords = [&](const auto& lane) {
                if (lane.regions.size() != harmony->regions.size()) return false;
                for (size_t i = 0; i < lane.regions.size(); ++i) {
                    const auto a = lane.regions[i].exactBars, b = harmony->regions[i].exactBars;
                    if (!a || !b || a->start != b->start || a->end != b->end) return false;
                }
                return true;
            };
            const auto& leadLanes = project->partLyricLanes.at(0);
            for (auto kind : {ostfstudio::TimelineLane::displayLyrics, ostfstudio::TimelineLane::pronunciation}) {
                const auto lane = std::find_if(leadLanes.begin(), leadLanes.end(),
                    [kind](const auto& entry) { return entry.kind == kind; });
                const bool sheet = kind == ostfstudio::TimelineLane::displayLyrics;
                if (lane == leadLanes.end() || (sheet ? !matchesChords(*lane) : lane->regions.size() != 194)) return 91;
                const auto first = std::find_if(lane->regions.begin(), lane->regions.end(), [](const auto& cell) { return cell.label[0] != 0; });
                if (first == lane->regions.end() || first->exactBars->start != (sheet ? 5.0 : 5.125)
                    || juce::String::fromUTF8(first->label) != juce::String::fromUTF8(sheet ? "雨の音が" : "あ")) return 91;
            }
            const bool printedLine=std::any_of(leadLanes.front().regions.begin(),leadLanes.front().regions.end(),[](const auto& cell) {
                return juce::String::fromUTF8(cell.label)==juce::String::fromUTF8("If the street lights all go out");
            });
            if (!printedLine) return 91;
            const auto& backingLanes = project->partLyricLanes.at(project->trackIds.indexOf("backing"));
            if (backingLanes.size() != 2 || backingLanes[0].kind != ostfstudio::TimelineLane::displayLyrics
                || backingLanes[1].kind != ostfstudio::TimelineLane::pronunciation
                || !matchesChords(backingLanes[0]) || backingLanes[1].regions.size() != 10) return 92;
            for (const auto& reading : backingLanes[1].regions) {
                const auto at = reading.exactBars->start;
                const auto cells = backingLanes[0].regions;
                const auto display = std::find_if(cells.begin(), cells.end(), [at](const auto& cell) {
                    return cell.exactBars->start <= at && at < cell.exactBars->end;
                });
                if (display == cells.end() || juce::String::fromUTF8(display->label) != "Ah"
                    || juce::String::fromUTF8(reading.label) != juce::String::fromUTF8("アー")
                    || display->exactBars->start >= at) return 92;
            }
            const auto id = project->pitchedNotes[0].front().id;
            const auto original = project->vocalNotes.at(id);
            auto changed = original;
            changed.text = juce::String::fromUTF8("灯");
            changed.pronunciation = juce::String::fromUTF8("ひ");
            changed.technique = "vibrato"; changed.intensity = .75;
            juce::MemoryBlock before;
            if (project->editVocalNote(0,id,changed,before).failed()) return 87;
            const auto& current = project->vocalNotes.at(id);
            if (project->displayPhrases.front().text != juce::String::fromUTF8("雨の音が")
                || current.text != changed.text || current.pronunciation != changed.pronunciation
                || current.technique != changed.technique || current.intensity != .75) return 88;
            juce::MemoryOutputStream out;
            if (writeOstfpPreview(*project,*project->savedMix,out).failed()) return 89;
            juce::MemoryInputStream saved(out.getData(),out.getDataSize(),false);
            std::unique_ptr<ostfstudio::OstfpPreview> reloaded;
            if (readOstfpPreview(saved,reloaded).failed() || reloaded->vocalNotes.at(id).pronunciation != changed.pronunciation
                || project->restoreNoteScore(before).failed() || project->vocalNotes.at(id).text != original.text) return 90;
        }
        if (std::string_view(expected.file) == "copper-mile.ostfp") {
            const auto guitar = size_t(project->trackIds.indexOf("lead"));
            const auto noteCount = project->pitchedNotes[guitar].size();
            const auto originalChoices = project->compChoices.size();
            juce::MemoryBlock beforePass;
            juce::Array<juce::var> expression;
            expression.add(juce::JSON::parse(R"({"start":8,"type":"controlChange","controller":11,"value":88})"));
            const auto overdub = project->addRecordedClip(guitar,{0,96},{},beforePass,"Controller pass",expression);
            if (overdub.failed() || originalChoices < 2 || project->compChoices.size()!=originalChoices
                || !project->compChoices.front().active || project->pitchedNotes[guitar].size()!=noteCount) {
                std::cerr << "Guitar expression overdub: " << overdub.getErrorMessage() << ", choices "
                          << originalChoices << " -> " << project->compChoices.size() << ", notes "
                          << noteCount << " -> " << project->pitchedNotes[guitar].size() << '\n';
                return 104;
            }
            const auto score = juce::JSON::parse(project->sourceScore.toString());
            const auto clips = score["tracks"][int(guitar)]["clips"];
            std::set<juce::String> recordedIds;
            for (const auto& clip : *clips.getArray()) {
                if (const auto* events = clip["midiEvents"].getArray()) for (const auto& event : *events)
                    if (event["type"] == "controlChange" && int(event["controller"]) == 11 && int(event["start"]) == 8)
                        recordedIds.insert(event["id"].toString());
            }
            if (recordedIds.size() != 2) return 106;
            auto hasPass = [](const auto& curves) {
                for (const auto& curve:curves) if (curve.control.type=="controlChange" && curve.control.number==11)
                    for (const auto& p:curve.points) if (p.tick==8 && juce::roundToInt(p.value*127)==88) return true;
                return false;
            };
            for (const auto& choice:project->compChoices) {
                if (!choice.ticks.contains(8)) continue;
                bool hasExpression=false;
                for (const auto& id:choice.outputClipIds) {
                    auto found=project->compOutputCurves.find(id);
                    hasExpression |= found!=project->compOutputCurves.end() && hasPass(found->second);
                }
                if (hasExpression!=choice.active) return 107;
                if (!choice.active) {
                    const auto saved=project->sourceScore;
                    std::unique_ptr<ostfstudio::OstfpPreview> audition;
                    if (project->compPlayback({choice},audition).failed() || saved!=project->sourceScore
                        || hasPass(audition->performanceCurves[guitar])) return 108;
                }
            }
            const auto& curves=project->performanceCurves[guitar];
            if (std::none_of(curves.begin(),curves.end(),[](const auto& curve){return curve.control.number==11
                    && !curve.points.empty() && curve.points.front().tick==8;}) || project->restoreNoteScore(beforePass).failed()) return 105;
            const auto& env = project->panAutomation.at("lead");
            if (project->contextAt(ostfstudio::TimelineLane::meter,153600) != "2/2"
                || project->clock.bpmAt(153600) != 104 || project->clock.bpmAt(168960) != 116
                || env.points.size() != 5 || env.valueAt(138240,0) < .6) return 1;
        }
        if (expected.bars != 0) {
            const auto index = *project->chordVoicingTrack;
            if (std::count(project->mixerGroups.begin(), project->mixerGroups.end(),
                           ostfstudio::MixerTrackGroup::voicing) != 1) return 1;
            for (std::size_t i = 0; i < project->sourceTrackCount(); ++i) {
                if (juce::String(project->trackLanes[i].label).containsIgnoreCase("voicing")) return 1;
            }
            if (std::string_view(expected.file) == "neon-platforms.ostfp") {
                auto legacy = juce::JSON::parse(project->sourceScore.toString());
                auto tracks = legacy["tracks"];
                auto* piano = (*tracks.getArray())[1].getDynamicObject();
                piano->setProperty("name", "Keys Voicing");
                piano->setProperty("role", "voicing");
                const auto json = juce::JSON::toString(legacy);
                juce::MemoryInputStream source(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
                std::unique_ptr<ostfstudio::OstfpPreview> old;
                if (ostfstudio::readOstfPreview(source, old).failed() || old->isGlobalNoteTrack(1)
                    || old->pitchedNotes[1].empty() || !old->isGlobalNoteTrack(*old->chordVoicingTrack)) return 1;
            }
            const auto& voicing = project->pitchedNotes[index];
            const bool copper = std::string_view(expected.file) == "copper-mile.ostfp";
            const int melody = copper ? project->trackIds.indexOf("voice-track") : 0;
            if (melody < 0 || !project->isGlobalNoteTrack(size_t(melody)) || (copper && project->isGlobalNoteTrack(0))
                || !project->isGlobalNoteTrack(index)
                || voicing.empty() || voicing.front().startTick != 0 || !voicing.front().velocity
                || !juce::String(project->trackLanes[index].regions.front().label).containsAnyOf("ABCDEFG")
                || project->addSessionClip(index, "Should not become a Core track", {{0, 120, 60, 80}})) return 1;
            if (!project->savedMix || project->savedMix->instruments.size() != project->sourceTrackCount()) return 1;
            const auto& authored = *project->savedMix;
            juce::FileInputStream standalone(directory.getChildFile(expected.file).withFileExtension("ostf"));
            std::unique_ptr<ostfstudio::OstfpPreview> fromScore;
            if (ostfstudio::readOstfPreview(standalone, fromScore).failed() || !fromScore->savedMix
                || fromScore->savedMix->trackEffects != authored.trackEffects
                || fromScore->savedMix->outputEffects != authored.outputEffects) return 1;
            if (authored.outputEffects[0] != juce::StringArray{ostfstudio::stockEffects[4].chainId()}
                || authored.outputEffects[1] != juce::StringArray{ostfstudio::stockEffects[14].chainId()}
                || authored.outputEffects[3] != juce::StringArray{ostfstudio::stockEffects[0].chainId()}) return 1;
            std::array<int, 2> members{};
            int roomSends = 0;
            for (const auto& strip : authored.tracks) {
                if (strip.outputBus >= 0) ++members.at(static_cast<std::size_t>(strip.outputBus));
                if (strip.returnSends[0] > 0 && strip.returnSends[0] < 1) ++roomSends;
            }
            const bool twoGmDemo = std::string_view(expected.file) == "neon-platforms.ostfp";
            if (members[0] < 2 || members[1] < 2 || roomSends < 2
                || std::none_of(authored.trackEffects.begin(), authored.trackEffects.end(),
                                [](const auto& chain) { return chain.size() >= 2; })) return 1;
            for (std::size_t track = 0; track < project->sourceTrackCount(); ++track) {
                const auto& plugin = project->savedMix->instruments[track];
                if (project->trackKinds[track] == ostfstudio::TrackKind::audio) {
                    const auto onTrack = [track](const auto& r) { return r.track == track; };
                    const auto wav = std::find_if(project->audio.begin(), project->audio.end(), onTrack);
                    const auto plain = std::find_if(fromScore->audio.begin(), fromScore->audio.end(), onTrack);
                    if (plugin.isObject() || wav == project->audio.end() || plain == fromScore->audio.end()
                        || authored.trackEffects[track].size() != 2 || authored.tracks[track].outputBus < 0
                        || authored.tracks[track].returnSends[0] <= 0 || fromScore->trackKinds[track] != ostfstudio::TrackKind::audio)
                        return 1;
                    juce::MemoryBlock external;
                    if (wav->startTick != plain->startTick || wav->durationTicks <= 0 || wav->durationTicks != plain->durationTicks
                        || wav->frameCount != plain->frameCount || wav->frameCount <= 0 || wav->embedded.isEmpty()
                        || !directory.getChildFile(plain->path).loadFileAsData(external) || external != wav->embedded) return 1;
                    continue;
                }
                const auto& events = project->programChanges[track];
                juce::String expectedInstrument = "OSTF GM Sound Module";
                if (std::string_view(expected.file) == "first-light-vector.ostfp") {
                    const auto id = project->trackIds[int(track)];
                    if (id == "arp") expectedInstrument = "OSTF FM Synth";
                    if (id == "sub") expectedInstrument = "OSTF Analog Synth";
                    if (id == "drums") expectedInstrument = "OSTF Drum Machine";
                    if (id == "pad") expectedInstrument = "OSTF Wavetable Synth";
                    if (expectedInstrument != "OSTF GM Sound Module" && (events.size() != 2 || events.back().program != 2)) return 1;
                }
                const auto& part = project->trackIds[int(track)];
                const std::string_view file(expected.file);
                if ((twoGmDemo && part == "keys") || (file == "blue-hour-waltz.ostfp" && part == "vibes")
                    || (file == "paper-lantern-replies.ostfp" && (part == "keys" || part == "answer"))
                    || (file == "copper-mile.ostfp" && part == "organ") || (file == "offset-bridges.ostfp" && part == "pulse")
                    || (file == "relay-circuit.ostfp" && part == "arp")) expectedInstrument = "OSTF FM Synth";
                if ((twoGmDemo && part == "pad") || (file == "relay-circuit.ostfp" && (part == "atmos" || part == "chord"))
                    || ((file == "paper-lantern-replies.ostfp" || file == "offset-bridges.ostfp") && part == "strings")) expectedInstrument = "OSTF Wavetable Synth";
                if (file == "relay-circuit.ostfp" && part == "sub") expectedInstrument = "OSTF Analog Synth";
                if ((twoGmDemo || file == "relay-circuit.ostfp") && part == "drums") expectedInstrument = "OSTF Drum Machine";
                if (twoGmDemo) {
                    const auto owner = part == "comp" ? size_t(project->trackIds.indexOf("bass"))
                        : (part == "brass" || part == "strings") ? size_t(project->trackIds.indexOf("hook")) : track;
                    const auto& route = authored.midiRoutes[track];
                    const auto& plain = fromScore->savedMix->midiRoutes[track];
                    if (route.destination.value_or(track) != owner || route.channel != project->sourceMidiChannels[track]
                        || plain.destination != route.destination || plain.channel != route.channel || events.empty()
                        || plugin.isObject() != (track == owner) || fromScore->savedMix->instruments[track].isObject() != (track == owner)) return 1;
                    if (track != owner) continue;
                }
                if ((file == "paper-lantern-replies.ostfp" || file == "copper-mile.ostfp") &&
                    (project->trackIds[int(track)] == "voice-track" || project->trackIds[int(track)] == "backing"))
                    expectedInstrument = "OSTF Formant Singer";
                if (plugin["format"] != "vst3" || plugin["name"].toString() != expectedInstrument || events.empty()
                    || events.front().channel != project->sourceMidiChannels[track]
                    || project->savedMix->midiRoutes[track].channel != project->sourceMidiChannels[track]) return 1;
            }
            const auto regions = project->trackLanes[index].regions;
            if (std::none_of(regions.begin(), regions.end(), [](const auto& region) {
                    return region.exactBars && region.exactBars->end - region.exactBars->start < 1.0;
                }) || std::none_of(regions.begin(), regions.end(), [](const auto& region) {
                    return region.exactBars && region.exactBars->end - region.exactBars->start > 1.0;
                })) return 1;
            auto mix = authored;
            mix.trackOrder.add(project->trackIds[1]);
            mix.trackOrder.add(project->trackIds[0]);
            mix.tracks.resize(index + 1);
            mix.midiRoutes.resize(index + 1);
            mix.instruments = project->savedMix->instruments;
            mix.tracks[index].pan = 0.35f;
            mix.tracks[index].muted = true;
            mix.stockEffectStates[ostfstudio::SessionMix::effectSlot(true, 3, 0)] = "test-state";
            mix.trackEffects.resize(index + 1);
            mix.trackEffects[index].add(ostfstudio::stockEffects[2].chainId());
            mix.stockEffectStates[ostfstudio::SessionMix::effectSlot(false, index, 0)] = "voicing-state";
            mix.deviceStates[ostfstudio::SessionMix::effectSlot(true,3,0)] = {false,false};
            mix.deviceStates[ostfstudio::SessionMix::effectSlot(false,index,0)] = {true,true};
            for (size_t track=0; track<index; ++track)
                if (mix.instruments[track].isObject()) {
                    mix.deviceStates[ostfstudio::SessionMix::instrumentSlot(track)] = {true,true};
                    break;
                }
            juce::MemoryOutputStream plain;
            juce::TemporaryFile destination("ostf");
            const auto file = destination.getFile();
            const auto savedPlain = ostfstudio::writeOstfPreview(*project, mix, file, plain);
            if (!project->audio.empty()) file.getSiblingFile(file.getFileNameWithoutExtension() + ".media").deleteRecursively();
            if (savedPlain.failed()) return 1;
            juce::MemoryInputStream plainInput(plain.getData(), plain.getDataSize(), false);
            if (ostfstudio::readOstfPreview(plainInput, fromScore).failed() || !fromScore->savedMix
                || fromScore->savedMix->trackOrder != mix.trackOrder
                || fromScore->savedMix->deviceStates != mix.deviceStates
                || fromScore->savedMix->stockEffectStates != mix.stockEffectStates
                || fromScore->savedMix->trackEffects != mix.trackEffects) return 1;
            juce::MemoryOutputStream saved;
            if (ostfstudio::writeOstfpPreview(*project, mix, saved).failed()) return 1;
            juce::MemoryInputStream roundtrip(saved.getData(), saved.getDataSize(), false);
            std::unique_ptr<ostfstudio::OstfpPreview> reopened;
            if (ostfstudio::readOstfpPreview(roundtrip, reopened).failed() || !reopened->savedMix
                || reopened->sourceTrackCount() != index || reopened->sourceScore != project->sourceScore
                || reopened->savedMix->deviceStates != mix.deviceStates
                || reopened->savedMix->instruments.front()["pluginId"] != mix.instruments.front()["pluginId"]
                || reopened->savedMix->tracks.size() != index + 1 || !reopened->savedMix->tracks[index].muted
                || reopened->savedMix->tracks[index].pan != 0.35f
                || reopened->savedMix->trackOrder != mix.trackOrder
                || reopened->savedMix->outputNames != mix.outputNames
                || reopened->savedMix->insertParameters != mix.insertParameters
                || reopened->savedMix->outputEffects != mix.outputEffects
                || reopened->savedMix->stockEffectStates != mix.stockEffectStates) return 1;
            if (std::string_view(expected.file) == "first-light-vector.ostfp") {
                for (const auto* copy : {project.get(), fromScore.get(), reopened.get()}) {
                    const auto& sweep = copy->audio.front();
                    const auto& timing = sweep.timing;
                    if (!timing.loop || timing.cycleTicks != 3840 || sweep.durationTicks != 3 * timing.cycleTicks
                        || timing.markers.size() != 2) return 1;
                    for (int pass = 0; pass < 3; ++pass)
                        if (timing.frameAt(0, (pass + .25) * timing.cycleTicks, 800) != 100
                            || timing.frameAt(0, (pass + .625) * timing.cycleTicks, 800) != 600) return 1;
                }
            }
            for (std::size_t i = 0; i < index; ++i)
                if (reopened->savedMix->trackEffects[i] != mix.trackEffects[i]
                    || reopened->savedMix->tracks[i].outputBus != mix.tracks[i].outputBus
                    || std::abs(reopened->savedMix->tracks[i].returnSends[0] - mix.tracks[i].returnSends[0]) > 0.00001f
                    || reopened->savedMix->tracks[i].pan != mix.tracks[i].pan) return 1;
        }
        if (std::string_view(expected.file) == "paper-lantern-replies.ostfp") {
            const auto& notes = project->pitchedNotes.front();
            const auto& curves = project->performanceCurves.front();
            const auto lane = [&](const juce::String& label) {
                return std::find_if(curves.begin(), curves.end(), [&](const auto& curve) { return curve.label == label; });
            };
            const auto cc = lane("CC 11");
            const auto channel = lane("Channel Aftertouch");
            const auto poly = lane("Poly Aftertouch / note " + juce::String(notes.front().pitch));
            const auto pitch = lane("Vocal / voice / Pitch (cents)");
            const auto firstPressureTick = notes.front().startTick + std::min<juce::int64>(200, (notes.front().endTick - notes.front().startTick) / 3);
            if (notes.size() < 160 || project->trackLanes.front().regions.size() != 6
                || project->trackLanes.front().regions.front().bars.firstBar != 5
                || cc == curves.end() || cc->points.size() < 40
                || cc->points.front().tick != notes.front().startTick
                || channel == curves.end() || channel->points.front().tick != firstPressureTick
                || poly == curves.end() || poly->points.front().tick != firstPressureTick
                || pitch == curves.end() || !pitch->cents || pitch->points.front().value != -24.0
                || project->trackLanes[7].regions.size() != 2 || project->pitchedNotes[7].size() != 10)
                return 1;
            for (const auto* parameter : {"dynamics", "breathiness", "tension", "brightness", "voicing"}) {
                const auto label = juce::String("Vocal / voice / ") + parameter;
                if (std::count_if(curves.begin(), curves.end(), [&](const auto& curve) {
                    return curve.label == label && curve.points.size() >= 6;
                }) != 6) return 1;
            }
            const auto score = juce::JSON::parse(project->sourceScore.toString());
            const auto lyrics = score["lyrics"];
            const auto units = lyrics["units"];
            const auto alignments = lyrics["alignments"];
            if (units.size() != static_cast<int>(notes.size() + project->pitchedNotes[7].size())
                || alignments.size() != units.size() || lyrics["voices"].size() != 2) return 1;
            std::unique_ptr<ostfstudio::OstfpPreview> doubled, restored;
            if (project->editTracks(ostfstudio::TrackKind::pitched, {}, doubled, 0).failed()) return 1;
            const auto duplicated = juce::JSON::parse(doubled->sourceScore.toString());
            const auto copyIndex = project->sourceTrackCount();
            const auto newTrack = duplicated["tracks"][static_cast<int>(copyIndex)];
            const auto voice = duplicated["lyrics"]["voices"][2];
            if (voice["trackId"] != newTrack["id"] || voice["id"] == lyrics["voices"][0]["id"]
                || newTrack["clips"][0]["vocalPerformances"][0]["voiceId"] != voice["id"]
                || duplicated["lyrics"]["units"].size() != units.size()
                || duplicated["lyrics"]["alignments"].size() != alignments.size() + static_cast<int>(notes.size())
                || doubled->editTracks(ostfstudio::TrackKind::pitched, copyIndex, restored).failed()) return 1;
            const auto audioIndex = restored->audio.front().track;
            const auto newName = juce::String::charToString(0x706f) + juce::String::charToString(0x308a);
            if (restored->renameTrack(audioIndex, "   ").wasOk() || restored->renameTrack(audioIndex, "  " + newName + "  ").failed()) return 1;
            const auto restoredScore = juce::JSON::parse(restored->sourceScore.toString());
            if (restoredScore["tracks"][static_cast<int>(audioIndex)]["name"].toString() != newName
                || restoredScore["tracks"][static_cast<int>(audioIndex)]["id"] != "foley"
                || juce::String::fromUTF8(restored->trackLanes[audioIndex].label) != newName) return 1;
            if (juce::JSON::toString(restoredScore["lyrics"]) != juce::JSON::toString(lyrics)) return 1;
        }
        std::cout << expected.file << ": preview opened" << '\n';
    }
    return 0;
}

static int checkSmf(const juce::File& demo) {
    juce::FileInputStream input(demo);
    std::unique_ptr<ostfstudio::OstfpPreview> project;
    if (ostfstudio::readOstfPreview(input, project).failed()) return 1;
    auto channels = project->sourceMidiChannels;
    channels[0] = 15;
    if (!project->addSessionClip(0, "MIDI export test", {{37, 175, 94, 63}})) return 2;
    for (const auto format : {ostfstudio::SmfFormat::merged, ostfstudio::SmfFormat::multitrack}) {
        juce::MemoryOutputStream output;
        const auto result = ostfstudio::writeSongMidi(*project, format, channels, output);
        if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 3; }
        juce::MemoryInputStream data(output.getData(), output.getDataSize(), false);
        juce::MidiFile file;
        int type = -1;
        if (!file.readFrom(data, false, &type) || type != static_cast<int>(format)
            || file.getTimeFormat() != project->ppq || file.getNumTracks() != (type == 0 ? 1 : 9)
            || file.getLastTimestamp() != (project->bars.endBar - 1) * project->ticksPerBar) return 4;
        bool tempo = false, meter = false, on = false, off = false, drums = false, expression = false, program = false;
        for (int i = 0; i < file.getNumTracks(); ++i) {
            const auto& track = *file.getTrack(i);
            for (const auto* event : track) {
                const auto& m = event->message;
                if (i == 0 && m.isTempoMetaEvent()) tempo |= std::abs(m.getTempoSecondsPerQuarterNote() - 60.0 / 78) < 1e-6;
                if (i == 0 && m.isTimeSignatureMetaEvent()) {
                    int n, d; m.getTimeSignatureInfo(n, d); meter |= n == 4 && d == 4;
                }
                if (type == 1 && i == 0 && !m.isMetaEvent()) return 5;
                if ((i == 1 || type == 0) && m.isNoteOnOrOff() && m.getChannel() == 15 && m.getNoteNumber() == 94) {
                    on |= m.isNoteOn() && m.getTimeStamp() == 37 && m.getVelocity() == 63;
                    off |= m.isNoteOff() && m.getTimeStamp() == 175;
                }
                drums |= m.isNoteOn() && m.getChannel() == 10;
                expression |= m.isController() && m.getControllerNumber() == 11;
                program |= m.isProgramChange();
            }
        }
        if (!(tempo && meter && on && off && drums && expression && program)) return 6;
    }
    project->ppq = 32768;
    juce::MemoryOutputStream rejected;
    return ostfstudio::writeSongMidi(*project, ostfstudio::SmfFormat::merged, {}, rejected).failed()
        && rejected.getDataSize() == 0 ? 0 : 7;
}

// Also accepts external official examples so the same checks can run without redistributing songs.
static int legacyRoundTrip(const juce::File& file) {
    using namespace ostfstudio;
    juce::FileInputStream input(file);
    std::unique_ptr<OstfpPreview> project;
    const auto opened = readOstfPreview(input, project);
    if (opened.failed()) { std::cerr << opened.getErrorMessage() << '\n'; return 1; }
    juce::MemoryBlock original;
    if (!file.loadFileAsData(original) || original != project->sourceScore) return 2;
    auto expected = juce::JSON::parse(original.toString());
    if (project->sourceVersion != expected["version"].toString() || project->sourceVersion == "5.0.0") return 3;

    SessionMix mix;
    mix.tracks.resize(project->sourceTrackCount());
    for (int mode = 0; mode < 3; ++mode) {
        juce::MemoryOutputStream output;
        const auto saved = mode == 0 ? writeOstfPreview(*project, output)
                         : mode == 1 ? writeOstfPreview(*project, mix, output) : writeOstfpPreview(*project, mix, output);
        if (saved.failed()) { std::cerr << saved.getErrorMessage() << '\n'; return 4; }
        juce::MemoryInputStream data(output.getData(), output.getDataSize(), false);
        std::unique_ptr<OstfpPreview> next;
        const auto read = mode == 2 ? readOstfpPreview(data, next) : readOstfPreview(data, next);
        if (read.failed()) { std::cerr << read.getErrorMessage() << '\n'; return 5; }
        auto actual = juce::JSON::parse(next->sourceScore.toString());
        if (file.getFileName() == "4.0.0.ostf" && !next->sourceScore.toString().contains("0.1234567890123456789012345")) return 13;
        if (actual["version"] != "5.0.0" || next->bars.endBar != project->bars.endBar
            || next->sourceTrackCount() != project->sourceTrackCount()) return 6;
        actual.getDynamicObject()->setProperty("version", expected["version"]);
        if (expected.hasProperty("document")) {
            const auto doc = actual["document"];
            if (doc["id"] != expected["document"]["id"] || doc["revisionId"] == expected["document"]["revisionId"]
                || doc["parents"][0]["revisionId"] != expected["document"]["revisionId"]
                || doc["parents"][0]["sha256"] != juce::SHA256(original).toHexString()) return 7;
            actual.getDynamicObject()->setProperty("document", expected["document"]);
        }
        if (mode == 1) {
            auto ext = actual["extensions"];
            ext.getDynamicObject()->removeProperty("org.ostf.studio");
            if (!expected.hasProperty("extensions")) actual.getDynamicObject()->removeProperty("extensions");
        }
        if (juce::JSON::toString(actual, true, 17) != juce::JSON::toString(expected, true, 17)) return 8;
        if (project->sourceScore != original) return 9;
    }
    if (file.getFileName() == "4.0.0.ostf") {
        juce::MemoryBlock before;
        if (project->setPatchAt(0, 0, 1, {2, 9, 127}, before).failed()) return 70;
        auto lookup = [&](const char* type, int number) -> const ostfstudio::PerformanceCurve* {
            for (const auto& curve : project->performanceCurves[0]) if (curve.control.type == type && curve.control.number == number) return &curve;
            return nullptr;
        };
        juce::MemoryBlock priorPreset;
        if (project->setPatchAt(0, 0, 1, {-1, -1, 27}, priorPreset, false, true).failed()) return 132;
        for (auto [cc, value] : {std::pair{0, 2}, std::pair{32, 9}}) {
            const auto* curve = lookup("controlChange", cc);
            if (!curve || !std::any_of(curve->points.begin(), curve->points.end(), [value](const auto& p) {
                return p.tick == 0 && std::lround(p.value * 127) == value;
            })) return 133;
        }
        if (project->restoreNoteScore(priorPreset).failed()) return 134;
        auto* patch = lookup("programChange", 0);
        const auto* bank = lookup("controlChange", 32);
        if (!patch || !bank || !std::any_of(bank->points.begin(), bank->points.end(), [](const auto& p) { return p.tick == 0 && std::lround(p.value * 127) == 9; })) return 71;
        juce::String point;
        for (const auto& p : patch->points) if (p.tick == 0 && p.value == 1) point = p.id;
        juce::MemoryBlock prior;
        if (point.isEmpty() || project->editController(0, patch->control, point, 100, 19, prior).failed()) return 72;
        const auto changes = project->programChanges[0];
        if (!std::any_of(changes.begin(), changes.end(), [](const auto& e) { return e.tick == 100 && e.program == 19; })
            || project->restoreNoteScore(before).failed()) return 73;
        if (project->durationTicks != 3360 || project->bars.endBar != 3 || project->pitchedNotes[0].size() != 2
            || project->pitchedNotes[0][0].startTick != 1800 || project->programChanges[0][0].tick != 1800) return 10;
        juce::MemoryOutputStream midi;
        if (writeSongMidi(*project, SmfFormat::multitrack, {}, midi).failed()) return 11;
        // 3.5 cannot declare the 4.0 MIDI stream even though Studio understands it in 4.0.
        for (const auto* unsupported : {"3.5.0", "3.4.0", "4.0.1", "5.1.1"}) {
            expected.getDynamicObject()->setProperty("version", unsupported);
            const auto text = juce::JSON::toString(expected);
            juce::MemoryInputStream wrong(text.toRawUTF8(), text.getNumBytesAsUTF8(), false);
            const auto* previous = project.get();
            if (readOstfPreview(wrong, project).wasOk() || previous != project.get()) return 12;
        }
    }
    if (file.getFileName() == "4.3.0.ostf") {
        juce::FileInputStream packed(file.withFileExtension(".ostfp"));
        std::unique_ptr<OstfpPreview> historical;
        if (readOstfpPreview(packed, historical).failed() || historical->sourceVersion != "4.3.0") return 14;
        juce::MemoryOutputStream upgraded;
        if (writeOstfPreview(*historical, upgraded).failed() || juce::JSON::parse(upgraded.toUTF8())["version"] != "5.0.0") return 15;
    }
    return 0;
}

static bool checkMultiClipTake(juce::var score, const juce::String& version) {
    using namespace ostfstudio;
    auto fail=[](int line){ std::cerr<<"Multi-clip take check failed at line "<<line<<"\n"; return false; };
    auto* root=score.getDynamicObject();
    root->setProperty("version",version);
    root->removeProperty("takeGroups");
    auto track=score["tracks"][0];
    const auto templateClip=track["clips"][0];
    auto makeClip=[&](int start,const juce::String& id,int pitch) {
        auto clip=templateClip.clone();
        auto* c=clip.getDynamicObject();
        c->setProperty("id",id);
        c->setProperty("enabled",true);
        c->setProperty("start",start);
        c->setProperty("duration",480);
        auto note=clip["notes"][0];
        note.getDynamicObject()->setProperty("id",id+"-note");
        note.getDynamicObject()->setProperty("pitch",pitch);
        c->setProperty("notes",juce::Array<juce::var>{note});
        return clip;
    };
    auto early=makeClip(240,"early",60), late=makeClip(1920,"late",65);
    track.getDynamicObject()->setProperty("clips",juce::Array<juce::var>{late,early});
    auto open=[&] (std::unique_ptr<OstfpPreview>& project) {
        auto text=juce::JSON::toString(score);
        juce::MemoryInputStream in(text.toRawUTF8(),text.getNumBytesAsUTF8(),false);
        auto result=readOstfPreview(in,project);
        if (result.failed()) std::cerr<<result.getErrorMessage()<<"\n";
        return result.wasOk();
    };
    const juce::Range<juce::int64> ticks(0,3840);
    juce::MemoryBlock before;
    std::unique_ptr<OstfpPreview> project, preview;
    if (!open(project)) return fail(__LINE__);
    const auto added=project->addScoreTake(0,ticks,before);
    if (added.failed()) std::cerr<<added.getErrorMessage()<<"\n";
    if (added.failed() || project->compChoices.size()!=3) return fail(__LINE__);
    const auto original=project->sourceScore;
    auto group=juce::JSON::parse(original.toString())["takeGroups"][0];
    auto active=group["comps"][0];
    if (active["outputClipIds"].size()!=2 || active["outputClipIds"][0]!="early" || active["outputClipIds"][1]!="late"
        || active["compRegions"].size()!=5 || active["compRegions"][2]["kind"]!="silence" || int(active["compRegions"][2]["durationTicks"])!=1200
        || active["noteLinks"].size()!=2 || group["activeCompId"]!=active["id"]) return fail(__LINE__);
    const auto choices=project->compChoices;
    if (project->compPlayback({choices[1]},preview).failed() || !preview->pitchedNotes[0].empty() || original!=project->sourceScore) return fail(__LINE__);
    auto notes=project->pitchedNotes[0];
    if (notes.size()!=2) return fail(__LINE__);
    auto changed=notes.front();
    changed.pitch=72;
    juce::StringArray ids;
    if (project->editNotes(0,{{NoteEdit::change,changed}},before,ids,ticks).failed()) return fail(__LINE__);
    auto edited=juce::JSON::parse(project->sourceScore.toString());
    active=edited["takeGroups"][0]["comps"][0];
    if (active["noteLinks"].size()!=2) return fail(__LINE__);
    for (const auto& link : *active["noteLinks"].getArray()) {
        bool matched=false;
        for (const auto& clip : *edited["tracks"][0]["clips"].getArray()) {
            if (bool(clip["enabled"]) || clip["notes"].size()!=1 || clip["notes"][0]["id"]!=link["sourceNoteId"]) continue;
            const auto outputId=link["outputNoteId"].toString();
            const auto expected=std::find_if(project->pitchedNotes[0].begin(),project->pitchedNotes[0].end(),[&](const auto& n){return n.id==outputId;});
            matched=expected!=project->pitchedNotes[0].end() && expected->pitch==int(clip["notes"][0]["pitch"]);
        }
        if (!matched) return fail(__LINE__);
    }
    if (project->selectScoreComp(choices[1],before).failed() || !project->pitchedNotes[0].empty()
        || project->selectScoreComp(choices[0],before).failed() || project->pitchedNotes[0].size()!=2) return fail(__LINE__);
    late.getDynamicObject()->setProperty("start",480);
    if (!open(project)) return fail(__LINE__);
    const auto untouched=project->sourceScore;
    return project->addScoreTake(0,ticks,before).failed() && project->sourceScore==untouched;
}
static int checkOstf52(const juce::File& fixtures) {
    using namespace ostfstudio;
    const auto files=fixtures.findChildFiles(juce::File::findFiles,false,"*.ostf");
    if (files.size()<5) return 1;
    for (const auto& file : files) {
        juce::FileInputStream in(file); std::unique_ptr<OstfpPreview> p;
        const auto opened=readOstfPreview(in,p);
        if(opened.failed()) {std::cerr<<file.getFileName()<<": "<<opened.getErrorMessage()<<"\n";return 2;}
        if(!p->supportsScoreTakes()) return 3;
        juce::MemoryOutputStream out;
        if(writeOstfPreview(*p,out).failed() || out.toString()!=file.loadFileAsString()) return 4;
        if(file.getFileName().startsWith("31-") && (p->declaredVocalTrackIds.size()!=1 || p->specialTrackNames.size()!=4)) return 5;
        if(file.getFileName().startsWith("03-")) {
            for (const auto version : {"5.1.0","5.2.0"})
                if (!checkMultiClipTake(juce::JSON::parse(file.loadFileAsString()),version)) { std::cerr<<"Multi-clip comp "<<version<<" failed\n"; return 23; }
            juce::MemoryOutputStream packed;
            SessionMix mix;
            mix.tracks.resize(p->trackLanes.size());
            mix.midiRoutes.resize(mix.tracks.size());
            const auto saved = writeOstfpPreview(*p,mix,packed);
            if (saved.failed()) {std::cerr << saved.getErrorMessage() << "\n"; return 15;}
            juce::MemoryInputStream zip(packed.getData(),packed.getDataSize(),false);
            std::unique_ptr<OstfpPreview> unpacked;
            const auto loaded = readOstfpPreview(zip,unpacked);
            if (loaded.failed()) {std::cerr << loaded.getErrorMessage() << "\n"; return 16;}
            if (unpacked->sourceVersion != "5.2.0" || unpacked->compChoices.size() != p->compChoices.size()) return 17;
            if(p->compChoices.empty()) return 6;
            const auto choices=p->compChoices;
            const auto alternative=std::find_if(choices.begin(),choices.end(),[](const auto& c){return !c.active && c.comp.isNotEmpty();});
            if(alternative==choices.end()) return 7;
            juce::MemoryBlock undo;
            if(p->selectScoreComps({*alternative},undo).failed() || p->sourceVersion!="5.2.0") return 8;
        }
    }
    const auto packages = fixtures.findChildFiles(juce::File::findFiles, false, "*.ostfp");
    if (packages.size() < 16) {
        std::cerr << "Expected the 16 official OSTF 5.2 package fixtures in " << fixtures.getFullPathName() << '\n';
        return 1;
    }
    for(const auto& package:packages) {
        juce::FileInputStream in(package); std::unique_ptr<OstfpPreview> project;
        const auto opened=readOstfpPreview(in,project);
        const auto name = package.getFileName();
        if (name.startsWith("04-") || name.startsWith("06-")) {
            const auto expected = name.startsWith("04-") ? "Unsupported sidechain routing" : "Unknown device or unsupported state asset";
            if (opened.getErrorMessage()!=expected || project) return 18;
            continue;
        }
        if(opened.failed()) {std::cerr<<package.getFileName()<<": "<<opened.getErrorMessage()<<"\n";return 10;}
        if(!project->importedProduction) return 11;
        if (name.startsWith("10-audio-")) {
            const auto& source = *project->importedProduction;
            auto manifest = juce::JSON::parse(source.manifestBytes.toString());
            auto session = juce::JSON::parse(source.productionBytes.toString());
            const auto& fx = ostfstudio::stockEffects[0];
            auto device = juce::JSON::parse(R"({"id":"foreign-fx","role":"effect","enabled":true,"bypass":false,"onUnavailable":"reportAndPreserve","plugin":{"format":"vst3","vendor":"OSTF Studio"}})");
            device["plugin"].getDynamicObject()->setProperty("name",fx.displayName());
            device["plugin"].getDynamicObject()->setProperty("pluginId",fx.classId());
            session.getDynamicObject()->setProperty("devices",juce::Array<juce::var>{device});
            session["channels"][0].getDynamicObject()->setProperty("deviceIds",juce::Array<juce::var>{"foreign-fx"});
            auto toBytes=[](const juce::var& value) {
                const auto json=juce::JSON::toString(value);
                return juce::MemoryBlock(json.toRawUTF8(),json.getNumBytesAsUTF8());
            };
            const auto production = toBytes(session);
            auto companion=manifest["documents"][0];
            companion.getDynamicObject()->setProperty("sha256",juce::SHA256(production).toHexString());
            const auto manifestData=toBytes(manifest);
            juce::ZipFile original(package); juce::ZipFile::Builder builder;
            for(int i=0; i<original.getNumEntries(); ++i) {
                const auto path=original.getEntry(i)->filename;
                std::unique_ptr<juce::InputStream> stream(original.createStreamForEntry(i));
                if (path=="manifest.json") stream=std::make_unique<juce::MemoryInputStream>(manifestData,false);
                if (path==companion["path"].toString()) stream=std::make_unique<juce::MemoryInputStream>(production,false);
                builder.addEntry(std::move(stream),path=="mimetype"?0:9,path,{});
            }
            juce::MemoryOutputStream inputZip,editedZip;
            if(!builder.writeToStream(inputZip,nullptr)) return 33;
            juce::MemoryInputStream before(inputZip.getData(), inputZip.getDataSize(), false);
            std::unique_ptr<OstfpPreview> test;
            if(const auto result=readOstfpPreview(before,test); result.failed()) {
                std::cerr << "Read imported device fixture: " << result.getErrorMessage() << '\n'; return 34;
            }
            auto mix=*test->savedMix;
            mix.memos.song = "Listen to the release on bar 2.\nKeep the dry reference.";
            mix.deviceStates[SessionMix::effectSlot(true,0,0)]={true,true};
            if(const auto result=writeOstfpPreview(*test,mix,editedZip); result.failed()) {
                std::cerr << "Save imported bypass: " << result.getErrorMessage() << '\n'; return 35;
            }
            juce::MemoryInputStream after(editedZip.getData(), editedZip.getDataSize(), false);
            if(readOstfpPreview(after,test).failed() || test->savedMix->deviceStates!=mix.deviceStates) return 36;
            const auto savedProduction=juce::JSON::parse(test->importedProduction->productionBytes.toString());
            if (test->sourceScore!=project->sourceScore || savedProduction["notes"]!=mix.memos.song ||
                test->savedMix->memos!=mix.memos || test->importedProduction->members!=source.members) return 38;
            const auto savedDevice=savedProduction["devices"][0];
            if(savedDevice["id"]!="foreign-fx" || !bool(savedDevice["bypass"])) return 37;
        }
        const auto active=std::count_if(project->audio.begin(),project->audio.end(),[](const auto& audio){return !audio.muted;});
        if(package.getFileName().startsWith("01-") ? active!=0 : active<1) return 12;
        if(package.getFileName().startsWith("02-") && active!=2) return 12;
        juce::MemoryOutputStream copy; const auto saved=writeOstfpPreview(*project,project->savedMix.value_or(SessionMix{}),copy);
        if(saved.failed()){std::cerr<<saved.getErrorMessage()<<"\n";return 13;}
        juce::MemoryInputStream second(copy.getData(),copy.getDataSize(),false); std::unique_ptr<OstfpPreview> reopened;
        if(readOstfpPreview(second,reopened).failed() || reopened->sourceScore!=project->sourceScore
           || reopened->importedProduction->productionBytes!=project->importedProduction->productionBytes
           || reopened->importedProduction->members!=project->importedProduction->members) return 14;
        if (name.startsWith("11-")) {
            AudioModelPitches pitches(juce::JSON::parse(project->importedProduction->productionBytes.toString()));
            if (project->audio.size()!=2) return 24;
            for (const auto& clip : project->audio) {
                const auto expected = clip.regionId=="r-original" ? 440. : 880.;
                if (pitches.frequenciesAt(clip,0)!=std::vector<double>{expected}
                    || pitches.frequenciesAt(clip,47999)!=std::vector<double>{expected}
                    || !pitches.frequenciesAt(clip,48000).empty()) return 25;
                auto replacement=clip;
                replacement.sha256="different-asset";
                if (!pitches.frequenciesAt(replacement,24000).empty()) return 26;
                auto trim=clip;
                trim.startFrame=12000; trim.frameCount=12000;
                if (!pitches.frequenciesAt(trim,11999).empty() || pitches.frequenciesAt(trim,12000).size()!=1
                    || !pitches.frequenciesAt(trim,24000).empty()) return 27;
            }
            auto& clip=project->audio.front();
            const auto base=pitches.frequenciesAt(clip,12000).front();
            const auto guide=analysePitchGuide(clip,std::atomic_bool{false});
            if (guide.empty() || std::abs(guide.front().hz-base)>4.) return 28;
            clip.timing.cycleTicks=clip.durationTicks;
            clip.timing.preservePitch=true;
            clip.timing.markers={{.65,.5}};
            clip.timing.pitches={{0.,.5,3}};
            juce::MemoryOutputStream changed;
            if (const auto result=writeOstfpPreview(*project,*project->savedMix,changed); result.failed()) {
                std::cerr<<result.getErrorMessage()<<"\n"; return 29;
            }
            juce::MemoryInputStream input(changed.getData(),changed.getDataSize(),false);
            if (const auto result=readOstfpPreview(input,reopened); result.failed()) {std::cerr<<result.getErrorMessage()<<"\n";return 30;}
            if (reopened->audio!=project->audio || reopened->importedProduction->members!=project->importedProduction->members) return 31;
            auto audible=reopened->audio.front(); audible.muted=false; audible.gainDb=0;
            AudioRegionPlayback play;
            if (play.load(audible,project->clock,48000,96000).failed()) return 32;
            const int length=play.wavEnd-play.wavStart;
            juce::AudioBuffer<float> sound(2,length); sound.clear();
            play.mixInto(sound,length,play.wavStart,1.,48000,project->clock);
            auto hzAt=[&](double t) {
                const int a=int(t*length),n=length/10;
                int edges=0;
                for(int i=a+1;i<a+n;++i) if(sound.getSample(0,i-1)<=0 && sound.getSample(0,i)>0) ++edges;
                return 48000.*edges/n;
            };
            const auto firstHz=hzAt(.30),lastHz=hzAt(.80);
            std::cout<<"Warped region: "<<length<<" frames, pitched / unchanged intervals: "<<firstHz<<" / "<<lastHz<<" Hz\n";
            if (std::abs(firstHz-base*std::exp2(3./12))>12 || std::abs(lastHz-base)>12) return 33;
            AudioRegionPlayback original;
            if (original.load(audible,project->clock,48000,96000,nullptr,true).failed()) return 41;
            sound.clear();
            original.mixInto(sound,length,original.wavStart,1.,48000,project->clock);
            if (std::abs(hzAt(.30)-base)>12 || original.wavEnd!=play.wavEnd || original.wavStart!=play.wavStart
                || audible.timing.pitches.size()!=1) return 42;
            auto info=project->songInformation();
            info.title="Edited score with original audio";
            if (project->applySongInformation(info).failed()) return 19;
            juce::MemoryOutputStream edited;
            if (writeOstfpPreview(*project,*project->savedMix,edited).failed()) return 20;
            juce::MemoryInputStream archive(edited.getData(),edited.getDataSize(),false);
            if (readOstfpPreview(archive,reopened).failed() || reopened->title!=info.title
                || reopened->importedProduction->members!=project->importedProduction->members) return 21;
        }
    }
    auto invalid=juce::JSON::parse(fixtures.getChildFile("10-notation-minimal.ostf"));
    invalid["notation"].getDynamicObject()->setProperty("profileVersion","99.0");
    const auto json=juce::JSON::toString(invalid);
    juce::MemoryInputStream bad(json.toRawUTF8(),json.getNumBytesAsUTF8(),false); std::unique_ptr<OstfpPreview> rejected;
    return readOstfPreview(bad,rejected).failed()?0:9;
}

int checkSynthVExport(const juce::File& root, const juce::File& output);
int dawProjectFileTest(const char*, const char*);
int dawProjectTests(const char*, const char*);
static int checkSdkWaveExtraction(const juce::File& file) {
    juce::ZipFile zip(file);
    std::unique_ptr<juce::InputStream> wave(zip.createStreamForEntry(zip.getIndexOfFileName("assets/source.wav")));
    if (!wave) return 20;
    juce::MemoryBlock expected;
    wave->readIntoMemoryBlock(expected);
    const auto digest = "12e009dad454793e3334d6bf112c1663730ffc41aa0956fea676cd46fffed631";
    juce::TemporaryFile exported(juce::String(".wav"));
    std::unique_ptr<ostfstudio::OstfpPreview> project;
    // Exercise the normal reader after releasing the original input stream.
    for (const auto mode : {juce::String("original"), juce::String("unbound"), juce::String("missing resource")}) {
        ostfstudio::SdkScoreInspection inspection;
        if (mode == "original") {
            juce::FileInputStream input(file);
            if (ostfstudio::readOstfpPreview(input, project, &inspection).failed()) return 21;
        } else {
            juce::ZipFile::Builder builder;
            for (int i = 0; i < zip.getNumEntries(); ++i) {
                const auto path = zip.getEntry(i)->filename;
                std::unique_ptr<juce::InputStream> member(zip.createStreamForEntry(i));
                if (path == "manifest.json") {
                    auto manifest = juce::JSON::parse(member->readEntireStreamAsString());
                    auto* bindings = manifest["bindings"].getArray();
                    for (int row = bindings->size(); --row >= 0;) {
                        auto& binding = bindings->getReference(row);
                        if (binding["assetId"] != "package-source-audio") continue;
                        if (mode == "unbound") bindings->remove(row);
                        else binding.getDynamicObject()->setProperty("resourceId", "absent-from-production");
                    }
                    const auto json = juce::JSON::toString(manifest);
                    member = std::make_unique<juce::MemoryInputStream>(json.toRawUTF8(), json.getNumBytesAsUTF8(), true);
                }
                builder.addEntry(std::move(member), path == "mimetype" ? 0 : 9, path, {});
            }
            juce::MemoryOutputStream repacked;
            if (!builder.writeToStream(repacked, nullptr)) return 22;
            juce::MemoryInputStream input(repacked.getData(), repacked.getDataSize(), false);
            if (ostfstudio::readOstfpPreview(input, project, &inspection).failed()) return 23;
        }
        if (inspection.waveAssets.size() != 1 || project) return 24;
        const auto& asset = inspection.waveAssets.front();
        if (!asset.label.contains("assets/source.wav") || asset.label.contains("production.json") != (mode != "unbound")) return 25;
        if (mode == "missing resource" && !exported.getFile().replaceWithText("preserve destination")) return 26;
        const auto result = ostfstudio::saveInspectedWave(exported.getFile(), asset);
        if (mode == "missing resource") {
            if (result.getErrorMessage() != "SDK.INVALID_MANIFEST" || exported.getFile().loadFileAsString() != "preserve destination") return 27;
        } else {
            juce::MemoryBlock actual;
            if (result.failed() || !exported.getFile().loadFileAsData(actual) || actual != expected ||
                juce::SHA256(actual).toHexString() != digest) return 28;
        }
    }
    return 0;
}
// Keep member hashes consistent so the checks exercise the document semantics.
static juce::MemoryBlock changedSdkCompanion(const juce::File& file, const juce::String& path,
        const juce::String& before, const juce::String& after) {
    juce::ZipFile zip(file);
    const auto read = [&](const juce::String& name) {
        std::unique_ptr<juce::InputStream> input(zip.createStreamForEntry(zip.getIndexOfFileName(name)));
        return input->readEntireStreamAsString();
    };
    auto manifest = juce::JSON::parse(read("manifest.json"));
    const auto original = read(path);
    const auto changed = original.replaceFirstOccurrenceOf(before, after);
    if (changed == original) return {};
    const auto digest = [](const juce::String& s) { return juce::SHA256(s.toRawUTF8(), s.getNumBytesAsUTF8()).toHexString(); };
    const auto oldHash = digest(original), newHash = digest(changed);
    std::map<juce::String, juce::String> replacements;
    for (auto& doc : *manifest["documents"].getArray()) {
        const auto name = doc["path"].toString();
        const auto source = read(name);
        const auto content = name == path ? changed : source.replace(oldHash, newHash);
        if (content == source) continue;
        replacements[name] = content;
        doc.getDynamicObject()->setProperty("sha256", digest(content));
    }
    replacements["manifest.json"] = juce::JSON::toString(manifest);
    juce::ZipFile::Builder builder;
    for (int i = 0; i < zip.getNumEntries(); ++i) {
        const auto name = zip.getEntry(i)->filename;
        std::unique_ptr<juce::InputStream> stream(zip.createStreamForEntry(i));
        if (const auto it = replacements.find(name); it != replacements.end())
            stream = std::make_unique<juce::MemoryInputStream>(it->second.toRawUTF8(), it->second.getNumBytesAsUTF8(), true);
        builder.addEntry(std::move(stream), 0, name, {});
    }
    juce::MemoryOutputStream packed;
    if (!builder.writeToStream(packed, nullptr)) return {};
    return packed.getMemoryBlock();
}

static int checkSdkOverview(const juce::File& root) {
    ostfstudio::SdkScoreInspection overview{"stale", {42}};
    std::unique_ptr<ostfstudio::OstfpPreview> project;
    juce::FileInputStream demo(root.getChildFile("examples/demo-songs/four-notes-pitch-study.ostfp"));
    if (ostfstudio::readOstfpPreview(demo, project, &overview).failed() || !project || overview.description.isNotEmpty() || !overview.scoreBytes.empty()) return 1;
    const auto* original = project.get();
    const auto originalBytes = project->sourceScore;
    const auto fixtures = root.getChildFile("tests/fixtures/sdk");
    const auto page = [](const ostfstudio::SdkScoreInspection& doc, const juce::String& name) {
        for (const auto& item : doc.details) if (item.title == name) return item.text;
        return juce::String{};
    };
    juce::FileInputStream prepared(fixtures.getChildFile("prepared-route.candidate.ostfp"));
    const auto route = ostfstudio::inspectSdkPackage(prepared);
    if (!page(route, "Prepared session").contains("Starting visit   visit")
        || !page(route, "Performance plans").contains("Source ticks 480   /   Performance tick 0")
        || !page(route, "Performance directions").contains("playingRole   solo")
        || !page(route, "Melody and lyrics").contains("lyric-doc")) return 42;
    if (page(route, "External asset readiness").isNotEmpty()) return 91;
    {
        // Match the required/warn declarations in the SDK 1.1 handoff example.
        juce::ZipFile zip(fixtures.getChildFile("prepared-route.candidate.ostfp"));
        juce::ZipFile::Builder builder;
        for (int i = 0; i < zip.getNumEntries(); ++i) {
            const auto name = zip.getEntry(i)->filename;
            std::unique_ptr<juce::InputStream> stream(zip.createStreamForEntry(i));
            if (name == "manifest.json") {
                auto manifest = juce::JSON::parse(stream->readEntireStreamAsString());
                const auto assets = juce::JSON::parse(R"([
                    {"id":"required-preset","uri":"https://example.invalid/preset","purpose":"pluginPreset",
                     "authorizationRequired":true,"onMissing":"fail",
                     "sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
                    {"id":"other-required-preset","uri":"https://example.invalid/other","purpose":"pluginPreset",
                     "authorizationRequired":true,"onMissing":"fail"},
                    {"id":"optional-preset","uri":"https://example.invalid/optional","purpose":"pluginPreset",
                     "authorizationRequired":true,"onMissing":"warn"}
                ])");
                manifest.getDynamicObject()->setProperty("externalAssets", assets);
                const auto json = juce::JSON::toString(manifest);
                stream = std::make_unique<juce::MemoryInputStream>(json.toRawUTF8(), json.getNumBytesAsUTF8(), true);
            }
            builder.addEntry(std::move(stream), 0, name, {});
        }
        juce::MemoryOutputStream packed;
        if (!builder.writeToStream(packed, nullptr)) return 92;
        juce::MemoryInputStream input(packed.getData(), packed.getDataSize(), false);
        const auto withExternal = ostfstudio::inspectSdkPackage(input);
        const auto readiness = page(withExternal, "External asset readiness");
        if (!readiness.contains("required-preset   SDK.UNRESOLVED_RESOURCE   /externalAssets/0")
            || !readiness.contains("Optional asset not supplied   optional-preset")
            || readiness.contains("https://") || withExternal.scoreBytes != route.scoreBytes
            || input.getPosition() != 0) return 93;
        juce::var catalog;
        if (ostfstudio::sdkPerformanceCatalog(withExternal, {}, catalog, true).failed()
            || catalog["external"].size() != 3 || catalog["external"][0]["id"] != juce::var("required-preset")
            || !catalog.hasProperty("claims")) return 94;
        juce::TemporaryFile local;
        juce::var report;
        if (!local.getFile().replaceWithText("abc")
            || ostfstudio::checkSdkExternalAsset(withExternal, {}, "required-preset", local.getFile(), report).failed()
            || report["identity"]["byteLength"] != juce::var(juce::int64(3))
            || report["declaredSha256"] != report["identity"]["sha256"]
            || report["archiveIdentity"]["sha256"] != juce::var(juce::SHA256(packed.getMemoryBlock()).toHexString())) return 95;
        if (ostfstudio::checkSdkExternalAsset(withExternal, {}, "optional-preset", local.getFile(), report).failed()
            || !report["declaredSha256"].isVoid()) return 96;
        if (!local.getFile().replaceWithText("different")
            || ostfstudio::checkSdkExternalAsset(withExternal, {}, "required-preset", local.getFile(), report).getErrorMessage()
               != "SDK.STALE_ARTIFACT"
            || ostfstudio::checkSdkExternalAsset(withExternal, {}, "absent", local.getFile(), report).getErrorMessage()
               != "SDK.UNRESOLVED_RESOURCE") return 97;
    }
    auto stale = changedSdkCompanion(fixtures.getChildFile("prepared-route.candidate.ostfp"), "session.json",
        R"("visitId":"visit")", R"("visitId":"other")");
    juce::MemoryInputStream staleStream(stale, false);
    const auto staleRoute = ostfstudio::inspectSdkPackage(staleStream);
    if (!page(staleRoute, "Prepared session").contains("Could not verify the session route.")
        || page(staleRoute, "Prepared session").contains("Starting visit") || staleRoute.scoreBytes != route.scoreBytes) return 45;
    for (const auto* name : {"02-expanded-song.ostf", "03-musical-expression.ostfp",
                             "portable-dsp.candidate.ostf", "portable-dsp.candidate.ostfp"}) {
        const auto file = fixtures.getChildFile(name);
        juce::FileInputStream input(file);
        const bool candidate = file.getFileName().contains("candidate");
        const bool package = file.hasFileExtension("ostfp");
        const auto result = package ? ostfstudio::readOstfpPreview(input, project, &overview)
                                    : ostfstudio::readOstfPreview(input, project, &overview);
        if (result.failed() || !overview.score || overview.scoreBytes.empty() || overview.waveAssets.size() != size_t(package && candidate) ||
            (candidate ? overview.description.contains("Score duration") : !overview.description.contains("30.000 s"))
            || !overview.description.contains(candidate ? "6.0.0 (candidate)" : "5.4.0")
            || !overview.description.contains(candidate ? "Portable DSP processing-plan fixture" : "A path into the chorus")
            || (!candidate && (!overview.description.contains("Lead melody") || !overview.description.contains("4/4") ||
                               !overview.description.contains("Initial key  Am") || !overview.description.contains("Verse, Chorus")))
            || original != project.get() || originalBytes != project->sourceScore) {
            std::cerr << name << ": " << result.getErrorMessage() << "\n" << overview.description << "\n";
            return 2;
        }
        juce::TemporaryFile titled(juce::String(".ostf"));
        if (!candidate && (!page(overview, "Harmony").contains("Am   [0, 3840)")
            || !page(overview, "Melody and lyrics").contains("lite.melody")
            || ostfstudio::sdkEffectiveScale(*overview.score, 0) != "A   [0 2 3 5 7 8 10]")) return 43;
        const auto newTitle = "edited " + juce::String::charToString(0x97f3) + " \"A\"";
        auto saved = ostfstudio::saveRetitledScore(titled.getFile(), file, overview, newTitle);
        if (saved.failed()) { std::cerr << name << " / title copy: " << saved.getErrorMessage() << '\n'; return 30; }
        juce::MemoryBlock modified;
        if (!titled.getFile().loadFileAsData(modified)) return 31;
        // Output from the public Python SDK title writers for the same four official inputs.
        const auto expectedDigest = candidate ? "4f6623c55023a76474746cecf953ed821abfdb9761d9c984252de97ef80747d9"
            : package ? "0399909c29ac811faded95524428addc7514681c051c8842efaf94bd59b9e95d"
                      : "bde71cb1a7f213e29d9e97faf855468e0b69a377d3ad715a2c0452120b2eaac1";
        if (juce::SHA256(modified).toHexString() != expectedDigest) return 37;
        const auto reopenedTitle = ostfstudio::inspectSdkScore(modified);
        if (ostfstudio::sdkScoreTitle(reopenedTitle) != newTitle || originalBytes != project->sourceScore) return 32;
        const auto origin = juce::String::fromUTF8(reinterpret_cast<const char*>(overview.scoreBytes.data()), int(overview.scoreBytes.size()));
        const auto token = "\"" + newTitle.replace("\"", "\\\"") + "\"";
        if (!modified.toString().contains(token) || modified.toString().replace(token, "\"" + ostfstudio::sdkScoreTitle(overview) + "\"") != origin) return 35;
        if (ostfstudio::saveRetitledScore(file, file, overview, newTitle).wasOk()) return 33;
        modified.reset();
        if (ostfstudio::saveRetitledScore(titled.getFile(), file, overview, ostfstudio::sdkScoreTitle(overview)).failed()
            || !titled.getFile().loadFileAsData(modified) || modified != juce::MemoryBlock(overview.scoreBytes.data(),overview.scoreBytes.size())) return 34;
        if (package) {
            // Compare against the actual manifest-selected member, including whitespace and line endings.
            juce::ZipFile zip(file);
            std::unique_ptr<juce::InputStream> manifest(zip.createStreamForEntry(zip.getIndexOfFileName("manifest.json")));
            const auto descriptor = juce::JSON::parse(manifest->readEntireStreamAsString())["score"];
            std::unique_ptr<juce::InputStream> member(zip.createStreamForEntry(zip.getIndexOfFileName(descriptor["path"].toString())));
            juce::MemoryBlock expected;
            member->readIntoMemoryBlock(expected);
            juce::TemporaryFile exported(juce::String(".ostf"));
            if (ostfstudio::saveInspectedScore(exported.getFile(), overview.scoreBytes).failed()) return 7;
            juce::MemoryBlock bytes;
            if (!exported.getFile().loadFileAsData(bytes) || bytes != expected ||
                juce::SHA256(bytes).toHexString() != descriptor["sha256"].toString()) return 8;
            juce::FileInputStream copy(exported.getFile());
            ostfstudio::SdkScoreInspection reopened;
            if (ostfstudio::readOstfPreview(copy, project, &reopened).failed() || reopened.description != overview.description ||
                reopened.scoreBytes != overview.scoreBytes || originalBytes != project->sourceScore) return 9;
            bytes.reset();
            if (ostfstudio::saveInspectedScore(exported.getFile(), {}).wasOk() ||
                !exported.getFile().loadFileAsData(bytes) || bytes != expected) return 10;
        }
    }
    const auto dependency = fixtures.getChildFile("portable-dsp.candidate.ostf").loadFileAsString().replaceFirstOccurrenceOf("{",
        R"({"extensions":{"org.example.review":{"status":"current","dependencies":{"scope":"document"}}},)");
    const auto protectedScore = ostfstudio::inspectSdkScore({dependency.toRawUTF8(), dependency.getNumBytesAsUTF8()});
    juce::TemporaryFile protectedCopy(juce::String(".ostf"));
    if (!protectedCopy.getFile().replaceWithText("original destination") ||
        ostfstudio::saveRetitledScore(protectedCopy.getFile(), {}, protectedScore, "new title").wasOk() ||
        protectedCopy.getFile().loadFileAsString() != "original destination") return 36;
    for (const auto* name : {"02-expanded-song.ostf", "portable-dsp.candidate.ostf"}) {
        auto broken = juce::JSON::parse(fixtures.getChildFile(name));
        {
            auto resource = broken.clone();
            juce::TemporaryFile chosen;
            const auto file = chosen.getFile();
            if (!file.replaceWithText("local bytes")) return 109;
            auto rows = juce::JSON::parse(R"([{"id":"local","kind":"text","uri":"missing.txt"}])");
            resource.getDynamicObject()->setProperty("resources", rows);
            const auto inspect = [&] {
                const auto json = juce::JSON::toString(resource);
                return ostfstudio::inspectSdkScore(juce::MemoryBlock(json.toRawUTF8(), json.getNumBytesAsUTF8()));
            };
            juce::String report;
            if (ostfstudio::checkSdkResource(inspect(), "local", file, report).failed()
                || !report.contains("unconfirmed")) return 110;
            rows[0].getDynamicObject()->setProperty("sha256", juce::SHA256(file).toHexString());
            const auto snapshot = inspect();
            if (ostfstudio::checkSdkResource(snapshot, "local", file, report).failed() || !report.contains("Matches")
                || !file.replaceWithText("changed bytes")) return 111;
            if (!ostfstudio::checkSdkResource(snapshot, "local", file, report).getErrorMessage().contains("SDK.STALE_ARTIFACT")
                || report.isNotEmpty() || ostfstudio::checkSdkResource(snapshot, "unknown", file, report).wasOk()) return 112;
        }
        broken["lyrics"].getDynamicObject()->setProperty("phrases", juce::JSON::parse(
            R"([{"id":"phrase","documentId":"missing-document","text":"test"}])"));
        const auto source = juce::JSON::toString(broken);
        juce::MemoryInputStream invalid(source.toRawUTF8(), source.getNumBytesAsUTF8(), false);
        const auto rejected = ostfstudio::readOstfPreview(invalid, project, &overview);
        if (!rejected.getErrorMessage().contains("SDK.UNRESOLVED_RESOURCE") || overview.score
            || project.get() != original || project->sourceScore != originalBytes) return 39;
        // Exercise the independent writer guard even though File > Open now rejects the source earlier.
        juce::MemoryBlock valid;
        if (!fixtures.getChildFile(name).loadFileAsData(valid)) return 39;
        auto inspected = ostfstudio::inspectSdkScore(valid);
        const auto* bytes = reinterpret_cast<const std::uint8_t*>(source.toRawUTF8());
        inspected.scoreBytes.assign(bytes, bytes + source.getNumBytesAsUTF8());
        const auto refusal = ostfstudio::saveRetitledScore(protectedCopy.getFile(), {}, inspected, "new title");
        if (!refusal.getErrorMessage().contains("SDK.UNRESOLVED_RESOURCE") ||
            protectedCopy.getFile().loadFileAsString() != "original destination") return 40;
        juce::TemporaryFile unchanged(juce::String(".ostf"));
        if (ostfstudio::saveRetitledScore(unchanged.getFile(), {}, inspected, ostfstudio::sdkScoreTitle(inspected)).failed() ||
            unchanged.getFile().loadFileAsString() != source) return 41;
    }
    const auto zeroTitle = fixtures.getChildFile("02-expanded-song.ostf").loadFileAsString().replace(
        "A path into the chorus", R"(lead\u0000vocal)");
    const auto zeroScore = ostfstudio::inspectSdkScore({zeroTitle.toRawUTF8(), zeroTitle.getNumBytesAsUTF8()});
    const auto displayed = ostfstudio::sdkScoreTitle(zeroScore);
    if (displayed != "lead" + juce::String::charToString(0x2400) + "vocal" ||
        ostfstudio::saveRetitledScore(protectedCopy.getFile(), {}, zeroScore, displayed).failed() ||
        protectedCopy.getFile().loadFileAsString() != zeroTitle) return 38;
    auto timed = juce::JSON::parse(fixtures.getChildFile("02-expanded-song.ostf"));
    auto* timeline = timed["timeline"].getDynamicObject();
    timeline->setProperty("duration", 1920);
    timeline->setProperty("tempoChanges", juce::JSON::parse(R"([{"at":0,"bpm":120},{"at":960,"bpm":60}])"));
    timeline->setProperty("keyChanges", juce::JSON::parse(R"([{"id":"key-b","at":960,"key":{"state":"tonal","tonic":{"step":"B","alter":-1},"mode":"major"}}])"));
    auto summarize = [&] {
        const auto json = juce::JSON::toString(timed);
        juce::MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
        return ostfstudio::readOstfPreview(stream, project, &overview).wasOk();
    };
    if (!summarize() || !overview.description.contains("1.500 s") || !overview.description.contains("Bb major  (960")) return 11;
    if (ostfstudio::sdkEffectiveScale(*overview.score, 959) != "A   [0 2 3 5 7 8 10]"
        || ostfstudio::sdkEffectiveScale(*overview.score, 960) != "Bb   [0 2 4 5 7 9 11]") return 47;
    if (!overview.score || ostfstudio::sdkFramePosition(*overview.score, 1920, 48000) != "72000" ||
        ostfstudio::sdkFramePosition(*overview.score, 1, 44100) != "735/32"
        || ostfstudio::sdkExactFrameRange(overview, 1, 960, 44100) != "735/32 - 22050") return 13;
    const std::string rawClock = R"({"format":"OSTF","version":"6.0.0","ppq":480,"timeline":{"tempoChanges":[{"at":0,"bpm":120.123456789}]}})";
    ostfstudio::SdkScoreInspection exactClock;
    exactClock.scoreBytes.assign(rawClock.begin(), rawClock.end());
    if (ostfstudio::sdkExactFrameRange(exactClock, 0, 480, 48000) != "0 - 960000000000000/40041152263") return 13;
    timeline->setProperty("tempoChanges", juce::JSON::parse(R"([{"at":10,"bpm":120}])"));
    if (!summarize() || !overview.description.contains("1920") || overview.description.contains(" s\n")) return 12;
    if (ostfstudio::sdkFramePosition(*overview.score, 1920, 48000) != "Unavailable"
        || ostfstudio::sdkExactFrameRange(overview, 0, 1920, 48000).isNotEmpty()) return 14;

    // A correct ZIP checksum cannot substitute for the Manifest digest of the score or a companion.
    juce::ZipFile baseline(fixtures.getChildFile("03-musical-expression.ostfp"));
    for (const auto* changedPath : {"score.ostf", "expression.json"}) {
        juce::ZipFile::Builder altered;
        for (int i = 0; i < baseline.getNumEntries(); ++i) {
            const auto path = baseline.getEntry(i)->filename;
            std::unique_ptr<juce::InputStream> stream(baseline.createStreamForEntry(i));
            if (path == changedPath) {
                juce::MemoryBlock changed;
                stream->readIntoMemoryBlock(changed);
                if (changed.isEmpty()) return 3;
                changed[0] ^= 1; // Preserve the declared byte length.
                stream = std::make_unique<juce::MemoryInputStream>(changed.getData(), changed.getSize(), true);
            }
            altered.addEntry(std::move(stream), path == "mimetype" ? 0 : 9, path, {});
        }
        juce::MemoryOutputStream packed;
        if (!altered.writeToStream(packed, nullptr)) return 3;
        juce::MemoryInputStream badPackage(packed.getData(), packed.getDataSize(), false);
        overview = {"stale", {42}};
        auto rejected = ostfstudio::readOstfpPreview(badPackage, project, &overview);
        if (rejected.getErrorMessage() != "SDK.INVALID_MANIFEST" || overview.description.isNotEmpty() ||
            !overview.scoreBytes.empty() || project.get() != original) {
            std::cerr << changedPath << " / " << rejected.getErrorMessage() << "\n";
            return 4;
        }
    }
    juce::String bad = R"({"format":"OSTF","version":"6.0.0","ppq":0})";
    juce::MemoryInputStream badScore(bad.toRawUTF8(), bad.getNumBytesAsUTF8(), false);
    if (ostfstudio::readOstfPreview(badScore, project, &overview).wasOk() || overview.description.isNotEmpty() || !overview.scoreBytes.empty()) return 5;
    juce::FileInputStream readOnly(fixtures.getChildFile("03-musical-expression.ostfp"));
    if (ostfstudio::readOstfpPreview(readOnly, project).wasOk() || project.get() != original || project->sourceScore != originalBytes) return 6;
    for (const auto* file : {"04-portable-dsp.ostfp", "portable-dsp.candidate.ostfp"}) {
        const auto error = checkSdkWaveExtraction(fixtures.getChildFile(file));
        if (error) { std::cerr << file << " / WAV extraction " << error << "\n"; return error; }
    }
    return 0;
}

static int checkSdkSavedAudioComp(const juce::File& fixtures, const juce::File& python) {
    using namespace ostfstudio;
    for (const bool withRender : {false, true}) {
        const auto file = fixtures.getChildFile(withRender ? "audio-comp-render.ostfp" : "audio-comps.ostfp");
        juce::FileInputStream input(file);
        const auto original = inspectSdkPackage(input);
        juce::String report;
        juce::Array<juce::var> groups;
        juce::var review;
        if (inspectSdkAudioModel(original, python, report, &groups).failed() || groups.size() != 1
            || !report.contains("MIDI take and clip choice diagnostics   0")
            || inspectSdkAudioComp(original, python, "group", {}, review).failed()
            || bool(review["canRetire"]) || review["previous"].toString() != "comp") return 65;
        juce::TemporaryFile copy(juce::String(".ostfp"));
        const auto dest = copy.getFile();
        if (!dest.replaceWithText("prior output")) return 66;
        auto result = saveSdkEditedCopy(dest, file, original, sdkScoreTitle(original), {}, true, python, {}, {review});
        if (withRender) {
            if (review["references"].size() == 0 || result.wasOk() || dest.loadFileAsString() != "prior output") return 67;
        } else {
            if (result.failed()) { std::cerr << result.getErrorMessage() << "\n"; return 68; }
            juce::FileInputStream saved(dest);
            const auto reopened = inspectSdkPackage(saved);
            if (reopened.score->version != "5.4.0" || reopened.scoreBytes != original.scoreBytes
                || inspectSdkAudioModel(reopened, python, report, &groups).failed() || groups.size() != 1
                || !groups[0]["active"].isVoid()) return 69;
        }
    }
    for (const bool withRender : {false, true}) {
        const auto file = fixtures.getChildFile(withRender ? "audio-comp-render.candidate.ostfp" : "audio-comps.candidate.ostfp");
        const juce::SHA256 sourceHash(file);
        juce::FileInputStream input(file);
        const auto original = inspectSdkPackage(input);
        juce::Array<juce::var> groups;
        juce::String report;
        const auto title = sdkScoreTitle(original);
        const auto target = juce::var(withRender ? "comp" : "alternate-comp");
        if (inspectSdkAudioModel(original, python, report, &groups).failed() || groups.size() != 1
            || groups[0]["choices"].size() != 2 || groups[0]["active"] == target) return 51;
        juce::var review;
        if (inspectSdkAudioComp(original, python, "group", target, review).failed()
            || bool(review["requiresReview"]) || (review["references"].size() != (withRender ? 1 : 0))) return 52;
        if (withRender && review["references"][0]["render"].toString() != "saved-render") return 53;
        juce::TemporaryFile output(juce::String(".ostfp"));
        const auto dest = output.getFile();
        if (!dest.replaceWithText("prior output")) return 54;
        auto stale = review.clone();
        stale.getDynamicObject()->setProperty("digest", "stale");
        if (saveSdkEditedCopy(dest, file, original, title, {}, true, python, {}, {stale}).wasOk()
            || dest.loadFileAsString() != "prior output") return 55;
        if (withRender) {
            if (saveSdkEditedCopy(dest, file, original, title, {}, true, python, {}, {review}).wasOk()
                || dest.loadFileAsString() != "prior output") return 56;
            review.getDynamicObject()->setProperty("retire", true);
        }
        auto saved = saveSdkEditedCopy(dest, file, original, title, {}, true, python, {}, {review});
        if (saved.failed()) { std::cerr << saved.getErrorMessage() << "\n"; return 57; }
        juce::FileInputStream copied(dest);
        const auto updated = inspectSdkPackage(copied);
        if (updated.scoreBytes != original.scoreBytes || juce::SHA256(file) != sourceHash
            || inspectSdkAudioModel(updated, python, report, &groups).failed() || groups.size() != 1
            || groups[0]["active"] != target) return 58;
        if (withRender) {
            bool restored = false;
            for (const auto& member : updated.package->members)
                if (member.path.starts_with("history/") && member.path.ends_with(".ostfp"))
                    restored |= updated.package->readMember(member.path, 64 << 20).copyBytes() == original.package->original.copyBytes();
            if (!restored) return 62;
        }
        if (!withRender) {
            juce::var point;
            if (inspectSdkAudioVisit(updated, python, "linear", "second", point, "120").failed()
                || int(point["sourceTick"]) != 920 || point["gates"].size() != 1
                || point["gates"][0]["id"].toString() != "n2.split"
                || inspectSdkAudioVisit(updated, python, "linear", "second", point, "240").wasOk()) return 70;
            for (const auto* visit : {"first", "second", "third"}) {
                juce::var info;
                if (inspectSdkAudioVisit(updated, python, "linear", visit, info).failed() || info["groups"].size() != 1) return 63;
                const auto row = info["groups"][0];
                const auto id = std::string_view(visit);
                if (row["source"].toString() != (id == "second" ? "saved" : "visit")
                    || (id == "first" && !row["comp"].isVoid())
                    || (id == "second" && row["comp"] != target)
                    || (id == "third" && row["comp"].toString() != "comp")) return 64;
            }
            juce::var clear;
            if (inspectSdkAudioComp(updated, python, "group", {}, clear).failed() || clear["previous"] != target) return 59;
            juce::TemporaryFile cleared(juce::String(".ostfp"));
            if (saveSdkEditedCopy(cleared.getFile(), dest, updated, title, {}, true, python, {}, {clear}).failed()) return 60;
            juce::FileInputStream clearedInput(cleared.getFile());
            if (inspectSdkAudioModel(inspectSdkPackage(clearedInput), python, report, &groups).failed()
                || groups.size() != 1 || !groups[0]["active"].isVoid()) return 61;
        }
    }
    return 0;
}

static int checkSdkEntryMidi(const juce::File& file, const juce::File& python) {
    using namespace ostfstudio;
    juce::FileInputStream input(file);
    const auto package = inspectSdkPackage(input);
    juce::var report;
    const auto status = inspectSdkAudioVisit(package, python, "linear", "second", report, "0");
    if (status.failed()) { std::cerr << status.getErrorMessage() << "\n"; return 1; }
    juce::MidiBuffer setup;
    const auto bus = report["midiEntry"]["buses"][0];
    if (bus["bus"].toString() != "keys" || buildSdkEntryMidi(bus, setup).failed() || setup.getNumEvents() != 5) return 2;
    juce::TemporaryFile saved(juce::String(".mid"));
    if (saveSdkEntryMidi(setup, saved.getFile()).failed()) return 3;
    juce::FileInputStream stream(saved.getFile());
    juce::MidiFile smf;
    if (!smf.readFrom(stream) || smf.getNumTracks() != 1) return 4;
    const auto* track = smf.getTrack(0);
    const juce::MidiMessage expected[]{juce::MidiMessage::controllerEvent(3, 0, 2), juce::MidiMessage::controllerEvent(3, 32, 7),
        juce::MidiMessage::programChange(3, 19), juce::MidiMessage::controllerEvent(3, 0, 5), juce::MidiMessage::pitchWheel(3, 12345)};
    if (track->getNumEvents() != 6 || !track->getEventPointer(5)->message.isEndOfTrackMetaEvent()) return 5;
    for (int i = 0; i < 5; ++i) {
        const auto& event = track->getEventPointer(i)->message;
        if (event.getTimeStamp() != 0 || event.getRawDataSize() != expected[i].getRawDataSize()
            || std::memcmp(event.getRawData(), expected[i].getRawData(), size_t(event.getRawDataSize())) != 0) return 6;
    }
    if (inspectSdkAudioVisit(package, python, "linear", "second", report, "120").failed()
        || buildSdkEntryMidi(report["midiEntry"]["buses"][0], setup).wasOk() || setup.getNumEvents() != 5) return 7;
    const auto& event = report["midiEvents"][0];
    if (int(report["midiCount"]) != 1 || report["midiEvents"].size() != 1
        || event["id"].toString() != "expression-later" || event["status"].toString() != "untargeted"
        || event["track"].toString().isEmpty() || event["clip"].toString().isEmpty() || !event["target"].isVoid()) return 8;
    const auto earlier = report["midiEntry"]["earlier"];
    if (earlier.size() != 1 || earlier[0]["event"] != "earlier" || int(earlier[0]["tick"]) != 799
        || earlier[0]["bus"] != "keys" || int(earlier[0]["channel"]) != 3 || earlier[0]["route"] != "resolved") return 9;
    const auto lanes = report["automation"], routes = report["routes"];
    if (lanes.size() != 2 || lanes[0]["parameter"] != "gainDb" || double(lanes[0]["value"]) != -11.5
        || lanes[0]["source"] != "linear" || !lanes[1]["value"].isBool() || bool(lanes[1]["value"])
        || lanes[1]["source"] != "held" || routes.size() != 3 || routes[0]["gate"] != "passes"
        || routes[1]["kind"] != "send" || routes[1]["gate"] != "disabled") return 10;
    return 0;
}

static int checkSdkTakeAndClip(const juce::File& fixtures, const juce::File& python) {
    using namespace ostfstudio;
    const auto fixture = fixtures.getChildFile("midi-take-selection.candidate.ostf");
    const auto original = fixture.loadFileAsString();
    for (const auto* version : {"5.4.0", "6.0.0"}) {
        auto source = juce::JSON::parse(original);
        source.getDynamicObject()->setProperty("version", version);
        auto track = source["tracks"][0];
        track.getDynamicObject()->setProperty("midi", juce::JSON::parse(R"({"mode":"multiChannel"})"));
        auto* tracks = source["tracks"].getArray();
        tracks->add(juce::JSON::parse(R"({"id":"other","name":"Other track","trackType":"melodic","clips":[]})"));
        source["harmony"].getDynamicObject()->setProperty("scales", juce::JSON::parse(R"([
            {"id":"shared","start":0,"duration":960,"tonic":{"step":"C","alter":0},"intervals":[0,2,4,5,7,9,11],
             "targets":[{"type":"track","id":"other"},{"type":"clip","id":"recording"}]},
            {"id":"other-only","start":0,"duration":960,"tonic":{"step":"D","alter":0},"intervals":[0,2,3,5,7,9,10],
             "targets":[{"type":"track","id":"other"}]}])"));
        auto clip = track["clips"][0];
        auto note = clip["notes"][0];
        note.getDynamicObject()->setProperty("releaseVelocity", 53);
        note.getDynamicObject()->setProperty("channel", 3);
        clip.getDynamicObject()->setProperty("midiEvents", juce::JSON::parse(
            R"([{"id":"expression","start":120,"type":"controlChange","channel":3,"controller":11,"value":84}])"));
        const auto inspect = [&] {
            const auto text = juce::JSON::toString(source);
            return inspectSdkScore(juce::MemoryBlock(text.toRawUTF8(), text.getNumBytesAsUTF8()));
        };
        const auto doc = inspect();
        juce::String report;
        auto status = inspectSdkMidiTakes(doc, python, report);
        if (status.failed() || !report.contains("MIDI take and clip choice diagnostics   0")
            || report.contains("Candidate migration blockers") != (juce::String(version) == "5.4.0")) {
            std::cerr << status.getErrorMessage() << report; return 91;
        }
        SdkRangeQuery query;
        query.kind = "frames";
        query.end = doc.score->ppq;
        if (inspectSdkRange(doc, python, query, report).failed() || !report.contains("24000/1")) return 107;
        if (doc.score->version == "6.0.0") {
            query.kind = "midi";
            query.track = track["id"].toString();
            query.clip = clip["id"].toString();
            query.start = 120;
            query.end = 121;
            status = inspectSdkRange(doc, python, query, report);
            if (status.failed() || !report.contains("controller=11") || !report.contains("value=84")) {
                std::cerr << status.getErrorMessage() << report; return 108;
            }
        }
        juce::TemporaryFile copy(juce::String(".ostf"));
        const auto dest = copy.getFile();
        if (!dest.replaceWithText("existing") || saveSdkClipCopy(dest, fixture, doc, 0, 1).wasOk()
            || dest.loadFileAsString() != "existing" || saveSdkClipCopy(dest, dest, doc, 0, 0).wasOk()) return 92;
        status = saveSdkClipCopy(dest, fixture, doc, 0, 0);
        if (status.failed()) { std::cerr << status.getErrorMessage(); return 93; }
        const auto saved = juce::JSON::parse(dest);
        const auto savedClip = saved["tracks"][0]["clips"][0];
        juce::FileInputStream stream(dest);
        std::unique_ptr<OstfpPreview> editable;
        if (saved["version"] != "5.2.0" || saved.hasProperty("takeGroups") || saved["tracks"].size() != 1
            || savedClip["id"] != "recording" || savedClip.getProperty("enabled", true) != juce::var(true)
            || juce::JSON::toString(savedClip["notes"]) != juce::JSON::toString(clip["notes"])
            || juce::JSON::toString(savedClip["midiEvents"]) != juce::JSON::toString(clip["midiEvents"])
            || saved["ppq"] != source["ppq"] || savedClip["duration"] != clip["duration"]
            || saved["harmony"]["scales"].size() != 1 || saved["harmony"]["scales"][0]["targets"].size() != 1
            || saved["harmony"]["scales"][0]["targets"][0]["id"] != "recording"
            || readOstfPreview(stream, editable).failed() || !editable) return 94;
        // The destination already contains a clip with the same IDs and a different timebase.
        auto arrangement = saved.clone();
        arrangement.getDynamicObject()->setProperty("ppq", 480);
        arrangement["song"].getDynamicObject()->setProperty("title", "Unsaved rehearsal");
        const auto text = juce::JSON::toString(arrangement);
        juce::MemoryInputStream destinationInput(text.toRawUTF8(), text.getNumBytesAsUTF8(), false);
        if (readOstfPreview(destinationInput, editable).failed()) return 101;
        const auto originalScore = editable->sourceScore;
        juce::MemoryBlock before;
        if (placeSdkClip(doc, 0, 0, *editable, 0, 0, before).wasOk()
            || editable->sourceScore != originalScore || !before.isEmpty()) return 102;
        status = placeSdkClip(doc, 0, 0, *editable, 0, 960, before);
        if (status.failed()) { std::cerr << status.getErrorMessage(); return 103; }
        const auto after = editable->sourceScore;
        const auto placedScore = juce::JSON::parse(after.toString());
        const auto placed = placedScore["tracks"][0]["clips"][1];
        if (before != originalScore || placedScore["song"]["title"] != "Unsaved rehearsal"
            || placed["id"] == savedClip["id"] || placed["notes"][0]["id"] == note["id"]
            || int(placed["start"]) != 960 || int(placed["duration"]) != 480
            || int(placed["midiEvents"][0]["start"]) != 60 || int(placed["midiEvents"][0]["value"]) != 84
            || int(placed["notes"][0]["duration"]) * 2 != int(note["duration"])
            || editable->restoreNoteScore(before).failed() || editable->sourceScore != originalScore
            || editable->restoreNoteScore(after).failed() || editable->sourceScore != after) return 104;
        clip["midiEvents"][0].getDynamicObject()->setProperty("start", 121);
        juce::MemoryBlock rejected;
        if (placeSdkClip(inspect(), 0, 0, *editable, 0, 1440, rejected).wasOk()
            || !rejected.isEmpty() || editable->sourceScore != after) return 105;
        source["takeGroups"][0].getDynamicObject()->setProperty("activeCompId", "missing");
        status = inspectSdkMidiTakes(inspect(), python, report);
        if (status.failed() || !report.contains("unresolved-active-comp   /takeGroups/0/activeCompId")) {
            std::cerr << status.getErrorMessage() << report; return 95;
        }
    }
    return 0;
}

static int checkSdkAudioEdits(const juce::File& fixtures, const juce::File& python) {
    using namespace ostfstudio;
    for (const bool region : {false, true}) {
        const auto file = fixtures.getChildFile(region ? "native-regions.ostfp" : "visit-selection.ostfp");
        juce::FileInputStream input(file);
        const auto original = inspectSdkPackage(input);
        juce::String report;
        juce::Array<juce::var> groups, regions;
        const auto status = inspectSdkAudioModel(original, python, report, &groups, &regions);
        if (status.failed() || !report.contains("PPQ 960")
            || !report.contains("preserve   ready   exact-original-bytes")
            || !report.contains("edit   requires-check")
            || (region ? regions.size() != 2 : groups.size() != 1 || !bool(groups[0]["visitEdits"]))) {
            std::cerr << status.getErrorMessage() << report;
            return 101;
        }
        if (!region) {
            SdkRangeQuery point;
            point.kind = "planFrame";
            point.plan = "fade-plan";
            point.rate = 44100;
            point.frame = 1;
            if (inspectSdkRange(original, python, point, report).failed()
                || !report.contains("fade-cut   512/11025")) return 111;
            point.region = "take-region";
            if (inspectSdkRange(original, python, point, report).failed()
                || !report.contains("take-region / native") || !report.endsWith("1/1")) return 112;
            point.kind = "sourceFrame";
            point.frame = 10000;
            if (inspectSdkRange(original, python, point, report).failed()
                || !report.contains("No source frame at this position.")) return 113;
        }
        const auto choice = juce::JSON::parse(region ? R"({"mode":"move","tick":240})"
            : R"({"plan":"fade-plan","visit":"fade-repeat","mode":"override","value":null})");
        juce::var review;
        if (inspectSdkAudioComp(original, python, region ? "room-region" : "room-group", choice, review).failed()) return 102;
        juce::TemporaryFile copy(juce::String(".ostfp"));
        const auto dest = copy.getFile();
        const auto saved = saveSdkEditedCopy(dest, file, original, sdkScoreTitle(original), {}, true, python, {}, {review});
        if (saved.failed()) { std::cerr << saved.getErrorMessage(); return 103; }
        juce::FileInputStream stream(dest);
        const auto reopened = inspectSdkPackage(stream);
        if (original.scoreBytes != reopened.scoreBytes || juce::SHA256(dest).toHexString() != review["resultDigest"].toString())
            return 104;
        if (region) {
            if (inspectSdkAudioModel(reopened, python, report, &groups, &regions).failed()
                || !std::any_of(regions.begin(), regions.end(), [](const auto& r) {
                    return r["id"].toString() == "room-region" && int(r["tick"]) == 240 && int(r["start"]) == 2;
                })) return 105;
        } else {
            juce::var visit;
            if (inspectSdkAudioVisit(reopened, python, "fade-plan", "fade-repeat", visit).failed()
                || visit["groups"][0]["source"].toString() != "visit" || !visit["groups"][0]["comp"].isVoid()) return 106;
        }
    }
    return 0;
}

static int checkSdkWriter(const juce::File& root, const juce::File& python) {
    using namespace ostfstudio;
    const auto fixtures = root.getChildFile("tests/fixtures/sdk");
    if (const int error = checkSdkTakeAndClip(fixtures, python)) return error;
    if (const int error = checkSdkSavedAudioComp(fixtures, python)) return error;
    if (const int error = checkSdkAudioEdits(fixtures, python)) return error;
    const auto standalone = fixtures.getChildFile("02-expanded-song.ostf");
    juce::MemoryBlock raw;
    if (!standalone.loadFileAsData(raw)) return 90;
    const auto score = inspectSdkScore(raw);
    juce::TemporaryFile projectFromScore(juce::String(".ostfp"));
    const auto destination = projectFromScore.getFile();
    for (const auto& title : {sdkScoreTitle(score), juce::String("Rehearsal score")}) {
        const auto result = saveSdkEditedCopy(destination, standalone, score, title, {}, true, python);
        if (result.failed()) { std::cerr << result.getErrorMessage(); return 91; }
        juce::FileInputStream stream(destination);
        const auto contents = inspectSdkPackage(stream);
        if (contents.score->version != "5.4.0" || sdkScoreTitle(contents) != title
            || (title == sdkScoreTitle(score) && contents.scoreBytes != score.scoreBytes)) return 92;
    }
    const auto candidateFile = fixtures.getChildFile("portable-dsp.candidate.ostf");
    juce::MemoryBlock candidateBytes;
    if (!candidateFile.loadFileAsData(candidateBytes)) return 93;
    const auto candidateScore = inspectSdkScore(candidateBytes);
    if (saveSdkEditedCopy(destination, candidateFile, candidateScore, sdkScoreTitle(candidateScore), {}, true, python).failed()
        || juce::SHA256(standalone) != juce::SHA256(raw) || juce::SHA256(candidateFile) != juce::SHA256(candidateBytes)) return 94;
    {
        juce::FileInputStream stream(destination);
        const auto reopened = inspectSdkPackage(stream);
        if (reopened.score->version != "6.0.0" || reopened.scoreBytes != candidateScore.scoreBytes) return 95;
    }
    const auto baseline = fixtures.getChildFile("03-musical-expression.ostfp");
    juce::FileInputStream original(baseline);
    const auto protectedPackage = inspectSdkPackage(original);
    juce::FileInputStream scoreOnly(fixtures.getChildFile("direct-clips.ostfp"));
    juce::String noProduction;
    if (inspectSdkAudioModel(inspectSdkPackage(scoreOnly), python, noProduction).failed()
        || !noProduction.contains("No production document")
        || !noProduction.contains("OSTF Tools edit scope  No companion review required")) return 48;
    juce::String expressionReview;
    if (inspectSdkAudioModel(protectedPackage, python, expressionReview).failed()
        || !expressionReview.contains("expression.json  (expression)  expression-state")) return 71;
    const auto broken = changedSdkCompanion(fixtures.getChildFile("04-portable-dsp.ostfp"), "production.json", "{",
        R"({"audioTakeGroups":[{"id":"a","channelId":"source","startTick":0,"durationTicks":960,"takes":[{"id":"t","kind":"take","audioRegionIds":["source-region"]}],"comps":[],"activeCompId":"missing"}],)");
    juce::MemoryInputStream brokenInput(broken, false);
    const auto brokenDoc = inspectSdkPackage(brokenInput);
    juce::String issue;
    const auto checked = inspectSdkAudioModel(brokenDoc, python, issue);
    if (checked.failed() || !issue.contains("missing-active-comp") || !issue.contains("production.json/audioTakeGroups/0/activeCompId")) {
        std::cerr << checked.getErrorMessage() << " / " << issue << "\n";
        return 46;
    }
    for (const auto* name : {"04-portable-dsp.ostfp", "portable-dsp.candidate.ostfp"}) {
        const auto file = fixtures.getChildFile(name);
        const juce::SHA256 before(file);
        juce::FileInputStream input(file);
        const auto doc = inspectSdkPackage(input);
        juce::String report;
        const auto status = inspectSdkAudioModel(doc, python, report);
        if (status.failed() || !report.contains(file.getFileName().contains("candidate") ? "candidate-audio-model" : "ostfp-5.4-audio-model")
            || !report.contains("Diagnostics  0") || !report.contains("Package validation diagnostics   0")
            || !report.contains("source   #1   fx   effect")
            || juce::SHA256(file) != before) {
            std::cerr << status.getErrorMessage() << " / " << report << "\n";
            return 44;
        }
    }
    const auto fallback = fixtures.getChildFile("05-dsp-fallback.ostfp");
    juce::FileInputStream fallbackInput(fallback);
    juce::String fallbackReport;
    if (inspectSdkAudioModel(inspectSdkPackage(fallbackInput), python, fallbackReport).failed()
        || !fallbackReport.contains("portable-alternative -> retained-audio")
        || !fallbackReport.contains("unassessed / authored-fixture") || !fallbackReport.contains("Saved regions  1")) {
        std::cerr << fallbackReport;
        return 77;
    }
    juce::TemporaryFile projectCopy(juce::String(".ostfp")), scoreCopy(juce::String(".ostf"));
    const auto copy = projectCopy.getFile();
    const auto title = juce::String::fromUTF8("New ") + juce::String::charToString(0x97f3);
    const auto sourceTitle = sdkScoreTitle(protectedPackage);
    auto result = saveSdkEditedCopy(copy, baseline, protectedPackage, sourceTitle, {}, true, {});
    juce::MemoryBlock a, b;
    if (result.failed() || !baseline.loadFileAsData(a) || !copy.loadFileAsData(b) || a != b) return 1;
    if (saveSdkEditedCopy(baseline, baseline, protectedPackage, sourceTitle, {}, true, {}).wasOk()) return 2;
    const auto refused = saveSdkEditedCopy(copy, baseline, protectedPackage, title, {}, true, python);
    b.reset();
    if (!refused.getErrorMessage().contains("SDK.UNSUPPORTED_FORMAT") || !copy.loadFileAsData(b) || a != b) {
        std::cerr << "Expression package refusal: " << refused.getErrorMessage() << '\n';
        return 3;
    }

    const auto firstVelocity = [](const auto& inspected) { return inspected.score->tracks.at(0).clips.at(0).notes.at(0).velocity; };
    const auto& track = protectedPackage.score->tracks.at(0);
    const auto& clip = track.clips.at(0);
    const auto& note = clip.notes.at(0);
    SdkVelocityEdit edit{track.id, clip.id, note.id, note.velocity, 103};
    result = saveSdkEditedCopy(scoreCopy.getFile(), baseline, protectedPackage, title, {edit}, false, python);
    if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 4; }
    a.reset();
    if (!scoreCopy.getFile().loadFileAsData(a) || firstVelocity(inspectSdkScore(a)) != 103) return 5;
    // The expected standalone bytes are the score member from the TypeScript SDK's edited project.
    if (juce::SHA256(a).toHexString() != "4d7775eb4832586c1d4a4102bb8363831d9054fc79bf765006aad8e92b48913b") return 16;
    edit.before = 1;
    b.reset();
    if (saveSdkEditedCopy(scoreCopy.getFile(), baseline, protectedPackage, title, {edit}, false, python).wasOk()
        || !scoreCopy.getFile().loadFileAsData(b) || a != b) return 6;
    edit.before = note.velocity;

    const auto scoreOnlyPackage = fixtures.getChildFile("direct-clips.ostfp");
    juce::FileInputStream input(scoreOnlyPackage);
    const auto editable = inspectSdkPackage(input);
    result = saveSdkEditedCopy(copy, scoreOnlyPackage, editable, title, {edit}, true, python);
    if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 8; }
    if (juce::SHA256(copy).toHexString() != "c6f8dd963654721d0cec9eb895f438eac34fed0388ecc5896e95ee4b26f12082") return 17;
    {
        juce::FileInputStream saved(copy);
        const auto checked = inspectSdkPackage(saved);
        if (sdkScoreTitle(checked) != title || firstVelocity(checked) != 103 || firstVelocity(editable) != note.velocity) return 9;
    }
    const auto& inherited = clip.notes.at(2);
    const auto& second = track.clips.at(1);
    const auto& explicitNote = second.notes.at(0);
    if (inherited.velocity || !explicitNote.velocity) return 18;
    std::vector<SdkVelocityEdit> batch{{track.id, clip.id, inherited.id, {}, 104},
                                      {track.id, second.id, explicitNote.id, explicitNote.velocity, 108}};
    result = saveSdkEditedCopy(copy, scoreOnlyPackage, editable, sourceTitle, batch, true, python);
    if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 19; }
    {
        juce::FileInputStream saved(copy);
        const auto checked = inspectSdkPackage(saved);
        const auto& clips = checked.score->tracks.at(0).clips;
        if (clips.at(0).notes.at(2).velocity != 104 || clips.at(1).notes.at(0).velocity != 108
            || clips.at(0).notes.at(0).velocity != note.velocity) return 20;
    }
    const auto previousCopy = juce::SHA256(copy);
    batch.back().before = 1;
    if (saveSdkEditedCopy(copy, scoreOnlyPackage, editable, sourceTitle, batch, true, python).wasOk()
        || juce::SHA256(copy) != previousCopy) return 21;

    const auto candidate = fixtures.getChildFile("portable-dsp.candidate.ostfp");
    juce::FileInputStream candidateStream(candidate);
    const auto inspected = inspectSdkPackage(candidateStream);
    result = saveSdkEditedCopy(copy, candidate, inspected, title, {}, true, python);
    if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 10; }
    juce::FileInputStream output(copy);
    const auto reopened = inspectSdkPackage(output);
    if (sdkScoreTitle(reopened) != title || reopened.waveAssets.size() != 1
        || reopened.waveAssets.front().readVerifiedBytes() != inspected.waveAssets.front().readVerifiedBytes()) return 11;
    // Independent public TypeScript replaceCandidateScoreTitle result for this complete package.
    if (juce::SHA256(copy).toHexString() != "2f0d7c34fa117d7c3909f7d707f00864aca549281bef2220d9827db6b0ca1dc4") return 14;
    juce::ZipFile before(candidate), after(copy);
    if (before.getNumEntries() != after.getNumEntries()) return 12;
    for (const auto* path : {"history/source.ostfp", "resources/two-tap.f64le", "assets/source.wav"}) {
        std::unique_ptr<juce::InputStream> oldData(before.createStreamForEntry(before.getIndexOfFileName(path)));
        std::unique_ptr<juce::InputStream> newData(after.createStreamForEntry(after.getIndexOfFileName(path)));
        if (!oldData || !newData || juce::SHA256(*oldData) != juce::SHA256(*newData)) return 13;
    }
    return 0;
}
int main(int argc, char** argv) {
    if (argc == 7 && std::string_view(argv[1]) == "--sdk-subtitle") {
        using namespace ostfstudio;
        const juce::File source(argv[2]), python(argv[3]), dest(argv[4]);
        const bool packaged = source.hasFileExtension("ostfp");
        juce::FileInputStream stream(source);
        juce::MemoryBlock bytes;
        if (!packaged && !source.loadFileAsData(bytes)) return 1;
        const auto inspected = packaged ? inspectSdkPackage(stream) : inspectSdkScore(bytes);
        const auto status = saveSdkEditedCopy(dest, source, inspected, juce::String::fromUTF8(argv[5]), {}, packaged, python, {}, {},
                                              SdkScoreCopyFormat::original, juce::String::fromUTF8(argv[6]));
        if (status.failed()) std::cerr << status.getErrorMessage();
        return status.failed() ? 1 : 0;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "--sdk-performance") {
        using namespace ostfstudio;
        try {
            const juce::File source(argv[2]), python(argv[3]);
            juce::FileInputStream input(source);
            const std::string_view action(argv[4]);
            juce::var report;
            if (action == "diagnose-rejected" && argc == 5) {
                SdkScoreInspection rejected;
                std::unique_ptr<OstfpPreview> loaded;
                const auto opening = readOstfpPreview(input, loaded, &rejected);
                if (opening.getErrorMessage() != "SDK.INVALID_MANIFEST" || loaded || rejected.package || rejected.score)
                    return 1;
                const auto diagnosis = inspectRejectedSdkPackage(rejected, python, report);
                if (diagnosis.failed()) { std::cerr << diagnosis.getErrorMessage(); return 1; }
                report.getDynamicObject()->setProperty("summary", formatSdkPackageReadiness(report));
                std::cout << juce::JSON::toString(report);
                return 0;
            }
            const auto project = inspectSdkPackage(input);
            auto status = juce::Result::fail("Invalid arguments");
            if (action == "assess-native-restore" && argc >= 6 && (argc - 6) % 2 == 0) {
                SdkReadinessFiles supplied;
                for (int index = 6; index < argc; index += 2)
                    supplied.emplace_back(juce::String::fromUTF8(argv[index]), juce::File(argv[index + 1]));
                status = assessSdkNativeRestore(project, python, supplied, juce::JSON::parse(juce::File(argv[5])), report);
            }
            if (action == "catalog" && argc == 5) status = sdkPerformanceCatalog(project, python, report);
            if (action == "session-parts" && argc == 5) status = readSdkSessionParts(project, python, report);
            if (action == "claims" && argc == 5) status = sdkPerformanceCatalog(project, python, report, true);
            if (action == "package-readiness" && (argc - 5) % 2 == 0) {
                SdkReadinessFiles supplied;
                for (int index = 5; index < argc; index += 2)
                    supplied.emplace_back(juce::String::fromUTF8(argv[index]), juce::File(argv[index + 1]));
                status = inspectSdkPackageReadiness(project, python, report, supplied);
                if (status.wasOk()) report.getDynamicObject()->setProperty("summary", formatSdkPackageReadiness(report));
            }
            if (action == "save-reviewed-fallback" && argc >= 7 && (argc - 7) % 2 == 0) {
                SdkReadinessFiles supplied;
                for (int index = 7; index < argc; index += 2)
                    supplied.emplace_back(juce::String::fromUTF8(argv[index]), juce::File(argv[index + 1]));
                status = saveSdkReviewedFallbackWave(project, python, juce::String::fromUTF8(argv[5]), source,
                                                     juce::File(argv[6]), supplied);
            }
            if (action == "audio-model" && argc == 5) {
                juce::String model;
                status = inspectSdkAudioModel(project, python, model);
                report = new juce::DynamicObject();
                report.getDynamicObject()->setProperty("summary", model);
            }
            if (action == "compare-fallback" && argc == 7)
                status = compareSdkFallbackWave(project, python, argv[5], juce::File(argv[6]), report);
            if (action == "save-fallback" && argc == 7)
                status = saveSdkFallbackWave(project, python, argv[5], source, juce::File(argv[6]));
            if (action == "external" && argc == 7) {
                juce::FileInputStream opened(source);
                SdkScoreInspection overview;
                std::unique_ptr<OstfpPreview> song;
                if (readOstfpPreview(opened, song, &overview).failed() || !overview.hasExternalAssets) return 2;
                status = checkSdkExternalAsset(overview, python, argv[5], juce::File(argv[6]), report);
            }
            if (action == "pcm" && argc >= 7) {
                juce::Array<juce::File> inputs;
                for (int i = 6; i < argc; ++i) inputs.add(juce::File(argv[i]));
                status = sdkPcmEvidence(project, python, juce::JSON::parse(juce::File(argv[5])), inputs, report);
            }
            if (action == "save-audit" && argc >= 7) {
                juce::Array<juce::File> inputs{source, juce::File(argv[5])};
                for (int i = 7; i < argc; ++i) inputs.add(juce::File(argv[i]));
                status = saveSdkPcmAudit(juce::JSON::parse(juce::File(argv[5])), juce::File(argv[6]), inputs);
            }
            if (action == "interpret" && argc == 6) status = reviewSdkExpressionVelocity(project, python, argv[5], report);
            if (action == "place-interpretation" && argc == 8) {
                std::shared_ptr<const SdkScoreInspection> clip;
                status = reviewSdkExpressionVelocity(project, python, argv[5], report, &clip);
                if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
                if (!clip) { std::cout << juce::JSON::toString(report); return 0; }
                juce::FileInputStream arrangement{juce::File(argv[6])};
                std::unique_ptr<OstfpPreview> song;
                if (readOstfPreview(arrangement, song).failed()) return 2;
                const auto original = song->sourceScore;
                const auto at = song->playbackEndTick();
                juce::MemoryBlock before;
                // The example targets the first clip. The UI separately limits the picker by both bound IDs.
                status = placeSdkClip(*clip, 0, 0, *song, 0, at, before);
                if (status.wasOk()) {
                    const auto after = song->sourceScore;
                    if (before != original || song->restoreNoteScore(before).failed() || song->sourceScore != original
                        || song->restoreNoteScore(after).failed() || song->sourceScore != after) return 3;
                    juce::MemoryOutputStream saved;
                    status = writeOstfPreview(*song, saved);
                    if (status.wasOk() && !juce::File(argv[7]).replaceWithData(saved.getData(), saved.getDataSize())) return 4;
                }
            }
            if (action == "verify" && argc == 7) status = saveSdkEqualityReport(project, python, argv[5], source, juce::File(argv[6]), report);
            if (action == "sample" && argc == 7) status = sampleSdkExpression(project, python, argv[5], argv[6], report);
            if (action == "render" && (argc == 9 || argc == 11)) status = renderSdkDspWave(project, python, argv[5], source,
                juce::File(argv[6]), juce::File(argv[7]), std::string_view(argv[8]) == "tail",
                argc == 11 ? SdkDspSidechain{juce::String(argv[9]), juce::File(argv[10])} : SdkDspSidechain{});
            if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
            if (report.isObject()) std::cout << juce::JSON::toString(report);
            return 0;
        } catch (const std::exception& e) { std::cerr << e.what(); return 1; }
    }
    if (argc >= 9 && argc <= 14 && std::string_view(argv[1]) == "--sdk-generation-job") {
        ostfstudio::SdkGenerationJob job{juce::File(argv[6]), juce::File(argv[7]), argv[8], argv[5]};
        const bool compare = std::string_view(argv[4]) == "compare-edits";
        if ((compare && argc < 12) || (!compare && argc > 12)) return 2;
        if (compare) job.editedProject = juce::File(argv[11]);
        const bool save = argc >= (compare ? 13 : 12);
        juce::var report;
        const auto message = argc >= 10 ? juce::File(argv[9]) : juce::File{};
        const auto candidate = argc >= 11 ? juce::File(argv[10]) : juce::File{};
        ostfstudio::SdkExchangeFile output;
        auto status = ostfstudio::runSdkGenerationJob(juce::File(argv[2]), juce::File(argv[3]), job, argv[4],
            message, candidate, report, save ? &output : nullptr);
        if (status.wasOk() && save) {
            // Simulate the edited file's contents changing while the Save dialog is open.
            if (argc == 14) job.editedProject = juce::File(argv[13]);
            status = ostfstudio::saveSdkGenerationOutput(output, juce::File(argv[compare ? 12 : 11]), job, message, candidate);
        }
        if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
        std::cout << juce::JSON::toString(report);
        return 0;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "--sdk-provider") {
        const juce::File python(argv[2]);
        juce::Array<juce::File> files;
        juce::String endpoint;
        if (argc == 4) endpoint = argv[3];
        else if (argc == 5 || argc == 8) files = {juce::File(argv[3]), juce::File(argv[4])};
        else return 2;
        ostfstudio::SdkProviderCatalogue catalogue;
        auto status = ostfstudio::discoverSdkProvider(python, endpoint, files, catalogue);
        juce::var report = catalogue.report;
        if (status.wasOk() && argc == 8)
            status = ostfstudio::compareSdkProviderOffer(python, catalogue, juce::File(argv[5]), juce::File(argv[6]), argv[7], report);
        if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
        std::cout << juce::JSON::toString(report);
        return 0;
    }
    const bool localReview = argc >= 9 && std::string_view(argv[1]) == "--sdk-review-exchange";
    if (argc >= 9 && (localReview || std::string_view(argv[1]) == "--sdk-exchange" || std::string_view(argv[1]) == "--sdk-snapshot-exchange")) {
        const juce::File source(argv[2]), python(argv[3]), destination(argv[5]);
        try {
            ostfstudio::SdkScoreInspection project;
            juce::MemoryBlock inventory;
            const bool packaged = source.hasFileExtension("ostfp");
            if (packaged) {
                juce::FileInputStream input(source);
                project = ostfstudio::inspectSdkPackage(input);
            } else if (!source.loadFileAsData(inventory)) return 2;
            juce::Array<juce::File> files;
            for (int i = 9; i < argc; ++i) files.add(juce::File(argv[i]));
            ostfstudio::SdkExchangeFile result;
            auto status = ostfstudio::prepareSdkExchange(packaged ? &project : nullptr, inventory, python,
                argv[4], argv[6], std::stoi(argv[7]), std::stoi(argv[8]), files, result,
                std::string_view(argv[1]) == "--sdk-snapshot-exchange", localReview ? juce::File(argv[6]) : juce::File{});
            if (localReview && status.wasOk()) {
                std::cout << result.report["review"].toString();
                if (destination == source) return 0;
                result.bytes = result.statusReplyBytes();
                if (result.bytes.getSize() == 0) return 0;
            }
            if (status.wasOk()) status = ostfstudio::saveSdkExchange(result, destination, source, files);
            if (status.wasOk()) return 0;
            std::cerr << status.getErrorMessage();
        } catch (const std::exception& e) { std::cerr << e.what(); }
        return 1;
    }
    if (argc == 6 && (std::string_view(argv[1]) == "--sdk-document" || std::string_view(argv[1]) == "--sdk-original")) {
        const juce::File source(argv[2]);
        try {
            juce::FileInputStream input(source);
            const auto inspected = ostfstudio::inspectSdkPackage(input);
            const auto save = std::string_view(argv[1]) == "--sdk-original" ? ostfstudio::saveSdkInterchangeOriginal : ostfstudio::saveSdkCompanionCopy;
            auto result = save(juce::File(argv[4]), source, inspected, juce::File(argv[3]), argv[5]);
            if (result.wasOk()) return 0;
            std::cerr << result.getErrorMessage();
        } catch (const std::exception& error) { std::cerr << error.what(); }
        return 1;
    }
    if ((argc == 4 || argc == 6) && std::string_view(argv[1]) == "--sdk-history") {
        const juce::File source(argv[2]), python(argv[3]);
        try {
            juce::FileInputStream input(source);
            const auto inspected = ostfstudio::inspectSdkPackage(input);
            juce::var report;
            auto status = ostfstudio::inspectSdkProjectHistory(inspected, python, report);
            if (argc == 4 && status.wasOk()) std::cout << juce::JSON::toString(report);
            if (argc == 6 && status.wasOk()) {
                const juce::String action(argv[5]);
                std::optional<int> index;
                if (action != "checkpoint" && action != "reissue") {
                    if (!action.containsOnly("0123456789")) return 2;
                    index = action.getIntValue();
                }
                status = ostfstudio::saveSdkHistoryCopy(juce::File(argv[4]), source, inspected, python, index, action == "reissue");
            }
            if (status.wasOk()) return 0;
            std::cerr << status.getErrorMessage();
        } catch (const std::exception& error) { std::cerr << error.what(); }
        return 1;
    }
    if (argc == 4 && std::string_view(argv[1]) == "--edit-first-note") {
        juce::FileInputStream input{juce::File(argv[2])};
        std::unique_ptr<ostfstudio::OstfpPreview> project;
        auto result = ostfstudio::readOstfPreview(input, project);
        if (result.failed() || project->pitchedNotes.empty() || project->pitchedNotes.front().empty()) return 1;
        auto note = project->pitchedNotes.front().front();
        note.pitch += note.pitch < 127 ? 1 : -1;
        juce::MemoryBlock undo;
        juce::StringArray ids;
        result = project->editNotes(0, {{ostfstudio::NoteEdit::change, note}}, undo, ids);
        if (result.failed() || ids.isEmpty()) return 2;
        juce::MemoryOutputStream output;
        result = ostfstudio::writeOstfPreview(*project, output);
        return result.wasOk() && juce::File(argv[3]).replaceWithData(output.getData(), output.getDataSize()) ? 0 : 3;
    }
    const bool scoreCopy = (argc == 6 || argc == 7) && std::string_view(argv[1]) == "--sdk-score-copy";
    const bool liteWindow = argc == 6 && std::string_view(argv[1]) == "--sdk-lite-notes";
    const bool coreWindow = argc >= 6 && argc <= 8 && std::string_view(argv[1]) == "--sdk-core-notes";
    const bool visitWindow = argc == 7 && std::string_view(argv[1]) == "--sdk-visit-notes";
    const bool noteWindow = liteWindow || coreWindow || visitWindow;
    const bool durationCheck = argc >= 8 && argc <= 10 && std::string_view(argv[1]) == "--sdk-duration";
    const bool musicXmlCopy = (argc == 6 || argc == 7) && std::string_view(argv[1]) == "--sdk-musicxml-copy";
    const bool phraseCopy = argc == 6 && std::string_view(argv[1]) == "--sdk-phrase-copy";
    const bool audioNoteCopy = argc == 10 && std::string_view(argv[1]) == "--sdk-audio-note-copy";
    if (scoreCopy || phraseCopy || audioNoteCopy || musicXmlCopy || noteWindow || durationCheck || (argc >= 5 && std::string_view(argv[1]) == "--sdk-lite")) {
        const juce::File source(argv[2]), python(argv[3]);
        try {
            juce::FileInputStream input(source);
            ostfstudio::SdkScoreInspection doc;
            if (source.getFileName().endsWithIgnoreCase(".ostfl.json")) {
                const auto read = ostfstudio::readSdkLiteScore(input, python, doc);
                if (read.failed()) { std::cerr << read.getErrorMessage(); return 1; }
            } else if (source.hasFileExtension("ostfp")) {
                doc = ostfstudio::inspectSdkPackage(input);
            } else {
                juce::MemoryBlock bytes;
                if (!source.loadFileAsData(bytes)) return 1;
                doc = ostfstudio::inspectSdkScore(bytes);
            }
            if (durationCheck) {
                const auto targets = ostfstudio::sdkDurationTargets(doc);
                const std::string_view clock(argv[7]);
                const auto target = std::find_if(targets.begin(), targets.end(), [&](const auto& t) {
                    using T = ostfstudio::SdkDurationTarget;
                    if (clock == "source") return argc == 8 && t.clock == T::sourceTicks;
                    if (clock == "visit") return argc == 10 && t.clock == T::visitTicks && t.planId == argv[8] && t.itemId == argv[9];
                    return clock == "frames" && argc == 9 && t.clock == T::sourceFrames && t.itemId == argv[8];
                });
                if (target == targets.end()) { std::cerr << "No matching duration target"; return 1; }
                bool within = false;
                const auto status = ostfstudio::compareSdkOfferDuration(doc, python, juce::File(argv[4]), *target, argv[5], argv[6], within);
                if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
                std::cout << (within ? "within-limit" : "incompatible");
                return 0;
            }
            if (noteWindow) {
                juce::var report;
                if (liteWindow != !doc.originalLite.isEmpty()) { std::cerr << "SDK.UNSUPPORTED_FORMAT"; return 1; }
                const auto status = ostfstudio::readSdkNoteWindow(doc, python, argv[4], argv[5],
                    coreWindow && argc >= 7 ? argv[6] : "", coreWindow && argc >= 8 ? argv[7] : "", report, visitWindow ? argv[6] : "");
                if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
                std::cout << juce::JSON::toString(report).toRawUTF8();
                return 0;
            }
            const juce::File destination(argv[4]);
            if (audioNoteCopy) {
                const juce::File analysis(argv[5]);
                ostfstudio::SdkStagedScoreCopy copy;
                auto status = ostfstudio::prepareSdkAudioNoteCopy(doc, python, analysis,
                    {argv[6], argv[7], argv[8], argv[9]}, copy);
                if (status.wasOk()) status = ostfstudio::saveSdkStagedScoreCopy(destination, {source, analysis}, copy);
                if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
                std::cout << copy.summary.toRawUTF8() << "\n" << copy.details.toRawUTF8();
                return 0;
            }
            if (musicXmlCopy || phraseCopy) {
                const juce::File xml(argv[5]);
                const auto mapping = argc == 7 ? juce::File(argv[6]) : juce::File{};
                ostfstudio::SdkStagedScoreCopy copy;
                auto status = phraseCopy ? ostfstudio::prepareSdkPhraseCopy(doc, python, xml, copy)
                    : ostfstudio::prepareSdkMusicXmlCopy(doc, python, xml, mapping, copy);
                juce::Array<juce::File> originals{source, xml};
                if (argc == 7) originals.add(mapping);
                if (status.wasOk()) status = ostfstudio::saveSdkStagedScoreCopy(destination, originals, copy);
                if (status.failed()) { std::cerr << status.getErrorMessage(); return 1; }
                std::cout << copy.summary.toRawUTF8();
                if (copy.details.isNotEmpty()) std::cout << "\n" << copy.details.toRawUTF8();
                return 0;
            }
            if (scoreCopy) {
                using Format = ostfstudio::SdkScoreCopyFormat;
                const std::string_view version(argv[5]);
                if (version != "5.2.0" && version != "5.4.0" && version != "6.0.0") return 1;
                const auto format = version == "5.2.0" ? Format::editable52
                    : version == "6.0.0" ? Format::core60 : Format::baseline54;
                const auto title = argc == 7 ? juce::String::fromUTF8(argv[6]) : ostfstudio::sdkScoreTitle(doc);
                const auto saved = ostfstudio::saveSdkEditedCopy(destination, source, doc, title, {}, false, python, {}, {}, format);
                if (saved.failed()) { std::cerr << saved.getErrorMessage(); return 1; }
                return 0;
            }
            ostfstudio::SdkLiteCopy copy;
            bool omitId = false;
            juce::StringArray fields;
            for (int i = 5; i < argc; ++i) {
                const juce::String option(argv[i]);
                if (option == "--omit-project-id") omitId = true;
                else if (option.startsWith("--omit-song=")) fields.add(option.fromFirstOccurrenceOf("=", false, false));
                else return 1;
            }
            const auto reviewed = ostfstudio::reviewSdkLiteCopy(doc, python, omitId, fields, copy);
            if (reviewed.failed()) { std::cerr << reviewed.getErrorMessage(); return 1; }
            std::cout << copy.summary.toRawUTF8() << '\n';
            if (copy.bytes.getSize() == 0) return 3;
            const auto saved = ostfstudio::saveSdkLiteCopy(destination, source, copy);
            if (saved.failed()) { std::cerr << saved.getErrorMessage(); return 1; }
            return 0;
        } catch (const std::exception& error) { std::cerr << error.what(); return 1; }
    }
    if (argc == 4 && std::string_view(argv[1]) == "--sdk-entry-midi")
        return checkSdkEntryMidi(juce::File(argv[2]), juce::File(argv[3]));
    if (argc == 4 && std::string_view(argv[1]) == "--sdk-writer") {
        try { return checkSdkWriter(juce::File(argv[2]), juce::File(argv[3])); }
        catch (const std::exception& e) { std::cerr << "SDK writer test: " << e.what() << '\n'; return 15; }
    }
    if (argc == 3 && std::string_view(argv[1]) == "--sdk-overview") return checkSdkOverview(juce::File(argv[2]));
    if (argc == 4 && std::string_view(argv[1]) == "--dawproject-file") return dawProjectFileTest(argv[2], argv[3]);
    if (argc == 4 && std::string_view(argv[1]) == "--dawproject") return dawProjectTests(argv[2], argv[3]);
    if (argc==4 && std::string_view(argv[1])=="--svp")
        return checkSynthVExport(juce::File(argv[2]),juce::File(argv[3]));
    if (argc==3 && std::string_view(argv[1])=="--ostf52") return checkOstf52(juce::File::createFileWithoutCheckingPath(argv[2]));
    if (argc == 3 && std::string_view(argv[1]) == "--legacy")
        return legacyRoundTrip(juce::File::createFileWithoutCheckingPath(argv[2]));
    if (argc == 3 && std::string_view(argv[1]) == "--smf")
        return checkSmf(juce::File::createFileWithoutCheckingPath(argv[2]));
    if (argc == 3 && std::string_view(argv[1]) == "--languages") {
        using ostfstudio::resolvedLanguage;
        juce::LocalisedStrings japanese(juce::File::createFileWithoutCheckingPath(argv[2]), false);
        return resolvedLanguage("system", "ja-JP") == "ja" && resolvedLanguage("system", "JA_jp") == "ja"
            && resolvedLanguage("system", "fr-CA") == "en" && resolvedLanguage("system", "") == "en"
            && resolvedLanguage("ja", "de") == "ja" && resolvedLanguage("en", "ja") == "en"
            && japanese.translate("File") != "File" && japanese.translate("Save as MIDI (SMF)") != "Save as MIDI (SMF)"
            && japanese.translate("Unknown string") == "Unknown string" ? 0 : 1;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--gallery")
        return checkGallery(juce::File(juce::String::fromUTF8(argv[2])));
    if (argc != 2 && argc != 3) return 1;
    juce::FileInputStream input(juce::File::createFileWithoutCheckingPath(argv[1]));
    std::unique_ptr<ostfstudio::OstfpPreview> project;
    const auto result = ostfstudio::readOstfpPreview(input, project);
    if (result.failed()) {
        std::cerr << result.getErrorMessage() << '\n';
        return 1;
    }
    const auto view = project->view();
    {
        std::unique_ptr<ostfstudio::OstfpPreview> withPart;
        if (project->editTracks(ostfstudio::TrackKind::pitched, {}, withPart, {}, ostfstudio::MixerTrackGroup::pitched, 16).failed())
            return 91;
        const auto added = withPart->sourceTrackCount() - 1;
        if (withPart->sourceMidiChannels[added] != 16 || !withPart->pitchedNotes[added].empty()
            || juce::String::fromUTF8(withPart->trackLanes[added].label) != "MIDI Ch 16") return 92;
        if (project->editTracks(ostfstudio::TrackKind::pitched, {}, withPart, {}, ostfstudio::MixerTrackGroup::pitched, 17).wasOk())
            return 93;
    }
    if (view.bars.endBar != 17 || view.globalLanes.size() != 6 || project->sourceTrackCount() != 3
        || view.trackLanes.size() != 4 || project->chordVoicingTrack != 3
        || view.trackLanes[3].kind != ostfstudio::TimelineLane::voicing || !project->isGlobalNoteTrack(3)
        || project->partLyricLanes.at(0).size() != 2) return 1;
    if (std::string_view(view.globalLanes[0].regions[0].label) != "Intro"
        || view.globalLanes[1].regions.size() != 16
        || std::string_view(view.trackLanes[0].label) != "Lead Guitar"
        || view.trackLanes[0].regions[0].bars.firstBar != 11
        || view.trackLanes[0].regions[0].bars.endBar != 15) return 1;
    if (view.globalLanes[0].kind != ostfstudio::TimelineLane::section
        || view.globalLanes[1].kind != ostfstudio::TimelineLane::chord
        || view.globalLanes[3].kind != ostfstudio::TimelineLane::scale
        || std::string_view(view.globalLanes[3].regions[0].label) != "A natural minor") return 1;

    const auto& notes = project->pitchedNotes;
    using enum ostfstudio::MixerTrackGroup;
    if (project->mixerGroups != std::vector {pitched, pitched, other, voicing}) return 1;
    if (project->ppq != 960 || project->previewBpm != 122.0 || project->ticksPerBar != 3840
        || notes.size() != 4 || notes[0].size() != 2
        || notes[0][0].startTick != 38400 || notes[0][0].endTick != 39360 || notes[0][0].pitch != 69
        || notes[0][1].startTick != 39360 || notes[0][1].pitch != 72
        || notes[1].size() != 1 || notes[1][0].startTick != 0 || notes[1][0].pitch != 45
        || !notes[2].empty()) return 1;

    const char invalid[] = "Not a ZIP";
    juce::MemoryInputStream badInput(invalid, sizeof invalid - 1, false);
    const auto* previousProject = project.get();
    if (ostfstudio::readOstfpPreview(badInput, project).wasOk() || project.get() != previousProject) return 1;

    if (!input.setPosition(0)) return 1;
    juce::ZipFile source(input);
    juce::ZipFile::Builder altered;
    altered.addEntry(std::unique_ptr<juce::InputStream>(source.createStreamForEntry(0)), 0, "mimetype", {});
    std::unique_ptr<juce::InputStream> manifest(source.createStreamForEntry(1));
    auto json = juce::JSON::parse(manifest->readEntireStreamAsString());
    json["score"].getDynamicObject()->setProperty("sha256", juce::String::repeatedString("0", 64));
    const auto changedManifest = juce::JSON::toString(json);
    altered.addEntry(std::make_unique<juce::MemoryInputStream>(changedManifest.toRawUTF8(), changedManifest.getNumBytesAsUTF8(), true),
                     9, "manifest.json", {});
    altered.addEntry(std::unique_ptr<juce::InputStream>(source.createStreamForEntry(2)), 9, source.getEntry(2)->filename, {});
    juce::MemoryOutputStream archive;
    if (!altered.writeToStream(archive, nullptr)) return 1;
    juce::MemoryInputStream mismatch(archive.getData(), archive.getDataSize(), false);
    const auto failure = ostfstudio::readOstfpPreview(mismatch, project);
    if (failure.getErrorMessage() != "OSTFP score SHA-256 mismatch" || project.get() != previousProject) return 1;

    juce::MemoryOutputStream unchanged;
    if (ostfstudio::writeOstfPreview(*project, unchanged).failed()
        || unchanged.getMemoryBlock() != project->sourceScore) return 1;
    if (project->insertGeneratorPattern(0, 17) || notes[0].size() != 2
        || !project->insertGeneratorPattern(0, 2) || notes[0].size() != 6
        || notes[0][0].startTick != 3840 || notes[0][0].endTick != 4320 || notes[0][0].pitch != 60
        || notes[0][4].startTick != 38400 || notes[1].size() != 1
        || project->trackLanes[0].regions.size() != 2
        || project->trackLanes[0].regions.back().bars.firstBar != 2
        || project->trackLanes[0].regions.back().bars.endBar != 3) return 1;
    if (!project->addSessionClip(1, "Recorded MIDI", {{480, 720, 59, 77}})) return 1;

    juce::MemoryOutputStream ostf, ostfp;
    auto mix = ostfstudio::SessionMix{};
    mix.tracks.resize(3);
    mix.midiRoutes.resize(3);
    mix.routing.busCount = 4;
    mix.routing.busDb[3] = -4.5;
    mix.tracks[2].outputBus = 3;
    mix.outputEffects[ostfstudio::busOutput(3)].add("VST3|Test|Bus D|23");
    for(const auto& fx:ostfstudio::stockEffects) if(juce::String(fx.name)=="OSTF Unmask") {
        mix.outputEffects[0].add(fx.chainId());
        mix.sidechainTracks[ostfstudio::SessionMix::effectSlot(true,0,0)]=project->trackIds[0];
    }
    for (const auto& fx : ostfstudio::stockEffects) if (fx.displayName()=="Bus Compressor") {
        const int slot = mix.outputEffects[0].size();
        mix.outputEffects[0].add(fx.chainId());
        mix.sidechainTracks[ostfstudio::SessionMix::effectSlot(true,0,slot)] = project->trackIds[1];
    }
    mix.sidechainTracks[ostfstudio::SessionMix::effectSlot(true,ostfstudio::busOutput(3),0)] = project->trackIds[2];
    mix.deviceStates[ostfstudio::SessionMix::effectSlot(true,ostfstudio::busOutput(3),0)] = {true,true};
    mix.routing.masterDb = -6.0;
    mix.routing.returnCount = 2;
    mix.routing.returnDb[1] = -8.0;
    mix.tracks[0].volumeDb = -9.0;
    mix.tracks[0].pan = 0.5f;
    mix.tracks[0].outputBus = 1;
    mix.tracks[0].returnSends[1] = 0.42f;
    mix.tracks[0].invertPolarity = true;
    mix.midiRoutes[1] = {10, 0};
    if (ostfstudio::writeOstfPreview(*project, ostf).failed()
        || ostfstudio::writeOstfpPreview(*project, mix, ostfp).failed()) return 1;
    std::unique_ptr<ostfstudio::OstfpPreview> scoreOnly, package;
    juce::MemoryInputStream scoreInput(ostf.getData(), ostf.getDataSize(), false);
    juce::MemoryInputStream packageInput(ostfp.getData(), ostfp.getDataSize(), false);
    if (ostfstudio::readOstfPreview(scoreInput, scoreOnly).failed() || scoreOnly->savedMix
        || ostfstudio::readOstfpPreview(packageInput, package).failed() || !package->savedMix
        || scoreOnly->sourceScore != package->sourceScore || scoreOnly->pitchedNotes[0].size() != 6
        || scoreOnly->pitchedNotes[1].size() != 2 || scoreOnly->pitchedNotes[1][1].velocity != 77) return 1;
    const auto& saved = *package->savedMix;
    if (saved.deviceStates != mix.deviceStates) return 1;
    if (saved.sidechainTracks.empty() || saved.sidechainTracks != mix.sidechainTracks) return 1;
    if (saved.routing.busCount != 4 || saved.routing.busDb[3] != -4.5 || saved.tracks[2].outputBus != 3
        || saved.outputEffects[ostfstudio::busOutput(3)] != mix.outputEffects[ostfstudio::busOutput(3)]) return 1;
    if (!saved.tracks[0].invertPolarity || saved.tracks[1].invertPolarity) return 1;
    if (saved.tracks[0].volumeDb != -9.0 || saved.tracks[0].pan != 0.5f || saved.tracks[0].outputBus != 1
        || std::abs(saved.tracks[0].returnSends[1] - 0.42f) > 0.001f || saved.routing.masterDb != -6.0
        || saved.routing.returnCount != 2 || saved.routing.returnDb[1] != -8.0
        || saved.midiRoutes[1].channel != 10 || saved.midiRoutes[1].destination != 0) return 1;
    mix.insertIds[0] = "VST3|Studio test|Stereo effect|123";
    mix.outputEffects[1].add("VST3|Studio test|Bus effect|456");
    mix.trackEffects.resize(3);
    mix.trackEffects[0].add("VST3|Studio test|First effect|789");
    mix.trackEffects[0].add("VST3|Studio test|Second effect|101");
    mix.routing.outputMuted[1] = true;
    juce::TemporaryFile destination(".ostf");
    juce::MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(40);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(1);
    wav.writeShort(1);
    wav.writeInt(48000);
    wav.writeInt(96000);
    wav.writeShort(2);
    wav.writeShort(16);
    wav.write("data", 4);
    wav.writeInt(4);
    wav.writeInt(0);
    project->audio.push_back({0, "test.wav", {}, wav.getMemoryBlock()});
    project->audio.front().timing = {true, 240, {{0.3, 0.6}}};
    project->audio.front().durationTicks = 960;
    mix.audioTracks.resize(project->sourceTrackCount(), false);
    mix.audioTracks[0] = true;
    mix.captureChannels[project->trackIds[0]] = 2;
    mix.audioInputs[project->trackIds[0]] = {4, -7.5};
    juce::MemoryOutputStream withMedia, bundledMedia;
    const auto scoreFile = destination.getFile();
    if (ostfstudio::writeOstfPreview(*project, mix, scoreFile, withMedia).failed()
        || ostfstudio::writeOstfpPreview(*project, mix, bundledMedia).failed()) return 1;
    juce::MemoryInputStream externalInput(withMedia.getData(), withMedia.getDataSize(), false);
    juce::MemoryInputStream bundledInput(bundledMedia.getData(), bundledMedia.getDataSize(), false);
    std::unique_ptr<ostfstudio::OstfpPreview> external, bundled;
    if (ostfstudio::readOstfPreview(externalInput, external).failed()
        || ostfstudio::readOstfpPreview(bundledInput, bundled).failed()
        || !external->savedMix || !bundled->savedMix
        || external->savedMix->insertIds != mix.insertIds || bundled->savedMix->insertIds != mix.insertIds
        || external->savedMix->outputEffects != mix.outputEffects || bundled->savedMix->outputEffects != mix.outputEffects
        || external->savedMix->trackEffects != mix.trackEffects || bundled->savedMix->trackEffects != mix.trackEffects
        || !external->savedMix->routing.outputMuted[1] || !bundled->savedMix->routing.outputMuted[1]
        || external->audio.size() != 1 || bundled->audio.size() != 1
        || bundled->audio.front().embedded != wav.getMemoryBlock()) return 1;
    for (auto* reopened : {external.get(), bundled.get()}) {
        const auto& route = reopened->savedMix->audioInputs.at(project->trackIds[0]);
        if (route.first != 4 || route.gainDb != -7.5 || reopened->savedMix->captureChannels != mix.captureChannels) return 1;
        const auto& clip = reopened->audio.front();
        if (clip.durationTicks != 960 || !clip.timing.loop || clip.timing.cycleTicks != 240
            || clip.timing.markers.size() != 1 || clip.timing.markers[0].source != 0.6
            || clip.timing.markers[0].position != 0.3) return 1;
    }
    // Two regions may share an embedded source and have independent warp phases.
    auto second = bundled->audio.front();
    second.regionId = "region-" + juce::Uuid().toString();
    second.startTick += second.durationTicks;
    second.timing.phaseOffset = 0.375;
    bundled->audio.push_back(second);
    juce::MemoryOutputStream repeated;
    if (ostfstudio::writeOstfpPreview(*bundled, mix, repeated).failed()) return 1;
    juce::MemoryInputStream repeatIn(repeated.getData(), repeated.getDataSize(), false);
    std::unique_ptr<ostfstudio::OstfpPreview> roundTrip;
    const auto reopenedRegions = ostfstudio::readOstfpPreview(repeatIn, roundTrip);
    if (reopenedRegions.failed() || roundTrip->audio.size() != 2) {
        std::cerr << "Multi-region OSTFP round trip: " << reopenedRegions.getErrorMessage() << '\n';
        return 1;
    }
    const auto& a = roundTrip->audio[0];
    const auto& b = roundTrip->audio[1];
    if (a.regionId != bundled->audio.front().regionId || b.regionId != second.regionId || a.track != b.track
        || b.timing != second.timing || a.embedded.getData() != b.embedded.getData() || a.path != b.path) return 1;
    // Consolidating independent clips keeps both sounds and the gap between them.
    auto constantClip = [&](int tick, juce::uint8 highByte) {
        auto data = wav.getMemoryBlock();
        auto* samples = static_cast<juce::uint8*>(data.getData()) + 44;
        samples[1] = samples[3] = highByte;
        ostfstudio::ProjectAudio region{0, "tone.wav", {}, std::move(data), tick, 8};
        region.timing.cycleTicks = 8;
        return region;
    };
    auto leftTone = constantClip(0, 0x20), rightTone = constantClip(12, 0xc0);
    ostfstudio::ProjectAudio rendered;
    if (ostfstudio::consolidateRegions(leftTone, rightTone, 20, project->clock, rendered).failed()
        || rendered.durationTicks != 20 || rendered.regionId != leftTone.regionId) return 1;
    auto renderReader = ostfstudio::wavReader(rendered.embedded);
    if (!renderReader || renderReader->numChannels != 2) return 1;
    juce::AudioBuffer<float> sample(2, 1);
    for (auto [tick, expected] : {std::pair{4, .25f}, std::pair{10, 0.f}, std::pair{16, -.5f}}) {
        if (!renderReader->read(&sample, 0, 1, std::llround(project->clock.secondsAt(tick) * renderReader->sampleRate), true, true)
            || std::abs(sample.getSample(0, 0) - expected) > .001f) return 1;
    }
    const auto relativePath = external->audio.front().path;
    if (!relativePath.startsWith(scoreFile.getFileNameWithoutExtension() + ".media/")) return 1;
    const auto copiedWav = scoreFile.getSiblingFile(relativePath);
    juce::MemoryBlock copiedBytes;
    if (!copiedWav.loadFileAsData(copiedBytes) || copiedBytes != wav.getMemoryBlock()) return 1;
    if (!copiedWav.deleteFile() || !copiedWav.getParentDirectory().deleteFile()) return 1;
    using ostfstudio::TrackKind;
    std::unique_ptr<ostfstudio::OstfpPreview> withPitched, drums, audio, removed;
    if (project->editTracks(TrackKind::pitched, {}, withPitched).failed()
        || withPitched->pitchedNotes[0].size() != project->pitchedNotes[0].size()
        || withPitched->editTracks(TrackKind::drum, {}, drums).failed()
        || drums->editTracks(TrackKind::audio, {}, audio).failed()
        || audio->trackKinds[3] != TrackKind::pitched || audio->trackKinds[4] != TrackKind::drum
        || audio->trackKinds[5] != TrackKind::audio || audio->insertGeneratorPattern(4, 1)
        || audio->editTracks(TrackKind::pitched, 3, removed).failed()
        || removed->trackKinds[3] != TrackKind::drum || removed->trackKinds[4] != TrackKind::audio
        || removed->audio.size() != 1 || removed->audio[0].track != 0) return 1;
    std::unique_ptr<ostfstudio::OstfpPreview> melodyProject, chorus, copied;
    if (project->editTracks(TrackKind::pitched, {}, melodyProject, {}, ostfstudio::MixerTrackGroup::melody).failed()
        || !melodyProject->isGlobalNoteTrack(3) || melodyProject->mixerGroups[3] != ostfstudio::MixerTrackGroup::melody
        || melodyProject->editTracks(TrackKind::pitched, {}, chorus, {}, ostfstudio::MixerTrackGroup::vocal).failed()
        || chorus->mixerGroups[4] != ostfstudio::MixerTrackGroup::vocal
        || chorus->editTracks(TrackKind::pitched, {}, copied, 0).failed()
        || copied->audio.back().track != 5 || copied->audio.back().embedded != project->audio[0].embedded
        || copied->pitchedNotes[5].size() != project->pitchedNotes[0].size()) return 1;
    const auto copyJson = juce::JSON::parse(copied->sourceScore.toString());
    auto originalTrack = copyJson["tracks"][0], copy = copyJson["tracks"][5];
    if (originalTrack["id"] == copy["id"] || originalTrack["clips"][0]["id"] == copy["clips"][0]["id"]) return 1;
    while (copied->sourceTrackCount() < ostfstudio::OstfpPreview::maxTracks) {
        std::unique_ptr<ostfstudio::OstfpPreview> next;
        if (copied->editTracks(TrackKind::pitched, {}, next).failed()) return 1;
        copied.swap(next);
    }
    std::unique_ptr<ostfstudio::OstfpPreview> overflow;
    if (copied->sourceTrackCount() != 15 || copied->editTracks(TrackKind::pitched, {}, overflow).wasOk() || overflow) return 1;
    removed->audio.clear();
    mix.tracks.resize(5);
    mix.audioTracks = {false, false, false, false, true};
    juce::MemoryOutputStream edited;
    if (ostfstudio::writeOstfPreview(*removed, mix, edited).failed()) return 1;
    juce::MemoryInputStream editedInput(edited.getData(), edited.getDataSize(), false);
    std::unique_ptr<ostfstudio::OstfpPreview> reopened;
    if (ostfstudio::readOstfPreview(editedInput, reopened).failed()
        || reopened->trackKinds[3] != TrackKind::drum || reopened->trackKinds[4] != TrackKind::audio) return 1;
    if (argc == 3) {
        const auto directory = juce::File::createFileWithoutCheckingPath(argv[2]);
        if (!directory.getChildFile("edited-tracks.ostf").replaceWithData(edited.getData(), edited.getDataSize())) return 1;
        if (!directory.getChildFile("roundtrip.ostf").replaceWithData(ostf.getData(), ostf.getDataSize())
            || !directory.getChildFile("roundtrip.ostfp").replaceWithData(ostfp.getData(), ostfp.getDataSize())) return 1;
    }
}
