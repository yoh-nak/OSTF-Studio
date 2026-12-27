#include "ui/OptionalToolModule.h"
#include "ui/MainComponent.h"
#include "ui/PluginRoles.h"
#include "ui/MotifSession.h"
#include "ui/SequenceSession.h"
#include "ui/ScaleProposal.h"
#include "ui/NoteSplitProposal.h"
#include "ui/SdkCopyTool.h"
#include "plugins/tools/PhraseDynamics.h"
#include "plugins/tools/TrackTool.h"
#include <pluginterfaces/vst/ivstcomponent.h>

namespace {
juce::String classKey(const juce::PluginDescription& type) {
    if (type.pluginFormatName == ostfstudio::tools::nativeToolFormat) return "ostf-tool:" + type.fileOrIdentifier;
    return type.pluginFormatName + "|" + type.manufacturerName + "|" + juce::String::toHexString(type.uniqueId);
}

juce::Result prepareNativeSplit(ostfstudio::tools::NativeTool& tool, const juce::var& snapshot,
                                juce::var& request, juce::String& preview) {
    using namespace ostfstudio::sdktool;
    return prepareSplit([&](const auto& input, auto& reply) {
        std::string envelope;
        if (auto result = encodeRequest(tool.descriptor(), "split-notes", "note-selection", input, envelope); result.failed())
            return result;
        return tool.propose(envelope, reply);
    }, snapshot, request, preview);
}
}
juce::Result ostfstudio::readSdkCopyTool(juce::AudioPluginFormatManager& formats, const juce::PluginDescription& type,
        const SdkScoreInspection& inspection, SdkCopyProposal& edit, juce::String& preview) {
    const auto* entry = type.pluginFormatName == tools::nativeToolFormat ? tools::findNativeTool(type.fileOrIdentifier) : nullptr;
    auto native = entry ? entry->create() : nullptr;
    juce::String error;
    auto plugin = native ? nullptr : formats.createPluginInstance(type, 44100, 512, error);
    auto* client = plugin ? plugin->getVST3Client() : nullptr;
    auto* component = client ? client->getIComponentPtr() : nullptr;
    if (!component && !native)
        return juce::Result::fail(error.isEmpty() ? TRANS("Unsupported OSTF tool contract.") : error);
    if (edit.kind == SdkCopyProposal::split) {
        const auto note = tools::toolObject({{"id", edit.note}, {"start", edit.start}, {"end", edit.end}});
        const auto snapshot = tools::toolObject({{"notes", juce::Array<juce::var>{note}}});
        juce::var request;
        const auto result = native ? prepareNativeSplit(*native, snapshot, request, preview)
                                   : sdktool::prepareNoteSplit(*component, snapshot, request, preview);
        if (result.failed()) return result;
        edit.wire = request["proposal"].toString();
        const auto groups = juce::JSON::parse(edit.wire);
        for (int i = 1; i < groups[0]["strokes"].size(); ++i)
            edit.newNoteIds.add("split-" + juce::Uuid().toString());
    } else {
        std::string wire;
        juce::Array<juce::var> rows;
        const auto range = scaleproposal::TickRange{edit.start, edit.end};
        const auto result = native ? scaleproposal::read(*native, inspection.harmonyContext, range, 0, wire, rows)
                                   : scaleproposal::read(*component, inspection.harmonyContext, range, 0, wire, rows);
        if (result.failed()) return result;
        edit.wire = juce::String::fromUTF8(wire.data(), int(wire.size()));
        juce::StringArray lines;
        for (const auto& row : rows) {
            const auto tonic = row["tonic"];
            const int alter = tonic["alter"];
            lines.add(row["start"].toString() + " - " + juce::String(juce::int64(row["start"]) + juce::int64(row["duration"]))
                + "   " + tonic["step"].toString() + juce::String::repeatedString(alter < 0 ? "b" : "#", std::abs(alter))
                + "   " + juce::JSON::toString(row["intervals"], true));
        }
        preview = lines.joinIntoString("\n");
    }
    return juce::Result::ok();
}
void MainComponent::showSdkToolMenu(const juce::PluginDescription& type) {
    if (!canEditTracks() || recordTrack_) return;
    const auto tick = selectedGlobal_ ? selectedGlobalTick_ : std::max<juce::int64>(0, cursorTick_);
    const auto bar = project_->measureRange(tick).getIntersectionWith({0, project_->durationTicks});
    const auto track = selectedTrack_;
    juce::String owner;
    if (track && *track < project_->sourceTrackCount()) owner = toolOwnerId(*track);
    uint64_t revision = 0;
    juce::PopupMenu menu;
    menu.addSectionHeader(type.name);
    const bool native = type.pluginFormatName == ostfstudio::tools::nativeToolFormat;
    if (!native || type.fileOrIdentifier == "scale-editor") menu.addItem(1, TRANS("Suggest scales for this bar..."), !bar.isEmpty());
    const bool hasNotes = owner.isNotEmpty() && toolVelocity(owner, revision, {}) > 0;
    if (!native || type.fileOrIdentifier.startsWith("velocity-"))
        menu.addItem(2, TRANS("Suggest velocities for selected notes..."), hasNotes);
    if (!native || type.fileOrIdentifier == "note-split")
        menu.addItem(3, TRANS("Suggest splits for selected notes..."), hasNotes);
    menu.showMenuAsync(juce::PopupMenu::Options{}, [safe = juce::Component::SafePointer<MainComponent>(this),
                       generation = projectGeneration_, type, track, owner, revision, bar](int choice) {
        if (!choice || !safe || safe->projectGeneration_ != generation || !safe->canEditTracks() || safe->recordTrack_) return;
        if (choice == 1) safe->reviewScaleProposal(bar, &type);
        if ((choice == 2 || choice == 3) && track) {
            uint64_t current = 0;
            if (safe->selectedTrack_ != track || !safe->toolVelocity(owner, current, {}) || current != revision) {
                safe->statusLabel_.setText(TRANS("The target has changed. Preview again."), juce::dontSendNotification);
                return;
            }
            if (choice == 2) safe->reviewSdkVelocity(*track, type);
            else safe->reviewSdkNoteSplit(*track, type);
        }
    });
}

void MainComponent::reviewSdkNoteSplit(std::size_t track, const juce::PluginDescription& type) {
    using namespace ostfstudio::tools;
    const auto owner = toolOwnerId(track);
    const auto review = [this, owner](auto&& prepare) {
        const auto snapshot = sectionToolRequest(owner, {}, splitNotes, toolObject({{"action","read"},{"section","selected"}}));
        juce::var request;
        juce::String summary;
        auto result = prepare(snapshot, request, summary);
        if (result.failed()) {
            statusLabel_.setText(result.getErrorMessage(), juce::dontSendNotification);
            return;
        }
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS("Suggest splits for selected notes..."),
            summary, TRANS("Apply"), TRANS("Cancel"), this,
            juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer<MainComponent>(this), owner, request](int accepted) {
                if (!safe || !accepted) return;
                const auto reply = safe->sectionToolRequest(owner, {}, splitNotes, request);
                if (reply.hasProperty("error")) safe->statusLabel_.setText(reply["error"].toString(), juce::dontSendNotification);
            }));
    };
    if (type.pluginFormatName == nativeToolFormat) {
        withNativeSdkTool(track, type, [&](auto& tool) {
            review([&](auto&&... args) { return prepareNativeSplit(tool, args...); });
        });
        return;
    }
    withSdkTool(track, &type, [&](auto& component) {
        review([&](auto&&... args) { return ostfstudio::sdktool::prepareNoteSplit(component, args...); });
    });
}

void MainComponent::withNativeSdkTool(std::size_t track, const juce::PluginDescription& type,
                                      const std::function<void(ostfstudio::tools::NativeTool&)>& use) {
    using namespace ostfstudio::tools;
    if (!canEditTracks() || recordTrack_ || track >= trackControls_.size()) return;
    const auto* entry = findNativeTool(type.fileOrIdentifier);
    if (!entry) return;
    for (const auto& slot : toolChain(track).toolSlots) {
        if (slot->key != classKey(type)) continue;
        if (!slot->enabled) {
            statusLabel_.setText(TRANS("Enable this tool to request a proposal."), juce::dontSendNotification);
            return;
        }
        if (slot->native) {
            use(static_cast<NativeTool&>(*slot->native));
            return;
        }
        auto tool = entry->create();
        juce::MemoryBlock bytes;
        if (slot->state.isNotEmpty() && bytes.fromBase64Encoding(slot->state))
            tool->setStateInformation(bytes.getData(), int(bytes.getSize()));
        use(*tool);
        return;
    }
    auto tool = entry->create();
    use(*tool);
}

void MainComponent::withSdkTool(std::size_t track, const juce::PluginDescription* requested,
                                const std::function<void(Steinberg::Vst::IComponent&)>& use) {
    if (!canEditTracks() || recordTrack_ || (!globalOwner(track) && track >= trackControls_.size())) return;
    auto report = [this](const juce::String& message) { statusLabel_.setText(message, juce::dontSendNotification); };
    ToolSlot* assigned = nullptr;
    for (auto& slot : toolChain(track).toolSlots) {
        if (requested ? slot->key == classKey(*requested) : slot->name == "OSTF Scale Editor") {
            assigned = slot.get();
            if (slot->enabled) break;
        }
    }
    if (assigned && !assigned->enabled) { report(TRANS("Enable this tool to request a proposal.")); return; }
    auto* plugin = assigned ? assigned->plugin.get() : nullptr;
    std::unique_ptr<juce::AudioPluginInstance> temporary;
    if (!plugin) {
        juce::String error;
        if (!requested) for (const auto& type : ensurePluginBrowser().types()) {
            if (type.pluginFormatName != "VST3" || type.name != "OSTF Scale Editor" ||
                type.manufacturerName != "OSTF Studio" || (assigned && classKey(type) != assigned->key)) continue;
            requested = &type;
            break;
        }
        if (requested) temporary = pluginFormats_.createPluginInstance(*requested, 44100, 512, error);
        plugin = temporary.get();
        if (!plugin) {
            if (error.isEmpty()) error = requested ? TRANS("Could not load the selected VST3.") : TRANS("Scan OSTF Scale Editor in the plug-in browser.");
            report(error);
            return;
        }
        if (assigned && assigned->state.isNotEmpty()) {
            juce::MemoryBlock state;
            if (state.fromBase64Encoding(assigned->state)) plugin->setStateInformation(state.getData(), int(state.getSize()));
        }
    }
    auto* client = plugin->getVST3Client();
    auto* component = client ? client->getIComponentPtr() : nullptr;
    if (!component) { report(TRANS("Unsupported OSTF tool contract.")); return; }
    use(*component);
}

void MainComponent::reviewScaleProposal(juce::Range<juce::int64> range, const juce::PluginDescription* requested) {
    using namespace ostfstudio::tools;
    if (range.isEmpty() || !canEditTracks() || recordTrack_) return;
    if (requested && requested->pluginFormatName != nativeToolFormat) {
        withSdkTool(globalToolOwner, requested, [this, range](auto& component) {
            showScaleProposal(range, [&](const auto& score, auto target, auto revision, auto& wire, auto& rows) {
                return ostfstudio::scaleproposal::read(component, score, target, revision, wire, rows);
            });
        });
        return;
    }
    const auto* entry = findNativeTool("scale-editor");
    for (const auto& chain:laneTools_) for (const auto& slot : chain.toolSlots) {
        if (slot->key != "ostf-tool:scale-editor" && slot->name != "OSTF Scale Editor") continue;
        if (!slot->enabled) {
            statusLabel_.setText(TRANS("Enable this tool to request a proposal."), juce::dontSendNotification);
            return;
        }
        break;
    }
    const auto tool = entry->create();
    showScaleProposal(range, [&](const auto& score, auto target, auto revision, auto& wire, auto& rows) {
        return ostfstudio::scaleproposal::read(*tool, score, target, revision, wire, rows);
    });
}

void MainComponent::showScaleProposal(juce::Range<juce::int64> range, const ReadScaleProposal& read) {
    auto source = project_->sourceScore;
    const auto generation = projectGeneration_;
    const auto revision = static_cast<juce::int64>(historyRevision_);
    const auto score = juce::JSON::parse(source.toString());
    juce::Array<juce::var> additions;
    std::string wire;
    const auto result = read(score, range, revision, wire, additions);
    if (result.failed()) { statusLabel_.setText(result.getErrorMessage(), juce::dontSendNotification); return; }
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
        juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer<MainComponent>(this), generation, revision, range,
                                             source = std::move(source), wire = std::move(wire), existing = score["harmony"]["scales"]](int accepted) {
            if (!accepted || !safe || !safe->canEditTracks() || safe->recordTrack_) return;
            if (safe->projectGeneration_ != generation || safe->project_->sourceScore != source) {
                safe->statusLabel_.setText(TRANS("The project has changed."), juce::dontSendNotification);
                return;
            }
            const auto staged = ostfstudio::sdktool::stageScaleAdditions(wire, range, existing, revision,
                                                                        static_cast<juce::int64>(safe->historyRevision_));
            if (!staged.isArray()) {
                safe->statusLabel_.setText(TRANS("The project has changed."), juce::dontSendNotification);
                return;
            }
            safe->applyGlobalChange(ostfstudio::TimelineLane::scale, {}, *staged.getArray());
        }));
}
juce::var MainComponent::saveTools(std::size_t track) const {
    juce::Array<juce::var> entries;
    for (const auto& slot : (globalOwner(track)?laneTools_[globalToolOwner-track].toolSlots:trackControls_[track]->toolSlots)) {
        juce::MemoryBlock state;
        if (auto* processor = slot->processor()) processor->getStateInformation(state);
        auto* entry=new juce::DynamicObject;
        if (globalOwner(track)) entry->setProperty("lane",globalRacks[globalToolOwner-track].key);
        entry->setProperty("class",slot->key);
        entry->setProperty("name",slot->name);
        entry->setProperty("state",state.isEmpty() ? slot->state : state.toBase64Encoding());
        entry->setProperty("enabled",slot->enabled);
        entries.add(juce::var(entry));
    }
    return entries;
}
void MainComponent::restoreTools(std::size_t track,const juce::var& data) {
    if (project_ && project_->chordVoicingTrack == track)
        track = globalToolOwner - rackIndex(ostfstudio::TimelineLane::chord);
    if (globalOwner(track) && !acceptsLanePlugins(globalToolOwner-track)) return;
    auto& strip=toolChain(track);
    if (const auto* entries=data.getArray()) for (const auto& entry:*entries) {
        auto slot=std::make_unique<ToolSlot>();
        slot->key=entry["class"].toString(); slot->name=entry["name"].toString(); slot->state=entry["state"].toString();
        if (slot->key.startsWith("ostf-tool:"))
            if (const auto* builtin = ostfstudio::tools::findNativeTool(slot->key.substring(10)))
                slot->name = builtin->name;
        slot->enabled=bool(entry.getProperty("enabled",true));
        strip.toolSlots.push_back(std::move(slot));
    }
    strip.tools.setButtonText((globalOwner(track)?TRANS("Global Tools"):juce::String("Tools"))+" "+juce::String(int(strip.toolSlots.size())));
}
juce::String MainComponent::toolOwnerId(std::size_t track) const {
    if (globalOwner(track) || !project_) return {};
    if (project_->chordVoicingTrack==track) return "studio-chord-voicing";
    return project_->trackIds[int(track)];
}
void MainComponent::openTool(std::size_t track,ToolSlot& slot) {
    if (!slot.enabled) return;
    if (slot.processor()) {openToolWindow(track,slot); return;}
    for (const auto& type:ensurePluginBrowser().types()) if (classKey(type)==slot.key) {
        addTool(track,type,&slot);
        return;
    }
    statusLabel_.setText(TRANS("Tool is not installed") + " / " + slot.name,juce::dontSendNotification);
}
void MainComponent::addTool(std::size_t track,const juce::PluginDescription& type,ToolSlot* existing) {
    if (project_ && project_->chordVoicingTrack == track)
        track = globalToolOwner - rackIndex(ostfstudio::TimelineLane::chord);
    if (globalOwner(track) && !acceptsLanePlugins(globalToolOwner-track)) return;
    if (!project_ || (!globalOwner(track) && track>=trackControls_.size()) || recordTrack_) return;
    const bool global=globalOwner(track);
    const bool audio=!global && project_->trackKinds[track]==ostfstudio::TrackKind::audio;
    const auto owner=toolOwnerId(track);
    using namespace ostfstudio::tools;
    const auto* entry = type.pluginFormatName == nativeToolFormat ? findNativeTool(type.fileOrIdentifier) : nullptr;
    auto native = entry ? entry->create() : nullptr;
    if (ostfstudio::projectgenerator::isProjectGenerator(type)) {
        if (!global) return;
        const auto key = classKey(type);
        if (!existing) for (auto& slot : toolChain(track).toolSlots) if (slot->key == key) {
            openTool(track, *slot);
            return;
        }
        native = createProjectGeneratorTool();
        if (!native) {
            statusLabel_.setText(TRANS("Tool is not installed") + " / " + type.name, juce::dontSendNotification);
            return;
        }
    }
    juce::String error;
    auto plugin = native ? nullptr : pluginFormats_.createPluginInstance(type,44100,512,error);
    auto* client=plugin ? plugin->getVST3Client() : nullptr;
    auto* component=client ? client->getIComponentPtr() : nullptr;
    void* raw=nullptr;
    if (!native && (!component || component->queryInterface(trackToolId,&raw)!=Steinberg::kResultOk || !raw)) {
        statusLabel_.setText(error.isEmpty()?TRANS("This VST3 does not support the track tool interface."):error,juce::dontSendNotification);
        return;
    }
    auto connection=Steinberg::owned(static_cast<TrackTool*>(raw));
    const auto flags=native ? native->capabilities() : connection->capabilities();
    if (global ? !(flags & globalScope) : project_->chordVoicingTrack==track ? !(flags & voicingScope) : audio ? !(flags & audioScope) :
        !(flags & (scaleAudition|selectedVelocity|guitarNotes|splitNotes|motifNotes|practiceNotes|patternTools|learningGuideNotes|sequenceNotes)) || ((flags & (guitarNotes|motifNotes|transposeNotes|chordNotes|arpeggioNotes|legatoNotes|learningGuideNotes|sequenceNotes)) && project_->trackKinds[track]!=ostfstudio::TrackKind::pitched)) {
        statusLabel_.setText(TRANS("This tool does not support this target."),juce::dontSendNotification);
        return;
    }
    void* sectionInterface=nullptr;
    auto scoped=Steinberg::owned(component && component->queryInterface(sectionToolId,&sectionInterface)==Steinberg::kResultOk
        ? static_cast<SectionTool*>(sectionInterface) : nullptr);
    if ((flags & motifNotes) && !scoped && !native) {
        statusLabel_.setText(TRANS("Unsupported OSTF tool contract."),juce::dontSendNotification);
        return;
    }
    auto& row=toolChain(track);
    auto fresh=existing ? nullptr : std::make_unique<ToolSlot>();
    auto& slot=existing ? *existing : *fresh;
    slot.key=classKey(type); slot.name=type.name;
    slot.preview=(flags & scaleAudition)!=0;
    slot.learning=(flags & learningGuideNotes)!=0;

    slot.velocity=[safe=juce::Component::SafePointer<MainComponent>(this),id=owner]
        (uint64_t& revision,const std::function<int(double,int,int,int)>& map) {
        return safe ? safe->toolVelocity(id,revision,map) : 0;
    };
    Host host;
    host.context=&slot;
    host.selection=[](void* ctx,std::uint64_t* revision) -> int {
        uint64_t token=0;
        const int count=static_cast<ToolSlot*>(ctx)->velocity(token,{});
        *revision=token; return count;
    };
    host.apply=[](void* ctx,std::uint64_t revision,const void* settings,MapVelocity map) -> bool {
        uint64_t token=revision;
        return map && static_cast<ToolSlot*>(ctx)->velocity(token,[=](double at,int n,int d,int v){
            return map(settings,at,n,d,v);
        })>0;
    };
    if (native) {
        if (!slot.learning) native->attachTool(&host);
    } else connection->attach(&host);
    if (scoped || native) {
        auto motif=(flags & motifNotes)?std::make_shared<MotifSession>():nullptr;
        auto sequence=(flags & sequenceNotes)?std::make_shared<ostfstudio::SequenceSession>():nullptr;
        slot.sectionRequest=[component,native = native.get(),motif,sequence,velocityReply=std::shared_ptr<MotifAiReply>{},safe=juce::Component::SafePointer<MainComponent>(this),id=owner,audition=slot.auditionId,slotPtr=&slot,flags](const juce::var& request) mutable {
            if (safe && (flags & learningGuideNotes)) {
                if (!slotPtr->enabled && request["action"] != "stop" && request["action"] != "settingsChanged")
                    return toolObject({{"ready",false},{"error",TRANS("Enable this guide to audition.")}});
                return safe->learningGuideRequest(id,audition,request);
            }
            if (safe && sequence) {
                if (!slotPtr->enabled && request["action"]!="stop" && request["action"]!="settingsChanged") {
                    safe->cellPlayers_.erase({id,audition});
                    return toolObject({{"error",TRANS("Enable Sequence Generator to use it.")}});
                }
                return safe->sequenceToolRequest(id,audition,*sequence,request);
            }
            if (safe && motif) return safe->motifToolRequest(id,audition,motif,request);
            if (safe && (flags & selectedVelocity) && (request["action"]=="previewVelocityProposal" || request["action"]=="applyVelocityProposal"))
                return safe->runVelocityProposal(id, component, native, request);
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
        if (native) native->attachTool(&sectionHost);
        else scoped->attach(&sectionHost);
    }
    juce::MemoryBlock bytes;
    auto& processor = native ? static_cast<juce::AudioProcessor&>(*native) : *plugin;
    if (slot.state.isNotEmpty() && bytes.fromBase64Encoding(slot.state))
        processor.setStateInformation(bytes.getData(),int(bytes.getSize()));
    stockEffectChanges_.observe(processor);
    slot.native=std::move(native);
    slot.plugin=std::move(plugin);
    if (slot.preview) connectScaleTool(slot);
    if (fresh) {row.toolSlots.push_back(std::move(fresh)); markSessionEdited();}
    row.tools.setButtonText((globalOwner(track)?TRANS("Global Tools"):juce::String("Tools"))+" "+juce::String(int(row.toolSlots.size())));
    openToolWindow(track,slot);
}
juce::Result MainComponent::prepareVelocityProposal(const juce::String& owner, Steinberg::FUnknown& component,
                                                     VelocityEditProposal& proposal) {
    return prepareVelocityProposalFrom(owner, [&](const auto& input, auto& bytes) {
        return ostfstudio::sdktool::requestProposal(component, "edit-note-velocity", "note-selection", input, bytes,
            ostf::tools::vst3_draft::readVelocityProposal) == Steinberg::kResultOk
            ? juce::Result::ok() : juce::Result::fail(TRANS("Cannot read velocity proposal. Try a smaller selection."));
    }, proposal);
}

juce::Result MainComponent::prepareNativeVelocity(const juce::String& owner, ostfstudio::tools::NativeTool& tool,
                                                  VelocityEditProposal& proposal) {
    return prepareVelocityProposalFrom(owner, [&](const auto& input, auto& reply) {
        std::string envelope;
        if (auto result = ostfstudio::sdktool::encodeRequest(tool.descriptor(), "edit-note-velocity", "note-selection",
                                                           input, envelope); result.failed())
            return result;
        return tool.propose(envelope, reply);
    }, proposal);
}

juce::Result MainComponent::prepareVelocityProposalFrom(const juce::String& owner,
        const std::function<juce::Result(const std::string&, std::string&)>& propose, VelocityEditProposal& proposal) {
    using namespace ostfstudio;
    using namespace ostfstudio::tools;
    uint64_t revision = 0;
    if (!toolVelocity(owner, revision, {})) return juce::Result::fail(TRANS("Select notes in the piano roll."));
    std::map<juce::String, PitchedNote> selected;
    juce::Array<juce::var> input;
    for (const auto& note : pianoGrid_.notes) {
        if (!pianoGrid_.selection.contains(note.id) || !pianoGrid_.acceptsOnset(note.startTick)) continue;
        if (!selected.emplace(note.id, note).second) return juce::Result::fail(TRANS("The selection contains ambiguous note IDs."));
        input.add(toolObject({{"noteId", note.id}, {"before", note.velocity ? juce::var(*note.velocity) : juce::var{}}}));
    }
    std::string bytes;
    const auto compact = juce::JSON::FormatOptions{}.withSpacing(juce::JSON::Spacing::none);
    if (auto result = propose(juce::JSON::toString(input, compact).toStdString(), bytes); result.failed())
        return result;
    const auto changes = sdktool::readVelocityChanges(bytes);
    const auto invalid = [] { return juce::Result::fail(TRANS("Invalid velocity proposal.")); };
    if (!changes.isArray()) return invalid();
    VelocityEditProposal staged;
    staged.revision = revision;
    for (const auto& row : *changes.getArray()) {
        auto it = selected.find(row["noteId"].toString());
        if (it == selected.end()) return invalid();
        auto note = it->second;
        selected.erase(it);
        if (note.velocity ? !sdktool::integerIn(row["before"], *note.velocity, *note.velocity) : !row["before"].isVoid())
            return invalid();
        const int after = int(row["after"]);
        if (note.velocity == after) continue;
        if (staged.examples.size() < 8) {
            const auto before = note.velocity ? juce::String(*note.velocity) : TRANS("Inherited");
            staged.examples.add(juce::MidiMessage::getMidiNoteName(note.pitch, true, true, 4) + "    " + before +
                                juce::String::fromUTF8(" \xe2\x86\x92 ") + juce::String(after));
        }
        note.velocity = after;
        staged.edits.push_back({NoteEdit::change, std::move(note)});
    }
    staged.stamp = juce::String::toHexString(juce::int64(revision)) + "-" +
                   juce::String::toHexString(juce::String::fromUTF8(bytes.data(), int(bytes.size())).hashCode64());
    proposal = std::move(staged);
    return juce::Result::ok();
}

juce::Result MainComponent::commitVelocityProposal(const juce::String& owner, const VelocityEditProposal& proposal) {
    uint64_t revision = 0;
    if (!toolVelocity(owner, revision, {}) || revision != proposal.revision)
        return juce::Result::fail(TRANS("The target has changed. Preview again."));
    if (proposal.edits.empty()) return juce::Result::ok();
    const auto previous = historyRevision_;
    const auto selection = pianoGrid_.selection;
    applyNoteGesture(proposal.edits);
    if (previous == historyRevision_) return juce::Result::fail(TRANS("Invalid note edit."));
    pianoGrid_.selection = selection;
    if (pianoGrid_.selectionChanged) pianoGrid_.selectionChanged();
    pianoGrid_.repaint();
    return juce::Result::ok();
}

juce::var MainComponent::runVelocityProposal(const juce::String& owner, Steinberg::Vst::IComponent* component,
                                             ostfstudio::tools::NativeTool* native, const juce::var& request) {
    using namespace ostfstudio::tools;
    VelocityEditProposal proposal;
    auto result = native ? prepareNativeVelocity(owner, *native, proposal) : prepareVelocityProposal(owner, *component, proposal);
    if (result.wasOk() && request["action"] == "applyVelocityProposal") {
        if (request["stamp"].toString() != proposal.stamp) result = juce::Result::fail(TRANS("The target has changed. Preview again."));
        else result = commitVelocityProposal(owner, proposal);
    }
    if (result.failed()) return toolObject({{"error", result.getErrorMessage()}});
    return toolObject({{"count", int(proposal.edits.size())}, {"stamp", proposal.stamp}});
}

void MainComponent::reviewSdkVelocity(std::size_t track, const juce::PluginDescription& type) {
    const auto owner = toolOwnerId(track);
    const auto review = [this, owner](auto&& prepare) {
        VelocityEditProposal proposal;
        const auto result = prepare(proposal);
        if (result.failed() || proposal.edits.empty()) {
            statusLabel_.setText(result.failed() ? result.getErrorMessage() : TRANS("No velocity changes for the selected notes."),
                                 juce::dontSendNotification);
            return;
        }
        juce::String summary = TRANS("Notes") + "  " + juce::String(int(proposal.edits.size())) + "\n\n" + proposal.examples.joinIntoString("\n");
        if (int(proposal.edits.size()) > proposal.examples.size()) summary += "\n+" + juce::String(int(proposal.edits.size()) - proposal.examples.size());
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS("Suggest velocities for selected notes..."),
            summary, TRANS("Apply"), TRANS("Cancel"), this,
            juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer<MainComponent>(this), owner, proposal = std::move(proposal)](int accepted) {
                if (!safe || !accepted) return;
                const auto applied = safe->commitVelocityProposal(owner, proposal);
                if (applied.failed()) safe->statusLabel_.setText(applied.getErrorMessage(), juce::dontSendNotification);
            }));
    };
    if (type.pluginFormatName == ostfstudio::tools::nativeToolFormat)
        withNativeSdkTool(track, type, [&](auto& tool) {
            review([&](auto& proposal) { return prepareNativeVelocity(owner, tool, proposal); });
        });
    else
        withSdkTool(track, &type, [&](auto& component) {
            review([&](auto& proposal) { return prepareVelocityProposal(owner, component, proposal); });
        });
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
