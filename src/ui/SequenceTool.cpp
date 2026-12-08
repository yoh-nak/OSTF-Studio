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
        if (id.isNotEmpty() && std::none_of(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==range && choice.comp==id;
        })) return fail(TRANS("This bank is no longer available."));
        section->bank=id;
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
    const auto keepTake=[&](const std::vector<Note>& notes,const char* label) {
        std::unique_ptr<OstfpPreview> trial;
        if (auto result=project_->compPlayback({},trial);result.failed()) return result;
        juce::String comp;
        if (auto result=addTake(*trial,range,notes,comp);result.failed()) return result;
        if (auto result=commitTakeEdit(*trial,label);result.failed()) return result;
        section->bank=comp;
        return juce::Result::ok();
    };
    const bool anyHarmony=std::any_of(s.sections.begin(),s.sections.end(),[](const auto& item){return !item.chords.empty();});
    if (action=="generate" || action=="generateSong") {
        if (!canApply) return fail(TRANS("This project cannot create native MIDI takes."));
        const bool song=action=="generateSong";
        if (song?!anyHarmony:section->chords.empty()) return fail(TRANS("Add timed chords before generating a sequence."));
        const auto settings=tools::sequence::fromOptions(request["options"]);
        const int count=bool(request["compare"])?4:1;
        const auto seed=std::uint32_t(int(request["seed"]));
        std::unique_ptr<OstfpPreview> trial;
        if (auto result=project_->compPlayback({},trial);result.failed()) return fail(result.getErrorMessage());
        std::vector<std::pair<SequenceSession::Section*,juce::String>> generated;
        int total=0;
        for (size_t i=0;i<s.sections.size();++i) {
            auto& item=s.sections[i];
            if (!song && &item!=&*section) continue;
            juce::String selected;
            const auto sectionSeed=song?seed+std::uint32_t(31*i):seed;
            for (int variant=0;variant<count;++variant) {
                const auto notes=tools::sequence::generate(item.chords,item.ticks.getLength(),int(project_->ppq),
                                                           settings,sectionSeed+std::uint32_t(131*variant));
                if (notes.empty()) continue;
                if (auto result=addTake(*trial,item.ticks,notes,selected);result.failed())
                    return fail(item.label+": "+result.getErrorMessage());
                ++total;
            }
            if (selected.isNotEmpty()) generated.emplace_back(&item,std::move(selected));
        }
        if (generated.empty()) return fail(TRANS("No notes generated. Check density, rhythm, and section length."));
        if (auto result=commitTakeEdit(*trial,"Generate sequence takes");result.failed()) return fail(result.getErrorMessage());
        for (const auto& [item,comp]:generated) item->bank=comp;
        s.message=TRANS("New takes on the track: ")+juce::String(total);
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
        if (auto result=keepTake(notes,"Create sequence variation");result.failed()) return fail(result.getErrorMessage());
        s.message=TRANS("Variation added to the track as a take.");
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
            auto baseline=choices.empty()?project_->pitchedNotes[track]:std::move(notes);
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
        if (!canApply || revisionChanged || request["section"].toString()!=section->id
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
            if (auto result=keepTake(notes,"Create edited sequence take");result.failed()) return fail(result.getErrorMessage());
        }
        s.message.clear();
    } else if (action=="adoptTake" || action=="deleteTake" || action=="newTake" || action=="copyTake") {
        const bool adopt=action=="adoptTake", removing=action=="deleteTake", duplicate=action=="copyTake";
        if (!canApply) return fail(TRANS("This project cannot edit native MIDI takes."));
        const auto* stored=bankFor(*section);
        if (adopt || removing) {
            if (revisionChanged || request["section"].toString()!=section->id || request["bank"].toString()!=section->bank
                || request["revision"].toString()!=juce::String(juce::int64(s.revision)) || !stored || stored->active)
                return fail(TRANS("Select the current unused take first."));
        }
        if (adopt && bankNotes(*section).empty()) return fail(TRANS("Add notes before choosing a production take."));
        if (duplicate && !stored && bankNotes(*section).empty()) return fail(TRANS("Choose a take to duplicate."));
        std::unique_ptr<OstfpPreview> trial;
        if (auto result=project_->compPlayback({},trial);result.failed()) return fail(result.getErrorMessage());
        juce::MemoryBlock before;
        juce::String selected=section->bank;
        OstfpPreview::TakeCopy copy;
        if (duplicate && stored) copy.sourceComp=stored->comp;
        const auto result=adopt?trial->selectScoreComp(*stored,before):removing?trial->removeUnusedScoreTake(*stored,before)
            :trial->addScoreTake(track,range,before,duplicate?&copy:nullptr,&selected);
        if (result.failed()) return fail(result.getErrorMessage());
        const auto* label=adopt?"Choose sequence production take":removing?"Delete unused sequence take":
            duplicate?"Duplicate sequence take":"Create empty sequence take";
        if (auto committed=commitTakeEdit(*trial,label);committed.failed()) return fail(committed.getErrorMessage());
        section->bank=removing?juce::String{}:selected;
        s.message.clear();
    } else if (action!="status" && action!="section" && action!="cursor" && action!="bank") return fail(TRANS("Unknown tool action."));

    juce::Array<juce::var> sections, notes, measures, banks;
    const auto& trackNotes=project_->pitchedNotes[track];
    bool anyNotes=std::any_of(trackNotes.begin(),trackNotes.end(),[](const auto& n){return n.enabled && n.pitch>=0;});
    for (const auto& item:s.sections) {
        const bool populated=item.bank.isNotEmpty()?!bankNotes(item).empty()
            :std::any_of(trackNotes.begin(),trackNotes.end(),[&](const auto& n) {
                return n.enabled && n.pitch>=0 && n.startTick<item.ticks.getEnd() && n.endTick>item.ticks.getStart();
            });
        anyNotes|=populated;
        sections.add(toolObject({{"id",item.id},{"label",item.label},{"bar",project_->measureNumber(item.ticks.getStart())},
            {"at",item.ticks.getStart()},{"end",item.ticks.getEnd()},{"populated",populated}}));
    }
    banks.add(toolObject({{"id",juce::String{}},{"label",TRANS("Track")},{"active",false}}));
    for (const auto& choice:project_->compChoices)
        if (choice.track==owner && choice.ticks==range && choice.comp.isNotEmpty())
            banks.add(toolObject({{"id",choice.comp},{"label",choice.label},{"active",choice.active}}));
    const auto* bank=bankFor(*section);
    for (const auto& note:relativeNotes(bankNotes(*section),range.getStart()))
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
        {"banks",banks},{"bank",section->bank},{"canAdopt",canApply && bank && !bank->active && !notes.isEmpty()},
        {"canDelete",canApply && bank && !bank->active && banks.size()>2},
        {"canVary",canApply && !notes.isEmpty()},{"canCreateTake",canApply},{"canCopyTake",canApply && (bank || !notes.isEmpty())},
        {"canEditRoll",canApply},{"ppq",project_->ppq},{"allowed",canApply && !section->chords.empty()},
        {"songAllowed",canApply && anyHarmony},{"instrument",ready?instrument->instance->getName():juce::String{}},
        {"message",message}});
}
