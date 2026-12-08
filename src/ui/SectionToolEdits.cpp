#include "ui/MainComponent.h"
#include "plugins/tools/TrackTool.h"
#include "plugins/tools/NoteSplitPlan.h"
#include "ui/SdkToolProposals.h"
#include "plugins/tools/MidiPattern.h"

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

juce::var MainComponent::learningGuideRequest(const juce::String& trackId,const juce::String& auditionId,
                                             const juce::var& request) {
    using namespace ostfstudio;
    const auto action = request["action"].toString();
    const CellKey playerKey{trackId,auditionId};
    if (action == "stop") {
        cellPlayers_.erase(playerKey);
        return fields({{"ok",true}});
    }
    if (action == "settingsChanged") {
        markSessionEdited(false);
        return fields({{"ok",true}});
    }
    const int index = project_ ? project_->trackIds.indexOf(trackId) : -1;
    if (index < 0 || size_t(index) >= project_->sourceTrackCount()
        || size_t(index) >= trackControls_.size() || project_->trackKinds[size_t(index)] != TrackKind::pitched) {
        cellPlayers_.erase(playerKey);
        return fields({{"ready",false},{"instrument",""},{"error",TRANS("Open this guide on a pitched track.")}});
    }

    const auto track = size_t(index);
    const auto& owner = *trackControls_[track];
    const auto destination = owner.outputTrack.value_or(track);
    if (destination >= trackControls_.size()) {
        cellPlayers_.erase(playerKey);
        return fields({{"ready",false},{"instrument",""},{"error",TRANS("Track not found.")}});
    }
    const auto& instrument = *trackControls_[destination];
    const bool ready = instrument.instance && instrument.playableInstrument && instrument.instance->acceptsMidi()
        && !instrument.instrumentPower.bypassed->load() && !midiOutputs_.contains(trackId) && !recordTrack_;
    if (action == "guideContext") {
        if (!ready) cellPlayers_.erase(playerKey);
        return fields({{"ready",ready},{"instrument",ready ? instrument.instance->getName() : juce::String{}}});
    }
    if (action != "guideListen") return failure(TRANS("Unknown tool action."));
    if (!ready) {
        cellPlayers_.erase(playerKey);
        return fields({{"ready",false},{"instrument",""},{"error",TRANS("Assign an active local instrument to audition this guide.")}});
    }

    // A chromatic octave and back takes 25 notes. An A/B preview can play two.
    constexpr int maxAuditionNotes = 50;
    constexpr int maxAuditionStartMs = 40000;
    const auto* notes = request["notes"].getArray();
    if (!notes || notes->isEmpty() || notes->size() > maxAuditionNotes)
        return failure(TRANS("Invalid guide audition."));
    constexpr int ppq = 1000;
    auto audition = std::make_unique<OstfpPreview>();
    audition->ppq = ppq;
    audition->clock = TempoMap(ppq);
    audition->clock.append(0,60.);
    audition->ticksPerBar = 4 * ppq;
    audition->previewBpm = 60.;
    audition->trackKinds = project_->trackKinds;
    audition->pitchedNotes.resize(trackControls_.size());

    // One transient tick equals one millisecond. Only the study notes enter this playback plan.
    int end = 0;
    for (const auto& event : *notes) {
        if (!event.isArray() || event.size() != 3 || !event[0].isInt() || !event[1].isInt() || !event[2].isInt())
            return failure(TRANS("Invalid guide audition."));
        const int pitch = event[0], start = event[1], duration = event[2];
        if (!juce::isPositiveAndBelow(pitch,128) || !juce::isPositiveAndBelow(start,maxAuditionStartMs)
            || duration < 15 || duration > 1500)
            return failure(TRANS("Invalid guide audition."));
        audition->pitchedNotes[track].push_back({start,start+duration,pitch,80,true,{},true});
        end = std::max(end,start+duration);
    }
    end += 450;
    const auto bars = (end + audition->ticksPerBar - 1) / audition->ticksPerBar;
    audition->bars = {1,1+int(bars)};
    audition->durationTicks = audition->playbackEndTick();
    audition->meters.push_back({0,4,4,1});

    // A track can select a patch on a shared instrument via a program change.
    if (track < project_->programChanges.size()) {
        const OstfpPreview::ProgramChange* current = nullptr;
        for (const auto& change : project_->programChanges[track])
            if (change.tick <= cursorTick_ && (owner.outputTrack || change.channel.value_or(owner.midiChannel) == owner.midiChannel)
                && (!current || std::tie(change.tick,change.order,change.ordinal) > std::tie(current->tick,current->order,current->ordinal)))
                current = &change;
        if (current) {
            audition->programChanges.resize(trackControls_.size());
            auto patch = *current;
            patch.tick = 0;
            audition->programChanges[track].push_back(patch);
        }
    }
    cellPlayers_.erase(playerKey);
    const auto result = startCellPlayer(track,{auditionId,"",{0,end},1},playerKey,std::move(audition),0,false,false);
    return result.wasOk() ? fields({{"ok",true}}) : failure(result.getErrorMessage());
}

juce::var MainComponent::sectionToolRequest(const juce::String& trackId,const juce::String& auditionId,unsigned flags,const juce::var& request,
                                            std::vector<ostfstudio::NoteEdit>* boundaryEdits) {
    using namespace ostfstudio;
    const auto command=request["action"].toString(), key=request["section"].toString();
    const CellKey playerKey{trackId,auditionId};
    if (command=="stop") { cellPlayers_.erase(playerKey); return fields({{"ok",true}}); }
    if (!project_ || !canEditTracks() || recordTrack_) return failure(TRANS("Finish recording or loading before editing notes."));
    const int index=project_->trackIds.indexOf(trackId);
    const bool global=trackId.isEmpty() && (flags & tools::globalScope);
    const bool voicing=trackId=="studio-chord-voicing" && project_->chordVoicingTrack.has_value() && (flags & tools::voicingScope);
    if (!voicing && !global && (index<0 || size_t(index)>=project_->sourceTrackCount())) return failure(TRANS("Track not found."));
    const bool audio=!voicing && !global && project_->trackKinds[size_t(index)]==TrackKind::audio;
    if (command=="context") return fields({{"scope",global?"global":voicing?"voicing":audio?"audio":"midi"},{"track",trackId}});
    if (command=="settingsChanged") {markSessionEdited(); return fields({{"ok",true}});}
    if (global || audio || voicing) return failure(TRANS("This tool does not support this target."));
    const size_t track=size_t(index);
    const bool guitar=(flags & tools::guitarNotes)!=0;
    const bool splitter=(flags & tools::splitNotes)!=0;
    if (splitter && (key!="selected" || (command!="read" && command!="split")))
        return failure(TRANS("Select notes on the owning track."));
    const bool patternTool=(flags & tools::patternTools)!=0;
    if (patternTool && (key!="selected" || (command!="patternPreview" && command!="patternApply" && command!="patternListen")))
        return failure(TRANS("Invalid note edit."));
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
    if (flags & tools::practiceNotes) {
        if (command=="practicePosition") {
            const auto it=cellPlayers_.find(playerKey);
            const auto tick=it!=cellPlayers_.end() && it->second->transport.isRunning()
                ? it->second->transport.positionTick() : transportActive_ ? transport_.positionTick() : juce::int64(-1);
            return fields({{"tick",tick}});
        }
        if (command!="practiceContext" && command!="practiceListen" && command!="practiceApply")
            return failure(TRANS("Invalid note edit."));
        if (selectedTrack_!=track || !pianoGrid_.editable || !project_->addedClips.empty() || chordReviewBlocksSwitch())
            return failure(TRANS("Select the owning MIDI track and finish pending edits."));
        const int bars=request["length"];
        if (bars!=1 && bars!=2 && bars!=4 && bars!=8) return failure(TRANS("Invalid note edit."));
        const auto first=project_->measureNumber(cursorTick_);
        const auto at=project_->measureStart(first);
        auto limit=project_->playbackEndTick();
        const auto editRange=takeRange();
        const int take=editingTake(track,editRange);
        if (take || workspaceMode_==WorkspaceMode::live) {
            if (!editRange.contains(at)) return failure(TRANS("Place the cursor in a complete editable bar on this track."));
            limit=std::min(limit,editRange.getEnd());
        }
        juce::Array<juce::var> measures;
        auto end=at;
        for (int i=0;i<bars;++i) {
            const auto next=project_->measureStart(first+i+1);
            if (next<=end || next>limit) break;
            const auto m=activeMeter(project_->meters,double(end),{0,project_->meterBeats,project_->beatUnit});
            measures.add(fields({{"number",first+i},{"at",end},{"end",next},{"n",m.numerator},{"d",m.denominator},{"bpm",project_->clock.bpmAt(end)}}));
            end=next;
        }
        if (measures.isEmpty()) return failure(TRANS("Place the cursor in a complete editable bar on this track."));
        const auto stamp=juce::String(projectGeneration_)+"/"+juce::String(historyRevision_)+"/"+trackId+"/"+juce::String(at)+"/"+juce::String(end)+"/"+juce::String(take);
        if (command=="practiceContext") return fields({{"bars",measures},{"stamp",stamp}});
        if (stamp!=request["stamp"].toString()) return failure(TRANS("The target has changed. Preview again."));
        const auto* events=request["hits"].getArray();
        if (!events || events->isEmpty() || events->size()>8192) return failure(TRANS("Invalid note edit."));
        const juce::Range<juce::int64> span(at,end);
        std::vector<NoteEdit> edits;
        std::set<std::pair<juce::int64,int>> occupied;
        for (const auto& n:pianoGrid_.notes) occupied.emplace(n.startTick,n.pitch);
        for (const auto& e:*events) {
            if (!e.isArray() || e.size()!=4 || !std::all_of(e.getArray()->begin(),e.getArray()->end(),[](const auto& v){return v.isInt() || v.isInt64();}))
                return failure(TRANS("Invalid note edit."));
            const juce::int64 start=e[0], finish=e[1], pitch=e[2], velocity=e[3];
            if (!span.contains(start) || finish<=start || finish>end || pitch<0 || pitch>127 || velocity<1 || velocity>127)
                return failure(TRANS("Invalid note edit."));
            if (occupied.emplace(start,int(pitch)).second)
                edits.push_back({NoteEdit::insert,{start,finish,int(pitch),int(velocity),true}});
        }
        juce::MemoryBlock before;
        juce::StringArray ids;
        if (command=="practiceListen") {
            std::unique_ptr<OstfpPreview> copy;
            if (auto r=project_->compPlayback({},copy);r.failed()) return failure(r.getErrorMessage());
            if (!edits.empty()) if (auto r=copy->editNotes(track,edits,before,ids,span,take);r.failed()) return failure(r.getErrorMessage());
            cellPlayers_.erase(playerKey);
            auto r=startCellPlayer(track,{auditionId,"",span,1},playerKey,std::move(copy),take,true);
            if (r.failed()) return failure(r.getErrorMessage());
        } else if (!edits.empty()) {
            if (auto r=project_->editNotes(track,edits,before,ids,span,take);r.failed()) return failure(r.getErrorMessage());
            committed(std::move(before),"Practice Drummer");
        }
        return fields({{"count",int(edits.size())}});
    }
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
    juce::Range<juce::int64> range;
    const auto whole=juce::Range<juce::int64>(0,project_->playbackEndTick());
    const PreviewTransport::LiveSection* section=nullptr;
    juce::String previous,previousTake;
    const PreviewTransport::LiveSection* preceding=nullptr;
    juce::Array<juce::var> choices;
    juce::Array<juce::var> ranges;
    juce::String preferred;
    const auto shown=command=="targets" && selectedTrack_==track ? takeRange() : juce::Range<juce::int64>{};
    auto describe=[&](const juce::String& id,const juce::String& label,juce::Range<juce::int64> span) {
        juce::Array<juce::var> options;
        const int editing=shown.contains(span) ? editingTake(track,shown) : 0;
        for (const auto& t:toolTakes(*project_,track,span)) {
            bool picked=editing && t.number==editing;
            if (workspaceMode_==WorkspaceMode::live && t.comp) {
                const auto pick=auditionComps_.find(t.comp->group);
                picked=pick!=auditionComps_.end() && pick->second==t.comp->comp;
            }
            options.add(fields({{"id",t.key},{"name",t.label},{"active",t.active},{"editing",picked}}));
        }
        return fields({{"id",id},{"name",label},{"takes",options}});
    };
    const auto sections=LiveSections::sourceSections(*project_);
    for (const auto& s:sections) {
        const auto sectionKey="section/"+s.id;
        if (command=="targets") {
            auto entry=describe(sectionKey,s.name,s.ticks);
            entry.getDynamicObject()->setProperty("current",workspaceMode_==WorkspaceMode::live ? live_.range()==s.ticks : s.ticks.contains(cursorTick_));
            choices.add(entry);
        }
        if (sectionKey==key) {section=&s; break;}
        previous=sectionKey;
        preceding=&s;
    }
    if (section) range=section->ticks;
    if (!guitar && (command=="targets" || key=="track" || key.startsWith("chord/") || key.startsWith("group/"))) {
        auto add=[&](const juce::String& id,const juce::String& label,juce::Range<juce::int64> ticks) {
            if (ticks.isEmpty()) return;
            if (command=="targets") ranges.add(describe(id,label,ticks));
            if (key==id) range=ticks;
        };
        add("track",TRANS("Entire MIDI track"),whole);
        if (command=="targets" || key.startsWith("chord/")) {
            const auto score=juce::JSON::parse(project_->sourceScore.toString());
            const auto chords=score["harmony"]["chords"];
            if (const auto* list=chords.getArray()) for (auto& chord:*list) {
                const juce::int64 at=chord["start"], duration=chord["duration"];
                const auto id="chord/"+chord["id"].toString();
                if (command!="targets" && key!=id) continue;
                const auto ticks=whole.getIntersectionWith({at,at+duration});
                const auto meter=activeMeter(project_->meters,double(at),{0,project_->meterBeats,project_->beatUnit});
                const double beat=1.+double(at-project_->measureStart(project_->measureNumber(at)))*meter.denominator/(4.*project_->ppq);
                const auto beatText=beat==std::floor(beat)?juce::String(int(beat)):juce::String(beat,2);
                const auto place=juce::String(project_->measureNumber(at))+":"+beatText;
                add(id,place+"  "+chord["label"].toString(),ticks);
                if (selectedGlobal_==TimelineLane::chord && ticks.contains(selectedGlobalTick_)) preferred=id;
            }
        }
        std::set<juce::String> groups;
        for (const auto& c:project_->compChoices) if (c.track==trackId && groups.insert(c.group).second)
            add("group/"+c.group,TRANS("Take range")+" · "+TRANS("Bar")+" "+juce::String(project_->measureNumber(c.ticks.getStart())),c.ticks);
    }
    if (command=="targets") {
        if (!guitar && preferred.isEmpty() && selectedTrack_==track && pianoGrid_.editable && !pianoGrid_.selection.isEmpty()) preferred="selected";
        return fields({{"sections",choices},{"ranges",ranges},{"preferred",preferred},{"track",juce::String::fromUTF8(project_->trackLanes[track].label)}});
    }
    if (!selected && range.isEmpty()) return failure(TRANS("This section has changed. Refresh the target."));
    if (selected && (selectedTrack_!=track || !pianoGrid_.editable)) return failure(TRANS("Select notes on the owning track."));

    if (selected) range=takeRange();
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
    if (patternTool) {
        namespace pat=tools::pattern;
        const auto kind=(flags & tools::transposeNotes)?pat::Kind::transpose:(flags & tools::chordNotes)?pat::Kind::chord:(flags & tools::rhythmNotes)?pat::Kind::rhythm:
                        (flags & tools::arpeggioNotes)?pat::Kind::arpeggio:(flags & tools::legatoNotes)?pat::Kind::legato:pat::Kind::quantize;
        const auto params=request["settings"].getArray();
        if (!params || (params->size()!=3 && !(kind==pat::Kind::rhythm && params->size()==4)) || !std::all_of(params->begin(),params->end(),[](const auto& v){return v.isInt();}))
            return failure(TRANS("Invalid note edit."));
        const pat::Settings settings{int((*params)[0]),int((*params)[1]),int((*params)[2]),params->size()==4 ? int((*params)[3]) : 0};
        if (!pat::valid(kind,settings)) return failure(TRANS("Invalid note edit."));
        if (!project_->addedClips.empty()) return failure(TRANS("Save recorded clips before editing with a tool."));
        const auto bar=song.measureRange(cursorTick_);
        auto allowed=take || workspaceMode_==WorkspaceMode::live ? range : whole;
        if (!pianoGrid_.editSection.isEmpty()) allowed=allowed.getIntersectionWith(pianoGrid_.editSection);
        if (kind==pat::Kind::rhythm && (!whole.contains(cursorTick_) || !allowed.contains(bar)))
            return failure(TRANS("Place the cursor in a complete editable bar on this track."));
        juce::Array<juce::var> drumSounds;
        juce::String sound;
        int pitch=settings.extra;
        if (kind==pat::Kind::rhythm && song.trackKinds[track]==TrackKind::drum) {
            const auto& slots=song.slotsByTrack[track];
            if (slots.empty()) return failure(TRANS("Select a drum kit first."));
            for (const auto& slot:slots) drumSounds.add(fields({{"id",slot.id},{"label",slot.name}}));
            const auto wanted=request["slot"].toString();
            auto it=std::find_if(slots.begin(),slots.end(),[&](const auto& slot){return slot.id==wanted;});
            if (it==slots.end()) it=slots.begin();
            sound=it->id; pitch=it->pitch; mix(sound.hashCode64());
        }
        mix(flags); mix(settings.choice); mix(settings.amount); mix(settings.extra);
        if (kind==pat::Kind::rhythm) {mix(bar.getStart()); mix(settings.rotation);}
        const auto stamp=juce::String::toHexString(static_cast<juce::int64>(token));
        if (command!="patternPreview" && stamp!=request["stamp"].toString())
            return failure(TRANS("The target has changed. Preview again."));
        std::vector<NoteEdit> edits;
        juce::Array<juce::var> display;
        std::set<std::pair<juce::int64,int>> occupied;
        for (const auto& n:pianoGrid_.notes)
            if (sound.isEmpty() || n.slotId==sound) occupied.emplace(n.startTick,n.pitch);
        auto add=[&](NoteEdit::Action action,PitchedNote n,juce::int64 before) {
            if (display.size()<256)
                display.add(fields({{"at",n.startTick},{"end",n.endTick},{"pitch",n.pitch},{"before",before},{"sourcePitch",kind==pat::Kind::transpose && included.contains(n.id)?included.at(n.id).pitch:n.pitch}}));
            edits.push_back({action,std::move(n)});
        };
        if (kind==pat::Kind::rhythm) {
            for (const auto& pulse:pat::rhythm(bar.getStart(),bar.getEnd(),settings))
                if (occupied.emplace(pulse.at,pitch).second)
                    add(NoteEdit::insert,{pulse.at,pulse.end,pitch,pulse.velocity,true,{},false,{},sound},pulse.at);
        } else if (kind==pat::Kind::legato) {
            for (const auto& edit:pianoGrid_.legatoChanges(settings)) {
                const auto& n=edit.note;
                if (included.contains(n.id) && allowed.contains(n.startTick) && n.endTick<=allowed.getEnd())
                    add(NoteEdit::change,n,n.startTick);
            }
        } else if (kind==pat::Kind::arpeggio) {
            std::map<std::pair<juce::String,juce::int64>,std::vector<PitchedNote>> groups;
            for (const auto& [id,n]:included)
                if (allowed.contains(n.startTick)) groups[{n.clipId,n.startTick}].push_back(n);
            for (auto& [key,voices]:groups) {
                if (voices.size()<2 || std::any_of(voices.begin(),voices.end(),[&](const auto& n) {
                    return n.fixedTrigger || song.vocalNotes.contains(n.id);
                })) continue;
                std::stable_sort(voices.begin(),voices.end(),[](const auto& a,const auto& b){return a.pitch<b.pitch;});
                auto end=allowed.getEnd();
                for (const auto& n:voices) end=std::min(end,n.endTick);
                std::vector<pat::ArpStep> steps;
                if (!pat::arpeggiate(key.second,end,int(voices.size()),song.ppq,settings,8192-edits.size(),steps))
                    return failure(TRANS("Select fewer notes."));
                // Duplicate before changing the original event so every repeat uses its original metadata.
                std::vector<NoteEdit> originals;
                for (size_t i=0;i<steps.size();++i) {
                    const auto& step=steps[i];
                    auto n=voices[size_t(step.voice)];
                    n.startTick=step.start; n.endTick=step.end;
                    if (i<voices.size()) originals.push_back({NoteEdit::change,std::move(n)});
                    else add(NoteEdit::duplicate,std::move(n),key.second);
                }
                for (auto& original:originals) add(original.action,std::move(original.note),key.second);
            }
        } else {
            for (const auto& [id,n]:included) {
                if (!allowed.contains(n.startTick)) continue;
                if (kind==pat::Kind::transpose) {
                    const int pitch=pat::transposePitch(n.pitch,settings);
                    if (pitch<0 || pitch>127) return failure(TRANS("Transposition exceeds the MIDI note range."));
                    if (pitch!=n.pitch) {
                        auto moved=n; moved.pitch=pitch;
                        add(NoteEdit::change,moved,n.startTick);
                    }
                } else if (kind==pat::Kind::chord) {
                    for (int pitch:pat::chord(n.pitch,settings)) if (occupied.emplace(n.startTick,pitch).second) {
                        auto copy=n; copy.pitch=pitch;
                        add(NoteEdit::duplicate,copy,n.startTick);
                    }
                } else {
                    const auto sourceBar=song.measureRange(n.startTick);
                    const auto dest=pat::quantize(n.startTick,sourceBar.getStart(),sourceBar.getEnd(),song.ppq,settings);
                    const auto delta=dest-n.startTick;
                    if (!delta || !allowed.contains(dest) || n.endTick+delta>allowed.getEnd()) continue;
                    auto moved=n; moved.startTick+=delta; moved.endTick+=delta;
                    add(NoteEdit::change,moved,n.startTick);
                }
                if (edits.size()>8192) return failure(TRANS("Select fewer notes."));
            }
        }
        if (edits.size()>8192) return failure(TRANS("Select fewer notes."));
        if (command=="patternPreview") {
            const auto label=kind==pat::Kind::rhythm ? TRANS("Bar")+" "+juce::String(song.measureNumber(cursorTick_)) : TRANS("Selected notes")+" "+juce::String(int(included.size()));
            return fields({{"preview",display},{"selected",int(included.size())},{"count",int(edits.size())},{"stamp",stamp},{"target",label},{"drums",drumSounds},{"slot",sound},
                           {"barStart",bar.getStart()},{"barEnd",bar.getEnd()}});
        }
        const auto clipRange=kind==pat::Kind::rhythm ? bar : allowed;
        if (command=="patternListen") {
            auto span=bar;
            if (kind!=pat::Kind::rhythm) {
                if (included.empty()) return failure(TRANS("Select notes on the owning track."));
                const auto& first=included.begin()->second;
                span={first.startTick,first.endTick};
                for (const auto& [id,n]:included) span=span.getUnionWith({n.startTick,n.endTick});
                for (const auto& edit:edits) span=span.getUnionWith({edit.note.startTick,edit.note.endTick});
            }
            std::unique_ptr<OstfpPreview> copy;
            if (auto r=project_->compPlayback({},copy);r.failed()) return failure(r.getErrorMessage());
            juce::MemoryBlock before; juce::StringArray ids;
            if (!edits.empty()) if (auto r=copy->editNotes(track,edits,before,ids,clipRange,take);r.failed()) return failure(r.getErrorMessage());
            cellPlayers_.erase(playerKey);
            auto r=startCellPlayer(track,{auditionId,"",span,1},playerKey,std::move(copy),take,false);
            return r.wasOk()?fields({{"ok",true}}):failure(r.getErrorMessage());
        }
        if (!edits.empty()) {
            juce::MemoryBlock before; juce::StringArray ids;
            const auto selection=pianoGrid_.selection;
            if (auto r=project_->editNotes(track,edits,before,ids,clipRange,take);r.failed()) return failure(r.getErrorMessage());
            const char* label=kind==pat::Kind::rhythm?"Generate rhythm":kind==pat::Kind::chord?"Create chords":
                 kind==pat::Kind::transpose?"Transpose notes":kind==pat::Kind::arpeggio?"Arpeggiate chords":kind==pat::Kind::legato?"Connect notes":"Quantize notes";
            committed(std::move(before),label);
            pianoGrid_.selection=kind==pat::Kind::rhythm?ids:selection;
            if (pianoGrid_.selectionChanged) pianoGrid_.selectionChanged();
            pianoGrid_.repaint();
        }
        return fields({{"ok",true}});
    }
    const auto stamp=juce::String::toHexString(static_cast<juce::int64>(token));
    if (splitter) {
        juce::Array<juce::var> meters;
        for (const auto& m:song.meters)
            meters.add(fields({{"at",m.tick},{"n",m.numerator},{"d",m.denominator},{"bar",m.firstBar}}));
        auto snapshot=fields({{"notes",notes},{"ppq",song.ppq},{"meters",meters},{"stamp",stamp},
                              {"editRevision",static_cast<juce::int64>(historyRevision_)},
                              {"splitProposalBytes",tools::splitProposalByteLimit}});
        if (command=="read") return snapshot;
        if (request["stamp"]!=stamp || included.empty()) return failure(TRANS("The target has changed. Preview again."));
        if (!project_->addedClips.empty()) return failure(TRANS("Save recorded clips before editing with a tool."));
        tools::SplitPlan plan;
        juce::StringArray stagedIds;
        if (request.hasProperty("proposal")) {
            if (!request["proposal"].isString()) return failure(TRANS("Invalid note edit."));
            const auto wire=request["proposal"].toString().toStdString();
            if (auto r=readSdkNoteSplits(wire,notes,plan); r.failed())
                return failure(TRANS("Invalid note edit.") + " (" + r.getErrorMessage() + ")");
            juce::Array<juce::var> occupied, fresh;
            for (const auto& group : plan.groups)
                for (size_t i=1; i<group.strokes.size(); ++i) fresh.add("note-" + juce::Uuid().toString());
            if (!fresh.isEmpty()) {
                // Only existing IDs colliding with the proposed reservations affect the SDK result.
                // Keep large song inventories out of the embedded JS call.
                std::set<juce::String> proposed;
                for (const auto& id : fresh) proposed.insert(id.toString());
                for (const auto* tracks : {&song.pitchedNotes,&song.drumNotes})
                    for (const auto& events : *tracks)
                        for (const auto& note : events) if (proposed.contains(note.id)) occupied.add(note.id);
            }
            // Earlier tools returned only the stamp, which has already matched the live selection above.
            const auto expected=request.getProperty("editRevision",snapshot["editRevision"]);
            if ((!expected.isInt() && !expected.isInt64()) || static_cast<juce::int64>(expected)<0)
                return failure(TRANS("Invalid note edit."));
            if (auto r=sdktool::stageSplitIds(wire,notes,expected,static_cast<juce::int64>(historyRevision_),occupied,fresh,stagedIds); r.failed())
                return failure(TRANS("Invalid note edit.") + " (" + r.getErrorMessage() + ")");
        } else {
            tools::SplitSettings settings;
            if (!settings.decode(request["settings"])) return failure(TRANS("Invalid note edit."));
            plan=tools::splitPlan(snapshot,settings);
            if (plan.overflow) return failure(TRANS("Select fewer notes or reduce split density."));
        }
        std::vector<NoteEdit> edits;
        auto keep=pianoGrid_.selection;
        int nextId=0;
        for (const auto& group:plan.groups) {
            if (group.strokes.empty()) continue;
            // Allocate duplicates in proposal order, then update the source ID.
            for (size_t pass=1;pass<=group.strokes.size();++pass) {
                const auto i=pass==group.strokes.size()?0:pass;
                auto note=included.at(group.id);
                const auto& stroke=group.strokes[i];
                if (!i && stroke.at==note.startTick && stroke.end==note.endTick && note.velocity==stroke.velocity) {
                    continue;
                }
                if (i==0) keep.removeString(group.id);
                note.startTick=stroke.at; note.endTick=stroke.end; note.velocity=stroke.velocity;
                const auto id=i && !stagedIds.isEmpty() ? stagedIds[nextId++] : juce::String{};
                edits.push_back({i?NoteEdit::duplicate:NoteEdit::change,std::move(note),id});
            }
        }
        if (edits.empty()) return fields({{"ok",true}});
        juce::MemoryBlock before;juce::StringArray ids;
        if (auto r=project_->editNotes(track,edits,before,ids,range,take);r.failed()) return failure(r.getErrorMessage());
        committed(std::move(before),"Split selected notes");
        ids.addArray(keep);pianoGrid_.selection=ids;
        if (pianoGrid_.selectionChanged) pianoGrid_.selectionChanged();
        pianoGrid_.repaint();
        return fields({{"ok",true}});
    }
    if (command=="read") {
        juce::Array<juce::var> bars;
        auto display=range;
        if (selected && !included.empty()) {
            display={included.begin()->second.startTick,included.begin()->second.endTick};
            for (const auto& [id,n]:included) display=display.getUnionWith({n.startTick,n.endTick});
        }
        if (!guitar && !display.isEmpty()) {
            for (auto bar=song.measureNumber(display.getStart());; ++bar) {
                const auto at=song.measureStart(bar);
                if (at>=display.getEnd()) break;
                const auto next=song.measureStart(bar+1);
                if (next<=at) break;
                const auto m=activeMeter(song.meters,double(at),{0,song.meterBeats,song.beatUnit});
                bars.add(fields({{"bar",bar},{"at",at},{"end",next},{"beats",m.numerator},{"beatUnit",m.denominator}}));
            }
        }
        juce::StringArray pianoTakes;
        if (selected && !guitar) for (const auto& [id,note]:included) {
            const auto comp=std::find_if(song.compChoices.begin(),song.compChoices.end(),[&](const ScoreCompChoice& c) {
                return c.track==trackId && c.active && c.ticks.contains(note.startTick);
            });
            pianoTakes.addIfNotAlreadyThere(comp!=song.compChoices.end()?comp->label:"Take "+juce::String(owners.takeOf(id)));
            if (pianoTakes.size()>1) break;
        }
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
        juce::var musicalContext;
        if (!guitar && !display.isEmpty()) {
            const auto meter=activeMeter(song.meters,double(display.getStart()),{0,song.meterBeats,song.beatUnit});
            juce::Array<juce::var> chords;
            auto addChord=[&](juce::int64 tick) {
                const auto label=song.contextAt(TimelineLane::chord,tick);
                if (label.isNotEmpty()) chords.add(fields({{"bar",song.measureNumber(tick)},{"name",label.substring(0,80)}}));
            };
            addChord(display.getStart());
            if (const auto it=song.globalEdges.find(TimelineLane::chord); it!=song.globalEdges.end()) {
                for (auto edge=std::upper_bound(it->second.begin(),it->second.end(),display.getStart());
                     edge!=it->second.end() && *edge<display.getEnd() && chords.size()<16;++edge) addChord(*edge);
            }
            musicalContext=fields({{"firstBar",song.measureNumber(display.getStart())},{"lastBar",song.measureNumber(display.getEnd()-1)},
                {"meter",juce::String(meter.numerator)+"/"+juce::String(meter.denominator)},{"chords",chords}});
        }
        return fields({{"notes",notes},{"musicalContext",musicalContext},{"bars",bars},{"from",display.getStart()},{"until",display.getEnd()},{"stamp",stamp},{"pianoTake",pianoTakes.size()>1?TRANS("Multiple takes"):pianoTakes.joinIntoString("")},
                       {"previous",selected?juce::String{}:previous},{"previousTake",previousTake},
                       {"precedingPitches",priorChord},
                       {"canFork",section!=nullptr && project_->supportsScoreTakes() && owners.count==1 && target.key!="active" &&
                            (!target.comp || (target.comp->ticks==range && target.comp->comp.isNotEmpty()))}});
    }
    const bool boundary=command=="boundary" && boundaryEdits && section && target.active && !guitar;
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
            if (!section || owners.count!=1 || !project_->supportsScoreTakes() || target.key=="active")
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
