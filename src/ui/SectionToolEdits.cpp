#include "ui/MainComponent.h"
#include "plugins/tools/TrackTool.h"

namespace {
juce::var fields(std::initializer_list<std::pair<juce::Identifier,juce::var>> values) {
    juce::var result(new juce::DynamicObject);
    for (const auto& [key,value]:values) result.getDynamicObject()->setProperty(key,value);
    return result;
}
juce::var failure(const juce::String& message) { return fields({{"error",message}}); }

struct ToolTake {
    juce::String key,label;
    bool active=false;
    int number=0;
    const ostfstudio::ScoreCompChoice* comp=nullptr;
};
std::vector<ToolTake> toolTakes(const ostfstudio::OstfpPreview& project,size_t track,juce::Range<juce::int64> range) {
    std::vector<ToolTake> takes;
    for (const auto& comp:project.compChoices) {
        if (comp.track!=project.trackIds[int(track)] || !comp.ticks.intersects(range)) continue;
        // A section spanning multiple comp maps has one composite playback target.
        if (!comp.ticks.contains(range)) return {{"active",TRANS("Adopted performance"),true}};
        takes.push_back({"comp/"+comp.comp,comp.label,comp.active,0,&comp});
    }
    if (takes.empty()) {
        const auto& state=project.takes(track);
        bool mixed=false;
        for (const auto& span:state.spans) if (span.ticks.intersects(range) && !span.ticks.contains(range)) mixed=true;
        if (mixed) takes.push_back({"active",TRANS("Adopted performance"),true});
        for (int n=1;n<=state.count;++n)
            takes.push_back({"take/"+juce::String(n),"Take "+juce::String(n),!mixed && n==state.adoptedAt(range.getStart()),n});
    }
    return takes;
}
}

juce::var MainComponent::sectionToolRequest(const juce::String& trackId,const juce::String& auditionId,unsigned flags,const juce::var& request,
                                            std::vector<ostfstudio::NoteEdit>* boundaryEdits) {
    using namespace ostfstudio;
    const auto command=request["action"].toString(), key=request["section"].toString();
    const CellKey playerKey{trackId,auditionId};
    if (command=="stop") { cellPlayers_.erase(playerKey); return fields({{"ok",true}}); }
    if (!project_ || !canEditTracks() || recordTrack_) return failure(TRANS("Finish recording or loading before editing notes."));
    const int index=project_->trackIds.indexOf(trackId);
    if (index<0 || size_t(index)>=project_->sourceTrackCount()) return failure(TRANS("Track not found."));
    const size_t track=size_t(index);
    if (command=="settingsChanged") {markSessionEdited(); return fields({{"ok",true}});}
    const bool guitar=(flags & tools::guitarNotes)!=0;
    auto committed=[&](juce::MemoryBlock before,const char* label) {
        cellPlayers_.erase(playerKey);
        rememberScoreEdit(std::move(before),label);
        refreshTrackTheory(track);
        const bool restart=transportActive_ && !livePerformanceActive_;
        if (restart) stopTransport();
        else if (transportActive_) {
            if (auto r=publishLiveNotes();r.failed()) statusLabel_.setText(r.getErrorMessage(),juce::dontSendNotification);
        }
        finishNoteEdit(restart);
    };
    if (command=="boundaries") {
        const auto mode=request["mode"].toString();
        const auto* plans=request["plans"].getArray();
        if (boundaryEdits || guitar || !plans || (mode!="apply" && mode!="listen") || !project_->addedClips.empty())
            return failure(TRANS("Invalid section plan."));
        std::vector<NoteEdit> edits;
        std::set<juce::String> unique;
        for (const auto& plan:*plans) {
            if (plan["action"]!="boundary" || !unique.insert(plan["section"].toString()).second)
                return failure(TRANS("Invalid section target."));
            auto result=sectionToolRequest(trackId,auditionId,flags,plan,&edits);
            if (!bool(result["ok"])) return result;
        }
        juce::MemoryBlock before;
        juce::StringArray ids;
        if (mode=="listen") {
            std::unique_ptr<OstfpPreview> copy;
            if (const auto r=project_->compPlayback({},copy);r.failed()) return failure(r.getErrorMessage());
            if (!edits.empty()) if (const auto r=copy->editNotes(track,edits,before,ids);r.failed()) return failure(r.getErrorMessage());
            cellPlayers_.erase(playerKey);
            const auto end=copy->playbackEndTick();
            const auto r=startCellPlayer(track,{auditionId,"",{0,end},1},playerKey,std::move(copy),0,false);
            if (r.failed()) return failure(r.getErrorMessage());
        } else if (!edits.empty()) {
            if (const auto r=project_->editNotes(track,edits,before,ids);r.failed()) return failure(r.getErrorMessage());
            committed(std::move(before),"Blend section velocities");
        }
        return fields({{"ok",true}});
    }
    const bool selected=key=="selected";
    const PreviewTransport::LiveSection* section=nullptr;
    juce::String previous,previousTake;
    const PreviewTransport::LiveSection* preceding=nullptr;
    juce::Array<juce::var> choices;
    const auto sections=LiveSections::sourceSections(*project_);
    for (const auto& s:sections) {
        const auto sectionKey="section/"+s.id;
        if (command=="targets") {
            juce::Array<juce::var> options;
            for (const auto& t:toolTakes(*project_,track,s.ticks))
                options.add(fields({{"id",t.key},{"name",t.label},{"active",t.active}}));
            choices.add(fields({{"id",sectionKey},{"name",s.name},{"takes",options},
                {"current",workspaceMode_==WorkspaceMode::live ? live_.range()==s.ticks : s.ticks.contains(cursorTick_)}}));
        }
        if (sectionKey==key) {section=&s; break;}
        previous=sectionKey;
        preceding=&s;
    }
    if (command=="targets") return fields({{"sections",choices},{"track",juce::String::fromUTF8(project_->trackLanes[track].label)}});
    if (!selected && !section) return failure(TRANS("This section has changed. Refresh the target."));
    if (selected && (selectedTrack_!=track || !pianoGrid_.editable)) return failure(TRANS("Select notes on the owning track."));

    const auto range=selected ? takeRange() : section->ticks;
    ToolTake target;
    if (!selected) {
        const auto options=toolTakes(*project_,track,range);
        const auto it=std::find_if(options.begin(),options.end(),[&](const auto& t){return t.key==request["take"].toString();});
        if (it==options.end()) return failure(TRANS("Select a take again."));
        target=*it;
    }
    const auto& owners=project_->takes(track);
    const int take=selected ? editingTake(track,range) : target.number;
    std::vector<ScoreCompChoice> comps;
    if (target.comp) comps.push_back(*target.comp);
    std::unique_ptr<OstfpPreview> projection;
    if (target.comp && !target.active) {
        if (auto r=project_->compPlayback(comps,projection); r.failed()) return failure(r.getErrorMessage());
    }
    const auto& song=projection ? *projection : *project_;
    std::map<juce::String,PitchedNote> included;
    juce::Array<juce::var> notes;
    uint64_t token=projectGeneration_;
    auto mix=[&](uint64_t n){token=(token^n)*1099511628211ULL;};
    mix(historyRevision_); mix(trackId.hashCode64()); mix(key.hashCode64()); mix(target.key.hashCode64());
    mix(range.getStart()); mix(range.getEnd()); mix(take);
    const auto firstMeter=activeMeter(song.meters,double(range.getStart()),{0,song.meterBeats,song.beatUnit});
    auto append=[&](const PitchedNote& n) {
        if (selected) {
            if (!pianoGrid_.selection.contains(n.id) || !pianoGrid_.acceptsOnset(n.startTick)) return;
        } else if (!range.contains(n.startTick) || owners.takeOf(n.id)!=(take?take:owners.adoptedAt(n.startTick))) return;
        if (!n.enabled && !owners.suppressed.contains(n.id)) return;
        if (guitar && (n.fixedTrigger || n.slotId.isNotEmpty() || song.vocalNotes.contains(n.id))) return;
        const auto meter=activeMeter(song.meters,double(n.startTick),{0,song.meterBeats,song.beatUnit});

        const int velocity=n.velocity.value_or(96);
        mix(n.id.hashCode64()); mix(n.startTick); mix(n.endTick); mix(n.pitch); mix(velocity);
        included.emplace(n.id,n);
        notes.add(fields({{"id",n.id},{"clip",n.clipId},{"start",n.startTick},{"end",n.endTick},{"pitch",n.pitch},
            {"velocity",velocity},{"quarters",double(n.startTick-meter.tick)/song.ppq},{"n",meter.numerator},{"d",meter.denominator},
            {"beatsIn",double(n.startTick-range.getStart())/song.ppq*firstMeter.denominator/4.0}}));
    };
    if (selected) for (const auto& n:pianoGrid_.notes) append(n);
    else {
        for (const auto& n:song.pitchedNotes[track]) append(n);
        if (!guitar) for (const auto& n:song.drumNotes[track]) append(n);
    }
    const auto stamp=juce::String::toHexString(static_cast<juce::int64>(token));
    if (command=="read") {
        if (preceding && section && preceding->ticks.getEnd()==section->ticks.getStart()) {
            for (const auto& option:toolTakes(*project_,track,preceding->ticks))
                if (option.active) previousTake=option.key;
        } else previous.clear();
        juce::Array<juce::var> priorChord;
        if (guitar && section && preceding && previous.isNotEmpty()) {
            juce::int64 onset=-1;
            juce::String clip;
            bool ambiguous=false;
            for (const auto& n:project_->pitchedNotes[track]) {
                if (!n.enabled || n.fixedTrigger || !preceding->ticks.contains(n.startTick) || n.startTick<onset) continue;
                if (n.startTick>onset) {onset=n.startTick; clip=n.clipId; ambiguous=false; priorChord.clear();}
                ambiguous|=clip!=n.clipId;
                priorChord.add(n.pitch);
            }
            if (ambiguous) priorChord.clear();
        }
        return fields({{"notes",notes},{"stamp",stamp},{"previous",selected?juce::String{}:previous},{"previousTake",previousTake},
                       {"precedingPitches",priorChord},
                       {"canFork",!selected && project_->supportsScoreTakes() && owners.count==1 && target.key!="active" &&
                            (!target.comp || (target.comp->ticks==range && target.comp->comp.isNotEmpty()))}});
    }
    const bool boundary=command=="boundary" && boundaryEdits && !selected && target.active && !guitar;
    if (!boundary && command!="apply" && command!="listen" && command!="fork") return failure(TRANS("Unknown tool action."));
    if (request["stamp"].toString()!=stamp) return failure(TRANS("The target has changed. Preview again."));
    const auto* changes=request["changes"].getArray();
    if (!changes || changes->size()>int64_t(included.size())*6) return failure(TRANS("Invalid note edit."));
    std::vector<NoteEdit> edits;
    std::set<juce::String> changed;
    for (const auto& change:*changes) {
        const auto id=change["id"].toString();
        auto original=included.find(id);
        if (original==included.end()) return failure(TRANS("Note outside the selected target."));
        auto note=original->second;
        const bool extra=bool(change["extra"]);
        if (!extra && !changed.insert(id).second) return failure(TRANS("Duplicate note edit."));
        if (guitar) {
            if (!change["value"].isInt()) return failure(TRANS("Invalid pitch."));
            note.pitch=int(change["value"]);
            if (note.pitch<0 || note.pitch>127) return failure(TRANS("Invalid pitch."));
        } else {
            if (extra || !change["value"].isInt() || int(change["value"])<1 || int(change["value"])>127)
                return failure(TRANS("Invalid velocity."));
            note.velocity=int(change["value"]);
        }
        edits.push_back({extra?NoteEdit::duplicate:NoteEdit::change,std::move(note)});
    }
    if (boundary) {
        boundaryEdits->insert(boundaryEdits->end(),edits.begin(),edits.end());
        return fields({{"ok",true}});
    }
    // Duplicate before touching its source ID. editNotes consumes an original ID on change.
    std::stable_partition(edits.begin(),edits.end(),[](const auto& e){return e.action==NoteEdit::duplicate;});
    juce::MemoryBlock before;
    juce::StringArray ids;
    const auto comp=target.comp ? target.comp->comp : juce::String{};
    if (command=="listen") {
        if (included.empty()) return failure(TRANS("No notes in this target."));
        if (!projection) if (auto r=project_->compPlayback(comps,projection); r.failed()) return failure(r.getErrorMessage());
        if (!edits.empty())
            if (auto r=projection->editNotes(track,edits,before,ids,range,take,comp); r.failed()) return failure(r.getErrorMessage());
        auto ticks=range;
        if (selected) {
            auto lo=included.begin()->second.startTick, hi=included.begin()->second.endTick;
            for (const auto& [id,n]:included) {lo=std::min(lo,n.startTick); hi=std::max(hi,n.endTick);}
            ticks={lo,hi};
        }
        cellPlayers_.erase(playerKey);
        const auto r=startCellPlayer(track,{playerKey.second,"",ticks,1},playerKey,std::move(projection),take,false);
        return r.wasOk()?fields({{"ok",true}}):failure(r.getErrorMessage());
    }
    juce::var copied;
    juce::String newComp,sourceTake;
    if (!edits.empty() || command=="fork") {
        if (!project_->addedClips.empty()) return failure(TRANS("Save recorded clips before editing with a tool."));
        if (command=="fork") {
            if (selected || owners.count!=1 || !project_->supportsScoreTakes() || target.key=="active")
                return failure(TRANS("Select one section and take to copy."));
            // Build the copy and its edit on a temporary score. Publish both in one undo step.
            std::unique_ptr<OstfpPreview> trial;
            if (auto r=project_->compPlayback({},trial); r.failed()) return failure(r.getErrorMessage());
            OstfpPreview::TakeCopy copy{comp};
            if (auto r=trial->addScoreTake(track,range,before,&copy); r.failed()) return failure(r.getErrorMessage());
            copied=fields({});
            for (const auto& [old,fresh]:copy.noteIds) copied.getDynamicObject()->setProperty(old,fresh);
            for (auto& edit:edits) {
                auto match=copy.noteIds.find(edit.note.id);
                if (match==copy.noteIds.end()) return failure(TRANS("The note does not belong to the copied take."));
                edit.note.id=match->second;
            }
            juce::MemoryBlock intermediate;
            if (!edits.empty()) if (auto r=trial->editNotes(track,edits,intermediate,ids,range,0,copy.newComp);r.failed())
                return failure(r.getErrorMessage());
            before=project_->sourceScore;
            if (auto r=project_->restoreNoteScore(trial->sourceScore); r.failed()) return failure(r.getErrorMessage());
            newComp="comp/"+copy.newComp;
            if (comp.isEmpty()) for (const auto& item:project_->compChoices)
                if (item.track==trackId && item.ticks==range && item.active) sourceTake="comp/"+item.comp;
        } else if (auto r=project_->editNotes(track,edits,before,ids,range,take,comp); r.failed()) return failure(r.getErrorMessage());
        committed(std::move(before),guitar?"Guitar voicing":"Section velocity");
    }
    return fields({{"ok",true},{"newTake",newComp},{"sourceTake",sourceTake},{"copiedIds",copied}});
}
