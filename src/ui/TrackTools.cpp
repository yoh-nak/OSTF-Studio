#include "ui/MainComponent.h"
#include "ui/PluginRoles.h"
#include "ui/MotifSession.h"
#include "plugins/tools/MotifDiscovery.h"
#include "plugins/tools/PhraseDynamics.h"
#include "plugins/tools/TrackTool.h"
#include <pluginterfaces/vst/ivstcomponent.h>

namespace {
juce::String classKey(const juce::PluginDescription& type) {
    return type.pluginFormatName + "|" + type.manufacturerName + "|" + juce::String::toHexString(type.uniqueId);
}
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
void MainComponent::showToolMenu(std::size_t track) {
    if (!project_ || (track!=globalToolOwner && track>=trackControls_.size()) || recordTrack_) return;
    auto& strip=toolChain(track);
    juce::PopupMenu menu;
    juce::Array<juce::PluginDescription> candidates;
    for (const auto& type : ensurePluginBrowser().types()) {
        if (!advertisesTrackTool(type)) continue;
        const auto categories=juce::StringArray::fromTokens(type.category,"|",{});
        if (project_->chordVoicingTrack==track && !categories.contains("OstfVoicing")) continue;
        if (categories.contains("OstfPitched") && (track==globalToolOwner || project_->trackKinds[track]!=ostfstudio::TrackKind::pitched)) continue;
        if (track==globalToolOwner && !categories.contains("OstfGlobal")) continue;
        if (track!=globalToolOwner && project_->trackKinds[track]==ostfstudio::TrackKind::audio && !categories.contains("OstfAudio")) continue;
        candidates.add(type);
    }
    const auto generation=projectGeneration_;
    const auto id=toolOwnerId(track);
    auto current=[safe=juce::Component::SafePointer<MainComponent>(this),generation,track,id]() -> MainComponent* {
        if (!safe || !safe->project_ || safe->projectGeneration_!=generation || safe->recordTrack_
            || (track!=globalToolOwner && (track>=safe->trackControls_.size() || safe->toolOwnerId(track)!=id))) return nullptr;
        return safe.getComponent();
    };
    for (const auto& ptr:strip.toolSlots) {
        auto* slot=ptr.get();
        auto locate=[current,track,slot]() -> ToolSlot* {
            if (auto* m=current()) for (auto& candidate:m->toolChain(track).toolSlots)
                if (candidate.get()==slot) return slot;
            return nullptr;
        };
        juce::PopupMenu actions;
        actions.addItem(TRANS("Open"),slot->enabled,false,[=]{if (auto* s=locate()) current()->openTool(track,*s);});
        actions.addItem(TRANS("Bypass"),true,!slot->enabled,[=]{
            if (!locate()) return;
            auto& m=*current();
            if (slot->enabled && slot->plugin) {
                m.cellPlayers_.erase({id,slot->auditionId});
                if (slot->preview && (m.transportActive_ || m.monitorActive_)) m.stopTransport();
                juce::MemoryBlock state;
                slot->plugin->getStateInformation(state);
                if (!state.isEmpty()) slot->state=state.toBase64Encoding();
                slot->editor.reset(); slot->plugin.reset();
            }
            slot->enabled=!slot->enabled;
            m.markSessionEdited();
        });
        actions.addItem(TRANS("Remove"),[=]{
            if (!locate()) return;
            auto& m=*current();
            if (slot->preview && (m.transportActive_ || m.monitorActive_)) m.stopTransport();
            m.cellPlayers_.erase({id,slot->auditionId});
            auto& row=m.toolChain(track);
            std::erase_if(row.toolSlots,[slot](const auto& s){return s.get()==slot;});
            row.tools.setButtonText((track==globalToolOwner?TRANS("Global Tools"):juce::String("Tools"))+" "+juce::String(int(row.toolSlots.size())));
            m.markSessionEdited();
        });
        menu.addSubMenu(slot->enabled ? slot->name : slot->name+" ("+TRANS("Bypass")+")",actions);
    }
    menu.addSectionHeader(TRANS("Add OSTF tool"));
    for (const auto& type:candidates)
        menu.addItem(type.name,[=]{if (auto* m=current()) m->addTool(track,type);});
    if (candidates.isEmpty()) menu.addItem(1,TRANS("Scan VST3 in the plug-in browser"),false);
    menu.showMenuAsync(juce::PopupMenu::Options{}.withTargetComponent(&strip.tools));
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
        !(flags & (scaleAudition|selectedVelocity|guitarNotes|splitNotes|motifNotes|patternTools)) || ((flags & (guitarNotes|motifNotes|chordNotes|arpeggioNotes|legatoNotes)) && project_->trackKinds[track]!=ostfstudio::TrackKind::pitched)) {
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
        slot.sectionRequest=[motif,velocityReply=std::shared_ptr<MotifAiReply>{},safe=juce::Component::SafePointer<MainComponent>(this),id=owner,audition=slot.auditionId,flags](const juce::var& request) mutable {
            if (safe && motif) return safe->motifToolRequest(id,audition,motif,request);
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
