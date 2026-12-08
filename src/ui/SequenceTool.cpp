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

std::vector<NoteEdit> sequenceEdits(const SequenceSession::Draft& draft,juce::int64 start,const juce::String& clip={}) {
    std::vector<NoteEdit> edits;
    edits.reserve(draft.notes.size());
    for (const auto& note:draft.notes) {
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
    const auto fail=[](const juce::String& message){return toolObject({{"error",message}});};
    if (action=="stop") {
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
        const bool hadIdeas=std::any_of(s.sections.begin(),s.sections.end(),[](const auto& item){return !item.drafts.empty();});
        s.score=juce::JSON::parse(project_->sourceScore.toString());
        s.sections.clear();
        s.generation=projectGeneration_; s.revision=historyRevision_; s.historyCursor=noteHistoryCursor_; s.loaded=true;
        s.message=hadIdeas?TRANS("The project changed. Generate new sequence ideas."):juce::String{};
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
    const int requested=request.getProperty("draft",-1);
    if (action!="section" && action!="cursor" && action!="status" && !action.startsWith("roll") && requested>=0) {
        const auto found=std::find_if(section->drafts.begin(),section->drafts.end(),[&](const auto& draft){return draft.number==requested;});
        if (found==section->drafts.end()) return fail(TRANS("Generate a current sequence idea first."));
        section->selected=requested;
    }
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
    const auto rememberDraft=[](SequenceSession::Section& item,std::vector<Note> notes) {
        const auto old=std::find_if(item.drafts.begin(),item.drafts.end(),[&](const auto& draft){return draft.notes==notes;});
        if (old!=item.drafts.end()) item.selected=old->number;
        else {
            if (item.drafts.size()>=16) item.drafts.erase(item.drafts.begin());
            item.selected=item.nextNumber++;
            item.drafts.push_back({item.selected,std::move(notes)});
        }
    };
    if (action=="bank") {
        const auto id=request["bank"].toString();
        if (id.isNotEmpty() && std::none_of(project_->compChoices.begin(),project_->compChoices.end(),[&](const auto& choice) {
            return choice.track==owner && choice.ticks==range && choice.comp==id;
        })) return fail(TRANS("This bank is no longer available."));
        section->bank=id;
        section->selected=-1;
        s.message.clear();
        cellPlayers_.erase(player);
    }
    const auto commitTakeEdit=[&](const OstfpPreview& trial,const char* label) {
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
    const bool anyHarmony=std::any_of(s.sections.begin(),s.sections.end(),[](const auto& item){return !item.chords.empty();});
    if (action=="generate" || action=="generateSong") {
        if (!canEdit) return fail(TRANS("Stop recording or unfreeze the track to generate a sequence."));
        const bool song=action=="generateSong";
        if (song?!anyHarmony:section->chords.empty()) return fail(TRANS("Add timed chords before generating a sequence."));
        const auto settings=tools::sequence::fromOptions(request["options"]);
        const int newCount=bool(request["compare"])?4:1;
        const auto seed=std::uint32_t(int(request["seed"]));
        const auto generate=[&](SequenceSession::Section& item,std::uint32_t baseSeed) {
            bool success=false;
            for (int i=0;i<newCount;++i) {
                auto notes=tools::sequence::generate(item.chords,item.ticks.getLength(),int(project_->ppq),
                                                     settings,baseSeed+std::uint32_t(131*i));
                if (notes.empty()) continue;
                rememberDraft(item,std::move(notes));
                success=true;
            }
            return success;
        };
        int generated=0;
        if (song) {
            for (size_t i=0;i<s.sections.size();++i)
                if (generate(s.sections[i],seed+std::uint32_t(31*i))) ++generated;
        } else generated=generate(*section,seed)?1:0;
        if (!generated) return fail(TRANS("No notes generated. Check density, rhythm, and section length."));
        s.message=song?TRANS("Generated sections: ")+juce::String(generated)
                      :TRANS("Choose an idea to audition or add as a new take.");
        cellPlayers_.erase(player);
    } else if (action=="variation" || action=="revoice" || action=="ending") {
        if (!canEdit) return fail(TRANS("Finish recording or loading before editing notes."));
        auto notes=section->activeDraft()?section->activeDraft()->notes:relativeNotes(bankNotes(*section),range.getStart());
        const auto original=notes;
        const auto kind=action=="variation"?PhraseEdit::variation:action=="revoice"?PhraseEdit::revoice:PhraseEdit::ending;
        editPhrase(notes,section->chords,tools::sequence::fromOptions(request["options"]),kind,std::uint32_t(int(request["seed"])));
        if (notes==original) return fail(TRANS("There is no applicable phrase change in this section."));
        rememberDraft(*section,std::move(notes));
        cellPlayers_.erase(player);
        s.message=TRANS("Created a phrase variation. Save it as a bank to use it in the arrangement.");
    } else if (action=="listen" || action=="listenSong") {
        if (!canEdit) return fail(TRANS("Finish recording or loading before editing notes."));
        if (!ready) return fail(TRANS("Assign an active local instrument to this track to audition."));
        const bool whole=action=="listenSong";
        const auto window=whole?juce::Range<juce::int64>{0,project_->durationTicks}:range;
        std::vector<ScoreCompChoice> choices;
        const auto choose=[&](const SequenceSession::Section& item) {
            if (!item.activeDraft()) if (const auto* bank=bankFor(item);bank && !bank->active) choices.push_back(*bank);
        };
        if (whole) for (const auto& item:s.sections) choose(item);
        else choose(*section);
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback(choices,trial);r.failed()) return fail(r.getErrorMessage());
        auto& notes=trial->pitchedNotes[track];
        auto baseline=whole && choices.empty()?project_->pitchedNotes[track]:std::move(notes);
        notes.clear();
        const auto addDraft=[&](const SequenceSession::Section& item) {
            if (const auto* draft=item.activeDraft())
                for (auto& edit:sequenceEdits(*draft,item.ticks.getStart())) notes.push_back(std::move(edit.note));
        };
        if (whole) {
            auto left=window.getStart();
            for (const auto& item:s.sections) if (item.activeDraft()) {
                const auto begin=item.ticks.getStart();
                if (begin>left) appendNotes(notes,baseline,{left,begin});
                addDraft(item);
                left=std::max(left,item.ticks.getEnd());
            }
            if (left<window.getEnd()) appendNotes(notes,baseline,{left,window.getEnd()});
        } else if (section->activeDraft()) addDraft(*section);
        else if (choices.empty()) appendNotes(notes,project_->pitchedNotes[track],window);
        else appendNotes(notes,baseline,window);
        if (notes.empty()) return fail(TRANS("There are no notes to audition in this range."));
        std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.startTick<b.startTick;});
        cellPlayers_.erase(player);
        const auto r=startCellPlayer(track,{audition,whole?TRANS("Whole song"):section->label,window,1},
                                     player,std::move(trial),0,bool(request["loop"]),false);
        if (r.failed()) return fail(r.getErrorMessage());
        s.wholePlayback=whole;
        s.message.clear();
    } else if (action=="rollInsert" || action=="rollMove" || action=="rollErase") {
        if (!canEdit || revisionChanged || request["section"].toString()!=section->id
            || int(request.getProperty("draft",-1))!=section->selected
            || request["bank"].toString()!=section->bank)
            return fail(TRANS("The phrase changed. Select the note again."));
        const auto* draft=section->activeDraft();
        const auto* stored=bankFor(*section);
        const auto existing=(!draft && stored)?bankNotes(*section):std::vector<PitchedNote>{};
        auto notes=draft?draft->notes:relativeNotes(stored?existing:bankNotes(*section),range.getStart());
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
        if (!draft && stored) {
            if (!canApply) return fail(TRANS("This take is not editable."));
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
            rememberDraft(*section,std::move(notes));
            cellPlayers_.erase(player);
        }
        s.message.clear();
    } else if (action=="apply" || action=="saveBank" || action=="useBank" || action=="newTake" || action=="copyTake") {
        const bool adoptBank=action=="useBank";
        const bool makeBlank=action=="newTake", duplicate=action=="copyTake";
        const bool activate=adoptBank || action=="apply";
        const auto* draft=section->activeDraft();
        const auto* stored=bankFor(*section);
        if (adoptBank && (!stored || stored->active || draft)) return fail(TRANS("Select an inactive bank first."));
        if (duplicate && (draft || (!stored && bankNotes(*section).empty())))
            return fail(TRANS("Select a saved take or the track's performance first."));
        if (!adoptBank && !makeBlank && !duplicate && (!draft || draft->committed))
            return fail(TRANS("Select an unsaved sequence idea first."));
        if (!canApply) return fail(TRANS("Creating a take requires an OSTF 5.1 or 5.2 score with no unsaved recordings or legacy takes."));
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback({},trial);r.failed()) return fail(r.getErrorMessage());
        juce::MemoryBlock intermediate;
        juce::String comp=adoptBank?stored->comp:juce::String{};
        if (!adoptBank) {
            OstfpPreview::TakeCopy copy;
            if (duplicate && stored) copy.sourceComp=stored->comp;
            if (auto r=trial->addScoreTake(track,range,intermediate,duplicate?&copy:nullptr,&comp);r.failed())
                return fail(r.getErrorMessage());
        }
        if (!adoptBank && !makeBlank && !duplicate && !draft->notes.empty()) {
            const auto choice=std::find_if(trial->compChoices.begin(),trial->compChoices.end(),
                [&](const auto& entry){return entry.track==owner && entry.comp==comp;});
            if (choice==trial->compChoices.end() || choice->outputClipIds.size()!=1)
                return fail(TRANS("Could not open the new take for editing."));
            juce::StringArray ids;
            if (auto r=trial->editNotes(track,sequenceEdits(*draft,range.getStart(),choice->outputClipIds[0]),
                                       intermediate,ids,range,0,comp);r.failed()) return fail(r.getErrorMessage());
        }
        const auto choice=std::find_if(trial->compChoices.begin(),trial->compChoices.end(),
            [&](const auto& entry){return entry.track==owner && entry.comp==comp;});
        if (choice==trial->compChoices.end()) return fail(TRANS("Could not open the selected bank."));
        const auto activation=*choice;
        if (activate)
            if (auto r=trial->selectScoreComp(activation,intermediate);r.failed()) return fail(r.getErrorMessage());
        const auto* label=adoptBank?"Use sequence take":makeBlank?"Create empty sequence take":
            duplicate?"Duplicate sequence take":activate?"Create and use sequence take":"Save sequence take";
        if (auto result=commitTakeEdit(*trial,label);result.failed()) return fail(result.getErrorMessage());
        if (!makeBlank && !duplicate)
            for (auto& item:section->drafts) if (item.number==section->selected) item.committed=true;
        section->bank=comp;
        section->selected=-1;
        s.message=activate?TRANS("The selected take is now used in the arrangement."):
            makeBlank?TRANS("Empty take created. Double-click the piano roll to add notes."):
            duplicate?TRANS("Take duplicated. The original performance is preserved."):
            TRANS("Saved to a new take. Choose Use this take to apply it.");
    } else if (action=="draft") {
        cellPlayers_.erase(player);
        s.message.clear();
    } else if (action!="status" && action!="section" && action!="cursor" && action!="bank") return fail(TRANS("Unknown tool action."));

    juce::Array<juce::var> sections, drafts, notes, measures, banks;
    const auto& trackNotes=project_->pitchedNotes[track];
    bool anyNotes=std::any_of(trackNotes.begin(),trackNotes.end(),[](const auto& n){return n.enabled && n.pitch>=0;});
    for (const auto& item:s.sections) {
        const bool populated=item.activeDraft()!=nullptr || (item.bank.isNotEmpty()?!bankNotes(item).empty()
            :std::any_of(trackNotes.begin(),trackNotes.end(),[&](const auto& n) {
                return n.enabled && n.pitch>=0 && n.startTick<item.ticks.getEnd() && n.endTick>item.ticks.getStart();
            }));
        anyNotes|=populated;
        sections.add(toolObject({{"id",item.id},{"label",item.label},{"bar",project_->measureNumber(item.ticks.getStart())},
            {"at",item.ticks.getStart()},{"end",item.ticks.getEnd()},{"populated",populated}}));
    }
    for (const auto& draft:section->drafts)
        drafts.add(toolObject({{"id",draft.number},{"size",int(draft.notes.size())},{"committed",draft.committed}}));
    banks.add(toolObject({{"id",juce::String{}},{"label",TRANS("Track")},{"active",false}}));
    int bankNumber=0;
    for (const auto& choice:project_->compChoices)
        if (choice.track==owner && choice.ticks==range && choice.comp.isNotEmpty()) {
            const auto label=bankNumber<26?juce::String::charToString(juce_wchar('A'+bankNumber)):juce::String(bankNumber+1);
            banks.add(toolObject({{"id",choice.comp},{"label",label},{"active",choice.active}}));
            ++bankNumber;
        }
    const auto* chosen=section->activeDraft();
    const auto* bank=bankFor(*section);
    const auto savedNotes=chosen?std::vector<Note>{}:relativeNotes(bankNotes(*section),range.getStart());
    for (const auto& note:chosen?chosen->notes:savedNotes)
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
    const auto message=tick<0?s.message:s.wholePlayback?TRANS("Playing the song with the selected banks and ideas.")
        :TRANS("Playing this section through the track instrument.");
    return toolObject({{"sections",sections},{"section",s.section},{"start",range.getStart()},{"span",range.getLength()},
        {"chords",section->chordLabels},{"measures",measures},{"genre",genre},{"tick",tick},{"playing",tick>=0},
        {"drafts",drafts},{"draft",section->selected},{"notes",notes},{"ready",ready},{"anyDraft",anyNotes},
        {"banks",banks},{"bank",section->bank},{"canUseBank",canApply && !chosen && bank && !bank->active},
        {"canVary",canEdit && !notes.isEmpty()},{"canCreateTake",canApply},
        {"canCopyTake",canApply && !chosen && (bank || !notes.isEmpty())},
        {"canEditRoll",canEdit && (chosen || !bank || canApply)},{"ppq",project_->ppq},
        {"canApply",canApply && chosen && !chosen->committed},{"allowed",canEdit && !section->chords.empty()},
        {"songAllowed",canEdit && anyHarmony},{"instrument",ready?instrument->instance->getName():juce::String{}},
        {"message",message}});
}
