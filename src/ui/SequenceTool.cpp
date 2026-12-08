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
    if (action=="stop") { cellPlayers_.erase(player); return toolObject({{"ok",true}}); }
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
    if (!s.loaded || s.generation!=projectGeneration_ || s.revision!=historyRevision_ || s.historyCursor!=noteHistoryCursor_) {
        const bool hadIdeas=!s.drafts.empty();
        s.score=juce::JSON::parse(project_->sourceScore.toString());
        s.sections.clear();
        s.drafts.clear();
        s.nextNumber=1;
        s.generation=projectGeneration_; s.revision=historyRevision_; s.historyCursor=noteHistoryCursor_; s.loaded=true;
        s.message=hadIdeas?TRANS("The project changed. Generate new sequence ideas."):juce::String{};
        const auto sections=s.score["timeline"]["sections"];
        if (auto* values=sections.getArray()) for (const auto& item:*values) {
            const juce::int64 start=item["start"], length=item["duration"];
            if (start<0 || length<=0 || start>=project_->durationTicks || length>project_->durationTicks-start) continue;
            const auto id=item["id"].toString();
            if (id.isNotEmpty()) s.sections.push_back({id,item.getProperty("label",item.getProperty("name",id)).toString(),{start,start+length}});
        }
        if (s.sections.empty() && project_->durationTicks>0)
            s.sections.push_back({"",TRANS("Whole song"),{0,project_->durationTicks}});
        cellPlayers_.erase(player);
    }
    auto select=[&](const juce::String& id) {
        return std::find_if(s.sections.begin(),s.sections.end(),[&](const auto& section){return section.id==id;});
    };
    const bool chooseSection=action=="section" || action=="cursor";
    auto section=chooseSection && action=="section"?select(request["section"].toString()):select(s.section);
    if (action=="cursor" || section==s.sections.end()) {
        section=std::find_if(s.sections.begin(),s.sections.end(),[&](const auto& item){return item.ticks.contains(cursorTick_);});
        if (section==s.sections.end()) section=s.sections.begin();
    }
    if (section==s.sections.end()) return fail(TRANS("Create a song section and chord progression first."));
    if (section->id!=s.section) {
        s.section=section->id;
        s.drafts.clear();
        s.nextNumber=1;
        s.message.clear();
        cellPlayers_.erase(player);
    }
    const auto range=section->ticks;
    const auto harmony=sequenceHarmony(s.score,range);
    int selected=request.getProperty("draft",-1);
    auto findDraft=[&]{
        return std::find_if(s.drafts.begin(),s.drafts.end(),[&](const auto& draft){return draft.number==selected;});
    };
    if (action=="generate") {
        if (!canEdit) return fail(TRANS("Stop recording or unfreeze the track to generate a sequence."));
        if (harmony.chords.empty()) return fail(TRANS("Add timed chords to this section first."));
        const auto settings=tools::sequence::fromOptions(request["options"]);
        const int newCount=bool(request["compare"])?4:1;
        const auto seed=std::uint32_t(int(request["seed"]));
        for (int i=0;i<newCount;++i) {
            const auto choiceSeed=seed+std::uint32_t(131*i);
            auto notes=tools::sequence::generate(harmony.chords,range.getLength(),int(project_->ppq),settings,choiceSeed);
            if (notes.empty() || std::any_of(s.drafts.begin(),s.drafts.end(),[&](const auto& old){return old.notes==notes;})) continue;
            if (s.drafts.size()>=16) s.drafts.erase(s.drafts.begin());
            s.drafts.push_back({s.nextNumber++,std::move(notes)});
            selected=s.drafts.back().number;
        }
        if (s.drafts.empty()) return fail(TRANS("No notes generated. Check density, rhythm, and section length."));
        s.message=TRANS("Choose an idea to audition or add as a new take.");
        cellPlayers_.erase(player);
    } else if (action=="apply" || action=="listen") {
        const auto draft=findDraft();
        if (action=="apply" && draft!=s.drafts.end() && draft->committed)
            return fail(TRANS("This idea already has a take."));
        if (draft==s.drafts.end()) return fail(TRANS("Generate a current sequence idea first."));
        if (!canEdit) return fail(TRANS("Finish recording or loading before editing notes."));
        if (action=="listen" && !ready) return fail(TRANS("Assign an active local instrument to this track to audition."));
        if (action=="apply" && !canApply)
            return fail(TRANS("Creating a take requires an OSTF 5.1 or 5.2 score with no unsaved recordings or legacy takes."));
        std::unique_ptr<OstfpPreview> trial;
        if (auto r=project_->compPlayback({},trial);r.failed()) return fail(r.getErrorMessage());
        if (action=="listen") {
            auto& notes=trial->pitchedNotes[track];
            notes.clear();
            for (auto& edit:sequenceEdits(*draft,range.getStart())) notes.push_back(std::move(edit.note));
            cellPlayers_.erase(player);
            const auto r=startCellPlayer(track,{audition,section->label,range,1},player,std::move(trial),0,false,false);
            if (r.failed()) return fail(r.getErrorMessage());
            s.message=TRANS("Auditioning through the track instrument.");
        } else {
            juce::MemoryBlock intermediate;
            juce::String comp;
            if (auto r=trial->addScoreTake(track,range,intermediate,nullptr,&comp);r.failed()) return fail(r.getErrorMessage());
            const auto choice=std::find_if(trial->compChoices.begin(),trial->compChoices.end(),
                [&](const auto& entry){return entry.track==owner && entry.comp==comp;});
            if (choice==trial->compChoices.end() || choice->outputClipIds.size()!=1)
                return fail(TRANS("Could not open the new take for editing."));
            const auto clip=choice->outputClipIds[0];
            juce::StringArray ids;
            if (auto r=trial->editNotes(track,sequenceEdits(*draft,range.getStart(),clip),intermediate,ids,range,0,comp);r.failed())
                return fail(r.getErrorMessage());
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
            draft->committed=true;
            s.message=TRANS("Added as a new take. Select it in the arrangement to adopt it.");
        }
    } else if (action!="status" && action!="draft" && !chooseSection) return fail(TRANS("Unknown tool action."));
    juce::Array<juce::var> sections, drafts, notes;
    for (const auto& item:s.sections)
        sections.add(toolObject({{"id",item.id},{"label",item.label},{"bar",project_->measureNumber(item.ticks.getStart())}}));
    for (const auto& draft:s.drafts)
        drafts.add(toolObject({{"id",draft.number},{"size",int(draft.notes.size())}}));
    auto chosen=findDraft();
    if (chosen==s.drafts.end() && !s.drafts.empty()) chosen=std::prev(s.drafts.end());
    if (chosen!=s.drafts.end()) for (const auto& note:chosen->notes)
        notes.add(juce::Array<juce::var>{juce::int64(note.start),juce::int64(note.end),note.pitch,note.velocity});
    const auto genres=s.score["song"]["genres"];
    const auto* genreList=genres.getArray();
    const auto firstGenre=genreList && !genreList->isEmpty()?genreList->getFirst():juce::var{};
    const auto genre=firstGenre.getProperty("name",firstGenre).toString();
    const auto playback=cellPlayers_.find(player);
    const juce::int64 playhead=playback!=cellPlayers_.end() && playback->second->transport.isRunning()
        ? playback->second->transport.positionTick()-range.getStart() : -1;
    return toolObject({{"sections",sections},{"section",s.section},{"span",range.getLength()},{"chords",harmony.labels},
        {"genre",genre},{"playhead",playhead},
        {"drafts",drafts},{"draft",chosen==s.drafts.end()?-1:chosen->number},{"notes",notes},
        {"ready",ready},{"canApply",canApply && (chosen==s.drafts.end() || !chosen->committed)},{"allowed",canEdit && !harmony.chords.empty()},
        {"instrument",ready?instrument->instance->getName():juce::String{}},{"message",s.message}});
}
