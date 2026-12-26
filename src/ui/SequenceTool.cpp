#include "ui/MainComponent.h"
#include "ui/GlobalTimelineEdit.h"
#include "ui/SequenceSession.h"
#include "plugins/tools/SequenceOptions.h"

namespace {
using namespace ostfstudio;
using namespace ostfstudio::tools::sequence;
using ostfstudio::tools::toolObject;

int chroma(const juce::var& spelling) {
    constexpr std::array<int,7> steps{0,2,4,5,7,9,11};
    const auto letter=spelling["step"].toString();
    const int index=juce::String("CDEFGAB").indexOf(letter);
    return letter.length()==1 && index>=0
        ? (steps[size_t(index)]+int(spelling["alter"])%12+12)%12 : -1;
}

struct Harmony {
    std::vector<Chord> chords;
    juce::Array<juce::var> labels;
};

Harmony sequenceHarmony(const juce::var& score,juce::Range<juce::int64> range) {
    Harmony result;
    const auto values=score["harmony"]["chords"];
    if (!values.isArray()) return result;
    for (const auto& value:*values.getArray()) {
        const juce::int64 start=value["start"], length=value["duration"];
        const auto span=range.getIntersectionWith({start,start+std::max<juce::int64>(0,length)});
        if (span.isEmpty()) continue;
        auto chord=value;
        if (chroma(chord["root"])<0 || !chord["intervals"].isArray()) {
            chord=value.clone();
            if (!chord.isObject() || editChordSymbol(chord,value["label"].toString()).failed()) continue;
        }
        const auto root=chroma(chord["root"]);
        const auto intervals=chord["intervals"];
        if (root<0 || !intervals.isArray() || intervals.size()==0) continue;
        Chord c{span.getStart()-range.getStart(),span.getEnd()-range.getStart(),root,{},chroma(chord["bass"])};
        for (const auto& interval:*intervals.getArray()) {
            const int offset=std::clamp(int(interval),0,36);
            if (std::find(c.intervals.begin(),c.intervals.end(),offset)==c.intervals.end()) c.intervals.push_back(offset);
        }
        std::sort(c.intervals.begin(),c.intervals.end());
        result.labels.add(toolObject({{"at",juce::int64(c.start)},{"end",juce::int64(c.end)},{"label",chord["label"]}}));
        result.chords.push_back(std::move(c));
    }
    std::stable_sort(result.chords.begin(),result.chords.end(),[](const auto& a,const auto& b){return a.start<b.start;});
    return result;
}

void appendNotes(std::vector<PitchedNote>& output,const std::vector<PitchedNote>& input,
                 juce::Range<juce::int64> window) {
    for (const auto& source:input) {
        if (!source.enabled || source.pitch<0 || source.pitch>127
            || source.endTick<=window.getStart() || source.startTick>=window.getEnd()) continue;
        auto note=source;
        note.startTick=std::max(note.startTick,window.getStart());
        note.endTick=std::min(note.endTick,window.getEnd());
        if (note.startTick<note.endTick) output.push_back(std::move(note));
    }
}

std::vector<Note> relativeNotes(const std::vector<PitchedNote>& input,juce::int64 start) {
    std::vector<Note> output;
    output.reserve(input.size());
    for (const auto& note:input)
        output.push_back({note.startTick-start,note.endTick-start,note.pitch,note.velocity.value_or(80)});
    std::stable_sort(output.begin(),output.end(),[](const auto& a,const auto& b){return a.start<b.start;});
    return output;
}

std::vector<NoteEdit> sequenceEdits(const std::vector<Note>& notes,juce::int64 start,const juce::String& clip) {
    std::vector<NoteEdit> edits;
    edits.reserve(notes.size());
    for (const auto& note:notes) {
        PitchedNote midi{start+note.start,start+note.end,note.pitch,note.velocity};
        midi.clipId=clip;
        midi.enabled=true;
        edits.push_back({NoteEdit::insert,std::move(midi)});
    }
    return edits;
}
}

juce::var MainComponent::sequenceToolRequest(const juce::String& owner,const juce::String& audition,
                                             ostfstudio::SequenceSession& s,const juce::var& request) {
    using namespace ostfstudio;
    const auto action=request["action"].toString();
    const CellKey player{owner,audition};
    const auto isMixOwner=[&]{return sequenceMixAudition_ && sequenceMixAudition_->owner==player;};
    const auto fail=[](const juce::String& message){return toolObject({{"error",message}});};
    if (action=="stop") {
        if (isMixOwner()) stopTransport();
        cellPlayers_.erase(player);
        s.message.clear();
        return toolObject({{"ok",true}});
    }
    if (action=="settingsChanged") { markSessionEdited(false); return toolObject({{"ok",true}}); }
    const auto index=project_?project_->trackIds.indexOf(owner):-1;
    if (index<0 || size_t(index)>=project_->sourceTrackCount() || size_t(index)>=trackControls_.size()
        || project_->trackKinds[size_t(index)]!=TrackKind::pitched)
        return fail(TRANS("Open Sequence Generator on a pitched MIDI track."));
    const auto track=size_t(index);
    const auto destination=trackControls_[track]->outputTrack.value_or(track);
    const auto* instrument=destination<trackControls_.size()?trackControls_[destination].get():nullptr;
    const bool ready=instrument && instrument->instance && instrument->playableInstrument
        && instrument->instance->acceptsMidi() && !instrument->instrumentPower.bypassed->load()
        && !midiOutputs_.contains(owner);
    if (!ready || recordTrack_) cellPlayers_.erase(player);
    const bool canEdit=canEditTracks() && !recordTrack_ && !frozenTracks_.contains(track);
    const bool canApply=canEdit && project_->supportsScoreTakes() && project_->takes(track).count==1
        && project_->addedClips.empty();
    const bool revisionChanged=!s.loaded || s.generation!=projectGeneration_
        || s.revision!=historyRevision_ || s.historyCursor!=noteHistoryCursor_;
    auto sectionAt=[&](juce::int64 tick) {
        return std::find_if(s.sections.begin(),s.sections.end(),[&](const auto& item){return item.ticks.contains(tick);});
    };
    auto position=[&]{
        if (isMixOwner() && transportActive_ && transport_.isRunning()) return transport_.positionTick();
        const auto playback=cellPlayers_.find(player);
        return playback!=cellPlayers_.end() && playback->second->transport.isRunning()
            ? playback->second->transport.positionTick() : juce::int64(-1);
    };
    if (action=="position") {
        if (revisionChanged) return toolObject({{"refresh",true}});
        const auto tick=position();
        const auto current=sectionAt(tick);
        return toolObject({{"tick",tick},{"playing",tick>=0},{"whole",s.wholePlayback && tick>=0},
            {"inSection",current!=s.sections.end()},{"section",current==s.sections.end()?juce::String{}:current->id}});
    }
    if (revisionChanged) {
        s.score=juce::JSON::parse(project_->sourceScore.toString());
        s.sections.clear();
        s.generation=projectGeneration_; s.revision=historyRevision_; s.historyCursor=noteHistoryCursor_; s.loaded=true;
        s.message.clear();
        const auto addSection=[&](const juce::String& id,const juce::String& name,juce::Range<juce::int64> ticks) {
            auto harmony=sequenceHarmony(s.score,ticks);
            s.sections.push_back({id,name,ticks,std::move(harmony.chords),std::move(harmony.labels)});
        };
        const auto sections=s.score["timeline"]["sections"];
        if (auto* values=sections.getArray()) for (const auto& item:*values) {
            const juce::int64 start=item["start"], length=item["duration"];
            if (start<0 || length<=0 || start>=project_->durationTicks || length>project_->durationTicks-start) continue;
            const auto id=item["id"].toString();
            if (id.isNotEmpty()) addSection(id,item.getProperty("label",item.getProperty("name",id)).toString(),{start,start+length});
        }
        if (s.sections.empty() && project_->durationTicks>0)
            addSection({},TRANS("Whole song"),{0,project_->durationTicks});
        std::stable_sort(s.sections.begin(),s.sections.end(),[](const auto& a,const auto& b){return a.ticks.getStart()<b.ticks.getStart();});
        cellPlayers_.erase(player);
    }
    const auto sectionId=action=="section"?request["section"].toString():s.section;
    auto section=std::find_if(s.sections.begin(),s.sections.end(),[&](const auto& item){return item.id==sectionId;});
    if (action=="cursor" || section==s.sections.end()) {
        section=sectionAt(cursorTick_);
        if (section==s.sections.end()) section=s.sections.begin();
    }
    if (section==s.sections.end()) return fail(TRANS("Create a song section and chord progression first."));
    if (section->id!=s.section) {
        s.section=section->id;
        if (position()<0) s.message.clear();
    }
    const auto range=section->ticks;
    const auto bankFor=[&](const SequenceSession::Section& item) -> const ScoreCompChoice* {
        if (item.bank.isEmpty()) return nullptr;
        const auto found=std::find_if(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==item.ticks && choice.comp==item.bank;
        });
        return found==project_->compChoices.end()?nullptr:&*found;
    };
    const auto bankNotes=[&](const SequenceSession::Section& item) {
        std::vector<PitchedNote> output;
        if (item.emptyTakes.contains(item.bank)) return output;
        if (const auto* choice=bankFor(item)) {
            for (const auto& clip:choice->outputClipIds)
                if (const auto found=project_->compOutputNotes.find(clip);found!=project_->compOutputNotes.end())
                    appendNotes(output,found->second,item.ticks);
        } else appendNotes(output,project_->pitchedNotes[track],item.ticks);
        std::stable_sort(output.begin(),output.end(),[](const auto& a,const auto& b){return a.startTick<b.startTick;});
        return output;
    };
    if (action=="bank") {
        const auto id=request["bank"].toString();
        if (id.isNotEmpty() && !section->emptyTakes.contains(id) && std::none_of(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==range && choice.comp==id;
        })) return fail(TRANS("This bank is no longer available."));
        section->bank=id;
        section->candidate=-1;
        s.message.clear();
        cellPlayers_.erase(player);
    }
    const auto commitTakeEdit=[&](const OstfpPreview& trial,const char* label) {
        if (isMixOwner()) stopTransport();
        auto before=project_->sourceScore;
        if (auto result=project_->restoreNoteScore(trial.sourceScore);result.failed()) return result;
        cellPlayers_.erase(player);
        rememberScoreEdit(std::move(before),label);
        refreshTrackTheory(track);
        const bool restart=transportActive_ && !livePerformanceActive_;
        if (restart) stopTransport();
        else if (transportActive_) publishLiveNotes();
        finishNoteEdit(restart);
        s.revision=historyRevision_;
        s.historyCursor=noteHistoryCursor_;
        return juce::Result::ok();
    };
    const auto addTake=[&](OstfpPreview& trial,juce::Range<juce::int64> ticks,
                           const std::vector<Note>& notes,juce::String& comp) {
        juce::MemoryBlock before;
        if (auto result=trial.addScoreTake(track,ticks,before,nullptr,&comp);result.failed() || notes.empty()) return result;
        const auto choice=std::find_if(trial.compChoices.begin(),trial.compChoices.end(),[&](const auto& entry) {
            return entry.track==owner && entry.comp==comp;
        });
        if (choice==trial.compChoices.end() || choice->outputClipIds.size()!=1)
            return juce::Result::fail(TRANS("Could not open the new take for editing."));
        juce::StringArray ids;
        return trial.editNotes(track,sequenceEdits(notes,ticks.getStart(),choice->outputClipIds[0]),before,ids,ticks,0,comp);
    };
    const auto takeDestination=[&](const SequenceSession::Section& item) {
        if (item.bank.isNotEmpty()) return item.bank;
        const auto selected=std::find_if(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==item.ticks && choice.active;
        });
        return selected==project_->compChoices.end()?juce::String{}:selected->comp;
    };
    const auto replacePhrase=[&](OstfpPreview& trial,const SequenceSession::Section& item,
                                  const std::vector<Note>& notes,juce::String& target) {
        const auto ticks=item.ticks;
        target=takeDestination(item);
        const bool isPending=item.emptyTakes.contains(target);
        const bool hasBaseline=std::any_of(trial.compChoices.begin(),trial.compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==ticks;
        }) || std::any_of(trial.pitchedNotes[track].begin(),trial.pitchedNotes[track].end(),[&](const auto& n) {
            return n.enabled && n.startTick<ticks.getEnd() && n.endTick>ticks.getStart();
        });
        if (isPending && notes.empty()) return juce::Result::ok();
        if (isPending && hasBaseline) return addTake(trial,ticks,notes,target);
        if (isPending) target.clear();

        const auto comp=std::find_if(trial.compChoices.begin(),trial.compChoices.end(),[&](const auto& choice) {
            return target.isNotEmpty() && choice.track==owner && choice.comp==target;
        });
        if (target.isNotEmpty() && comp==trial.compChoices.end())
            return juce::Result::fail(TRANS("This take is no longer available."));
        if (target.isEmpty() && std::any_of(trial.compChoices.begin(),trial.compChoices.end(),[&](const auto& c) {
            return c.track==owner && c.ticks.intersects(ticks);
        })) return juce::Result::fail(TRANS("Select the take for this section before generating."));
        std::vector<NoteEdit> edits;
        const auto erase=[&](const std::vector<PitchedNote>& values) {
            for (const auto& note:values)
                if (note.enabled && note.pitch>=0 && note.startTick>=ticks.getStart() && note.endTick<=ticks.getEnd())
                    edits.push_back({NoteEdit::erase,note});
        };
        if (comp==trial.compChoices.end()) erase(trial.pitchedNotes[track]);
        else for (const auto& clip:comp->outputClipIds)
            if (const auto found=trial.compOutputNotes.find(clip);found!=trial.compOutputNotes.end()) erase(found->second);

        const auto trackClips=juce::JSON::parse(trial.sourceScore.toString())["tracks"][int(track)]["clips"];
        for (auto& insertion:sequenceEdits(notes,ticks.getStart(),{})) {
            auto& note=insertion.note;
            if (comp!=trial.compChoices.end()) {
                for (const auto& clip:comp->outputClipIds)
                    if (const auto found=trial.compOutputRanges.find(clip);found!=trial.compOutputRanges.end()
                        && found->second.contains(note.startTick)) {
                        note.clipId=clip;
                        note.endTick=std::min(note.endTick,found->second.getEnd());
                        break;
                    }
                if (note.clipId.isEmpty()) return juce::Result::fail(TRANS("This take has a gap with no editable clip. Add a take for the complete phrase."));
            } else if (const auto* clips=trackClips.getArray()) {
                for (const auto& clip:*clips) if (bool(clip.getProperty("enabled",true))) {
                    const juce::int64 start=clip["start"],end=start+juce::int64(clip["duration"]);
                    if (start>note.startTick) note.endTick=std::min(note.endTick,start);
                    else if (note.startTick<end) note.endTick=std::min(note.endTick,end);
                }
            }
            edits.push_back(std::move(insertion));
        }
        if (edits.empty()) return juce::Result::ok();
        juce::MemoryBlock before;
        juce::StringArray ids;
        return trial.editNotes(track,edits,before,ids,ticks,0,target);
    };
    const auto finishPhrase=[](SequenceSession::Section& item,const juce::String& target) {
        item.emptyTakes.removeString(item.bank);
        item.bank=target;
        item.candidate=-1;
        item.candidates.clear();
    };
    const auto keepPhrase=[&](const std::vector<Note>& notes,const char* label) {
        std::unique_ptr<OstfpPreview> trial;
        if (auto result=project_->compPlayback({},trial);result.failed()) return result;
        juce::String target;
        if (auto result=replacePhrase(*trial,*section,notes,target);result.failed()) return result;
        if (auto result=commitTakeEdit(*trial,label);result.failed()) return result;
        finishPhrase(*section,target);
        return juce::Result::ok();
    };
    const bool anyHarmony=std::any_of(s.sections.begin(),s.sections.end(),[](const auto& item){return !item.chords.empty();});
    if (action=="generate" || action=="generateSong" || action=="compare") {
        if (!canApply) return fail(TRANS("This project cannot edit native MIDI takes."));
        const bool song=action=="generateSong";
        if (song?!anyHarmony:section->chords.empty()) return fail(TRANS("Add timed chords before generating a sequence."));
        const auto settings=tools::sequence::fromOptions(request["options"]);
        const auto seed=std::uint32_t(int(request["seed"]));
        const auto generate=[&](const SequenceSession::Section& item,std::uint32_t candidateSeed) {
            auto phrase=settings;
            if (phrase.role==SectionRole::automatic) phrase.role=sectionRole(item.label);
            std::vector<Tick> bars;
            if (phrase.retrigger==Retrigger::bar) {
                auto bar=project_->measureNumber(item.ticks.getStart());
                for (auto start=project_->measureStart(bar);start<item.ticks.getEnd() && bars.size()<maxNotes;
                     start=project_->measureStart(++bar)) bars.push_back(start-item.ticks.getStart());
            }
            return tools::sequence::generate(item.chords,item.ticks.getLength(),int(project_->ppq),
                                             phrase,candidateSeed,{item.ticks.getStart(),bars});
        };
        if (action=="compare") {
            section->candidates.clear();
            struct RatedPhrase {std::vector<Note> notes; int coveredChords; int pitchCount;};
            std::vector<RatedPhrase> pool;
            for (int i=0;i<12;++i) {
                auto notes=generate(*section,seed+131u*std::uint32_t(i));
                if (notes.empty() || std::any_of(pool.begin(),pool.end(),[&](const auto& candidate){return candidate.notes==notes;}))
                    continue;
                std::array<bool,128> pitches{};
                for (const auto& note:notes) pitches[size_t(note.pitch)]=true;
                const int covered=int(std::count_if(section->chords.begin(),section->chords.end(),[&](const auto& chord) {
                    const auto first=std::lower_bound(notes.begin(),notes.end(),chord.start,[](const auto& n,auto tick){return n.start<tick;});
                    return first!=notes.end() && first->start<chord.end;
                }));
                pool.push_back({std::move(notes),covered,int(std::count(pitches.begin(),pitches.end(),true))});
            }
            std::stable_sort(pool.begin(),pool.end(),[&](const auto& left,const auto& right) {
                if (left.coveredChords!=right.coveredChords) return left.coveredChords>right.coveredChords;
                return settings.complexity>=35?left.pitchCount>right.pitchCount:left.pitchCount<right.pitchCount;
            });
            for (size_t i=0;i<std::min<size_t>(4,pool.size());++i) section->candidates.push_back(std::move(pool[i].notes));
            section->candidate=section->candidates.empty()?-1:0;
            if (section->candidate<0) return fail(TRANS("No notes generated. Check density, rhythm, and section length."));
            cellPlayers_.erase(player);
        } else {
            std::unique_ptr<OstfpPreview> trial;
            if (auto result=project_->compPlayback({},trial);result.failed()) return fail(result.getErrorMessage());
            std::vector<std::pair<SequenceSession::Section*,juce::String>> generated;
            for (size_t i=0;i<s.sections.size();++i) {
                auto& item=s.sections[i];
                if (!song && &item!=&*section) continue;
                const auto notes=generate(item,song?seed+31u*std::uint32_t(i):seed);
                if (notes.empty()) continue;
                juce::String target;
                if (auto result=replacePhrase(*trial,item,notes,target);result.failed())
                    return fail(item.label+": "+result.getErrorMessage());
                generated.emplace_back(&item,std::move(target));
            }
            if (generated.empty()) return fail(TRANS("No notes generated. Check density, rhythm, and section length."));
            if (auto result=commitTakeEdit(*trial,"Generate sequence phrase");result.failed()) return fail(result.getErrorMessage());
            for (const auto& [item,target]:generated) finishPhrase(*item,target);
        }
        s.message.clear();
    } else if (action=="candidate") {
        const int candidate=request.getProperty("candidate",-1);
        if (!juce::isPositiveAndBelow(candidate,int(section->candidates.size()))) return fail(TRANS("Generate ideas first."));
        section->candidate=candidate;
        cellPlayers_.erase(player);
    } else if (action=="useIdea" || action=="dismissIdeas") {
        if (action=="useIdea") {
            const auto* idea=section->idea();
            if (!canApply || !idea) return fail(TRANS("Choose a current idea."));
            if (auto result=keepPhrase(*idea,"Use sequence idea");result.failed()) return fail(result.getErrorMessage());
        } else {
            section->candidate=-1;
            section->candidates.clear();
            cellPlayers_.erase(player);
        }
    } else if (action=="variation" || action=="revoice" || action=="ending" || action=="scatter") {
        if (!canApply) return fail(TRANS("This project cannot create native MIDI takes."));
        auto notes=relativeNotes(bankNotes(*section),range.getStart());
        const auto original=notes;
        const auto settings=tools::sequence::fromOptions(request["options"]);
        const auto seed=std::uint32_t(int(request["seed"]));
        if (action=="scatter") {
            const int amount=request["options"].getProperty("scatter",35);
            scatterTiming(notes,section->chords,range.getLength(),project_->ppq/settings.subdivision,amount,seed);
        } else {
            const auto kind=action=="variation"?PhraseEdit::variation:action=="revoice"?PhraseEdit::revoice:PhraseEdit::ending;
            editPhrase(notes,section->chords,settings,kind,seed);
        }
        if (notes==original) return fail(TRANS("There is no applicable phrase change in this section."));
        if (auto result=keepPhrase(notes,"Edit sequence phrase");result.failed()) return fail(result.getErrorMessage());
        s.message.clear();
    } else if (action=="listen" || action=="listenSong") {
        if (!canEdit) return fail(TRANS("Finish recording or loading before editing notes."));
        const bool withDaw=bool(request["mix"]);
        if (!withDaw && !ready) return fail(TRANS("Assign an active local instrument to this track to audition."));
        const bool whole=action=="listenSong";
        const auto window=whole?juce::Range<juce::int64>{0,withDaw?project_->playbackEndTick():project_->durationTicks}:range;
        std::vector<ScoreCompChoice> choices;
        const auto choose=[&](const SequenceSession::Section& item) {
            if (const auto* bank=bankFor(item);bank && !bank->active) choices.push_back(*bank);
        };
        if (whole) for (const auto& item:s.sections) choose(item);
        else choose(*section);
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback(choices,trial);r.failed()) return fail(r.getErrorMessage());
        cellPlayers_.erase(player);
        const auto hasPreview=[](const SequenceSession::Section& item) {
            return item.idea()!=nullptr || item.emptyTakes.contains(item.bank);
        };
        if (std::any_of(s.sections.begin(),s.sections.end(),[&](const auto& item) {
            return (whole || &item==&*section) && hasPreview(item);
        })) {
            auto& notes=trial->pitchedNotes[track];
            const auto baseline=std::move(notes);
            auto from=juce::int64(0);
            for (const auto& item:s.sections) if ((whole || &item==&*section) && hasPreview(item)) {
                if (from<item.ticks.getStart()) appendNotes(notes,baseline,{from,item.ticks.getStart()});
                if (const auto* idea=item.idea())
                    for (auto& edit:sequenceEdits(*idea,item.ticks.getStart(),{})) notes.push_back(std::move(edit.note));
                from=std::max(from,item.ticks.getEnd());
            }
            if (from<project_->playbackEndTick()) appendNotes(notes,baseline,{from,project_->playbackEndTick()});
            std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.startTick<b.startTick;});
        }
        if (withDaw) {
            stopTransport();
            listeningScore_=std::move(trial);
            sequenceMixAudition_=SequenceMixAudition{player,window,bool(request["loop"])};
            startTransport(false);
            if (!transportActive_) {
                sequenceMixAudition_.reset();
                listeningScore_.reset();
                return fail(statusLabel_.getText());
            }
        } else {
            auto& notes=trial->pitchedNotes[track];
            auto baseline=std::move(notes);
            notes.clear();
            appendNotes(notes,baseline,window);
            if (notes.empty()) return fail(TRANS("There are no notes to audition in this range."));
            if (transportActive_) stopTransport();
            std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.startTick<b.startTick;});
            const auto result=startCellPlayer(track,{audition,whole?TRANS("Whole song"):section->label,window,1},
                                              player,std::move(trial),0,bool(request["loop"]),false);
            if (result.failed()) return fail(result.getErrorMessage());
        }
        s.wholePlayback=whole;
        s.message.clear();
    } else if (action=="rollInsert" || action=="rollMove" || action=="rollErase") {
        if (!canApply || section->idea() || revisionChanged || request["section"].toString()!=section->id
            || request["revision"].toString()!=juce::String(juce::int64(s.revision))
            || request["bank"].toString()!=section->bank)
            return fail(TRANS("The phrase changed. Select the note again."));
        const auto* stored=bankFor(*section);
        const auto existing=bankNotes(*section);
        auto notes=relativeNotes(existing,range.getStart());
        const auto noteIndex=int(request.getProperty("note",-1));
        const bool insert=action=="rollInsert", erase=action=="rollErase";
        if (!insert && !juce::isPositiveAndBelow(noteIndex,int(notes.size())))
            return fail(TRANS("The selected note has changed."));
        const auto pitch=int(request.getProperty("pitch",-1));
        const auto start=juce::int64(request["at"]);
        const auto length=insert?juce::int64(request["length"]):
            notes[size_t(noteIndex)].end-notes[size_t(noteIndex)].start;
        if (!erase && (pitch<0 || pitch>127 || start<0 || start>=range.getLength() || length<=0
                       || length>range.getLength()-start))
            return fail(TRANS("The note must fit inside this section."));
        const auto velocity=insert?96:notes[size_t(noteIndex)].velocity;
        if (stored) {
            auto changed=insert?PitchedNote{0,0,pitch,velocity}:existing[size_t(noteIndex)];
            if (!erase) {
                changed.startTick=range.getStart()+start;
                changed.endTick=changed.startTick+length;
                changed.pitch=pitch;
            }
            if (insert)
                for (const auto& id:stored->outputClipIds)
                    if (const auto clip=project_->compOutputRanges.find(id);clip!=project_->compOutputRanges.end()
                        && clip->second.contains({changed.startTick,changed.endTick})) {changed.clipId=id;break;}
            if (!erase) {
                const auto clip=project_->compOutputRanges.find(changed.clipId);
                if (clip==project_->compOutputRanges.end() || !clip->second.contains({changed.startTick,changed.endTick}))
                    return fail(TRANS("Keep the note inside its take clip."));
            }
            const auto comp=stored->comp;
            std::unique_ptr<OstfpPreview> trial;
            if (auto result=project_->compPlayback({},trial);result.failed()) return fail(result.getErrorMessage());
            const auto kind=insert?NoteEdit::insert:erase?NoteEdit::erase:NoteEdit::change;
            juce::MemoryBlock previous;
            juce::StringArray ids;
            if (auto result=trial->editNotes(track,{{kind,changed}},previous,ids,range,0,comp);result.failed())
                return fail(result.getErrorMessage());
            if (auto result=commitTakeEdit(*trial,"Edit sequence take note");result.failed()) return fail(result.getErrorMessage());
        } else {
            if (insert) notes.push_back({start,start+length,pitch,velocity});
            else if (erase) notes.erase(notes.begin()+noteIndex);
            else notes[size_t(noteIndex)]={start,start+length,pitch,velocity};
            std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.start<b.start;});
            if (auto result=keepPhrase(notes,"Edit sequence phrase");result.failed()) return fail(result.getErrorMessage());
        }
        s.message.clear();
    } else if (action=="newTake") {
        if (!canApply) return fail(TRANS("This project cannot edit native MIDI takes."));
        section->bank="pending-"+juce::Uuid().toString();
        section->emptyTakes.add(section->bank);
        section->candidate=-1;
        cellPlayers_.erase(player);
        s.message.clear();
    } else if (action=="adoptTake" || action=="deleteTake" || action=="copyTake") {
        const bool adopt=action=="adoptTake", removing=action=="deleteTake";
        if (!canApply) return fail(TRANS("This project cannot edit native MIDI takes."));
        const auto* stored=bankFor(*section);
        const bool pending=section->emptyTakes.contains(section->bank);
        const auto takes=std::count_if(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==range && choice.comp.isNotEmpty();
        });
        if (adopt || removing) {
            if (revisionChanged || request["section"].toString()!=section->id || request["bank"].toString()!=section->bank
                || request["revision"].toString()!=juce::String(juce::int64(s.revision))
                || (!pending && (!stored || stored->active || takes<2)) || (pending && adopt))
                return fail(TRANS("Select an unused take first."));
        }
        if (removing && pending) {
            section->emptyTakes.removeString(section->bank);
            section->bank.clear();
            section->candidate=-1;
            s.message.clear();
            cellPlayers_.erase(player);
        } else {
            if (!removing && (section->idea() || bankNotes(*section).empty()))
                return fail(TRANS("Select a take with notes."));
            std::unique_ptr<OstfpPreview> trial;
            if (auto result=project_->compPlayback({},trial);result.failed()) return fail(result.getErrorMessage());
            juce::MemoryBlock before;
            juce::String selected=section->bank;
            OstfpPreview::TakeCopy copy;
            if (stored) copy.sourceComp=stored->comp;
            const auto result=adopt?trial->selectScoreComp(*stored,before):removing?trial->removeUnusedScoreTake(*stored,before)
                :trial->addScoreTake(track,range,before,&copy,&selected);
            if (result.failed()) return fail(result.getErrorMessage());
            const auto* label=adopt?"Choose sequence production take":removing?"Delete unused sequence take":"Duplicate sequence take";
            if (auto committed=commitTakeEdit(*trial,label);committed.failed()) return fail(committed.getErrorMessage());
            section->bank=removing?juce::String{}:selected;
            section->candidate=-1;
            s.message.clear();
        }
    } else if (action!="status" && action!="section" && action!="cursor" && action!="bank") return fail(TRANS("Unknown tool action."));

    juce::Array<juce::var> sections, notes, measures, banks, candidates;
    const auto& trackNotes=project_->pitchedNotes[track];
    bool anyNotes=std::any_of(trackNotes.begin(),trackNotes.end(),[](const auto& n){return n.enabled && n.pitch>=0;});
    for (const auto& item:s.sections) {
        const bool populated=item.idea()!=nullptr || (item.bank.isNotEmpty()?!bankNotes(item).empty()
            :std::any_of(trackNotes.begin(),trackNotes.end(),[&](const auto& n) {
                return n.enabled && n.pitch>=0 && n.startTick<item.ticks.getEnd() && n.endTick>item.ticks.getStart();
            }));
        anyNotes|=populated;
        sections.add(toolObject({{"id",item.id},{"label",item.label},{"bar",project_->measureNumber(item.ticks.getStart())},
            {"at",item.ticks.getStart()},{"end",item.ticks.getEnd()},{"populated",populated}}));
    }
    int nativeCount=0;
    juce::String active;
    for (const auto& choice:project_->compChoices)
        if (choice.track==owner && choice.ticks==range && choice.comp.isNotEmpty()) {
            banks.add(toolObject({{"id",choice.comp},{"label",choice.label},{"active",choice.active}}));
            if (choice.active) active=choice.comp;
            ++nativeCount;
        }
    if (nativeCount==0)
        banks.add(toolObject({{"id",juce::String{}},{"label","Take 1"},{"active",false}}));
    else if (section->bank.isEmpty()) section->bank=active;
    for (const auto& id:section->emptyTakes)
        banks.add(toolObject({{"id",id},{"label","Take "+juce::String(banks.size()+1)},{"active",false},{"empty",true}}));
    for (int i=0;i<int(section->candidates.size());++i)
        candidates.add(toolObject({{"id",i},{"notes",int(section->candidates[size_t(i)].size())}}));
    const auto* bank=bankFor(*section);
    const auto* idea=section->idea();
    const auto normalNotes=idea?std::vector<Note>{}:relativeNotes(bankNotes(*section),range.getStart());
    for (const auto& note:idea?*idea:normalNotes)
        notes.add(juce::Array<juce::var>{juce::int64(note.start),juce::int64(note.end),note.pitch,note.velocity});
    const auto firstBar=project_->measureNumber(range.getStart());
    const auto lastBar=project_->measureNumber(range.getEnd()-1);
    const auto stride=std::max<juce::int64>(1,(lastBar-firstBar+128)/128);
    for (auto bar=firstBar;bar<=lastBar;bar+=stride) {
        const auto at=project_->measureStart(bar);
        if (at>=range.getStart() && at<range.getEnd())
            measures.add(toolObject({{"at",at-range.getStart()},{"number",bar}}));
    }
    const auto genres=s.score["song"]["genres"];
    const auto* genreList=genres.getArray();
    const auto firstGenre=genreList && !genreList->isEmpty()?genreList->getFirst():juce::var{};
    const auto genre=firstGenre.getProperty("name",firstGenre).toString();
    const auto tick=position();
    const auto message=tick<0?s.message:isMixOwner()?TRANS("Auditioning with the DAW mix."):s.wholePlayback?TRANS("Auditioning the selected takes across the song.")
        :TRANS("Playing this section through the track instrument.");
    return toolObject({{"sections",sections},{"section",s.section},{"start",range.getStart()},{"span",range.getLength()},
        {"chords",section->chordLabels},{"measures",measures},{"genre",genre},{"tick",tick},{"playing",tick>=0},
        {"notes",notes},{"ready",ready},{"anyNotes",anyNotes},{"revision",juce::String(juce::int64(s.revision))},
        {"banks",banks},{"bank",section->bank},{"canAdopt",canApply && !idea && nativeCount>=2 && bank && !bank->active && !notes.isEmpty()},
        {"canDelete",canApply && !idea && (section->emptyTakes.contains(section->bank) || (bank && !bank->active && nativeCount>=2))},
        {"candidates",candidates},{"candidate",section->candidate},{"canUseIdea",canApply && idea},
        {"canVary",canApply && !idea && !notes.isEmpty()},{"canCreateTake",canApply},{"canCopyTake",canApply && !idea && !notes.isEmpty()},
        {"canEditRoll",canApply && !idea},{"ppq",project_->ppq},{"allowed",canApply && !section->chords.empty()},
        {"songAllowed",canApply && anyHarmony},{"instrument",ready?instrument->instance->getName():juce::String{}},
        {"message",message}});
}
