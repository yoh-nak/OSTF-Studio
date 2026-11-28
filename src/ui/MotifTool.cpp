#include "ui/MainComponent.h"
#include "ui/MotifSession.h"
#include "plugins/tools/MotifPlan.h"

juce::var MainComponent::motifToolRequest(const juce::String& owner,const juce::String& audition,
                                          const std::shared_ptr<MotifSession>& session,const juce::var& req) {
    using namespace ostfstudio;
    using tools::toolObject;
    auto& s=*session;
    const auto action=req["action"].toString();
    const CellKey player{owner,audition};
    auto fail=[](const juce::String& why){return toolObject({{"error",why}});};
    if (action=="stop") {cellPlayers_.erase(player);return toolObject({{"ok",true}});}
    if (action=="settingsChanged") {markSessionEdited();return toolObject({{"ok",true}});}
    if (!project_ || recordTrack_ || !canEditTracks()) return fail(TRANS("Finish recording or loading before editing notes."));
    const auto index=project_->trackIds.indexOf(owner);
    if (index<0 || size_t(index)>=project_->sourceTrackCount() || project_->trackKinds[size_t(index)]!=TrackKind::pitched)
        return fail(TRANS("Select a pitched MIDI track."));
    const auto track=size_t(index);
    auto cursorTarget=[&]() -> juce::String {
        if (cursorTick_<0 || !selectedTrack_ || *selectedTrack_>=project_->sourceTrackCount() ||
            project_->trackKinds[*selectedTrack_]!=TrackKind::pitched) return {};
        const auto dest=*selectedTrack_;
        const auto& id=project_->trackIds[int(dest)];
        auto number=editingTake(dest,takeRange());
        auto label="Take "+juce::String(number?number:project_->takes(dest).adoptedAt(cursorTick_));
        for (const auto& c:project_->compChoices) if (c.track==id && c.active && c.ticks.contains(cursorTick_)) {
            label=c.label;
            if (workspaceMode_==WorkspaceMode::live) for (const auto& chosen:cueCompChoices(c.ticks,int(dest)))
                if (chosen.group==c.group) label=chosen.label;
            break;
        }
        return juce::String::fromUTF8(project_->trackLanes[dest].label)+" / "+label+" / "+TRANS("Bar")+" "+juce::String(project_->measureNumber(cursorTick_));
    };
    auto state=[&] {
        return toolObject({{"source",s.source},{"idea",s.idea},{"label",s.label},{"span",s.footprint.getLength()},{"ppq",project_->ppq},
                           {"destination",cursorTarget()},
                           {"pending",bool(s.pending)},{"message",s.error},{"connected",bool(activeAi_)},
                           {"canFork",!s.hasLinkedLyrics && project_->supportsScoreTakes() && project_->takes(track).count==1}});
    };
    if (action=="capture") {
        if (selectedTrack_!=track || !pianoGrid_.editable || pianoGrid_.selection.isEmpty())
            return fail(TRANS("Select notes on the owning track."));
        MotifSession next;
        for (const auto& note:pianoGrid_.notes) if (pianoGrid_.selection.contains(note.id) && pianoGrid_.acceptsOnset(note.startTick)) {
            if (note.fixedTrigger) return fail(TRANS("Select a pitched MIDI track."));
            next.originals.push_back(note);
        }
        if (next.originals.empty() || next.originals.size()>96) return fail(TRANS("Select 1 to 96 notes."));
        std::stable_sort(next.originals.begin(),next.originals.end(),[](const auto& a,const auto& b){
            return std::tie(a.startTick,a.pitch,a.id)<std::tie(b.startTick,b.pitch,b.id);
        });
        const auto& first=next.originals.front();
        auto end=first.endTick;
        const auto& takes=project_->takes(track);
        next.legacyTake=takes.takeOf(first.id);
        juce::Array<juce::var> source;
        std::set<juce::String> clips;
        for (const auto& n:next.originals) {
            if (takes.takeOf(n.id)!=next.legacyTake) return fail(TRANS("Select notes from one take."));
            end=std::max(end,n.endTick);
            clips.insert(n.clipId);
            source.add(toolObject({{"at",n.startTick-first.startTick},{"length",n.endTick-n.startTick},{"pitch",n.pitch},{"velocity",n.velocity.value_or(96)}}));
        }
        next.footprint={first.startTick,end};
        next.copyRange=next.footprint;
        const auto score=juce::JSON::parse(project_->sourceScore.toString());
        const auto trackClips=score["tracks"][index]["clips"];
        if (auto* list=trackClips.getArray()) for (const auto& clip:*list) if (clips.count(clip["id"].toString())) {
            const auto clipNotes=clip["notes"];
            if (auto* events=clipNotes.getArray()) for (const auto& event:*events)
                next.hasLinkedLyrics |= project_->vocalNotes.contains(event["id"].toString());
            next.hasLinkedLyrics |= clip.hasProperty("vocalPerformances");
            const juce::int64 at=clip["start"],len=clip["duration"];
            next.clipBounds.emplace(clip["id"].toString(),juce::Range<juce::int64>{at,at+len});
            next.copyRange=next.copyRange.getUnionWith({at,at+len});
        }
        auto takeLabel="Take "+juce::String(next.legacyTake);
        const auto groups=score["takeGroups"];
        if (const auto* list=groups.getArray()) for (const auto& group:*list) {
            if (group["trackId"].toString()!=owner) continue;
            const juce::int64 from=group["startTick"],length=group["durationTicks"];
            const juce::Range<juce::int64> bounds(from,from+length);
            if (!bounds.intersects(next.copyRange)) continue;
            if (!bounds.contains(next.copyRange)) return fail(TRANS("Select notes within one take range."));
            const auto comps=group["comps"];
            int matching=0;
            if (auto* items=comps.getArray()) for (const auto& c:*items) {
                const auto outputs=c["outputClipIds"];
                const auto* ids=outputs.getArray();
                if (!ids || !std::all_of(clips.begin(),clips.end(),[&](const auto& id){return ids->contains(id);})) continue;
                ++matching;
                const auto key=c["id"].toString();
                if (next.comp.isEmpty() || key==group["activeCompId"].toString()) next.comp=key;
            }
            if (next.comp.isEmpty() || (matching>1 && next.comp!=group["activeCompId"].toString()))
                return fail(TRANS("Select notes from one take."));
            next.copyRange=bounds;
            for (const auto& c:project_->compChoices) if (c.group==group["id"].toString() && c.comp==next.comp) takeLabel=c.label;
        }
        if (!tools::validMotif(source,int(next.originals.size()),next.footprint.getLength())) return fail(TRANS("Invalid note edit."));
        next.source=source;
        if (next.hasLinkedLyrics)
            next.error=juce::translate("Linked lyrics: audition the variation or place its MIDI notes in a gap.");
        next.label=juce::String::fromUTF8(project_->trackLanes[track].label)+"  /  "+takeLabel+"  /  "+TRANS("Bar")+" "+juce::String(project_->measureNumber(first.startTick));
        next.generation=projectGeneration_;next.revision=historyRevision_;next.historyCursor=noteHistoryCursor_;
        cellPlayers_.erase(player);s=std::move(next);return state();
    }
    if (!s.originals.empty() && (s.generation!=projectGeneration_ || s.revision!=historyRevision_ || s.historyCursor!=noteHistoryCursor_)) {
        s.pending.reset();s.source=juce::var{};s.idea=juce::var{};s.originals.clear();s.label.clear();
        s.error=TRANS("The score changed. Capture the selection again.");
    }
    if (s.pending && s.pending->ready.load(std::memory_order_acquire)) {
        auto reply=std::move(s.pending);
        if (reply->error.isNotEmpty()) s.error=reply->error;
        else if (!tools::validMotif(reply->notes,int(s.originals.size()),s.footprint.getLength()))
            s.error=TRANS("The AI variation did not fit the captured notes.");
        else s.idea=std::move(reply->notes);
    }
    if (action=="status") return state();
    if (action=="cursor") return toolObject({{"destination",cursorTarget()},{"captured",!s.originals.empty()}});
    if (s.originals.empty()) return fail(TRANS("Capture the selection first."));
    const auto span=s.footprint.getLength();
    if (action=="generate" || action=="ai") {
        const int mode=std::clamp(int(req["mode"]),0,5), similarity=std::clamp(int(req["similarity"]),20,95);
        if (action=="ai" && !activeAi_) return fail(TRANS("Connect AI in the tool window first."));
        s.error.clear();s.pending.reset();
        if (action=="generate") {
            s.idea=tools::varyMotif(s.source,span,project_->ppq,mode,similarity,juce::Random::getSystemRandom());
        } else {
            s.pending=std::make_shared<MotifAiReply>();
            const char* styles[]{"free variation","new ending","rhythmic displacement","articulation","contour","sequence"};
            const auto data=toolObject({{"ppq",project_->ppq},{"span",span},{"notes",s.source},{"style",styles[mode]},{"similarityPercent",similarity}});
            const auto prompt="Compose a playable variation of this MIDI motif. Keep one output note per input in the same array order. "
                "at and length are integer ticks relative to the motif start. Every note must end within span. Pitch is 0..127, velocity 1..127. "
                "Preserve the requested resemblance and musical contour. "+juce::JSON::toString(data,true);
            aiConnectionWorker_.addJob([provider=activeAi_,weak=std::weak_ptr<MotifAiReply>(s.pending),prompt]{
                if (weak.expired()) return;
                juce::var result;
                const auto outcome=provider->request(prompt,tools::motifSchema,{},result);
                if (auto reply=weak.lock()) {
                    reply->error=outcome.getErrorMessage();
                    reply->notes=result["notes"];
                    reply->ready.store(true,std::memory_order_release);
                }
            });
        }
        return state();
    }
    const bool original=action=="original", listen=original || action=="listen", place=action=="place";
    if (!listen && !place && action!="fork") return fail(TRANS("Unknown tool action."));
    const auto notes=original?s.source:s.idea;
    if (s.pending || !tools::validMotif(notes,int(s.originals.size()),span)) return fail(TRANS("Generate a variation first."));
    if (!project_->addedClips.empty()) return fail(TRANS("Save recorded clips before editing with a tool."));
    std::unique_ptr<OstfpPreview> trial;
    std::vector<ScoreCompChoice> auditionComps;
    if (listen && s.comp.isNotEmpty()) for (const auto& c:project_->compChoices)
        if (c.track==owner && c.comp==s.comp && !c.active) auditionComps.push_back(c);
    if (auto r=project_->compPlayback(auditionComps,trial);r.failed()) return fail(r.getErrorMessage());
    auto dest=track;
    auto start=s.footprint.getStart();
    auto range=s.copyRange;
    auto take=s.legacyTake;
    auto comp=s.comp;
    juce::String destinationClip;
    juce::MemoryBlock before;
    OstfpPreview::TakeCopy copy{comp};
    if (place) {
        if (!selectedTrack_ || *selectedTrack_>=project_->sourceTrackCount() || project_->trackKinds[*selectedTrack_]!=TrackKind::pitched)
            return fail(TRANS("Select a destination MIDI track."));
        dest=*selectedTrack_;start=cursorTick_;
        if (start<0 || span>project_->playbackEndTick()-start) return fail(TRANS("The motif extends beyond the song."));
        range={start,start+span};take=editingTake(dest,takeRange());comp.clear();
        const auto& owners=project_->takes(dest);
        const auto destinationId=project_->trackIds[int(dest)];
        const ScoreCompChoice* groupAtCursor=nullptr;
        for (const auto& c:project_->compChoices) if (c.track==destinationId && c.ticks.intersects(range)) {
            if (!c.ticks.contains(range)) return fail(TRANS("Choose a gap within one take range."));
            groupAtCursor=&c;
            if (c.active) comp=c.comp;
        }
        if (groupAtCursor) {
            if (workspaceMode_==WorkspaceMode::live) for (const auto& chosen:cueCompChoices(groupAtCursor->ticks,int(dest)))
                if (chosen.group==groupAtCursor->group) comp=chosen.comp;
            if (comp.isEmpty()) return fail(TRANS("Choose a gap within one take range."));
            const auto score=juce::JSON::parse(project_->sourceScore.toString());
            const auto groups=score["takeGroups"];
            juce::var outputs;
            if (auto* list=groups.getArray()) for (const auto& group:*list) if (group["trackId"]==destinationId) {
                const auto cs=group["comps"];
                if (auto* entries=cs.getArray()) for (const auto& c:*entries) if (c["id"]==comp) outputs=c["outputClipIds"];
            }
            const auto clips=score["tracks"][int(dest)]["clips"];
            if (auto* list=clips.getArray()) for (const auto& clip:*list) {
                if (!outputs.isArray() || !outputs.getArray()->contains(clip["id"])) continue;
                const juce::int64 at=clip["start"],len=clip["duration"];
                if (!juce::Range<juce::int64>(at,at+len).contains(range)) continue;
                if (destinationClip.isNotEmpty()) return fail(TRANS("Choose a gap within one take range."));
                destinationClip=clip["id"].toString();
                const auto events=clip["notes"];
                if (auto* ns=events.getArray()) for (const auto& n:*ns) {
                    const juce::int64 onset=at+juce::int64(n["start"]);
                    if (range.intersects({onset,onset+juce::int64(n["duration"])})) return fail(TRANS("The destination already contains notes."));
                }
            }
            if (destinationClip.isEmpty()) return fail(TRANS("Choose a gap within one take range."));
        } else {
            for (const auto& n:project_->pitchedNotes[dest]) if (owners.takeOf(n.id)==(take?take:owners.adoptedAt(n.startTick)) && range.intersects({n.startTick,n.endTick}))
                return fail(TRANS("The destination already contains notes."));
        }
    } else if (!listen) {
        if (auto r=trial->addScoreTake(track,range,before,&copy);r.failed()) return fail(r.getErrorMessage());
        comp=copy.newComp;take=0;
    }
    std::vector<NoteEdit> edits;
    if (!original) for (size_t i=0;i<s.originals.size();++i) {
        auto n=s.originals[i];const auto v=notes[int(i)];
        n.startTick=start+juce::int64(v["at"]);n.endTick=n.startTick+juce::int64(v["length"]);
        n.pitch=int(v["pitch"]);n.velocity=int(v["velocity"]);
        const auto clip=s.clipBounds.find(n.clipId);
        if (!place && (clip==s.clipBounds.end() || !clip->second.contains(juce::Range<juce::int64>{n.startTick,n.endTick})))
            return fail(TRANS("This variation crosses a clip boundary. Use a gap or generate another variation."));
        if (!listen && !place) {
            const auto it=copy.noteIds.find(n.id);
            if (it==copy.noteIds.end()) return fail(TRANS("Select notes from one take."));
            n.id=it->second;
        }
        if (place) {n.id.clear();n.clipId=destinationClip;n.enabled=true;}
        edits.push_back({place?NoteEdit::insert:NoteEdit::change,n});
    }
    juce::StringArray ids;
    if (!edits.empty()) if (auto r=trial->editNotes(dest,edits,before,ids,range,take,comp);r.failed()) return fail(r.getErrorMessage());
    if (listen) {
        cellPlayers_.erase(player);
        auto r=startCellPlayer(track,{audition,"",s.footprint,1},player,std::move(trial),take,false);
        return r.failed()?fail(r.getErrorMessage()):state();
    }
    before=project_->sourceScore;
    if (auto r=project_->restoreNoteScore(trial->sourceScore);r.failed()) return fail(r.getErrorMessage());
    cellPlayers_.erase(player);rememberScoreEdit(std::move(before),place?"Place motif variation":"Create motif take");
    refreshTrackTheory(dest);
    const bool restart=transportActive_ && !livePerformanceActive_;
    if (restart) stopTransport();else if (transportActive_) publishLiveNotes();
    finishNoteEdit(restart);
    s.revision=historyRevision_;s.historyCursor=noteHistoryCursor_;
    s.error=place?TRANS("Placed at the cursor."):TRANS("New take created. The adopted take is unchanged.");
    return state();
}
