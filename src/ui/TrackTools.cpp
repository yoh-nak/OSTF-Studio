#include "ui/MainComponent.h"
#include "ui/PluginRoles.h"
#include "ui/MotifSession.h"
#include "ui/ScaleProposal.h"
#include "plugins/tools/MotifDiscovery.h"
#include "plugins/tools/PhraseDynamics.h"
#include "plugins/tools/TrackTool.h"
#include <pluginterfaces/vst/ivstcomponent.h>

namespace {
juce::String classKey(const juce::PluginDescription& type) {
    return type.pluginFormatName + "|" + type.manufacturerName + "|" + juce::String::toHexString(type.uniqueId);
}
}
void MainComponent::reviewScaleProposal(juce::Range<juce::int64> range) {
    if (!canEditTracks() || recordTrack_ || range.isEmpty()) return;
    auto report = [this](const juce::String& message) { statusLabel_.setText(message, juce::dontSendNotification); };
    ToolSlot* assigned = nullptr;
    for (auto& slot : globalTools_.toolSlots) {
        if (slot->name == "OSTF Scale Editor") {
            assigned = slot.get();
            if (slot->enabled) break;
        }
    }
    if (assigned && !assigned->enabled) { report(TRANS("Enable the global Scale Editor to request a proposal.")); return; }
    auto* plugin = assigned ? assigned->plugin.get() : nullptr;
    std::unique_ptr<juce::AudioPluginInstance> temporary;
    if (!plugin) {
        juce::String error;
        for (const auto& type : ensurePluginBrowser().types()) {
            if (type.pluginFormatName != "VST3" || type.name != "OSTF Scale Editor" || type.manufacturerName != "OSTF Studio" ||
                (assigned && classKey(type) != assigned->key)) continue;
            temporary = pluginFormats_.createPluginInstance(type, 44100, 512, error);
            plugin = temporary.get();
            break;
        }
        if (!plugin) { report(error.isNotEmpty() ? error : TRANS("Scan OSTF Scale Editor in the plug-in browser.")); return; }
        if (assigned && assigned->state.isNotEmpty()) {
            juce::MemoryBlock state;
            if (state.fromBase64Encoding(assigned->state)) plugin->setStateInformation(state.getData(), int(state.getSize()));
        }
    }
    auto* client = plugin->getVST3Client();
    auto* component = client ? client->getIComponentPtr() : nullptr;
    if (!component) { report(TRANS("Unsupported OSTF tool contract.")); return; }
    auto source = project_->sourceScore;
    juce::Array<juce::var> additions;
    const auto result = ostfstudio::scaleproposal::read(*component, juce::JSON::parse(source.toString()), range, additions);
    if (result.failed()) { report(result.getErrorMessage()); return; }
    juce::StringArray summary;
    for (const auto& row : additions) {
        const auto& tonic = row["tonic"];
        const int alter = tonic["alter"];
        auto name = tonic["step"].toString() + juce::String::repeatedString(alter < 0 ? "b" : "#", std::abs(alter));
        const auto& intervals = *row["intervals"].getArray();
        for (size_t i = 0; i < std::size(SongBasicsPanel::scaleNames); ++i) {
            const auto& steps = SongBasicsPanel::scaleSteps[i];
            if (std::equal(intervals.begin(), intervals.end(), std::begin(steps), std::end(steps),
                           [](const juce::var& interval, int step) { return int(interval) == step; })) {
                name += " " + juce::String(SongBasicsPanel::scaleNames[i]);
                break;
            }
        }
        const auto start = static_cast<juce::int64>(row["start"]);
        summary.add(TRANS("Ticks") + " " + juce::String(start) + " - " + juce::String(start + static_cast<juce::int64>(row["duration"])) +
                    "    " + name + "   " + juce::JSON::toString(row["intervals"], true));
    }
    juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS("Suggest scales for this bar..."),
        summary.joinIntoString("\n"), TRANS("Apply"), TRANS("Cancel"), this,
        juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer<MainComponent>(this), generation = projectGeneration_,
                                             revision = historyRevision_, source = std::move(source), additions](int accepted) {
            if (!accepted || !safe || !safe->canEditTracks() || safe->recordTrack_) return;
            if (safe->projectGeneration_ != generation || safe->historyRevision_ != revision || safe->project_->sourceScore != source) {
                safe->statusLabel_.setText(TRANS("The project has changed."), juce::dontSendNotification);
                return;
            }
            safe->applyGlobalChange(ostfstudio::TimelineLane::scale, {}, additions);
        }));
}
juce::var MainComponent::saveTools(std::size_t track) const {
    juce::Array<juce::var> entries;
    for (const auto& slot : (track==globalToolOwner?globalTools_.toolSlots:trackControls_[track]->toolSlots)) {
        juce::MemoryBlock state;
        if (slot->plugin) slot->plugin->getStateInformation(state);
        auto* entry=new juce::DynamicObject;
        entry->setProperty("class",slot->key);
        entry->setProperty("name",slot->name);
        entry->setProperty("state",state.isEmpty() ? slot->state : state.toBase64Encoding());
        entry->setProperty("enabled",slot->enabled);
        entries.add(juce::var(entry));
    }
    return entries;
}
void MainComponent::restoreTools(std::size_t track,const juce::var& data) {
    auto& strip=toolChain(track);
    if (const auto* entries=data.getArray()) for (const auto& entry:*entries) {
        auto slot=std::make_unique<ToolSlot>();
        slot->key=entry["class"].toString(); slot->name=entry["name"].toString(); slot->state=entry["state"].toString();
        slot->enabled=bool(entry.getProperty("enabled",true));
        strip.toolSlots.push_back(std::move(slot));
    }
    strip.tools.setButtonText((track==globalToolOwner?TRANS("Global Tools"):juce::String("Tools"))+" "+juce::String(int(strip.toolSlots.size())));
}
juce::String MainComponent::toolOwnerId(std::size_t track) const {
    if (track==globalToolOwner || !project_) return {};
    if (project_->chordVoicingTrack==track) return "studio-chord-voicing";
    return project_->trackIds[int(track)];
}
void MainComponent::openTool(std::size_t track,ToolSlot& slot) {
    if (!slot.enabled) return;
    if (slot.plugin) {openToolWindow(track,slot); return;}
    for (const auto& type:ensurePluginBrowser().types()) if (classKey(type)==slot.key) {
        addTool(track,type,&slot);
        return;
    }
    statusLabel_.setText(TRANS("Missing VST3") + " / " + slot.name,juce::dontSendNotification);
}
void MainComponent::addTool(std::size_t track,const juce::PluginDescription& type,ToolSlot* existing) {
    if (!project_ || (track!=globalToolOwner && track>=trackControls_.size()) || recordTrack_) return;
    const bool global=track==globalToolOwner;
    const bool audio=!global && project_->trackKinds[track]==ostfstudio::TrackKind::audio;
    const auto owner=toolOwnerId(track);
    juce::String error;
    auto plugin=pluginFormats_.createPluginInstance(type,44100,512,error);
    auto* client=plugin ? plugin->getVST3Client() : nullptr;
    auto* component=client ? client->getIComponentPtr() : nullptr;
    void* raw=nullptr;
    using namespace ostfstudio::tools;
    if (!component || component->queryInterface(trackToolId,&raw)!=Steinberg::kResultOk || !raw) {
        statusLabel_.setText(error.isEmpty()?TRANS("This VST3 does not support the track tool interface."):error,juce::dontSendNotification);
        return;
    }
    auto* connection=static_cast<TrackTool*>(raw);
    const auto flags=connection->capabilities();
    if (flags & motifNotes) {
        std::string bytes;
        bool usable=false;
        if (draft::readToolDescription(*component,bytes)==Steinberg::kResultOk) {
            const auto descriptor=juce::JSON::parse(juce::String::fromUTF8(bytes.data(),int(bytes.size())));
            const auto* revisions=descriptor["revisions"].getArray();
            const auto* ops=descriptor["operations"].getArray();
            if (revisions && revisions->contains(1) && ops) for (const auto& op:*ops) {
                const auto* features=op["requiredHostFeatures"].getArray();
                if (op["operation"]==juce::String(motifOperation) && op["target"]=="note-selection" && features &&
                    std::all_of(features->begin(),features->end(),[](const auto& f){return f=="edit-transaction" || f=="org.ostf.studio.section-tool";}))
                    usable=true;
            }
        }
        if (!usable) {
            connection->release();
            statusLabel_.setText(TRANS("Unsupported OSTF tool contract."),juce::dontSendNotification);
            return;
        }
    }
    if (global ? !(flags & globalScope) : project_->chordVoicingTrack==track ? !(flags & voicingScope) : audio ? !(flags & audioScope) :
        !(flags & (scaleAudition|selectedVelocity|guitarNotes|splitNotes|motifNotes|practiceNotes|patternTools)) || ((flags & (guitarNotes|motifNotes|transposeNotes|chordNotes|arpeggioNotes|legatoNotes)) && project_->trackKinds[track]!=ostfstudio::TrackKind::pitched)) {
        connection->release();
        statusLabel_.setText(TRANS("This tool does not support this target."),juce::dontSendNotification);
        return;
    }
    auto& row=toolChain(track);
    auto fresh=existing ? nullptr : std::make_unique<ToolSlot>();
    auto& slot=existing ? *existing : *fresh;
    slot.key=classKey(type); slot.name=type.name;
    slot.preview=(flags & scaleAudition)!=0;

    slot.velocity=[safe=juce::Component::SafePointer<MainComponent>(this),id=owner]
        (uint64_t& revision,const std::function<int(double,int,int,int)>& map) {
        return safe ? safe->toolVelocity(id,revision,map) : 0;
    };
    Host host;
    host.context=&slot;
    host.selection=[](void* ctx,Steinberg::uint64* revision) -> int {
        uint64_t token=0;
        const int count=static_cast<ToolSlot*>(ctx)->velocity(token,{});
        *revision=token; return count;
    };
    host.apply=[](void* ctx,Steinberg::uint64 revision,const void* settings,MapVelocity map) -> bool {
        uint64_t token=revision;
        return map && static_cast<ToolSlot*>(ctx)->velocity(token,[=](double at,int n,int d,int v){
            return map(settings,at,n,d,v);
        })>0;
    };
    connection->attach(&host);
    connection->release();
    raw=nullptr;
    if (component->queryInterface(sectionToolId,&raw)==Steinberg::kResultOk && raw) {
        auto* scoped=static_cast<SectionTool*>(raw);
        auto motif=(flags & motifNotes)?std::make_shared<MotifSession>():nullptr;
        slot.sectionRequest=[component,motif,velocityReply=std::shared_ptr<MotifAiReply>{},safe=juce::Component::SafePointer<MainComponent>(this),id=owner,audition=slot.auditionId,flags](const juce::var& request) mutable {
            if (safe && motif) return safe->motifToolRequest(id,audition,motif,request);
            if (safe && (flags & selectedVelocity) && (request["action"]=="previewVelocityProposal" || request["action"]=="applyVelocityProposal"))
                return safe->runVelocityProposal(id,*component,request);
            if (safe && (flags & selectedVelocity) && request["action"]=="velocityAI") {
                const auto instruction=request["prompt"].toString().trim();
                if (!safe->activeAi_ || instruction.isEmpty() || instruction.length()>2000)
                    return toolObject({{"error",TRANS("Connect AI and enter a prompt (1-2000 characters).")}});
                velocityReply=std::make_shared<MotifAiReply>();
                const bool layered=request["context"].isObject();
                const auto musicalFacts=juce::JSON::toString(request["context"],true);
                if (layered && musicalFacts.length()>14000) return toolObject({{"error",TRANS("Musical context is too large.")}});
                const auto prompt=layered ? juce::String("Propose four integer MIDI velocity offsets between -32 and 32. "
                    "level is the loudness of this target relative to other sections. entry and exit shape a linear contour "
                    "relative to that level. accent reinforces the meter. Bar is the regular rhythmic unit; emphasize a chord "
                    "change only when the target or request indicates it. Leave unaffected layers at zero, preserve the player\'s "
                    "articulation, and prefer modest changes. Timeline and current settings: ")+musicalFacts+"\nMusician: "+instruction
                    : "Suggest three integer MIDI velocity offsets from -32 to +32, relative to each performed velocity. "
                    "entry and exit describe a linear phrase, accent adds emphasis on downbeats (half on secondary beats). "
                    "Use modest values unless asked. The musician requests: "+instruction;
                safe->aiConnectionWorker_.addJob([provider=safe->activeAi_,weak=std::weak_ptr<MotifAiReply>(velocityReply),prompt,layered] {
                    if (weak.expired()) return;
                    juce::var response;
                    auto result=provider->request(prompt,layered?PhraseDynamics::layeredSchema:PhraseDynamics::schema,{},response);
                    if (result.wasOk() && layered && !response["level"].isInt()) result=juce::Result::fail(TRANS("Invalid velocity."));
                    if (auto reply=weak.lock()) {
                        reply->error=result.getErrorMessage();
                        reply->notes=response;
                        reply->ready.store(true,std::memory_order_release);
                    }
                });
                return toolObject({{"pending",true}});
            }
            if (safe && (flags & selectedVelocity) && request["action"]=="velocityAIResult") {
                if (!velocityReply) return toolObject({{"error",TRANS("No pending proposal.")}});
                if (!velocityReply->ready.load(std::memory_order_acquire)) return toolObject({{"pending",true}});
                auto reply=std::move(velocityReply);
                PhraseDynamics shape;
                if (reply->error.isNotEmpty()) return toolObject({{"error",reply->error}});
                if (!shape.decode(reply->notes)) return toolObject({{"error",TRANS("Invalid velocity.")}});
                return toolObject({{"phrase",reply->notes}});
            }
            return safe ? safe->sectionToolRequest(id,audition,flags,request) : juce::var{};
        };
        SectionHost sectionHost{&slot,[](void* ctx,const char* data,void* recipient,SectionReply reply) {
            const auto result=static_cast<ToolSlot*>(ctx)->sectionRequest(juce::JSON::parse(juce::String::fromUTF8(data)));
            const auto json=juce::JSON::toString(result,true);
            reply(recipient,json.toRawUTF8());
        }};
        scoped->attach(&sectionHost);
        scoped->release();
    }
    juce::MemoryBlock bytes;
    if (slot.state.isNotEmpty() && bytes.fromBase64Encoding(slot.state))
        plugin->setStateInformation(bytes.getData(),int(bytes.getSize()));
    if (slot.preview) connectScaleEditor(*plugin);
    stockEffectChanges_.observe(*plugin);
    slot.plugin=std::move(plugin);
    if (fresh) {row.toolSlots.push_back(std::move(fresh)); markSessionEdited();}
    row.tools.setButtonText((track==globalToolOwner?TRANS("Global Tools"):juce::String("Tools"))+" "+juce::String(int(row.toolSlots.size())));
    openToolWindow(track,slot);
}
juce::var MainComponent::runVelocityProposal(const juce::String& owner, Steinberg::Vst::IComponent& component,const juce::var& request) {
    using namespace ostfstudio::tools;
    auto error=[](juce::String message){return toolObject({{"error",message}});};
    std::string descriptor;
    if (draft::readToolDescription(component,descriptor)!=Steinberg::kResultOk)
        return error(TRANS("Unsupported OSTF tool contract."));
    const auto contract=juce::JSON::parse(juce::String::fromUTF8(descriptor.data(),int(descriptor.size())));
    const auto* revisions=contract["revisions"].getArray();
    const auto* operations=contract["operations"].getArray();
    if (!revisions || !revisions->contains(1) || !operations ||
        !std::any_of(operations->begin(),operations->end(),[](const auto& op) {
            const auto* required=op["requiredHostFeatures"].getArray();
            return op["operation"]=="edit-note-velocity" && op["target"]=="note-selection" && required &&
                std::all_of(required->begin(),required->end(),[](const auto& f){return f=="edit-transaction";});
        })) return error(TRANS("Unsupported OSTF tool contract."));
    uint64_t revision=0;
    if (!toolVelocity(owner,revision,{})) return error(TRANS("Select notes in the piano roll."));
    std::map<juce::String,ostfstudio::PitchedNote> selected;
    juce::Array<juce::var> input;
    for (const auto& note:pianoGrid_.notes) {
        if (!pianoGrid_.selection.contains(note.id) || !pianoGrid_.acceptsOnset(note.startTick)) continue;
        selected.emplace(note.id,note);
        input.add(toolObject({{"noteId",note.id},{"before",note.velocity ? juce::var(*note.velocity) : juce::var{}}}));
    }
    std::string bytes;
    if (draft::readVelocityProposal(component,juce::JSON::toString(input,true).toStdString(),bytes)!=Steinberg::kResultOk)
        return error(TRANS("Cannot read velocity proposal. Try a smaller selection."));
    if (bytes.find(char(0))!=std::string::npos || !juce::CharPointer_UTF8::isValidString(bytes.data(),int(bytes.size())))
        return error(TRANS("Invalid velocity proposal."));
    const auto changes=juce::JSON::parse(juce::String::fromUTF8(bytes.data(),int(bytes.size())));
    if (!changes.isArray()) return error(TRANS("Invalid velocity proposal."));
    std::vector<ostfstudio::NoteEdit> edits;
    for (const auto& row:*changes.getArray()) {
        const auto* object=row.getDynamicObject();
        if (!object || object->getProperties().size()!=3) return error(TRANS("Invalid velocity proposal."));
        auto it=selected.find(row["noteId"].toString());
        if (it==selected.end() || !row["noteId"].isString() || !row.hasProperty("before") ||
            (it->second.velocity ? !row["before"].isInt() || int(row["before"])!=*it->second.velocity : !row["before"].isVoid()) ||
            !row["after"].isInt() || int(row["after"])<1 || int(row["after"])>127) return error(TRANS("Invalid velocity proposal."));
        auto note=it->second;
        selected.erase(it);
        if (note.velocity==int(row["after"])) continue;
        note.velocity=int(row["after"]);
        edits.push_back({ostfstudio::NoteEdit::change,std::move(note)});
    }
    const auto stamp=juce::String::toHexString(juce::int64(revision))+"-"+juce::String::toHexString(juce::String::fromUTF8(bytes.data(),int(bytes.size())).hashCode64());
    if (request["action"]=="applyVelocityProposal") {
        uint64_t current=0;
        if (!toolVelocity(owner,current,{}) || current!=revision || request["stamp"].toString()!=stamp)
            return error(TRANS("The target has changed. Preview again."));
        if (!edits.empty()) {
            const auto previous=historyRevision_;
            const auto selection=pianoGrid_.selection;
            applyNoteGesture(edits);
            if (previous==historyRevision_) return error(TRANS("Invalid note edit."));
            pianoGrid_.selection=selection;
            if (pianoGrid_.selectionChanged) pianoGrid_.selectionChanged();
            pianoGrid_.repaint();
        }
    }
    return toolObject({{"count",int(edits.size())},{"stamp",stamp}});
}

int MainComponent::toolVelocity(const juce::String& trackId,uint64_t& revision,const std::function<int(double,int,int,int)>& map) {
    if (!project_ || !selectedTrack_ || *selectedTrack_>=project_->sourceTrackCount() || project_->trackIds[int(*selectedTrack_)]!=trackId ||
        !pianoGrid_.editable || recordTrack_ || pianoGrid_.selection.isEmpty() || !canEditTracks()) return 0;
    const auto scope=takeRange();
    uint64_t token=historyRevision_;
    auto combine=[&](uint64_t value){token=token*1099511628211ULL ^ value;};
    combine(projectGeneration_); combine(scope.getStart()); combine(scope.getEnd()); combine(editingTake(*selectedTrack_,scope));
    std::vector<ostfstudio::NoteEdit> edits;
    int count=0;
    for (const auto& note:pianoGrid_.notes) {
        if (!pianoGrid_.selection.contains(note.id) || !pianoGrid_.acceptsOnset(note.startTick)) continue;
        ++count; combine(note.clipId.hashCode64()); combine(note.id.hashCode64()); combine(note.startTick); combine(note.velocity.value_or(96));
        if (!map) continue;
        const auto meter=ostfstudio::activeMeter(project_->meters,double(note.startTick),{0,project_->meterBeats,project_->beatUnit});
        const int value=map(double(note.startTick-meter.tick)/project_->ppq,meter.numerator,meter.denominator,note.velocity.value_or(96));
        if (value<1 || value>127) return 0;
        if (value!=note.velocity.value_or(96)) {
            auto changed=note; changed.velocity=value;
            edits.push_back({ostfstudio::NoteEdit::change,std::move(changed)});
        }
    }
    if (map && token!=revision) return 0;
    revision=token;
    if (!edits.empty()) {
        const auto selected=pianoGrid_.selection;
        const auto before=historyRevision_;
        applyNoteGesture(edits);
        if (before==historyRevision_) return 0;
        pianoGrid_.selection=selected;
        if (pianoGrid_.selectionChanged) pianoGrid_.selectionChanged();
        pianoGrid_.repaint();
    }
    return count;
}
