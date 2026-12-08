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
    if (action!="section" && action!="cursor" && action!="status" && requested>=0) {
        const auto found=std::find_if(section->drafts.begin(),section->drafts.end(),[&](const auto& draft){return draft.number==requested;});
        if (found==section->drafts.end()) return fail(TRANS("Generate a current sequence idea first."));
        section->selected=requested;
    }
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
                const auto old=std::find_if(item.drafts.begin(),item.drafts.end(),[&](const auto& draft){return draft.notes==notes;});
                if (old!=item.drafts.end()) item.selected=old->number;
                else {
                    if (item.drafts.size()>=16) item.drafts.erase(item.drafts.begin());
                    item.selected=item.nextNumber++;
                    item.drafts.push_back({item.selected,std::move(notes)});
                }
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
    } else if (action=="listen" || action=="listenSong") {
        if (!canEdit) return fail(TRANS("Finish recording or loading before editing notes."));
        if (!ready) return fail(TRANS("Assign an active local instrument to this track to audition."));
        const bool whole=action=="listenSong";
        const auto window=whole?juce::Range<juce::int64>{0,project_->durationTicks}:range;
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback({},trial);r.failed()) return fail(r.getErrorMessage());
        auto& notes=trial->pitchedNotes[track];
        notes.clear();
        const auto addNotes=[&](const SequenceSession::Section& item) {
            if (const auto* draft=item.activeDraft())
                for (auto& edit:sequenceEdits(*draft,item.ticks.getStart())) notes.push_back(std::move(edit.note));
        };
        if (whole) for (const auto& item:s.sections) addNotes(item);
        else addNotes(*section);
        if (notes.empty()) return fail(TRANS("Generate a current sequence idea first."));
        std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.startTick<b.startTick;});
        cellPlayers_.erase(player);
        const auto r=startCellPlayer(track,{audition,whole?TRANS("Whole song"):section->label,window,1},
                                     player,std::move(trial),0,bool(request["loop"]),false);
        if (r.failed()) return fail(r.getErrorMessage());
        s.wholePlayback=whole;
        s.message.clear();
    } else if (action=="apply") {
        const auto* draft=section->activeDraft();
        if (!draft) return fail(TRANS("Generate a current sequence idea first."));
        if (draft->committed) return fail(TRANS("This idea already has a take."));
        if (!canApply) return fail(TRANS("Creating a take requires an OSTF 5.1 or 5.2 score with no unsaved recordings or legacy takes."));
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback({},trial);r.failed()) return fail(r.getErrorMessage());
        juce::MemoryBlock intermediate;
        juce::String comp;
        if (auto r=trial->addScoreTake(track,range,intermediate,nullptr,&comp);r.failed()) return fail(r.getErrorMessage());
        const auto choice=std::find_if(trial->compChoices.begin(),trial->compChoices.end(),
            [&](const auto& entry){return entry.track==owner && entry.comp==comp;});
        if (choice==trial->compChoices.end() || choice->outputClipIds.size()!=1)
            return fail(TRANS("Could not open the new take for editing."));
        juce::StringArray ids;
        if (auto r=trial->editNotes(track,sequenceEdits(*draft,range.getStart(),choice->outputClipIds[0]),
                                   intermediate,ids,range,0,comp);r.failed()) return fail(r.getErrorMessage());
        auto before=project_->sourceScore;
        if (auto r=project_->restoreNoteScore(trial->sourceScore);r.failed()) return fail(r.getErrorMessage());
        cellPlayers_.erase(player);
        rememberScoreEdit(std::move(before),"Create sequence take");
        refreshTrackTheory(track);
        const bool restart=transportActive_ && !livePerformanceActive_;
        if (restart) stopTransport(); else if (transportActive_) publishLiveNotes();
        finishNoteEdit(restart);
        s.revision=historyRevision_;
        s.historyCursor=noteHistoryCursor_;
        for (auto& item:section->drafts) if (item.number==section->selected) item.committed=true;
        s.message=TRANS("Added as a new take. Select it in the arrangement to adopt it.");
    } else if (action=="draft") {
        cellPlayers_.erase(player);
        s.message.clear();
    } else if (action!="status" && action!="section" && action!="cursor") return fail(TRANS("Unknown tool action."));

    juce::Array<juce::var> sections, drafts, notes, measures;
    bool anyDraft=false;
    for (const auto& item:s.sections) {
        const bool populated=item.activeDraft()!=nullptr;
        anyDraft|=populated;
        sections.add(toolObject({{"id",item.id},{"label",item.label},{"bar",project_->measureNumber(item.ticks.getStart())},
            {"at",item.ticks.getStart()},{"end",item.ticks.getEnd()},{"populated",populated}}));
    }
    for (const auto& draft:section->drafts)
        drafts.add(toolObject({{"id",draft.number},{"size",int(draft.notes.size())},{"committed",draft.committed}}));
    const auto* chosen=section->activeDraft();
    if (chosen) for (const auto& note:chosen->notes)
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
    const auto message=tick<0?s.message:s.wholePlayback?TRANS("Playing all selected ideas. Sections without ideas are silent.")
        :TRANS("Playing this section through the track instrument.");
    return toolObject({{"sections",sections},{"section",s.section},{"start",range.getStart()},{"span",range.getLength()},
        {"chords",section->chordLabels},{"measures",measures},{"genre",genre},{"tick",tick},{"playing",tick>=0},
        {"drafts",drafts},{"draft",section->selected},{"notes",notes},{"ready",ready},{"anyDraft",anyDraft},
        {"canApply",canApply && chosen && !chosen->committed},{"allowed",canEdit && !section->chords.empty()},
        {"songAllowed",canEdit && anyHarmony},{"instrument",ready?instrument->instance->getName():juce::String{}},
        {"message",message}});
}
