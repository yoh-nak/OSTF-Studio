#include "ui/SongMusic.h"
#include "ui/PluginPicker.h"
#include "ui/OptionalToolModule.h"
#include "ui/PluginLibrary.h"
#include "plugins/tools/TrackTool.h"
#include "plugins/tools/SectionPlan.h"
#include "ui/MainComponent.h"
#include "ui/TimelineValueInput.h"
#include "ui/AudioRegionPlayback.h"
#include "ui/GlobalTimelineEdit.h"
#include "ui/PluginRoles.h"
#include "ui/PluginLibrary.h"
#include "ui/ScaleProposal.h"
#include "ui/NoteSplitProposal.h"
#include <pluginterfaces/vst/ivstcomponent.h>
#include "plugins/scale/ScoreExchange.h"
#include "plugins/studio/HostAudio.h"
#include "ui/SongMidi.h"
#include "ui/MediaImport.h"
#include "ui/NoteTextFile.h"
#include <BinaryData.h>
#include <iostream>
#include <cstring>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
// Leave only the SDK's revision-1 interfaces visible to the Studio host.
class PublicToolProbe final : public ostf::tools::vst3_draft::IToolDiscovery {
public:
    explicit PublicToolProbe(Steinberg::FUnknown& provider) : provider_(provider) {}
    std::string declaration;
    bool unexpectedQuery = false;
    bool legacyOnly = false;
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** out) override {
        using namespace ostf::tools::vst3_draft;
        if (!out) return Steinberg::kInvalidArgument;
        *out = nullptr;
        if (std::memcmp(iid, discovery_iid, sizeof(discovery_iid)) == 0 && !declaration.empty()) {
            *out = static_cast<IToolDiscovery*>(this);
            addRef();
            return Steinberg::kResultOk;
        }
        if (!std::memcmp(iid, tool_proposal_iid, sizeof(tool_proposal_iid)))
            return legacyOnly ? Steinberg::kNoInterface : provider_.queryInterface(iid, out);
        if (std::memcmp(iid, discovery_iid, sizeof(discovery_iid)) == 0 || (legacyOnly && (
            std::memcmp(iid, velocity_proposal_iid, sizeof(velocity_proposal_iid)) == 0 ||
            std::memcmp(iid, scale_proposal_iid, sizeof(scale_proposal_iid)) == 0 ||
            std::memcmp(iid, note_split_proposal_iid, sizeof(note_split_proposal_iid)) == 0)))
            return provider_.queryInterface(iid, out);
        unexpectedQuery = true;
        return Steinberg::kNoInterface;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return ++references_; }
    Steinberg::uint32 PLUGIN_API release() override { return --references_; }
    Steinberg::tresult PLUGIN_API getToolDescription(char* data, Steinberg::uint32 capacity, Steinberg::uint32* size) override {
        return ostf::tools::vst3_draft::writeToolDescription(declaration, data, capacity, size);
    }
private:
    Steinberg::FUnknown& provider_;
    Steinberg::uint32 references_ = 1;
};

template <typename T>
T* descendant(juce::Component& parent) {
    for (auto* child : parent.getChildren()) {
        if (auto* match = dynamic_cast<T*>(child)) return match;
        if (auto* match = descendant<T>(*child)) return match;
    }
    return nullptr;
}

juce::MouseEvent pointer(juce::Component& target, int y) {
    const auto time = juce::Time::getCurrentTime();
    return {juce::Desktop::getInstance().getMainMouseSource(), {10.0f, static_cast<float>(y)},
            juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &target, &target, time, {10, 2}, time, 1, y != 2};
}

template <typename T>
T* findControl(juce::Component& root, const juce::String& title) {
    for (auto* child : root.getChildren()) {
        if (auto* control = dynamic_cast<T*>(child); control && control->getTitle() == title) return control;
        if (auto* found = findControl<T>(*child, title)) return found;
    }
    return nullptr;
}
}

int checkSharedPartEditing(std::unique_ptr<juce::AudioPluginInstance> instrument, std::unique_ptr<juce::AudioPluginInstance> second) {
    {
        juce::MemoryInputStream input(BinaryData::neonplatforms_ostfp, BinaryData::neonplatforms_ostfpSize, false);
        std::unique_ptr<ostfstudio::OstfpPreview> song;
        if (ostfstudio::readOstfpPreview(input, song).failed() || !song->savedMix) return 211;
        const auto& mix = *song->savedMix;
        std::vector<PreviewTransport::TrackSetup> routes(song->trackLanes.size());
        const int guitar = song->trackIds.indexOf("hook"), bass = song->trackIds.indexOf("bass");
        if (guitar < 0 || bass < 0) return 212;
        PreviewTransport playback;
        for (size_t i = 0; i < song->sourceTrackCount(); ++i) {
            const auto& r = mix.midiRoutes[i];
            auto* module = int(i) == guitar ? instrument.get() : int(i) == bass ? second.get() : nullptr;
            // The demo also has FM, drum and wavetable instruments on independent tracks.
            if (matchesVst3Instrument(mix.instruments[i], instrument->getPluginDescription()) != (module != nullptr)) return 213;
            routes[i] = {r.destination, module, r.channel};
            playback.setChannelMix(i, mix.tracks[i], true, 0);
        }
        playback.setOutputMix(mix.routing);
        if (playback.preparePlayback(*song, routes, {}, 44100, 512).failed()) return 214;
        playback.seekToTick(16LL * 4 * song->ppq);
        juce::AudioBuffer<float> block(2,512);
        for (int i = 0; i < 24; ++i) playback.renderBlock(block.getArrayOfWritePointers(), 2, 512);
        const auto meters = playback.takeMeters();
        if (meters.tracks[guitar][0] < .001f || meters.tracks[bass][0] < .001f) return 215;
        for (const auto owner : {guitar, bass}) {
            juce::MemoryBlock state, component;
            routes[owner].instrument->getStateInformation(state);
            auto wrapper = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
            const auto* child = wrapper ? wrapper->getChildByName("IComponent") : nullptr;
            if (!child || !component.fromBase64Encoding(child->getAllSubText())) return 216;
            auto xml = juce::AudioProcessor::getXmlFromBinary(component.getData(), int(component.getSize()));
            std::array<int,16> programs{};
            for (size_t i = 0; i < song->sourceTrackCount(); ++i) {
                if (routes[i].outputTrack.value_or(i) != size_t(owner)) continue;
                if (song->programChanges[i].empty()) return 217;
                programs[routes[i].midiChannel - 1] = song->programChanges[i].front().program;
            }
            for (int ch = 0; ch < 16; ++ch)
                if (!xml || xml->getIntAttribute("p" + juce::String(ch), -1) != programs[ch]) return 218;
        }
    }
    {
        juce::MemoryInputStream input(BinaryData::bluehourwaltzsharedgm_ostfp, BinaryData::bluehourwaltzsharedgm_ostfpSize, false);
        std::unique_ptr<ostfstudio::OstfpPreview> shared;
        if (ostfstudio::readOstfpPreview(input, shared).failed() || !shared->savedMix) return 60;
        const auto& mix = *shared->savedMix;
        const auto owner = shared->trackIds.indexOf("keys");
        if (owner < 0 || !matchesVst3Instrument(mix.instruments[owner], instrument->getPluginDescription())) return 61;
        std::vector<PreviewTransport::TrackSetup> routes(shared->trackLanes.size());
        for (size_t i = 0; i < shared->sourceTrackCount(); ++i) {
            const auto& route = mix.midiRoutes[i];
            if (i != size_t(owner) && (route.destination != size_t(owner) || mix.instruments[i].isObject())) return 62;
            routes[i] = {route.destination, i == size_t(owner) ? instrument.get() : nullptr, route.channel};
        }
        PreviewTransport playback;
        playback.setChannelMix(size_t(owner), {}, true, 0);
        playback.setOutputMix({});
        if (playback.preparePlayback(*shared, routes, {}, 44100, 512).failed()) return 63;
        playback.seekToTick(60 * 3 * shared->ppq);
        juce::AudioBuffer<float> block(2, 512);
        float peak = 0;
        for (int i = 0; i < 12; ++i) {
            playback.renderBlock(block.getArrayOfWritePointers(), 2, 512);
            peak = std::max(peak, block.getMagnitude(0, 512));
        }
        if (peak < .001f) return 64;
        juce::MemoryBlock state, component;
        instrument->getStateInformation(state);
        auto wrapper = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        const auto* child = wrapper ? wrapper->getChildByName("IComponent") : nullptr;
        if (!child || !component.fromBase64Encoding(child->getAllSubText())) return 65;
        auto xml = juce::AudioProcessor::getXmlFromBinary(component.getData(), int(component.getSize()));
        for (size_t i = 0; i < shared->sourceTrackCount(); ++i) {
            const auto& events = shared->programChanges[i];
            if (events.empty() || !xml || xml->getIntAttribute("p" + juce::String(routes[i].midiChannel - 1), -1) != events.front().program)
                return 66;
        }
        playback.stop();
        const auto pitched = shared->pitchedNotes;
        const auto drums = shared->drumNotes;
        for (size_t part = 0; part < shared->sourceTrackCount(); ++part) {
            for (auto& notes : shared->pitchedNotes) notes.clear();
            for (auto& notes : shared->drumNotes) notes.clear();
            shared->pitchedNotes[part] = pitched[part];
            shared->drumNotes[part] = drums[part];
            const auto& notes = drums[part].empty() ? pitched[part] : drums[part];
            if (notes.empty() || playback.preparePlayback(*shared, routes, {}, 44100, 512).failed()) return 76;
            playback.seekToTick(notes.front().startTick);
            float partPeak = 0;
            for (int i = 0; i < 12; ++i) {
                playback.renderBlock(block.getArrayOfWritePointers(), 2, 512);
                partPeak = std::max(partPeak, block.getMagnitude(0, 512));
            }
            playback.stop();
            if (partPeak < .0001f) return 77;
        }
        // Render two notes starting on the same sample through the restored GM owner.
        // Each isolated waveform must be present in the simultaneous render.
        for (auto& notes : shared->pitchedNotes) notes.clear();
        for (auto& notes : shared->drumNotes) notes.clear();
        const int bass = shared->trackIds.indexOf("bass");
        if (bass < 0) return 207;
        auto renderPair = [&](bool keysOn, bool bassOn, juce::AudioBuffer<float>& samples) {
            shared->pitchedNotes[owner].clear();
            shared->pitchedNotes[bass].clear();
            if (keysOn) shared->pitchedNotes[owner].push_back({0, shared->ppq, 72, 90});
            if (bassOn) shared->pitchedNotes[bass].push_back({0, shared->ppq, 40, 90});
            if (playback.preparePlayback(*shared, routes, {}, 44100, 512).failed()) return false;
            for (int offset = 0; offset < samples.getNumSamples(); offset += 512) {
                playback.renderBlock(block.getArrayOfWritePointers(), 2, 512);
                for (int ch = 0; ch < 2; ++ch) samples.copyFrom(ch, offset, block, ch, 0, 512);
            }
            playback.stop();
            return true;
        };
        juce::AudioBuffer<float> keysOnly(2,4096), bassOnly(2,4096), together(2,4096);
        if (!renderPair(true,false,keysOnly) || !renderPair(false,true,bassOnly) || !renderPair(true,true,together)) return 208;
        if (keysOnly.getMagnitude(0,4096) < .001f || bassOnly.getMagnitude(0,4096) < .001f) return 209;
        for (int ch = 0; ch < 2; ++ch) {
            together.addFrom(ch, 0, keysOnly, ch, 0, 4096, -1.f);
            together.addFrom(ch, 0, bassOnly, ch, 0, 4096, -1.f);
        }
        if (together.getMagnitude(0,4096) > .0001f) return 210;
    }
    MainComponent studio;
    studio.newProject();
    studio.editTracks(ostfstudio::TrackKind::pitched);
    if (!studio.project_ || studio.project_->sourceTrackCount() != 1) return 70;
    auto* original = instrument.get();
    studio.trackControls_[0]->instance = std::move(instrument);
    studio.trackControls_[0]->playableInstrument = true;
    studio.trackControls_[0]->midiChannel = 16;
    studio.addSharedPart(0);
    if (studio.project_->sourceTrackCount() != 2) return 71;
    studio.addSharedPart(1);
    if (studio.project_->sourceTrackCount() != 3 || studio.trackControls_[0]->instance.get() != original) return 72;
    for (size_t i = 1; i <= 2; ++i) {
        const auto& part = *studio.trackControls_[i];
        if (part.instance || part.outputTrack != 0 || part.midiChannel != int(i)
            || studio.project_->sourceMidiChannels[i] != int(i) || !part.plugin.getButtonText().contains("Ch ")) return 73;
    }
    studio.detachSharedPart(1);
    if (studio.trackControls_[1]->outputTrack || studio.trackControls_[2]->outputTrack != 0
        || studio.trackControls_[0]->instance.get() != original || studio.trackControls_[1]->plugin.getButtonText().contains("Ch ")) return 75;
    if (!studio.isEmptyMidiTrack(1) || studio.isEmptyMidiTrack(2)) return 187;
    studio.routeMidiPart(1, 0, 1);
    if (studio.project_->sourceTrackCount() != 3 || studio.trackControls_[1]->outputTrack != 0 || studio.isEmptyMidiTrack(1)) return 188;
    studio.detachSharedPart(1);
    studio.trackControls_[0]->midiChannel = 9;
    studio.addSharedPart(2);
    if (studio.project_->sourceTrackCount() != 4 || studio.project_->trackKinds[3] != ostfstudio::TrackKind::drum
        || studio.trackControls_[3]->midiChannel != 10 || studio.trackControls_[3]->outputTrack != 0) return 74;
    studio.selectTrack(2);
    if (!studio.trackControls_[2]->editInstrument.isEnabled()) return 197;
    studio.trackControls_[2]->editInstrument.onClick();
    const auto* sharedWindow = studio.trackControls_[0]->editor.get();
    studio.trackControls_[3]->plugin.onClick();
    if (!sharedWindow || sharedWindow->getAssociatedComponent() != &studio || studio.trackControls_[0]->editor.get() != sharedWindow || studio.trackControls_[2]->editor || studio.trackControls_[3]->editor) return 197;
    studio.loadTrackPlugin(2, original->getPluginDescription());
    if (studio.trackControls_[2]->loading || studio.trackControls_[2]->instance || studio.trackControls_[2]->outputTrack != 0) return 202;
    studio.trackControls_[0]->plugin.onClick();
    if (studio.trackControls_[0]->editor.get() != sharedWindow || studio.trackControls_[0]->instance.get() != original) return 203;
    juce::AudioProcessorParameter* partProgram = nullptr;
    for (auto* param : original->getParameters())
        if (param->getName(64) == "MIDI Program Ch 2") partProgram = param;
    if (!partProgram) return 193;
    partProgram->beginChangeGesture();
    partProgram->setValueNotifyingHost(44.f / 127.f);
    partProgram->endChangeGesture();
    const auto deadline = juce::Time::getMillisecondCounterHiRes() + 3000.0;
    while (!juce::Component::getCurrentlyModalComponent() && juce::Time::getMillisecondCounterHiRes() < deadline) {
        juce::Timer::callPendingTimersSynchronously();
        juce::Thread::sleep(10);
    }
    auto* prompt = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!prompt) return 194;
    auto* tracks = prompt->getComboBoxComponent("track");
    if (!tracks || tracks->getNumItems() != 1 || !tracks->getItemText(0).startsWith("#3 ")) return 195;
    prompt->exitModalState(0);
    if (!studio.project_->programChanges[2].empty()) return 196;
    using Group = ostfstudio::MixerTrackGroup;
    studio.editTracks(ostfstudio::TrackKind::pitched, {}, {}, Group::melody);
    studio.editTracks(ostfstudio::TrackKind::pitched, {}, {}, Group::vocal);
    studio.editTracks(ostfstudio::TrackKind::pitched, {}, {}, Group::vocal);
    const auto writtenBit = 1u << unsigned(ostfstudio::TimelineLane::displayLyrics);
    const auto readingBit = 1u << unsigned(ostfstudio::TimelineLane::pronunciation);
    studio.timelineLaneMask_ |= writtenBit | readingBit;
    auto order = studio.displayedTrackOrder();
    auto before = [&](size_t a, size_t b) { return std::find(order.begin(),order.end(),a)<std::find(order.begin(),order.end(),b); };
    if (!before(4,5) || !before(5,6) || studio.adjacentMovableTrack(4,1) || studio.adjacentMovableTrack(5,-1)) return 198;
    studio.moveTrackRow(6,-1);
    studio.moveTrackRow(1,-1);
    order=studio.displayedTrackOrder();
    if (!before(4,6) || !before(6,5) || !before(1,0) || studio.trackControls_[2]->outputTrack != 0) return 199;
    if (!studio.trackOrderHandle(4).isEmpty()) return 204;
    // Keep both drag endpoints on screen with the full-height output analyzers.
    studio.setSize(1600, 1900);
    studio.trackEditorOpen_ = false;
    studio.resized();
    auto drag = [&](size_t source, size_t target, bool after) {
        const auto from = studio.trackOrderHandle(source).getCentre().toFloat();
        auto row = studio.trackGroupBounds(target);
        const juce::Point<float> to(from.x, float(after ? row.getBottom() - 2 : row.getY() + 2));
        if (!studio.rowOverlay_.getBounds().contains(from.toInt()) || !studio.rowOverlay_.getBounds().contains(to.toInt()))
            return false;
        const auto now = juce::Time::getCurrentTime();
        auto event = [&](juce::Point<float> p) {
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), p,
                juce::ModifierKeys::leftButtonModifier, 1.f, 0, 0, 0, 0, &studio, &studio, now, from, now, 1, p != from);
        };
        studio.mouseDown(event(from));
        studio.mouseDrag(event(to));
        studio.mouseUp(event(to));
        return true;
    };
    if (!drag(5, 6, false) || !drag(1, 3, true)) return 228;
    order = studio.displayedTrackOrder();
    if (!before(5,6) || !before(3,1) || studio.trackControls_[2]->outputTrack != 0) return 205;
    const int lyricsHeight = studio.timelineRowHeight() * 2;
    auto& lyricGrip=*studio.childSizes_.at({4,-int(ostfstudio::TimelineLane::displayLyrics)});
    lyricGrip.mouseDown(pointer(lyricGrip,2));
    lyricGrip.mouseDrag(pointer(lyricGrip,24));
    if (studio.partLyricHeight(4)!=lyricsHeight+22 || studio.partLyricHeight(5)!=lyricsHeight) return 227;
    // The grip has moved down 22 pixels. Restore the original screen position.
    lyricGrip.mouseDrag(pointer(lyricGrip,-20));
    for (const auto part : {4, 5, 6})
        if (studio.trackGroupBounds(part).getY() + lyricsHeight != studio.trackRows_[part].getY()) return 226;
    if (studio.trackGroupBounds(5).getBottom() >= studio.trackGroupBounds(6).getY()
        || studio.trackGroupBounds(4).getBottom() >= studio.trackGroupBounds(5).getY()) return 227;
    for (const auto hidden : {writtenBit, readingBit, writtenBit | readingBit}) {
        studio.timelineLaneMask_ &= ~hidden;
        studio.resized();
        const int height = hidden == (writtenBit | readingBit) ? 0 : lyricsHeight / 2;
        if (studio.trackRows_[5].getY() - studio.trackGroupBounds(5).getY() != height
            || studio.trackRows_[6].getY() - studio.trackGroupBounds(6).getY() != height) return 228;
        studio.timelineLaneMask_ |= hidden;
    }
    studio.resized();
    drag(5,4,false);
    drag(0,6,true);
    if (order != studio.displayedTrackOrder()) return 206;
    studio.trackControls_[1]->instance = std::move(second);
    studio.trackControls_[1]->playableInstrument = true;
    studio.routeMidiPart(5, 1, 5);
    if (studio.trackControls_[5]->outputTrack != 1) return 222;
    studio.trackControls_[2]->plugin.onClick();
    studio.refreshMixerPlugins();
    const auto memberButton = juce::String::fromUTF8(studio.project_->trackLanes[5].label) + " instrument editor";
    auto* sharedEditorButton = findControl<juce::TextButton>(studio.mixer_, memberButton);
    if (!sharedEditorButton || !sharedEditorButton->getTooltip().contains("#2 Ch 5") || !sharedEditorButton->isEnabled()) return 225;
    // Plug-in count and missing slots must not move the source fader or open a missing insert.
    {
        MixerPanel rack;
        rack.setSize(1500,620);
        rack.setTracks(*studio.project_);
        const auto track = juce::String::fromUTF8(studio.project_->trackLanes[0].label);
        auto* fx = findControl<juce::TextButton>(rack,track + " effect editor");
        auto* arrow = findControl<juce::TextButton>(rack,track + " effect selection");
        auto* pan = findControl<juce::Slider>(rack,track + " mixer pan");
        if (!fx || !arrow || !pan || fx->isEnabled()) return 228;
        const auto bounds = pan->getBounds();
        int opened = -1;
        rack.openPlugin = [&](bool output,size_t index,int slot) { if (!output && index == 0) opened = slot; };
        rack.setStripPlugins(false,0,2,{{"Absent",0,false},{"First",1,true},{"Second",2,true}});
        if (!fx->isEnabled() || !arrow->isEnabled() || fx->getTooltip() != "First") return 229;
        fx->onClick();
        if (opened != 1 || pan->getBounds() != bounds) return 230;
        rack.setStripPlugins(false,0,2,{{"Second",0,true}});
        fx->onClick();
        if (opened != 0 || fx->getTooltip() != "Second") return 231;
    }
    sharedEditorButton->onClick();
    if (!studio.trackControls_[0]->editor) return 219;
    if (!studio.trackControls_[1]->editor) return 224;
    if (studio.trackControls_[5]->editor) return 225;
    if (!studio.trackControls_[1]->editor->getName().contains("#2")
        || !studio.trackControls_[5]->plugin.getButtonText().contains("GM #2")) return 223;
    const auto firstBounds = studio.trackControls_[0]->editor->getScreenBounds();
    const auto secondBounds = studio.trackControls_[1]->editor->getScreenBounds();
    const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(firstBounds);
    if (display && display->userArea.getWidth() >= firstBounds.getWidth() + secondBounds.getWidth() + 8
        && firstBounds.intersects(secondBounds)) return 221;
    studio.detachSharedPart(5);
    if (studio.trackControls_[5]->outputTrack || studio.hasSharedParts(1) || !studio.hasSharedParts(0)
        || studio.trackControls_[2]->outputTrack != 0 || studio.project_->sourceTrackCount() != 7) return 220;
    return 0;
}

class VocalTrackProbe final : public juce::Timer {
public:
    VocalTrackProbe(const juce::File& song, const juce::File& wav, bool editorOnly, std::function<void(int)> done)
        : output(wav), finish(std::move(done)), editingOnly(editorOnly) {
        studio.preferredHeaderWidth_ = 487;
        studio.setSize(1500,1000);
        studio.openSongFile(song, [this](bool ok) {
            opened = ok && !studio.loadingOverlay_.isVisible();
            startTimer(50);
        });
        sawLoading = studio.loadingOverlay_.isVisible() && studio.loadingOverlay_.getName() == song.getFileName();
        const auto preview = juce::SystemStats::getEnvironmentVariable("OSTF_LOADING_PNG", {});
        if (preview.isNotEmpty()) {
            juce::FileOutputStream out{juce::File(preview)};
            if (out.openedOk() && out.setPosition(0) && out.truncate().wasOk())
                juce::PNGImageFormat().writeImageToStream(studio.createComponentSnapshot(
                    studio.getLocalBounds().withSizeKeepingCentre(600, 210)), out);
        }
    }
private:
    int verifyEditing() {
        auto& project=*studio.project_;
        const int lead=project.trackIds.indexOf("voice-track");
        const int backing=project.trackIds.indexOf("backing");
        if (lead<0 || backing<0) return 1;
        studio.selectTrack(size_t(lead));
        studio.vocalLane_.entrance.onClick();
        auto& lane=studio.vocalLane_;
        if (backing < 0 || !studio.referenceVoice(size_t(backing)) || studio.referenceVoice(size_t(lead))
            || lane.overlay.getWidth()<60 || !lane.overlay.isEnabled()) return 60;
        lane.overlay.setToggleState(true,juce::dontSendNotification);
        lane.overlay.onClick();
        if (studio.pianoGrid_.notes.empty()) return 61;
        const auto firstId=studio.pianoGrid_.notes.front().id;
        studio.pianoGrid_.selection.clear(); studio.pianoGrid_.selection.add(firstId);
        lane.entryMode.setToggleState(true,juce::dontSendNotification); lane.entryMode.onClick();
        if (lane.editingId!=firstId || !lane.reading.isVisible()) return 62;
        const auto initial=project.sourceScore;
        lane.reading.setText(juce::String::fromUTF8("ら"),false);
        if (!lane.reading.keyPressed(juce::KeyPress(juce::KeyPress::tabKey))) return 69;
        if (lane.editingId==firstId || project.vocalNotes.at(firstId).pronunciation!=juce::String::fromUTF8("ら")) return 64;
        if (!lane.reading.keyPressed(juce::KeyPress(juce::KeyPress::tabKey,juce::ModifierKeys::shiftModifier,0))) return 70;
        if (lane.editingId!=firstId) return 65;
        lane.reading.setText("discard",false); lane.reading.onEscapeKey();
        if (lane.reading.isVisible() || !lane.editingId.isEmpty()) return 66;
        studio.undoPianoEdit(false);
        if (project.sourceScore!=initial) return 67;
        for (auto gesture : { std::pair{"Fall depth","fall"},std::pair{"Accent strength","accent"} }) {
            const auto option=studio.performanceLaneNames_.indexOf(gesture.first);
            if (option<0) return 71;
            studio.performanceLane_.setSelectedId(option+1,juce::sendNotificationSync);
            studio.editPerformancePoint(firstId,studio.pianoGrid_.notes.front().startTick,.72);
            if (project.vocalNotes.at(firstId).technique!=gesture.second
                || std::abs(project.vocalNotes.at(firstId).intensity-.72)>.0001) return 72;
            studio.undoPianoEdit(false);
        }
        studio.performanceLane_.setSelectedId(1,juce::sendNotificationSync);
        MainComponent::InputMonitor monitor;
        monitor.route.channel = 2;
        monitor.observe("test", juce::MidiMessage::controllerEvent(2, 7, 100));
        monitor.observe("test", juce::MidiMessage::noteOn(1, 60, juce::uint8(100)));
        monitor.observe("test", juce::MidiMessage::noteOn(2, 60, juce::uint8(0)));
        if (monitor.pendingVelocity) return 105;
        monitor.observe("test", juce::MidiMessage::noteOn(2, 60, juce::uint8(47)));
        monitor.observe("test", juce::MidiMessage::noteOff(2, 60));
        studio.trackControls_[lead]->velocity.strike(monitor.pendingVelocity);
        if (studio.trackControls_[lead]->velocity.velocity()!=47) return 105;
        const auto previousWidth=studio.preferredHeaderWidth_;
        for (int width : {400,487,760}) {
            studio.preferredHeaderWidth_=width;
            studio.resized();
            const auto& strip=*studio.trackControls_[lead];
            if (strip.volume.isShowing() || strip.pan.isShowing() || !strip.meter.hasAnalyzerSpace()
                || strip.meter.getWidth() < studio.trackHeaderWidth - 25) return 37;
            for (const auto* action : {&strip.tools, &strip.effects.button, &strip.mix})
                if (action->getParentComponent() == &studio.rowOverlay_) return 37;
        }
        studio.preferredHeaderWidth_=previousWidth;
        studio.resized();
        const auto capture=juce::SystemStats::getEnvironmentVariable("OSTF_VOCAL_EDIT_PNG",{});
        if (capture.isNotEmpty()) {
            studio.arrangementFraction_=.26;
            studio.preferredHeaderWidth_=365;
            studio.resized();
            studio.arrangementZoom_.setValue(.64,juce::sendNotificationSync);
            const auto start=project.pitchedNotes[backing].front().startTick;
            auto note=std::find_if(studio.pianoGrid_.notes.begin(),studio.pianoGrid_.notes.end(),
                [start](const auto& n){return n.endTick>start;});
            if (note==studio.pianoGrid_.notes.end()) return 68;
            lane.entryMode.setToggleState(true,juce::dontSendNotification);
            studio.beginReading(note->id);
            studio.arrangementScroll_.setCurrentRangeStart(1.0+double(start)/project.ticksPerBar,juce::sendNotificationSync);
            const auto bounds=lane.getBounds().getUnion(studio.pianoGrid_.getBounds());
            juce::FileOutputStream out{juce::File(capture)};
            if (bounds.isEmpty() || !out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(studio.createComponentSnapshot(bounds),out)) return 63;
        }
        studio.selectTrack(size_t(backing));
        if (studio.referenceVoice(size_t(backing)) || !studio.referenceVoice(size_t(lead))
            || !lane.editingId.isEmpty() || !lane.overlay.getToggleState()) return 29;
        {
            const auto target=std::find_if(project.displayPhrases.begin(),project.displayPhrases.end(),[&](const auto& phrase){
                return project.partDisplaysDocument(size_t(lead),phrase.document);
            });
            if (target==project.displayPhrases.end()) return 191;
            auto phrase=*target;
            studio.setSize(1800,1800);
            studio.verticalScroll_.setCurrentRangeStart(0,juce::sendNotificationSync);
            studio.cursorTick_=phrase.start;
            auto bounds=studio.trackGroupBounds(size_t(lead));
            for (const auto& part:project.partLyricLanes.at(size_t(lead))) {
                auto row=bounds.removeFromTop(studio.childHeight(size_t(lead),-int(part.kind)));
                if (part.kind!=ostfstudio::TimelineLane::displayLyrics) continue;
                const auto point=ostfstudio::timelineInput::valueBounds(row.withWidth(studio.trackHeaderWidth),8).getCentre();
                if (!studio.beginTimelineInput(point,0) || !studio.timelineInput_) return 192;
                auto* input=dynamic_cast<juce::TextEditor*>(studio.timelineInput_->findChildWithID("timeline-value"));
                if (!input || input->getText()!=phrase.text) return 193;
                input->setText("Test lyric",false);
                input->onFocusLost();
                if (studio.timelineInput_->isVisible() || std::none_of(project.displayPhrases.begin(),project.displayPhrases.end(),
                    [&](const auto& item){return item.id==phrase.id && item.text=="Test lyric" && item.reading==phrase.reading;})) return 194;
                studio.undoPianoEdit(false);
                break;
            }
            const auto& notes=project.pitchedNotes[size_t(lead)];
            auto note=std::find_if(notes.begin(),notes.end(),[&](const auto& n){
                return project.vocalNotes.contains(n.id) && project.vocalNotes.at(n.id).pronunciation.isNotEmpty();
            });
            if (note==notes.end()) return 195;
            const auto id=note->id;
            const auto original=project.vocalNotes.at(id);
            studio.cursorTick_=note->startTick;
            bounds=studio.trackGroupBounds(size_t(lead));
            for (const auto& part:project.partLyricLanes.at(size_t(lead))) {
                auto row=bounds.removeFromTop(studio.childHeight(size_t(lead),-int(part.kind)));
                if (part.kind!=ostfstudio::TimelineLane::pronunciation) continue;
                const auto point=ostfstudio::timelineInput::valueBounds(row.withWidth(studio.trackHeaderWidth),8).getCentre();
                if (!studio.beginTimelineInput(point,0) || !studio.timelineInput_) return 196;
                auto* input=dynamic_cast<juce::TextEditor*>(studio.timelineInput_->findChildWithID("timeline-value"));
                if (!input || input->getText()!=original.pronunciation) return 197;
                input->setText("la",false);
                input->onReturnKey();
                if (studio.timelineInput_->isVisible() || project.vocalNotes.at(id).pronunciation!="la"
                    || project.vocalNotes.at(id).text!=original.text) return 198;
                studio.undoPianoEdit(false);
                return project.vocalNotes.at(id).pronunciation==original.pronunciation ? 0 : 199;
            }
        }
        return 200;
    }
    int verify() {
        auto& project = *studio.project_;
        const int lead = project.trackIds.indexOf("voice-track");
        const int backing = project.trackIds.indexOf("backing");
        if (lead >= 0) studio.selectTrack(size_t(lead));
        if (lead < 0 || backing < 0 || project.primaryMelodyTrack != size_t(lead)
            || studio.selectedTrack_ != size_t(lead) || !studio.vocalLane_.isVisible()) return 3;
        if (!project.chordVoicingTrack || studio.displayedTrackOrder().front() != size_t(lead)
            || !studio.trackRows_[*project.chordVoicingTrack].isEmpty()
            || studio.trackPicker_.getNumItems() != int(project.sourceTrackCount()+1)
            || studio.trackPicker_.getItemText(int(project.sourceTrackCount())) != TRANS("Chord")
            || studio.trackRows_[lead].getBottom() >= studio.trackGroupBounds(backing).getY()) return 16;
        for (const auto track : {lead,backing}) {
            for (const auto& lane : project.partLyricLanes.at(track)) {
                if (lane.kind != ostfstudio::TimelineLane::displayLyrics) continue;
                for (const auto& cell : lane.regions) {
                    const auto start = std::llround((cell.exactBars->start-1)*project.ticksPerBar);
                    const auto end = std::llround((cell.exactBars->end-1)*project.ticksPerBar);
                    for (auto tick : {start,end-1})
                        if (juce::String::fromUTF8(project.displayLyricAt(track,tick)) != juce::String::fromUTF8(cell.label)) return 24;
                }
            }
        }
        // Syllables can change several times within one written lyric cell.
        juce::int64 syllableTick = -1;
        const auto& lyricLanes = project.partLyricLanes.at(size_t(lead));
        for (const auto& lane : lyricLanes) {
            if (lane.kind != ostfstudio::TimelineLane::pronunciation) continue;
            for (const auto& cell : lane.regions) {
                const auto onset = std::llround((cell.exactBars->start-1)*project.ticksPerBar);
                if (onset <= 0 || project.displayLyricAt(lead,onset) != project.displayLyricAt(lead,onset-1)
                    || !*project.displayLyricAt(lead,onset)) continue;
                if (studio.lyricCellAt(lane,onset) != &cell || studio.lyricCellAt(lane,onset-1) == &cell) return 231;
                const auto end = std::llround((cell.exactBars->end-1)*project.ticksPerBar);
                if (studio.lyricCellAt(lane,end) == &cell) return 232;
                syllableTick = onset;
                break;
            }
        }
        if (syllableTick < 0) return 233;
        if (!studio.mixer_.channel(*project.chordVoicingTrack).muted
            || studio.trackControls_[*project.chordVoicingTrack]->size.height() != 100) return 26;
        const auto& backingStrip = *studio.trackControls_[backing];
        if (backingStrip.cue.getY() != backingStrip.mute.getY()
            || backingStrip.cue.getBottom() != backingStrip.arm.getBottom()) return 27;
        if (!backingStrip.size.expanded() || backingStrip.size.height() != 100 || studio.trackControls_[lead]->size.height() != 100
            || backingStrip.volume.isShowing() || backingStrip.pan.isShowing() || !backingStrip.meter.isVisible()
            || project.trackLanes[backing].regions.empty()) return 21;
        const auto pianoBounds = studio.pianoGrid_.getBounds();
        studio.mixerButton_.onClick();
        if (!studio.mixer_.isVisible() || studio.pianoGrid_.isVisible() || studio.pianoButton_.getToggleState()) return 17;
        studio.mixerButton_.onClick();
        if (studio.mixer_.isVisible() || !studio.pianoGrid_.isVisible() || !studio.pianoButton_.getToggleState()
            || studio.pianoGrid_.getBounds() != pianoBounds || studio.selectedTrack_ != size_t(lead)) return 18;
        studio.pianoButton_.onClick();
        studio.mixerButton_.onClick();
        if (!studio.mixer_.isVisible()) return 19;
        studio.mixerButton_.onClick();
        if (studio.mixer_.isVisible() || studio.pianoGrid_.isVisible() || studio.pianoButton_.getToggleState()) return 20;
        studio.pianoButton_.onClick();
        for (const auto i : {lead,backing}) {
            const auto& strip = *studio.trackControls_[i];
            if (!strip.playableInstrument || !strip.instance || strip.instance->getName() != "OSTF Formant Singer") return 4;
        }
        if (studio.trackControls_[lead]->instance.get() == studio.trackControls_[backing]->instance.get()
            || !studio.trackControls_[backing]->plugin.isVisible()) return 12;
        if (std::none_of(studio.vocalLane_.phrases.begin(), studio.vocalLane_.phrases.end(), [](const auto& phrase) {
                return phrase.text == juce::String::fromUTF8("雨の音が") && phrase.start > 0; }))
            return 14;
        {
            const auto before = project.sourceScore;
            auto score = juce::JSON::parse(before.toString());
            const auto chord = score["harmony"]["chords"][0];
            auto scale = juce::JSON::parse(R"({"id":"scale-return-smoke","start":0,"duration":1,"tonic":{"step":"C","alter":0},"intervals":[0,2,4,5,7,9,11],"targets":[{"type":"chord","id":"first"}]})");
            scale.getDynamicObject()->setProperty("start",chord["start"]);
            scale.getDynamicObject()->setProperty("duration",chord["duration"]);
            scale["targets"][0].getDynamicObject()->setProperty("id",chord["id"]);
            auto scales = score["harmony"]["scales"];
            scales.getArray()->add(scale);
            auto track = score["tracks"][0];
            auto direction = juce::JSON::parse(R"({"id":"direction-return-smoke","start":0,"duration":960,"type":"improvisation","parameters":{"pitchSource":{"type":"explicitScale","scale":{"tonic":{"step":"D","alter":0},"intervals":[0,2,3,5,7,9,10],"label":"D Dorian"}},"adherence":"preferred"}})");
            auto directions = track.getProperty("directions",juce::Array<juce::var>{});
            directions.getArray()->add(direction);
            track.getDynamicObject()->setProperty("directions",directions);
            const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory);
            const auto file = dir.getChildFile("studio-scales-"+juce::SHA256(before).toHexString()+"-"+juce::Uuid().toString()+".ostf");
            juce::ScopeGuard cleanup([&]{ file.deleteFile(); });
            if (!file.replaceWithText(juce::JSON::toString(score),false,false,nullptr)) return 33;
            auto drop = [&]{studio.filesDropped({file.getFullPathName()},studio.rowOverlay_.getX()+studio.trackHeaderWidth+3,studio.rowOverlay_.getY()+4);};
            drop();
            const auto applied = project.sourceScore;
            const auto loaded = juce::JSON::parse(applied.toString());
            if (loaded["harmony"]["scales"].size()!=scales.size() || loaded["tracks"].size()!=score["tracks"].size()
                || juce::JSON::toString(loaded["tracks"][0]["directions"])!=juce::JSON::toString(directions)) return 34;
            drop();
            if (project.sourceScore!=applied) return 35;
            studio.undoPianoEdit(false);
            if (project.sourceScore!=before) return 36;
            const auto generation=studio.projectGeneration_;
            const auto revision=juce::SHA256(before).toHexString();
            const auto proposal=juce::JSON::toString(score);
            auto assign=[&](std::size_t owner) { return studio.applyScaleEdit(owner,revision.toRawUTF8(),
                proposal.toRawUTF8(),int(proposal.getNumBytesAsUTF8())); };
            if (assign(generation+1) || project.sourceScore!=before || !assign(generation)) return 131;
            const auto committed=project.sourceScore;
            if (assign(generation) || project.sourceScore!=committed) return 132;
            const auto syncScore=juce::JSON::parse(committed.toString());
            if (syncScore["harmony"]["scales"].size()!=scales.size()
                || juce::JSON::toString(syncScore["tracks"][0]["directions"])!=juce::JSON::toString(directions)) return 133;
            studio.undoPianoEdit(false);
            if (project.sourceScore!=before) return 134;
            const auto copy=ostfstudio::scale::clipboardReturnPrefix+juce::SHA256(before).toHexString()+"\r\n"+juce::JSON::toString(score);
            studio.pasteScaleChanges("unrelated clipboard text");
            if (project.sourceScore!=before) return 95;
            studio.pasteScaleChanges(copy);
            const auto newScore=project.sourceScore;
            const auto copied=juce::JSON::parse(newScore.toString());
            if (copied["harmony"]["scales"].size()!=scales.size()
                || juce::JSON::toString(copied["tracks"][0]["directions"])!=juce::JSON::toString(directions)) return 96;
            studio.pasteScaleChanges(copy);
            if (project.sourceScore!=newScore) return 97;
            studio.undoPianoEdit(false);
            if (project.sourceScore!=before) return 98;
        }
        {
            const auto before = project.sourceScore;
            const auto routed = project.trackIds[lead];
            const auto previous = studio.midiRoutes_[routed];
            auto& route = studio.midiRoutes_[routed];
            route.enabled = true; route.port = "test-midi"; route.channel = 2;
            studio.mixerButton_.onClick();
            studio.setRecordArm(lead,true);
            if (!studio.mixer_.isVisible()) return 45;
            auto* capture = dynamic_cast<juce::TextButton*>(studio.mixer_.findChildWithID("mixer-capture-midi"));
            auto* cueOutput = findControl<juce::TextButton>(studio.mixer_, "Cue hardware output");
            auto* busEffects = findControl<juce::TextButton>(studio.mixer_, MixerPanel::busName(0) + " effects");
            if (!capture || !capture->isVisible() || capture->isEnabled() || capture->getWidth() < 60) return 41;
            if (!cueOutput || cueOutput->getY() > 104
                || (busEffects && cueOutput->getY() > busEffects->getY() + 2)) return 46;
            const auto now = juce::Time::getMillisecondCounterHiRes()*.001;
            {
                const juce::SpinLock::ScopedLockType lock(studio.surfaceLock_);
                const auto on = juce::MidiMessage::noteOn(2,69,juce::uint8(88));
                studio.rememberMidiInput("wrong-port",on,now-.9);
                studio.rememberMidiInput("test-midi",juce::MidiMessage::noteOn(1,60,juce::uint8(77)),now-.8);
                if (studio.midiPerformance_.hasNotes()) return 40;
                studio.rememberMidiInput("test-midi",on,now-.5);
                studio.rememberMidiInput("test-midi",juce::MidiMessage::noteOff(2,69),now-.25);
            }
            studio.showPadInput();
            if (!capture->isEnabled()) return 41;
            const auto count = project.pitchedNotes[lead].size();
            capture->onClick();
            if (capture->isEnabled() || project.pitchedNotes[lead].size()!=count+1) return 42;
            if (std::none_of(project.pitchedNotes[lead].begin(),project.pitchedNotes[lead].end(),[&](const auto& n) {
                return n.pitch==69 && n.startTick==studio.cursorTick_ && n.velocity==88 && n.endTick>n.startTick;
            })) return 43;
            studio.undoPianoEdit(false);
            if (project.sourceScore!=before) return 44;
            studio.midiRoutes_[routed]=previous;
            studio.setRecordArm(lead,false);
            if (!studio.mixer_.isVisible()) return 45;
            studio.mixerButton_.onClick();
        }
        const auto pre = project.vocalNotes.find("vocal-part-3-line-1-note-1");
        if (pre == project.vocalNotes.end() || pre->second.pronunciation != juce::String::fromUTF8("イフ")) return 32;
        studio.vocalLane_.entrance.onClick();
        if (studio.cursorTick_ != project.pitchedNotes[lead].front().startTick || studio.cursorTick_/project.ticksPerBar != 4) return 5;
        const auto previewDir=juce::SystemStats::getEnvironmentVariable("OSTF_TRACK_HEADER_PREVIEWS",{});
        if(previewDir.isNotEmpty()) {
            const auto audio=std::find(project.trackKinds.begin(),project.trackKinds.end(),ostfstudio::TrackKind::audio);
            if(audio==project.trackKinds.end()) return 38;
            const size_t track=size_t(audio-project.trackKinds.begin());
            const auto originalScroll=studio.verticalScroll_.getCurrentRangeStart();
            const auto originalWidth=studio.preferredHeaderWidth_;
            for(int width:{400,760}) {
                studio.preferredHeaderWidth_=width; studio.resized();
                studio.verticalScroll_.setCurrentRangeStart(studio.verticalScroll_.getCurrentRangeStart()
                    +studio.trackRows_[track].getY()-studio.rowOverlay_.getY()-4,juce::sendNotificationSync);
                studio.resized();
                auto area=studio.trackRows_[track].withWidth(studio.trackHeaderWidth).getIntersection(studio.rowOverlay_.getBounds());
                juce::FileOutputStream out(juce::File(previewDir).getChildFile("track-sends-"+juce::String(width)+".png"));
                if(area.isEmpty() || !out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                    || !juce::PNGImageFormat().writeImageToStream(studio.createComponentSnapshot(area),out)) return 38;
            }
            studio.preferredHeaderWidth_=originalWidth;
            studio.verticalScroll_.setCurrentRangeStart(originalScroll,juce::sendNotificationSync); studio.resized();
        }
        const auto headerImage = juce::SystemStats::getEnvironmentVariable("OSTF_LYRIC_HEADER_PNG",{});
        if (headerImage.isNotEmpty()) {
            const auto previousScroll = studio.verticalScroll_.getCurrentRangeStart();
            studio.verticalScroll_.setCurrentRangeStart(previousScroll + studio.trackGroupBounds(lead).getY()
                - studio.rowOverlay_.getY() - studio.timelineRowHeight(),juce::sendNotificationSync);
            studio.resized();
            const auto oldPosition = studio.cursorTick_;
            studio.displayTransportPosition(syllableTick-1);
            studio.displayTransportPosition(syllableTick);
            studio.trackControls_[lead]->velocity.strike(project.pitchedNotes[lead].front().velocity.value_or(80));
            auto crop = studio.trackGroupBounds(lead).withWidth(studio.trackHeaderWidth + 380);
            crop = crop.getIntersection(studio.rowOverlay_.getBounds());
            juce::FileOutputStream stream{juce::File(headerImage)};
            if (crop.isEmpty() || !stream.openedOk() || !stream.setPosition(0) || stream.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(studio.createComponentSnapshot(crop),stream)) return 25;
            studio.displayTransportPosition(oldPosition);
            studio.verticalScroll_.setCurrentRangeStart(previousScroll,juce::sendNotificationSync);
            studio.resized();
        }
        const auto& note = project.pitchedNotes[lead].front();
        auto kind = studio.performanceLaneNames_.indexOf("Vibrato depth");
        if (kind < 0) return 6;
        studio.performanceLane_.setSelectedId(kind+1,juce::sendNotificationSync);
        if (!studio.controllerEditor_.isVisible()) return 7;
        const auto id = note.id;
        studio.editPerformancePoint(id,note.startTick,.82);
        if (project.vocalNotes.at(id).technique != "vibrato" || std::abs(project.vocalNotes.at(id).intensity-.82)>.0001) return 8;
        studio.undoPianoEdit(false);
        std::vector<PreviewTransport::TrackSetup> routes(project.trackLanes.size());
        routes[lead].instrument = studio.trackControls_[lead]->instance.get();
        routes[lead].midiChannel = studio.trackControls_[lead]->midiChannel;
        routes[backing].instrument = studio.trackControls_[backing]->instance.get();
        routes[backing].midiChannel = studio.trackControls_[backing]->midiChannel;
        PreviewTransport playback;
        playback.setChannelMix(lead,{},true,0);
        playback.setOutputMix({});
        constexpr int rate = 48000, block = 512;
        PreviewTransport::Inserts inserts{};
        if (juce::SystemStats::getEnvironmentVariable("OSTF_VOCAL_INSERTS",{})=="1") {
            for (size_t i=0;i<project.trackLanes.size();++i)
                playback.setChannelMix(i,studio.mixer_.channel(i),i==size_t(lead),0);
            playback.setOutputMix(studio.mixer_.routing());
            const auto copyChain = [&](const auto& chain,size_t index) {
                for (size_t i=0;i<chain.slots.size();++i) inserts[index][i]=chain.slots[i].effect.get();
            };
            copyChain(studio.trackControls_[lead]->effects,PreviewTransport::outputCount+size_t(lead));
            for (size_t i=0;i<studio.outputControls_.size();++i) copyChain(studio.outputControls_[i].effects,i);
        }
        if (playback.preparePlayback(project,routes,inserts,rate,block).failed()) return 9;
        const auto start = project.pitchedNotes[lead].front().startTick;
        playback.seekToTick(start);
        std::unique_ptr<juce::AudioFormatWriter> writer;
        if (output != juce::File{}) {
            if (output.exists()) return 10;
            std::unique_ptr<juce::OutputStream> out = output.createOutputStream();
            if (!out) return 10;
            writer = juce::WavAudioFormat{}.createWriterFor(out,juce::AudioFormatWriterOptions{}
                .withSampleRate(rate).withNumChannels(2).withBitsPerSample(16));
            if (!writer) return 10;
        }
        double energy = 0;
        juce::AudioBuffer<float> audio(2,block);
        const auto frames = juce::roundToInt(rate*(project.clock.secondsAt(start+4*project.ticksPerBar)-project.clock.secondsAt(start)));
        for (int pos=0;pos<frames;pos+=block) {
            const int count = std::min(block,frames-pos);
            playback.renderBlock(audio.getArrayOfWritePointers(),2,count);
            energy += count*std::pow(audio.getRMSLevel(0,0,count),2);
            if (writer && !writer->writeFromAudioSampleBuffer(audio,0,count)) return 10;
        }
        if (energy <= frames*.000001 || project.pitchedNotes[backing].empty()) return 11;
        playback.takeMeters();
        playback.setChannelMix(backing,{},true,0);
        playback.seekToTick(project.pitchedNotes[backing].front().startTick);
        for (int i=0; i<20; ++i) playback.renderBlock(audio.getArrayOfWritePointers(),2,block);
        const auto meters = playback.takeMeters();
        return meters.tracks[lead][0] > .001f && meters.tracks[backing][0] > .001f
            && meters.vu[backing][0] > .001f && meters.master.vu[0] > .001f && meters.master.vu[1] > .001f
            && std::any_of(meters.master.scope.begin(), meters.master.scope.end(), [](auto point) {
                return point[0] != 0 || point[1] != 0;
            }) ? 0 : 13;
    }
    void timerCallback() override {
        if (dropped) {
            auto& chain = studio.effectChain(true,0);
            if (chain.loading && ++polls < 600) return;
            stopTimer();
            if (chain.slots.empty() || !chain.slots.back().effect || chain.slots.back().effect->getName()!="EQ"
                || !studio.mixer_.isVisible()) { finish(47); return; }
            checkMissingSong();
            return;
        }
        if (opened && !studio.canEditTracks() && ++polls < 600) return;
        stopTimer();
        if (editingOnly) {
            finish(opened && studio.canEditTracks() ? verifyEditing() : 2);
            return;
        }
        const int result = !sawLoading || !opened ? 1 : !studio.canEditTracks() ? 2 : verify();
        if (result) {
            std::cerr << "Vocal track check " << result << '\n';
            finish(result);
            return;
        }
        studio.mixerButton_.onClick();
        auto& browser = studio.ensurePluginBrowser();
        const auto& types = browser.types();
        const auto eq = std::find_if(types.begin(),types.end(),[](const auto& p) {
            return p.manufacturerName=="OSTF Studio" && p.name=="EQ";
        });
        auto* outputButton = findControl<juce::TextButton>(studio.mixer_, "Master hardware output");
        if (eq==types.end() || !outputButton) { finish(46); return; }
        auto& chain = studio.effectChain(true,0);
        const auto initial = chain.slots.size();
        const auto point = studio.getLocalPoint(outputButton,outputButton->getLocalBounds().getCentre());
        juce::DragAndDropTarget::SourceDetails drag("ostf-vst3:"+eq->createIdentifierString(),&browser,point);
        studio.itemDragMove(drag);
        studio.itemDropped(drag);
        if (chain.slots.size()!=initial+1) { finish(46); return; }
        dropped=true; polls=0; startTimer(50);
    }
    void checkMissingSong() {
        const auto* original = studio.project_.get();
        const auto missing = juce::File::createTempFile(".ostfp");
        studio.openSongFile(missing, [this, original](bool ok) {
            finish(!ok && studio.project_.get() == original && !studio.loadingOverlay_.isVisible() ? 0 : 29);
        });
    }
    MainComponent studio;
    juce::File output;
    std::function<void(int)> finish;
    const bool editingOnly;
    bool opened = false, sawLoading = false, dropped = false;
    int polls = 0;
};
std::unique_ptr<juce::Timer> startVocalTrackCheck(const juce::File& song,const juce::File& wav,bool editorOnly,std::function<void(int)> done) {
    return std::make_unique<VocalTrackProbe>(song,wav,editorOnly,std::move(done));
}

class PluginFocusProbe final : public juce::Timer {
public:
    PluginFocusProbe(const juce::File& bundle, std::function<void(int)> done)
        : file(bundle), finished(std::move(done)), studio(bundle.getFileNameWithoutExtension()=="OSTF Velocity Shaper"?&testAudio:nullptr) {
        studio.setBounds(-10000, -10000, 1440, 900);
#if JUCE_MAC
        if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            studio.setTopLeftPosition(display->userArea.getTopLeft());
#endif
        studio.addToDesktop(juce::ComponentPeer::windowHasTitleBar);
        studio.setVisible(true);
        studio.newProject();
        startTimer(150);
    }
private:
    bool checkScaleProposal(juce::AudioPluginInstance& plugin) {
        using namespace ostfstudio;
        const auto chord = juce::JSON::parse(R"({"id":"sdk-chord","start":240,"duration":1920,"label":"G7","root":{"step":"G","alter":0},"intervals":[0,4,7,10]})");
        const auto authored = juce::JSON::parse(R"({"id":"keep","start":720,"duration":240,"tonic":{"step":"D","alter":0},"intervals":[0,2,3,5,7,9,10]})");
        studio.applyGlobalChange(TimelineLane::chord, {}, {chord});
        studio.applyGlobalChange(TimelineLane::scale, {}, {authored});
        const auto original = studio.project_->sourceScore;
        const auto score = juce::JSON::parse(original.toString());
        auto* client = plugin.getVST3Client();
        auto* component = client ? client->getIComponentPtr() : nullptr;
        if (!component) return false;
        const scaleproposal::TickRange range(480, 1440);
        juce::Array<juce::var> rows;
        bool loaded = false;
        const auto browserType = plugin.getPluginDescription();
        studio.withSdkTool(MainComponent::globalToolOwner, &browserType, [&](auto& selected) {
            std::string description;
            loaded = ostf::tools::vst3_draft::readToolDescription(selected, description) == Steinberg::kResultOk
                && sdktool::negotiate(description, "edit-scale", "harmony-range", {"edit-transaction"});
        });
        if (!loaded) return false;
        PublicToolProbe independent(*component);
        std::string wire;
        const auto revision = static_cast<juce::int64>(studio.historyRevision_);
        const auto read = scaleproposal::read(independent, score, range, revision, wire, rows);
        if (independent.unexpectedQuery) return false;
        if (read.failed()) { std::cerr << read.getErrorMessage() << '\n'; return false; }
        const auto native = ostfstudio::tools::makeScaleEditor();
        std::string nativeWire;
        juce::Array<juce::var> nativeRows;
        if (scaleproposal::read(*native, score, range, revision, nativeWire, nativeRows).failed()
            || nativeWire != wire || nativeRows.size() != rows.size()) return false;
        PublicToolProbe legacy(*component);
        legacy.legacyOnly = true;
        std::string legacyWire;
        juce::Array<juce::var> legacyRows;
        if (scaleproposal::read(legacy, score, range, revision, legacyWire, legacyRows).failed()
            || legacy.unexpectedQuery || legacyWire != wire) return false;
        if (rows.size() != 2 || int(rows[0]["start"]) != 480 || int(rows[0]["duration"]) != 240 ||
            int(rows[1]["start"]) != 960 || int(rows[1]["duration"]) != 480 || rows[0]["tonic"]["step"] != "G") return false;
        auto outside = rows[1].clone();
        outside.getDynamicObject()->setProperty("duration", 481);
        auto collision = rows[0].clone();
        collision.getDynamicObject()->setProperty("id", "keep");
        const auto& scales = score["harmony"]["scales"];
        if (sdktool::stageScaleAdditions(wire, range, scales, revision, revision + 1).isArray()) return false;
        for (const auto& bad : {outside, collision, rows[0]}) {
            const auto mixed = juce::JSON::toString(juce::Array<juce::var>{rows[0],bad}, true).toStdString();
            if (sdktool::stageScaleAdditions(mixed, range, scales, revision, revision).isArray()) return false;
        }

        studio.applyGlobalChange(TimelineLane::scale, {}, rows);
        const auto edited = studio.project_->sourceScore;
        const auto after = juce::JSON::parse(edited.toString());
        if (after["harmony"]["scales"].size() != 3 || scaleproposal::read(*component, after, range,
                static_cast<juce::int64>(studio.historyRevision_), wire, rows).wasOk()) return false;
        juce::MemoryOutputStream package;
        if (writeOstfpPreview(*studio.project_, studio.sessionMix(), package).failed()) return false;
        juce::MemoryInputStream input(package.getData(), package.getDataSize(), false);
        std::unique_ptr<OstfpPreview> reopened;
        if (readOstfpPreview(input, reopened).failed() || reopened->contextAt(TimelineLane::scale,720) != "keep" ||
            reopened->contextAt(TimelineLane::scale,480) != rows[0]["id"].toString() ||
            reopened->contextAt(TimelineLane::scale,960) != rows[1]["id"].toString()) return false;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore != original) return false;
        studio.undoPianoEdit(true);
        return studio.project_->sourceScore == edited;
    }

    int openFromChain() {
        juce::OwnedArray<juce::PluginDescription> types;
        studio.pluginFormats_.getFormat(0)->findAllTypesForFile(types, file.getFullPathName());
        if (types.size() != 1) return 1;
        auto& chain = studio.effectChain(true, 0);
        juce::String error;
        chain.slots.reserve(2);
        auto& slot = chain.slots.emplace_back();
        slot.effect = studio.pluginFormats_.createPluginInstance(*types[0], 48000, 256, error);
        if (!slot.effect) return 2;
        const auto capture=juce::SystemStats::getEnvironmentVariable("OSTF_EFFECT_RACK_PNG",{});
        if (capture.isNotEmpty()) {
            juce::OwnedArray<juce::PluginDescription> others;
            studio.pluginFormats_.getFormat(0)->findAllTypesForFile(others,file.getSiblingFile("OSTF Compressor.vst3").getFullPathName());
            if (others.size()!=1) return 6;
            auto& second=chain.slots.emplace_back();
            second.effect=studio.pluginFormats_.createPluginInstance(*others[0],48000,256,error);
            if (!second.effect) return 7;
        }
        studio.showEffects(true, 0);
        auto* box = dynamic_cast<juce::CallOutBox*>(juce::Component::getCurrentlyModalComponent());
        if (!box || !box->getChildComponent(0)) return 3;
        if (capture.isNotEmpty()) {
            auto& panel=*box->getChildComponent(0);
            juce::MemoryOutputStream png;
            if (!juce::PNGImageFormat{}.writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()),png) ||
                !juce::File(capture).replaceWithData(png.getData(),png.getDataSize())) return 8;
        }
        for (auto* child : box->getChildComponent(0)->getChildren()) {
            auto* edit = dynamic_cast<juce::TextButton*>(child);
            if (!edit || edit->getButtonText() != TRANS("Edit") || !edit->isShowing()) continue;
            edit->onClick();
            editor = slot.editor.get();
            if (!editor || box->isCurrentlyModal() || editor->isCurrentlyBlockedByAnotherModalComponent()
                || editor->getAssociatedComponent() != &studio || !editor->isShowing()) return 4;
#if ! JUCE_MAC
            editor->setTopLeftPosition(-9500, -9500);
#endif
            return 0;
        }
        return 5;
    }

    bool editorFocused() const {
#if JUCE_WINDOWS
        const auto handle = static_cast<HWND>(editor->getPeer()->getNativeHandle());
        const auto owner = GetWindow(handle, GW_OWNER);
        const auto host = studio.getPeer()->getNativeHandle();
        const auto focusedRoot = GetAncestor(GetFocus(), GA_ROOT);
        DWORD foregroundProcess = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &foregroundProcess);
        // Windows can leave an unattended test in the background. Studio must respect that too.
        const bool studioInactive = focusedRoot == nullptr && GetActiveWindow() == nullptr
            && foregroundProcess != GetCurrentProcessId();
        const bool correctFocus = focusedRoot == handle || studioInactive;
        const bool correctStack = owner == host && (GetWindowLongPtrW(handle, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0;
        if (!correctFocus || !correctStack)
            std::cerr << "Focused root " << focusedRoot << ", editor " << handle << ", owner " << owner
                      << ", workspace " << host << ", foreground PID " << foregroundProcess
                      << ", Studio PID " << GetCurrentProcessId() << '\n';
        return correctFocus && correctStack;
#elif JUCE_MAC
        if (!editor->getPeer() || editor->getAssociatedComponent() != &studio
            || !editor->isShowing() || editor->isCurrentlyBlockedByAnotherModalComponent()) return false;
        if (editor->getPeer()->isFocused()) return true;
        const bool active = juce::Process::isForegroundProcess();
        for (int i = 0; i < juce::ComponentPeer::getNumPeers(); ++i) {
            auto* peer = juce::ComponentPeer::getPeer(i);
            if (peer->isFocused()) {
                std::cerr << "Unexpected key window: " << peer->getComponent().getName() << '\n';
                return false;
            }
        }
        if (active) std::cerr << "Studio is active with no key window\n";
        return !active;
#else
        return editor->getPeer()->isFocused();
#endif
    }
    int advance() {
        if (tick == 0) {
            const int result = openFromChain();
            // Leave the editor alone across Studio's 15-second prompt guide refresh.
            startTimer(16000);
            return result;
        }
        if (!editor || !editorFocused()) {
            std::cerr << "Plug-in focus lost at check " << tick << '\n';
            return 6;
        }
        if (tick == 1) {
            if (studio.surfaceWindow_ && studio.surfaceWindow_->isOnDesktop()) return 12;
            if (studio.deviceSettings_ && studio.deviceSettings_->isOnDesktop()) return 13;
            startTimer(150);
        }
        if (tick == 3) {
            PreviewTransport::Inserts inserts{};
            inserts[0][0] = studio.effectChain(true, 0).slots.front().effect.get();
            if (studio.transport_.preparePlayback(*studio.project_, {}, inserts, 48000, 256).failed()) return 7;
            studio.transportActive_ = true;
            studio.startTimerHz(24);
        }
        if (studio.transportActive_) {
            juce::AudioBuffer<float> block(2, 256);
            studio.transport_.renderBlock(block.getArrayOfWritePointers(), 2, 256);
        }
        if (tick == 7) {
            if (studio.cursorTick_ <= 0) return 8;
            studio.stopTransport();
            studio.getPeer()->toFront(true);
            studio.grabKeyboardFocus();
#if JUCE_WINDOWS
            auto hwnd = static_cast<HWND>(studio.getPeer()->getNativeHandle());
            const auto child = editor->getPeer()->getNativeHandle();
            while (hwnd && hwnd != child) hwnd = GetWindow(hwnd, GW_HWNDPREV);
            if (!hwnd) return 9;
#endif
            editor->closeButtonPressed();
            if (editor->isVisible()) return 10;
            studio.openEffectEditor(true, 0, 0);
            if (editor != studio.effectChain(true, 0).slots.front().editor.get() || !editor->isShowing()) return 11;
        }
        return 0;
    }
    int checkSectionTools() {
        auto score=juce::JSON::parse(juce::String::fromUTF8(BinaryData::NewProject_ostf,BinaryData::NewProject_ostfSize));
        const int bar=int(score["ppq"])*4;
        auto makeSection=[&](juce::String id,int start) {
            auto* section=new juce::DynamicObject;
            section->setProperty("id",id); section->setProperty("name",id);
            section->setProperty("start",start); section->setProperty("duration",bar); return juce::var(section);
        };
        score["timeline"].getDynamicObject()->setProperty("sections",juce::Array<juce::var>{makeSection("verse",0),makeSection("chorus",bar)});
        auto chord1=juce::JSON::parse(R"({"id":"c1","start":0,"label":"C","root":{"step":"C","alter":0},"intervals":[0,4,7]})");
        chord1.getDynamicObject()->setProperty("duration",bar);
        auto chord2=chord1.clone();
        chord2.getDynamicObject()->setProperty("id","c2"); chord2.getDynamicObject()->setProperty("start",bar);
        score["harmony"].getDynamicObject()->setProperty("chords",juce::Array<juce::var>{chord1,chord2});
        const auto data=juce::JSON::toString(score);
        juce::MemoryInputStream input(data.toRawUTF8(),data.getNumBytesAsUTF8(),false);
        if (!studio.openPreview(input,{},true)) {std::cerr<<studio.statusLabel_.getText();return 50;}
        studio.editTracks(ostfstudio::TrackKind::pitched);
        studio.selectTrack(0);
        std::vector<ostfstudio::NoteEdit> edits;
        for (int at:{0,bar}) for (int p:{60,64,67}) edits.push_back({ostfstudio::NoteEdit::insert,{at,at+120,p,80}});
        studio.applyNoteGesture(edits);
        juce::OwnedArray<juce::PluginDescription> types;
        studio.pluginFormats_.getFormat(0)->findAllTypesForFile(types,file.getSiblingFile("OSTF Guitar Voicer.vst3").getFullPathName());
        if (types.size()!=1 || !advertisesTrackTool(*types[0])) return 51;
        studio.loadTrackPlugin(0,*types[0]);
        auto& slots=studio.trackControls_[0]->toolSlots;
        if (slots.size()!=1 || !slots[0]->sectionRequest || !slots[0]->editor) return 52;
        auto& invoke=slots[0]->sectionRequest;
        auto request=juce::JSON::parse(R"({"action":"read","section":"section/chorus","take":"take/1"})");
        auto read=invoke(request);
        if (read["notes"].size()!=3 || read["previous"]!="section/verse") {std::cerr<<juce::JSON::toString(read);return 53;}
        auto* obj=request.getDynamicObject();
        const auto original=studio.project_->sourceScore;
        auto id=read["notes"][0]["id"];
        auto edit=juce::JSON::parse(R"({"value":48})");
        edit.getDynamicObject()->setProperty("id",id);
        auto extra=edit.clone(); extra.getDynamicObject()->setProperty("extra",true);
        extra.getDynamicObject()->setProperty("value",55);
        types.clear();
        studio.pluginFormats_.getFormat(0)->findAllTypesForFile(types,file.getSiblingFile("OSTF FM Synth.vst3").getFullPathName());
        if (types.size()!=1) return 67;
        auto& row=*studio.trackControls_[0];
        juce::String error;
        row.instance=studio.pluginFormats_.createPluginInstance(*types[0],testAudio.rate,testAudio.block,error);
        if (!row.instance) return 68;
        row.playableInstrument=true;
        obj->setProperty("action","listen"); obj->setProperty("stamp",read["stamp"]);
        auto render=[&](juce::Array<juce::var> changes,juce::AudioBuffer<float>& audio) {
            obj->setProperty("changes",changes);
            const auto result=invoke(request);
            if (!bool(result["ok"])) {std::cerr<<result["error"].toString();return false;}
            auto& transport=studio.cellPlayers_.begin()->second->transport;
            const auto start=transport.positionTick();
            testAudio.render(audio,{},testAudio.rate);
            if (audio.getMagnitude(0,audio.getNumSamples())>1.e-6f) return true;
            std::cerr<<"Silent section audition ("<<changes.size()<<" edits), ticks "<<start<<" to "<<transport.positionTick()
                <<", running "<<transport.isRunning()<<", DAW callback "<<(testAudio.callback!=nullptr)<<"\n";
            return false;
        };
        juce::AudioBuffer<float> a(2,8192),b(2,8192);
        if (!render({},a) || !render({edit,extra},b)) return 69;
        for (int ch=0;ch<b.getNumChannels();++ch) b.addFrom(ch,0,a,ch,0,a.getNumSamples(),-1.f);
        if (b.getMagnitude(0,b.getNumSamples())<=1.e-5f || studio.project_->sourceScore!=original) return 70;
        invoke(juce::JSON::parse(R"({"action":"stop"})"));
        obj->setProperty("action","fork"); obj->setProperty("stamp","stale");
        if (!invoke(request).hasProperty("error") || original!=studio.project_->sourceScore) return 54;
        obj->setProperty("stamp",read["stamp"]);
        auto fork=invoke(request);
        if (!bool(fork["ok"])) {std::cerr<<fork["error"].toString()<<'\n';return 55;}
        if (studio.project_->pitchedNotes[0].size()!=6 || studio.project_->compChoices.size()!=3) return 56;
        obj->setProperty("action","read"); obj->setProperty("take",fork["newTake"]);
        auto alternate=invoke(request);
        if (alternate["notes"].size()!=4 || !fork["copiedIds"].hasProperty(id.toString())) return 57;
        obj->setProperty("stamp",alternate["stamp"]); obj->setProperty("action","apply");
        edit.getDynamicObject()->setProperty("id",fork["copiedIds"].getProperty(id.toString(),{}));
        edit.getDynamicObject()->setProperty("value",50);
        obj->setProperty("changes",juce::Array<juce::var>{edit});
        if (!bool(invoke(request)["ok"])) return 58;
        for (const auto& n:studio.project_->pitchedNotes[0]) if (n.pitch==50 || n.pitch==48 || n.pitch==55) return 59;
        types.clear();
        studio.pluginFormats_.getFormat(0)->findAllTypesForFile(types,file.getSiblingFile("OSTF Velocity Shaper.vst3").getFullPathName());
        if (types.size()!=1) return 61;
        studio.loadTrackPlugin(0,*types[0]);
        auto& velocities=slots.back()->sectionRequest;
        studio.selectedGlobal_=ostfstudio::TimelineLane::chord; studio.selectedGlobalTick_=bar;
        const auto available=velocities(juce::JSON::parse(R"({"action":"targets"})"));
        if (available["preferred"]!="chord/c2") return 71;
        juce::String group;
        for (auto& r:*available["ranges"].getArray())
            if (r["id"].toString().startsWith("group/")) for (auto& t:*r["takes"].getArray())
                if (t["id"]==fork["newTake"]) group=r["id"].toString();
        auto readTarget=[&](juce::String key,juce::var take) {
            auto job=juce::JSON::parse(R"({"action":"read"})");
            job.getDynamicObject()->setProperty("section",key);job.getDynamicObject()->setProperty("take",take);
            return velocities(job);
        };
        if (group.isEmpty() || readTarget(group,fork["newTake"])["notes"].size()!=4
            || readTarget("track","active")["notes"].size()!=6) return 72;
        auto targetNotes=readTarget("chord/c2",fork["newTake"]);
        if (targetNotes["notes"].size()!=4) return 73;
        auto applyOne=juce::JSON::parse(R"({"action":"apply","section":"chord/c2","changes":[{"value":37}]})");
        applyOne.getDynamicObject()->setProperty("take",fork["newTake"]);
        applyOne.getDynamicObject()->setProperty("stamp",targetNotes["stamp"]);
        applyOne["changes"][0].getDynamicObject()->setProperty("id",id);
        const auto beforeVelocity=studio.project_->sourceScore;
        if (!velocities(applyOne).hasProperty("error") || studio.project_->sourceScore!=beforeVelocity) return 74;
        applyOne["changes"][0].getDynamicObject()->setProperty("id",targetNotes["notes"][0]["id"]);
        if (!bool(velocities(applyOne)["ok"]) || !velocities(applyOne).hasProperty("error")) return 75;
        const auto updated=readTarget(group,fork["newTake"]);
        int count=0;
        for (const auto& note:*updated["notes"].getArray()) if (int(note["velocity"])==37) ++count;
        if (count!=1) return 76;
        for (const auto& note:studio.project_->pitchedNotes[0]) if (note.velocity!=80) return 77;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=beforeVelocity) return 78;
        studio.undoPianoEdit(false); studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=original) return 60;
        const auto aNotes=readTarget("chord/c1","take/1"),bNotes=readTarget("chord/c2","take/1");
        if (aNotes["notes"].size()!=3 || bNotes["notes"].size()!=3 || readTarget("track","take/1")["notes"].size()!=6
            || int(aNotes["notes"][0]["start"])!=0 || int(bNotes["notes"][0]["start"])!=bar) return 79;
        studio.selectedGlobal_.reset();
        auto batch=juce::JSON::parse(R"({"action":"boundaries","mode":"apply"})");
        juce::Array<juce::var> plans;
        for (const auto* section:{"section/verse","section/chorus"}) {
            auto job=juce::JSON::parse(R"({"action":"read","take":"take/1"})");
            job.getDynamicObject()->setProperty("section",section);
            auto result=velocities(job);
            if (result["notes"].size()!=3) return 62;
            auto change=juce::JSON::parse(R"({"value":94})");
            change.getDynamicObject()->setProperty("id",result["notes"][0]["id"]);
            job.getDynamicObject()->setProperty("changes",juce::Array<juce::var>{change});
            job.getDynamicObject()->setProperty("action","boundary");
            job.getDynamicObject()->setProperty("stamp",result["stamp"]); plans.add(job);
        }
        batch.getDynamicObject()->setProperty("plans",plans);
        auto stale=batch.clone(); stale["plans"][1].getDynamicObject()->setProperty("stamp","stale");
        if (!velocities(stale).hasProperty("error") || studio.project_->sourceScore!=original) return 63;
        if (!bool(velocities(batch)["ok"])) return 64;
        int shaped=0;
        for (const auto& n:studio.project_->pitchedNotes[0]) shaped+=n.velocity==94;
        if (shaped!=2) return 65;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=original) return 66;
        juce::MemoryBlock beforeTake;
        juce::StringArray takeIds;
        const auto span=studio.takeRange();
        const auto at=span.getStart();
        if (studio.project_->addMidiTake(0,beforeTake).failed()
            || studio.project_->editNotes(0,{{ostfstudio::NoteEdit::insert,{at,at+120,72,90}}},
                                          beforeTake,takeIds,span,2).failed()) return 80;
        studio.editTakes_[{studio.project_->trackIds[0],at}]=2;
        studio.refreshPianoNotes();
        studio.pianoGrid_.selection={takeIds[0]};
        const auto selected=readTarget("selected",{});
        if (selected["notes"].size()!=1 || selected["notes"][0]["id"]!=takeIds[0] || selected["pianoTake"]!="Take 2") return 81;
        auto selectedEdit=applyOne.clone();
        selectedEdit.getDynamicObject()->setProperty("take","");
        selectedEdit.getDynamicObject()->setProperty("section","selected");
        selectedEdit.getDynamicObject()->setProperty("stamp",selected["stamp"]);
        selectedEdit["changes"][0].getDynamicObject()->setProperty("id",takeIds[0]);
        const auto unshapedTake=studio.project_->sourceScore;
        if (!bool(velocities(selectedEdit)["ok"])) return 82;
        for (auto& note:studio.project_->pitchedNotes[0])
            if (note.id==takeIds[0] ? note.velocity!=37 || note.enabled : note.velocity!=80) return 83;
        studio.undoPianoEdit(false);
        return studio.project_->sourceScore==unshapedTake ? 0 : 84;
    }
    int checkTools() {
        auto typeFor=[&](juce::String name) -> std::optional<juce::PluginDescription> {
            juce::OwnedArray<juce::PluginDescription> found;
            studio.pluginFormats_.getFormat(0)->findAllTypesForFile(found,file.getSiblingFile(name+".vst3").getFullPathName());
            if (found.size()==1) return *found[0];
            return {};
        };
        auto scale=typeFor("OSTF Scale Editor"), velocity=typeFor("OSTF Velocity Shaper"), synth=typeFor("OSTF FM Synth");
        if (!scale || !velocity || !synth) return 31;
        studio.editTracks(ostfstudio::TrackKind::pitched);
        studio.selectTrack(0);
        auto& row=*studio.trackControls_.front();
        juce::String error;
        row.instance=studio.pluginFormats_.createPluginInstance(*synth,48000,256,error);
        auto* original=row.instance.get();
        if (!original) return 32;
        row.playableInstrument=true;
        studio.addTool(0,*synth);
        if (!row.toolSlots.empty()) return 33;
        studio.loadTrackPlugin(0,*velocity);
        studio.loadTrackPlugin(0,*scale);
        if (row.instance.get()!=original || row.toolSlots.size()!=2 || !row.toolSlots[1]->preview
            || !row.toolSlots[0]->editor || !row.toolSlots[1]->editor) return 34;
        const auto quarter=studio.project_->ppq;
        studio.applyNoteGesture({{ostfstudio::NoteEdit::insert,{0,quarter,60,83}},
                                 {ostfstudio::NoteEdit::insert,{quarter,2*quarter,65,64}}});
        auto& grid=studio.pianoGrid_;
        if (grid.notes.size()<2) return 35;
        grid.selection={grid.notes.front().id};
        const auto before=studio.project_->sourceScore;
        const auto id=studio.project_->trackIds[0];
        uint64_t revision=0;
        if (studio.toolVelocity(id,revision,{})!=1) return 36;
        grid.selection={grid.notes.back().id};
        auto accent=[](double,int,int,int){return 120;};
        if (studio.toolVelocity(id,revision,accent)!=0 || studio.project_->sourceScore!=before) return 37;
        studio.toolVelocity(id,revision,{});
        if (studio.toolVelocity(id,revision,accent)!=1 || grid.notes.back().velocity!=120 || grid.notes.front().velocity!=83) return 38;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=before) return 39;
        auto* parameter=row.toolSlots[0]->plugin->getParameters().getFirst();
        const auto savedValue=parameter->getValueForText("51");
        parameter->setValueNotifyingHost(savedValue);
        auto mix=studio.sessionMix();
        juce::MemoryOutputStream package;
        if (ostfstudio::writeOstfpPreview(*studio.project_,mix,package).failed()) return 40;
        juce::MemoryInputStream input(package.getData(),package.getDataSize(),false);
        std::unique_ptr<ostfstudio::OstfpPreview> recovered;
        if (ostfstudio::readOstfpPreview(input,recovered).failed() || !recovered->savedMix) return 41;
        const auto stored=recovered->savedMix->trackTools.find(id);
        if (stored==recovered->savedMix->trackTools.end() || stored->second.size()!=2 ||
            stored->second[0]["name"]!="OSTF Velocity Shaper" || stored->second[1]["name"]!="OSTF Scale Editor"
            || stored->second[0]["state"].toString().isEmpty()) return 42;
        studio.stopTransport();
        row.toolSlots.clear();
        studio.restoreTools(0,stored->second);
        if (row.toolSlots.size()!=2 || row.toolSlots[0]->plugin || row.toolSlots[1]->plugin) return 43;
        if (file.getParentDirectory()==juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory()) {
            const auto& catalog=studio.ensurePluginBrowser().types();
            for (const auto& required:{*scale,*velocity}) {
                if (std::none_of(catalog.begin(),catalog.end(),[&](const auto& type) {
                    return type.name==required.name && advertisesTrackTool(type);
                })) return 46;
            }
            studio.openTool(0,*row.toolSlots[0]);
        } else {
            studio.addTool(0,*velocity,row.toolSlots[0].get());
        }
        if (!row.toolSlots[0]->plugin || row.instance.get()!=original) return 44;
        const auto restoredValue=row.toolSlots[0]->plugin->getParameters().getFirst()->getValue();
        if (std::abs(restoredValue-savedValue)>1.e-5f) {
            std::cerr<<"Restored "<<row.toolSlots[0]->plugin->getParameters().getFirst()->getName(32)
                <<" at "<<restoredValue<<" (saved "<<savedValue<<")\n";
            return 45;
        }
        for (const auto* device:{"OSTF Chord Trigger","OSTF Rhythm Generator","OSTF Quantize","OSTF Arpeggiator","OSTF Legato"}) {
            const juce::String name=device;
            const bool rhythm=name.endsWith("Generator"), quantize=name.endsWith("Quantize");
            const auto type=typeFor(name);
            if (!type) return 201;
            const bool arp=name.endsWith("Arpeggiator"), legato=name.endsWith("Legato");
            if (arp) studio.applyNoteGesture({{ostfstudio::NoteEdit::insert,{0,quarter,67,79}}});
            if (legato) {
                auto shorter=grid.notes.front(); shorter.endTick=shorter.startTick+quarter/2;
                studio.applyNoteGesture({{ostfstudio::NoteEdit::change,shorter}});
            }
            if (quantize) {
                auto shifted=grid.notes.front();
                shifted.startTick+=quarter/10; shifted.endTick+=quarter/10;
                studio.applyNoteGesture({{ostfstudio::NoteEdit::change,shifted}});
            }
            grid.selection.clear();
            if (!rhythm) for (const auto& n:grid.notes) grid.selection.add(n.id);
            const auto saved=studio.project_->sourceScore;
            studio.addTool(0,*type);
            if (row.toolSlots.size()!=3 || !row.toolSlots.back()->sectionRequest) return 202;
            auto& slot=*row.toolSlots.back();
            auto request=juce::JSON::parse(R"({"action":"patternPreview","section":"selected"})");
            request.getDynamicObject()->setProperty("settings",juce::JSON::parse(rhythm?"[16,5,62]":arp?"[0,4,88]":legato?"[0,4,0]":quantize?"[2,100,0]":"[1,0,0]"));
            const auto preview=slot.sectionRequest(request);
            if (int(preview["count"])!=(rhythm?5:(quantize || legato)?1:4) || saved!=studio.project_->sourceScore) {
                std::cerr<<name<<" preview: "<<juce::JSON::toString(preview);return 203;
            }
            request.getDynamicObject()->setProperty("action","patternApply");
            request.getDynamicObject()->setProperty("stamp","expired");
            if (!slot.sectionRequest(request).hasProperty("error") || saved!=studio.project_->sourceScore) return 206;
            request.getDynamicObject()->setProperty("stamp",preview["stamp"]);
            if (!bool(slot.sectionRequest(request)["ok"]) || saved==studio.project_->sourceScore) return 207;
            request.getDynamicObject()->setProperty("action","patternPreview");
            if (int(slot.sectionRequest(request)["count"])!=0) return 208;
            studio.undoPianoEdit(false);
            if (saved!=studio.project_->sourceScore) return 209;
            row.toolSlots.pop_back();
            if (quantize || arp || legato) studio.undoPianoEdit(false);
        }
        auto range=typeFor("OSTF Velocity Range");
        if (!range) return 280;
        studio.addTool(0,*range);
        if (row.toolSlots.size()!=3 || !row.toolSlots.back()->sectionRequest) return 281;
        {
            auto& tool=*row.toolSlots.back();
            auto quiet=grid.notes.front(), loud=grid.notes.back();
            quiet.velocity=30; loud.velocity=125;
            studio.applyNoteGesture({{ostfstudio::NoteEdit::change,quiet},{ostfstudio::NoteEdit::change,loud}});
            grid.selection={grid.notes.front().id,grid.notes.back().id};
            const auto beforeRange=studio.project_->sourceScore;
            const auto owner = studio.toolOwnerId(0);
            bool reused = false;
            studio.withSdkTool(0, &*range, [&](auto& component) {
                reused = &component == tool.plugin->getVST3Client()->getIComponentPtr();
            });
            if (!reused) {
                std::cerr << "Assigned SDK instance was not reused: " << tool.key << ", " << studio.statusLabel_.getText() << '\n';
                return 301;
            }
            PublicToolProbe independent(*tool.plugin->getVST3Client()->getIComponentPtr());
            MainComponent::VelocityEditProposal staged;
            for (const auto* descriptor : {
                    R"({"revisions":[2],"operations":[]})",
                    R"({"revisions":[1],"operations":[{"operation":"edit-note-velocity","target":"note-selection","requiredHostFeatures":["something-else"]}]})",
                    R"({"revisions":[1],"operations":[{"operation":"edit-note-velocity","target":"note-selection","requiredHostFeatures":[]},{}]})"}) {
                independent.declaration = descriptor;
                if (studio.prepareVelocityProposal(owner, independent, staged).wasOk()) return 302;
            }
            const auto acceptsDescriptorField = [](const std::string& field) {
                const auto bytes = R"({"revisions":[1],"operations":[{"operation":"edit","target":"notes","requiredHostFeatures":[]}],"extra":)"
                                   + field + "}";
                return ostfstudio::sdktool::negotiate(bytes, "edit", "notes", {});
            };
            for (const auto* invalid : {R"({"x":1,"x":2})", "[] []", R"({"x":"\u0000"})", R"("\ud800")", "[1,]", "[", "\x80",
                                       "[1.00000000000000001]", "[1e-500]", "[9007199254740992]", "[18446744073709551617]"}) {
                if (acceptsDescriptorField(invalid)) return 303;
            }
            if (!acceptsDescriptorField(R"([1.0,1e2,-0.00120,0.1,"\ud834\udd1e"])")) return 308;
            independent.declaration = R"({"revisions":[2,1],"operations":[{"operation":"unrelated","target":"note-selection","requiredHostFeatures":["unknown"]},{"operation":"edit-note-velocity","target":"note-selection","requiredHostFeatures":["edit-transaction"]}]})";
            if (studio.prepareVelocityProposal(owner, independent, staged).failed() || staged.edits.size() != 2 ||
                independent.unexpectedQuery || studio.project_->sourceScore != beforeRange) return 304;
            grid.selection = {quiet.id};
            if (studio.commitVelocityProposal(owner, staged).wasOk() || studio.project_->sourceScore != beforeRange) return 305;
            grid.selection = {quiet.id, loud.id};
            independent.declaration = "{}";
            if (studio.commitVelocityProposal(owner, staged).failed() || grid.notes.front().velocity != 48 || grid.notes.back().velocity != 112) return 306;
            studio.undoPianoEdit(false);
            if (studio.project_->sourceScore != beforeRange) return 307;
            grid.selection = {quiet.id, loud.id};
            auto request=juce::JSON::parse(R"({"action":"previewVelocityProposal"})");
            auto preview=tool.sectionRequest(request);
            if (int(preview["count"])!=2 || beforeRange!=studio.project_->sourceScore) return 282;
            request.getDynamicObject()->setProperty("action","applyVelocityProposal");
            request.getDynamicObject()->setProperty("stamp",preview["stamp"]);
            grid.selection={grid.notes.front().id};
            if (!tool.sectionRequest(request).hasProperty("error") || beforeRange!=studio.project_->sourceScore) return 283;
            grid.selection={grid.notes.front().id,grid.notes.back().id};
            if (tool.sectionRequest(request).hasProperty("error")) return 284;
            if (grid.notes.front().velocity!=48 || grid.notes.back().velocity!=112) return 285;
            studio.undoPianoEdit(false);
            if (studio.project_->sourceScore!=beforeRange) return 286;
            studio.undoPianoEdit(false);
        }
        row.toolSlots.pop_back();
        auto splitter=typeFor("OSTF Note Split");
        if (!splitter) return 120;
        studio.addTool(0,*splitter);
        if (row.toolSlots.size()!=3 || !row.toolSlots.back()->sectionRequest) return 121;
        auto& ask=row.toolSlots.back()->sectionRequest;
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        const auto beforeSplit=studio.project_->sourceScore;
        auto query=juce::JSON::parse(R"({"action":"read","section":"selected"})");
        {
            auto* component = row.toolSlots.back()->plugin->getVST3Client()->getIComponentPtr();
            PublicToolProbe publicOnly(*component);
            juce::var apply;
            juce::String summary;
            if (ostfstudio::sdktool::prepareNoteSplit(publicOnly,ask(query),apply,summary).failed() ||
                summary.isEmpty() || publicOnly.unexpectedQuery) return 432;
            auto stale=apply.clone();
            stale.getDynamicObject()->setProperty("editRevision",static_cast<juce::int64>(apply["editRevision"])+1);
            if (!ask(stale).hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 439;
            juce::MemoryBlock original;
            juce::StringArray ids;
            const ostfstudio::NoteEdit colliding{ostfstudio::NoteEdit::duplicate,grid.notes.front(),grid.notes.back().id};
            if (studio.project_->editNotes(0,{colliding},original,ids).wasOk() || !ids.isEmpty() ||
                studio.project_->sourceScore!=beforeSplit) return 440;
            grid.selection={grid.notes.front().id};
            if (!ask(apply).hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 433;
            grid.selection={grid.notes.front().id,grid.notes.back().id};
            if (!bool(ask(apply)["ok"]) || grid.notes.size()!=8) return 434;
            juce::MemoryOutputStream saved;
            if (ostfstudio::writeOstfpPreview(*studio.project_, studio.sessionMix(), saved).failed()) return 435;
            juce::MemoryInputStream input(saved.getData(),saved.getDataSize(),false);
            std::unique_ptr<ostfstudio::OstfpPreview> reopened;
            if (ostfstudio::readOstfpPreview(input,reopened).failed() || reopened->pitchedNotes[0].size()!=8) return 436;
            for (const auto& note : grid.notes) {
                const auto& persisted=reopened->pitchedNotes[0];
                if (std::none_of(persisted.begin(),persisted.end(),[&](const auto& n) {
                    return n.id==note.id && n.clipId==note.clipId && n.startTick==note.startTick &&
                           n.endTick==note.endTick && n.velocity==note.velocity;
                })) return 437;
            }
            studio.undoPianoEdit(false);
            if (studio.project_->sourceScore!=beforeSplit) return 438;
            grid.selection={grid.notes.front().id,grid.notes.back().id};
        }
        const auto splitSnapshot=ask(query);
        if (splitSnapshot["notes"].size()!=2) return 122;
        query.getDynamicObject()->setProperty("action","split");
        query.getDynamicObject()->setProperty("settings",juce::JSON::parse("[0,2,2,50,4,0,0,50,0,100,85,85,50,0,100]"));
        query.getDynamicObject()->setProperty("stamp",splitSnapshot["stamp"]);
        grid.selection={grid.notes.front().id};
        if (!ask(query).hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 123;
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        if (!bool(ask(query)["ok"]) || grid.notes.size()!=4 || grid.selection.size()!=4) return 124;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=beforeSplit) return 125;
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        query.getDynamicObject()->setProperty("action","read");
        const auto current=ask(query);
        if (int(current["splitProposalBytes"])!=65536) return 426;
        const auto first=current["notes"][0];
        const juce::int64 start=first["start"], end=first["end"];
        const auto middle=start+(end-start)/2;
        const auto makeProposal=[&](juce::int64 secondStart) {
            using ostfstudio::tools::toolObject;
            juce::Array<juce::var> strokes{
                toolObject({{"startTick",start},{"endTick",middle},{"velocity",61}}),
                toolObject({{"startTick",secondStart},{"endTick",end},{"velocity",103}})};
            return juce::JSON::toString(juce::Array<juce::var>{toolObject({{"noteId",first["id"]},{"strokes",strokes}})},true);
        };
        query.getDynamicObject()->setProperty("action","split");
        query.getDynamicObject()->setProperty("stamp",current["stamp"]);
        query.getDynamicObject()->setProperty("proposal",makeProposal(middle-1));
        if (!ask(query).hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 427;
        query.getDynamicObject()->setProperty("proposal",makeProposal(middle));
        grid.selection={grid.notes.front().id};
        if (!ask(query).hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 428;
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        const auto splitReply=ask(query);
        if (!bool(splitReply["ok"]) || grid.notes.size()!=3 || grid.selection.size()!=3) {
            std::cerr<<splitReply["error"].toString(); return 429;
        }
        const auto preserved=std::find_if(grid.notes.begin(),grid.notes.end(),[&](const auto& n){return n.id==first["id"].toString();});
        if (preserved==grid.notes.end() || preserved->endTick!=middle || preserved->velocity!=61) return 430;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=beforeSplit) return 431;
        auto motif=typeFor("OSTF Motif Expander");
        if (!motif) return 140;
        studio.addTool(0,*motif);
        if (row.toolSlots.size()!=4) {std::cerr<<studio.statusLabel_.getText();return 141;}
        auto& motifSlot=*row.toolSlots.back();
        auto call=[&](const char* action) {
            auto request=juce::JSON::parse(R"({"mode":1,"similarity":70})");
            request.getDynamicObject()->setProperty("action",action);
            return motifSlot.sectionRequest(request);
        };
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        studio.project_->vocalNotes[grid.notes.front().id]={};
        const auto vocalCapture=call("capture");
        if (vocalCapture["source"].size()!=2 || bool(vocalCapture["canFork"]) || call("generate")["idea"].size()!=2)
            return 160;
        studio.project_->vocalNotes.erase(grid.notes.front().id);
        if (call("capture")["source"].size()!=2 || call("generate")["idea"].size()!=2) return 142;
        struct MotifProvider final : ostfstudio::AnalysisProvider {
            juce::var proposal;
            juce::String name() const override {return "Motif fixture";}
            bool connected() const override {return true;}
            juce::Result connect(const ostfstudio::SignInLink&) const override {return juce::Result::ok();}
            juce::Result disconnect() const override {return juce::Result::ok();}
            juce::Result request(const juce::String& prompt,const juce::String& schema,const juce::File& file,juce::var& result) const override {
                if (prompt.contains("lift the ending") && schema.contains("accent")) {
                    if (schema.contains("level") && (!prompt.contains("6/8") || !prompt.contains("Chorus")))
                        return juce::Result::fail("Missing performance context");
                    result=proposal.clone();return juce::Result::ok();
                }
                if (!prompt.contains("similarityPercent") || prompt.contains("clipId") || schema.isEmpty() || file!=juce::File{})
                    return juce::Result::fail("Unexpected motif request");
                result=proposal.clone();return juce::Result::ok();
            }
        };
        auto provider=std::make_shared<MotifProvider>();
        auto savedConnection=studio.activeAi_;
        studio.activeAi_=provider;
        auto& velocityRequest=row.toolSlots[0]->sectionRequest;
        auto velocityProposal=[&](bool layered=false) {
            auto request=juce::JSON::parse(R"({"action":"velocityAI","prompt":"lift the ending"})");
            if (layered) request.getDynamicObject()->setProperty("context",juce::JSON::parse(R"({"section":"Chorus","meter":"6/8"})"));
            auto result=velocityRequest(request);
            for (int i=0;i<400 && bool(result["pending"]);++i) {
                juce::Thread::sleep(5);
                result=velocityRequest(juce::JSON::parse(R"({"action":"velocityAIResult"})"));
            }
            return result;
        };
        provider->proposal=juce::JSON::parse(R"({"entry":-6,"exit":9,"accent":3})");
        if (int(velocityProposal()["phrase"]["exit"])!=9 || studio.project_->sourceScore!=beforeSplit) return 161;
        if (!velocityProposal(true).hasProperty("error")) return 163;
        provider->proposal.getDynamicObject()->setProperty("level",5);
        const auto layeredProposal = velocityProposal(true);
        if (int(layeredProposal["phrase"]["level"])!=5 || studio.project_->sourceScore!=beforeSplit) {
            std::cerr << "Layered velocity preview: " << juce::JSON::toString(layeredProposal) << '\n';
            return 164;
        }
        provider->proposal.getDynamicObject()->setProperty("accent",300);
        if (!velocityProposal().hasProperty("error")) return 162;
        provider->proposal=juce::JSON::parse(R"({"notes":[]})");
        auto aiResult=[&] {
            auto state=call("ai");
            for (int i=0;i<400 && bool(state["pending"]);++i) {juce::Thread::sleep(5);state=call("status");}
            return state;
        };
        const auto rejected=aiResult();
        if (bool(rejected["pending"]) || rejected["message"].toString().isEmpty()) return 150;
        auto source=call("status")["source"].clone();
        source[0].getDynamicObject()->setProperty("pitch",61);
        provider->proposal.getDynamicObject()->setProperty("notes",source);
        auto accepted=aiResult();
        studio.activeAi_=savedConnection;
        if (bool(accepted["pending"]) || accepted["message"].toString().isNotEmpty() ||
            int(accepted["idea"][0]["pitch"])!=61 || studio.project_->sourceScore!=beforeSplit) return 151;
        for (auto action:{"original","listen"}) {
            const auto sounding=call(action);
            if (sounding.hasProperty("error")) {std::cerr<<sounding["error"].toString();return 160;}
            juce::AudioBuffer<float> buffer(2,4096);buffer.clear();testAudio.render(buffer,{},testAudio.rate);
            if (buffer.getMagnitude(0,buffer.getNumSamples())<=1.e-6f) return 161;
            call("stop");
        }
        studio.cursorTick_=0;
        if (!call("place").hasProperty("error") || studio.project_->sourceScore!=beforeSplit) return 143;
        const auto savedTake=call("fork");
        const auto& comps=studio.project_->compChoices;
        if (savedTake.hasProperty("error") || std::count_if(comps.begin(),comps.end(),[](const auto& c){return c.comp.isNotEmpty();})!=2) {
            std::cerr<<savedTake["error"].toString();return 144;
        }
        if (!comps[0].active || comps[1].active) return 145;
        if (studio.takeLanes_.empty() || studio.takeLanes_.front().rows!=2) return 163;
        const auto forkedScore=studio.project_->sourceScore;
        const auto alternate=comps[1];
        studio.listenToTake(alternate);
        if (!studio.listeningTake_ || !studio.listeningScore_ || !studio.transportActive_
            || studio.listeningTake_->comp!=alternate.comp || !studio.project_->compChoices[0].active) return 174;
        {
            juce::AudioBuffer<float> buffer(2,32768);
            testAudio.render(buffer,{},testAudio.rate);
            if (buffer.getMagnitude(0,buffer.getNumSamples())<=1.e-6f) return 175;
        }
        studio.listenToTake(alternate);
        if (studio.transportActive_ || studio.listeningTake_ || studio.listeningScore_ || studio.project_->sourceScore!=forkedScore) return 176;
        studio.cursorTick_=2*quarter;
        const auto placedInComp=call("place");
        if (placedInComp.hasProperty("error") || forkedScore==studio.project_->sourceScore) {
            std::cerr<<placedInComp["error"].toString();return 158;
        }
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=forkedScore) return 159;
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=beforeSplit || !call("fork").hasProperty("error")) return 146;
        grid.selection={grid.notes.front().id,grid.notes.back().id};
        if (call("capture")["source"].size()!=2 || call("generate")["idea"].size()!=2) return 147;
        studio.cursorTick_=quarter*4;
        const auto placed=call("place");
        if (placed.hasProperty("error") || studio.project_->pitchedNotes[0].size()!=4) {
            std::cerr<<placed["error"].toString();return 148;
        }
        studio.undoPianoEdit(false);
        if (studio.project_->sourceScore!=beforeSplit) return 149;
        // Exercise global and audio placement in a separate session from the MIDI edit history.
        studio.newProject();
        studio.editTracks(ostfstudio::TrackKind::audio);
        if (studio.project_->sourceTrackCount()==0 || studio.project_->trackKinds.front()!=ostfstudio::TrackKind::audio) {
            std::cerr<<"Audio track setup: "<<studio.statusLabel_.getText()<<"\n";return 128;
        }
        const size_t audio=0;
        studio.addTool(studio.globalToolOwner,*velocity);
        if (!studio.laneTools_[0].toolSlots.empty()) return 126;
        auto& browser=studio.ensurePluginBrowser();
        // The arrangement and the lower editor share a vertically scrollable workspace.
        // Reveal the drop target even on a compact native display.
        const auto overlay=studio.rowOverlay_.getBounds();
        juce::Point<int> scalePoint;
        const auto scrollLimit = studio.verticalScroll_.getMaximumRangeLimit();
        for (int offset = 0; offset <= scrollLimit && scalePoint.isOrigin(); offset += studio.timelineRowHeight()) {
            studio.verticalScroll_.setCurrentRangeStart(offset, juce::sendNotificationSync);
            for (int y=overlay.getY();y<overlay.getBottom();++y) {
                juce::Point<int> p(overlay.getRight()-4,y);
                if (studio.globalLaneAt(p)!=ostfstudio::TimelineLane::scale) continue;
                scalePoint=p;break;
            }
        }
        if (scalePoint.isOrigin() || !studio.globalToolDropAt(scalePoint)) {
            std::cerr << "Scale lane drop target in " << overlay.toString() << " at " << scalePoint.toString()
                      << ", overlay showing " << studio.rowOverlay_.isShowing() << '\n';
            return 565;
        }
        if (browser.find(scale->createIdentifierString())) {
            const juce::DragAndDropTarget::SourceDetails drag{"ostf-vst3:"+scale->createIdentifierString(),&browser,scalePoint};
            studio.itemDragMove(drag);
            if (!studio.globalToolDropHighlight_) return 165;
            studio.itemDropped(drag);
            if (studio.globalToolDropHighlight_) return 166;
        } else studio.addTool(studio.globalToolOwner,*scale);
        if (studio.laneTools_[0].toolSlots.size()!=1 || !studio.laneTools_[0].toolSlots.front()->editor) return 127;
        studio.inspectGlobalRack(0);
        if (studio.inspectedTrack_ || studio.displayedLane_!=0 || !studio.inspectorView_.getViewedComponent()
            || studio.inspectorView_.getViewedComponent()->getComponentID()!="global-tool-rack") return 567;
        studio.laneVolume_.setValue(-12.,juce::sendNotificationSync);
        studio.inspectGlobalRack(2);
        if (std::abs(studio.laneVolume_.getValue()) > .01 ||
            std::abs(studio.laneAudio_[0].gain->load()-juce::Decibels::decibelsToGain(-12.f)) > .001f) return 581;
        studio.laneVolume_.setValue(-60.,juce::sendNotificationSync);
        studio.inspectGlobalRack(0);
        if (studio.laneAudio_[2].gain->load()!=0.f || std::abs(studio.laneVolume_.getValue()+12.)>.01) return 582;
        studio.inspectGlobalRack(2);
        if (studio.displayedLane_!=2 || !studio.laneTools_[2].toolSlots.empty()) return 568;
        studio.restoreTools(studio.globalToolOwner-2,studio.saveTools(studio.globalToolOwner));
        studio.laneTools_[2].toolSlots.front()->enabled=false;
        studio.selectTrack(audio);
        if (!studio.trackControls_[audio]->tools.isVisible() || studio.displayedLane_) return 133;
        studio.addTool(audio,*splitter);
        if (!studio.trackControls_[audio]->toolSlots.empty()) return 129;
        studio.addTool(audio,*scale);
        if (studio.trackControls_[audio]->toolSlots.size()!=1) return 130;
        auto scopedMix=studio.sessionMix();
        juce::MemoryOutputStream scopedPackage;
        if (ostfstudio::writeOstfpPreview(*studio.project_,scopedMix,scopedPackage).failed()) return 131;
        juce::MemoryInputStream scopedInput(scopedPackage.getData(),scopedPackage.getDataSize(),false);
        if (ostfstudio::readOstfpPreview(scopedInput,recovered).failed() || !recovered->savedMix
            || recovered->savedMix->globalTools.size()!=2
            || recovered->savedMix->globalTools[0]["lane"].toString()!="scale"
            || recovered->savedMix->globalTools[1]["lane"].toString()!="chord"
            || !bool(recovered->savedMix->globalTools[0]["enabled"]) || bool(recovered->savedMix->globalTools[1]["enabled"])
            || recovered->savedMix->trackTools.at(studio.project_->trackIds[int(audio)]).size()!=1) return 132;
        auto voiced=juce::JSON::parse(juce::String::fromUTF8(BinaryData::NewProject_ostf,BinaryData::NewProject_ostfSize));
        const auto chord=juce::JSON::parse(R"({"id":"c1","start":0,"duration":3840,"label":"C","root":{"step":"C","alter":0},"intervals":[0,4,7],"voicing":{"pitches":[60,64,67]}})");
        voiced["harmony"].getDynamicObject()->setProperty("chords",juce::Array<juce::var>{chord});
        auto voicedJson=juce::JSON::toString(voiced);
        juce::MemoryInputStream voicedInput(voicedJson.toRawUTF8(),voicedJson.getNumBytesAsUTF8(),false);
        if (!studio.openPreview(voicedInput,{},true) || !studio.project_->chordVoicingTrack) return 152;
        const auto voicing=*studio.project_->chordVoicingTrack;
        studio.selectTrack(voicing);
        const auto chordLane = studio.rackIndex(ostfstudio::TimelineLane::chord);
        auto* stack = studio.inspectorView_.getViewedComponent();
        if (studio.displayedLane_ != chordLane || studio.globalEditor_.isVisible() ||
            !studio.pianoGrid_.isVisible() || !stack || !stack->findChildWithID("inspector-instrument") ||
            !stack->findChildWithID("inspector-fx") || !stack->findChildWithID("inspector-tools")) return 153;
        for (auto lane : {studio.degreeRack, studio.functionRack}) {
            studio.addTool(studio.globalToolOwner-lane,*scale);
            if (!studio.laneTools_[lane].toolSlots.empty()) return 154;
        }
        studio.addTool(voicing,*scale);
        if (!studio.trackControls_[voicing]->toolSlots.empty() || studio.laneTools_[chordLane].toolSlots.size()!=1) return 155;
        juce::MemoryOutputStream voicingPack;
        if (ostfstudio::writeOstfpPreview(*studio.project_,studio.sessionMix(),voicingPack).failed()) return 156;
        juce::MemoryInputStream vin(voicingPack.getData(),voicingPack.getDataSize(),false);
        if (ostfstudio::readOstfpPreview(vin,recovered).failed() || !recovered->savedMix ||
            recovered->savedMix->trackTools.count("studio-chord-voicing") ||
            recovered->savedMix->globalTools.size()!=1 || recovered->savedMix->globalTools[0]["lane"]!="chord") return 157;
        studio.editTracks(ostfstudio::TrackKind::drum);
        const auto drum=studio.selectedTrack_.value();
        const auto generator=typeFor("OSTF Rhythm Generator");
        if (!generator || studio.project_->slotsByTrack.at(drum).empty()) return 210;
        studio.addTool(drum,*generator);
        auto& drumSlots=studio.trackControls_[drum]->toolSlots;
        if (drumSlots.empty() || !drumSlots.back()->sectionRequest) return 211;
        auto& generate=drumSlots.back()->sectionRequest;
        auto message=juce::JSON::parse(R"({"action":"patternPreview","section":"selected","settings":[12,3,60]})");
        const auto sound=studio.project_->slotsByTrack[drum].back().id;
        message.getDynamicObject()->setProperty("slot",sound);
        const auto result=generate(message);
        if (result["drums"].size()<1 || result["slot"]!=sound || int(result["count"])!=3) {
            std::cerr<<juce::JSON::toString(result); return 212;
        }
        message.getDynamicObject()->setProperty("stamp",result["stamp"]);
        message.getDynamicObject()->setProperty("action","patternApply");
        if (!bool(generate(message)["ok"]) || std::count_if(studio.project_->drumNotes[drum].begin(),studio.project_->drumNotes[drum].end(),
                [&](const auto& n){return n.slotId==sound;})!=3) return 213;
        return checkSectionTools();
    }
    void timerCallback() override {
        if (file.getFileNameWithoutExtension() == "OSTF Velocity Shaper") {
            stopTimer(); finished(checkTools()); return;
        }
        if (file.getFileNameWithoutExtension() == "OSTF Scale Editor") {
            stopTimer();
            juce::OwnedArray<juce::PluginDescription> types;
            studio.pluginFormats_.getFormat(0)->findAllTypesForFile(types,file.getFullPathName());
            studio.editTracks(ostfstudio::TrackKind::pitched);
            if (types.size()!=1 || studio.trackControls_.empty()) {finished(20); return;}
            auto& track=*studio.trackControls_.front();
            juce::String error;
            track.instance=studio.pluginFormats_.createPluginInstance(*types[0],48000,256,error);
            if (!track.instance) {finished(21); return;}
            if (!checkScaleProposal(*track.instance)) {std::cerr << "Scale proposal transaction failed\n"; finished(24); return;}
            studio.openTrackPluginEditor(0);
            auto* window=track.editor.get();
            if (!window || !window->isResizable()) {finished(22); return;}
            for (int width : {825,1760}) {
                window->setBoundsConstrained(window->getBounds().withSizeKeepingCentre(width,700));
                auto* content=window->getContentComponent();
                if (!content || std::abs(content->getWidth()-width)>32) {finished(23); return;}
            }
            finished(0); return;
        }
        const int result = advance();
        if (result != 0 || ++tick == 9) { stopTimer(); finished(result); }
    }
    juce::File file;
    std::function<void(int)> finished;
    ostfstudio::HostAudio testAudio;
    MainComponent studio;
    juce::Component::SafePointer<juce::DocumentWindow> editor;
    int tick = 0;
};

std::unique_ptr<juce::Timer> startPluginFocusCheck(const juce::File& bundle, std::function<void(int)> done) {
    return std::make_unique<PluginFocusProbe>(bundle, std::move(done));
}

// Optional integration check using the user's installed VST3 and its real native editor.
// Exercise the same menu item twice, closing and reopening the independent window.
int checkSamplePlacement(const juce::File& file) {
    {
        auto session=std::make_unique<MainComponent>();
        auto& main=*session;
        main.newProject();
        main.editTracks(ostfstudio::TrackKind::drum);
        const size_t track=0;
        main.selectTrack(track);
        auto practice=[&](const char* action,juce::String stamp={},juce::var hits={}) {
            juce::DynamicObject::Ptr msg=new juce::DynamicObject();
            msg->setProperty("action",action);msg->setProperty("length",1);
            msg->setProperty("stamp",stamp);msg->setProperty("hits",hits);
            return main.sectionToolRequest(main.project_->trackIds[int(track)],"practice-test",ostfstudio::tools::practiceNotes,juce::var(msg.get()));
        };
        const auto snapshot=practice("practiceContext");
        const auto bars=snapshot["bars"];
        if (bars.size()!=1 || int(bars[0]["n"])!=4 || int(bars[0]["at"])!=0) { std::cerr<<"Practice context "<<juce::JSON::toString(snapshot,true)<<"\n"; return 424; }
        const juce::var hits=juce::Array<juce::var>{juce::var(juce::Array<juce::var>{25,75,76,96})};
        if (!practice("practiceApply","stale",hits).hasProperty("error")) return 425;
        if (int(practice("practiceApply",snapshot["stamp"].toString(),hits)["count"])!=1) return 426;
        if (int(practice("practiceApply",practice("practiceContext")["stamp"].toString(),hits)["count"])!=0) return 427;
        main.undoPianoEdit(false);
        if (!main.project_->drumNotes[track].empty()) return 428;
    }
    MainComponent main;
    main.setSize(1650, 1400);
    main.newProject();
    main.editTracks(ostfstudio::TrackKind::audio);
    main.editTracks(ostfstudio::TrackKind::audio);
    const auto x = main.rowOverlay_.getX() + main.trackHeaderWidth + 40;
    main.filesDropped({file.getFullPathName()}, x, main.trackRows_[0].getCentreY());
    auto* clip = main.clipOn(0);
    if (!clip || clip->localFile != file || clip->startTick != main.arrangementTickAt(x)) return 151;
    const auto start = clip->startTick;
    const auto length = clip->durationTicks;
    const auto begin = juce::Point<int>(x + 14, main.trackRows_[0].getCentreY());
    auto drag = [&](juce::Point<int> position, bool moved) {
        const auto time = juce::Time::getCurrentTime();
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), position.toFloat(),
            juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &main, &main, time, begin.toFloat(), time, 1, moved);
    };
    main.splitTool_.onClick();
    main.mouseDown(drag(begin,false));
    if (!main.splitTool_.getToggleState() || main.clipsOn(0).size()!=2 || !main.clipAt(0,main.arrangementTickAt(begin.x))) return 216;
    main.joinTool_.onClick();
    main.mouseDown(drag({x+2,begin.y},false));
    if (main.splitTool_.getToggleState() || !main.joinTool_.getToggleState() || main.clipsOn(0).size()!=1
        || main.clipsOn(0).front().end!=start+length) return 217;
    main.joinTool_.onClick();
    main.mouseDown(drag(begin, false));
    if (!main.movingAudio_ || main.resizingAudio_ != 0) return 152;
    const auto end = juce::Point<int>(begin.x + 120, main.trackRows_[1].getCentreY());
    main.mouseDrag(drag(end, true));
    main.mouseUp(drag(end, true));
    clip = main.clipOn(1);
    if (main.clipOn(0) || !clip || clip->durationTicks != length || clip->startTick <= start
        || clip->startFrame != 0 || clip->timing.leadingTicks != 0 || clip->localFile != file) return 153;
    using Op = MainComponent::ClipOp;
    auto hit = main.clipAt(1, clip->startTick);
    if (!hit || length < 4) return 170;
    const auto original = *hit;
    const auto cut = original.start + length / 2;
    clip->timing = {true, length, {{0.3, 0.6}}};
    main.clipCommand(Op::split, hit, 1, cut);
    auto right = main.clipAt(1, cut);
    if (main.clipsOn(1).size() != 2 || !right || right->id == original.id || right->end != original.end
        || std::abs(main.clipOn(1)->timing.phaseOffset - double(cut - original.start) / length) > 1e-7) return 171;
    main.clipCommand(Op::copy, right, 0, 0);
    main.clipCommand(Op::paste, {}, 0, 0);
    auto pasted = main.clipAt(0, 0);
    if (!pasted || pasted->id == right->id || pasted->end != right->end - right->start) return 172;
    main.clipCommand(Op::duplicate, pasted, 0, 0);
    if (main.clipsOn(0).size() != 2 || !main.clipAt(0, pasted->end)) return 173;
    main.clipCommand(Op::paste, {}, 0, 1);
    if (main.clipsOn(0).size() != 2) return 174;
    main.clipCommand(Op::join, main.clipAt(1, original.start), 1, 0);
    auto joined = main.clipAt(1, original.start);
    if (!joined || joined->id != original.id || joined->end != original.end || main.clipsOn(1).size() != 1
        || !main.clipOn(1)->timing.loop || main.clipOn(1)->localFile != file) return 175;
    main.undoPianoEdit(false);
    if (main.clipsOn(1).size() != 2 || main.clipsOn(0).size() != 2) return 176;
    main.undoPianoEdit(true);
    if (main.clipsOn(1).size() != 1) return 177;
    // A separator file carries playable triads and named regions in the same standard MIDI track.
    juce::MidiMessageSequence notes;
    notes.addEvent(juce::MidiMessage::textMetaEvent(3, "OSTF Stem Separator Chords"));
    notes.addEvent(juce::MidiMessage::textMetaEvent(6, "Dm"), 0);
    notes.addEvent(juce::MidiMessage::controllerEvent(4, 32, 8), 0);
    notes.addEvent(juce::MidiMessage::programChange(4, 33), 0);
    for (int pitch : {62,65,69}) {
        notes.addEvent(juce::MidiMessage::noteOn(4, pitch, juce::uint8(90)), 0);
        notes.addEvent(juce::MidiMessage::noteOff(4,pitch), 480);
    }
    juce::TemporaryFile temporary(".mid");
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote(480); midi.addTrack(notes);
    { auto out = temporary.getFile().createOutputStream(); if (!out || !midi.writeTo(*out)) return 154; }
    const auto before = main.project_->sourceTrackCount();
    main.filesDropped({temporary.getFile().getFullPathName()}, x, main.trackRows_[0].getCentreY());
    if (main.project_->sourceTrackCount() != before + 1 || main.project_->pitchedNotes[before].size() != 3) return 155;
    const auto midiClips = main.clipsOn(before);
    if (midiClips.size() != 1) return 178;
    const auto first = midiClips.front();
    if (main.trackControls_[before]->midiChannel != 4 || main.project_->programChanges[before].size() != 1
        || main.project_->programChanges[before][0].program != 33) return 189;
    main.clipCommand(Op::duplicate, first, before, 0);
    auto duplicate = main.clipAt(before, first.end);
    if (!duplicate || duplicate->id == first.id || main.project_->pitchedNotes[before].size() != 6) return 179;
    const auto midiCut = first.start + (first.end - first.start) / 2;
    main.clipCommand(Op::split, first, before, midiCut);
    if (main.clipsOn(before).size() != 3 || !main.clipAt(before, midiCut)) return 180;
    main.clipCommand(Op::join, main.clipAt(before, first.start), before, 0);
    if (main.clipsOn(before).size() != 2 || main.clipAt(before, first.start)->end != first.end) return 181;
    main.clipCommand(Op::copy, duplicate, before, 0);
    main.clipCommand(Op::paste, {}, before, duplicate->end);
    auto last = main.clipAt(before, duplicate->end);
    if (!last || last->id == duplicate->id) return 182;
    main.clipCommand(Op::move, last, before, last->end);
    if (main.clipAt(before, last->start) || !main.clipAt(before, last->end) || main.clipAt(before, last->end)->id != last->id) return 183;
    const auto grabbed = *main.clipAt(before, last->end);
    const auto trackId = main.project_->trackIds[int(before)];
    main.bounceClipIds_ = {{trackId, duplicate->id}, {trackId, grabbed.id}};
    const auto delta = grabbed.end - grabbed.start;
    main.moveDraggedClip(grabbed, before, grabbed.start + delta);
    const auto movedFirst = main.clipAt(before, duplicate->start + delta);
    const auto movedLast = main.clipAt(before, grabbed.start + delta);
    if (!movedFirst || movedFirst->id != duplicate->id || !movedLast || movedLast->id != grabbed.id) return 381;
    main.undoPianoEdit(false);
    main.bounceClipIds_.clear();
    main.verticalScroll_.setCurrentRangeStart(0, juce::sendNotificationSync);
    main.timelineLaneMask_ |= 1u << static_cast<unsigned>(ostfstudio::TimelineLane::chord);
    main.refreshTimelineLanes();
    main.resized();
    bool placedChord = false;
    const auto expectedTick = main.arrangementTickAt(x);
    for (int y = main.rowOverlay_.getY(); y < main.rowOverlay_.getBottom(); ++y) {
        if (main.globalLaneAt({x,y}) != ostfstudio::TimelineLane::chord) continue;
        main.filesDropped({temporary.getFile().getFullPathName()}, x, y);
        const auto score = juce::JSON::parse(main.project_->sourceScore.toString());
        for (const auto& region : *score["harmony"]["chords"].getArray())
            if (region["label"] == "Dm" && juce::int64(region["start"]) == expectedTick) placedChord = true;
        if (!placedChord) {
            std::fprintf(stderr, "Chord drop at %lld: %s; %s\n", static_cast<long long>(expectedTick),
                         main.statusLabel_.getText().toRawUTF8(), juce::JSON::toString(score["harmony"]["chords"], true).toRawUTF8());
            return 156;
        }
        break;
    }
    if (!placedChord) return 232;
    {
        using namespace ostfstudio;
        const auto score=juce::JSON::parse(R"({"harmony":{"chords":[{"id":"a","start":0,"duration":480,"label":"C"},{"id":"b","start":480,"duration":960,"label":"G"}]},"timeline":{"tempoChanges":[{"at":0,"bpm":100},{"at":480,"bpm":130}]}})");
        for (bool later:{false,true}) {
            juce::Array<juce::var> remove,insert;
            if(globalBoundaryEdit(score,TimelineLane::chord,120,1440,false,later,remove,insert).failed() || remove.size()!=2 || insert.size()!=1
                || int(insert[0]["duration"])!=1440 || insert[0]["label"].toString()!=(later?"G":"C")) return 208;
            remove.clear(); insert.clear();
            if(globalBoundaryEdit(score,TimelineLane::tempo,120,1440,false,later,remove,insert).failed() || int(insert[0]["at"])!=0
                || int(insert[0]["bpm"])!=(later?130:100)) return 209;
        }
        juce::Array<juce::var> remove,insert;
        if(globalBoundaryEdit(score,TimelineLane::chord,120,1440,true,false,remove,insert).failed() || insert.size()!=2
            || int(insert[0]["duration"])!=120 || int(insert[1]["start"])!=120 || int(insert[1]["duration"])!=360
            || insert[0]["id"]==insert[1]["id"]) return 210;
        const std::vector<PitchedNote> notes{{0,480,62,90},{0,480,65,90},{0,480,69,90}};
        OstfpPreview single;
        single.trackLanes.resize(1);
        single.trackKinds = {TrackKind::pitched};
        single.pitchedNotes = {notes};
        const ChordAnalysis singlePart(single);
        if (singlePart.rank({0,480})[0] != "Dm" || !singlePart.rank({480,960}).isEmpty()) return 211;
        OstfpPreview overlap;
        auto withTracks = score.clone();
        withTracks.getDynamicObject()->setProperty("tracks", juce::JSON::parse(
            R"([{"clips":[{"id":"disabled-clip","enabled":false}]},{"clips":[]},{"clips":[]}])"));
        const auto json=juce::JSON::toString(withTracks);
        overlap.sourceScore=juce::MemoryBlock(json.toRawUTF8(),json.getNumBytesAsUTF8());
        overlap.durationTicks=1440; overlap.ticksPerBar=1440;
        // The melody sustains C while the bass and keys supply C major, then F major.
        overlap.trackLanes.resize(6);
        overlap.trackKinds = {TrackKind::pitched, TrackKind::pitched, TrackKind::pitched,
                              TrackKind::drum, TrackKind::audio, TrackKind::pitched};
        overlap.chordVoicingTrack = 5;
        overlap.pitchedNotes = {{{0,1440,60}}, {{0,480,48},{480,1440,41}},
                                {{480,1440,69},{0,480,64},{0,480,67}}, {}, {}, {}};
        const auto clean = ChordAnalysis(overlap).review({{0,1440}});
        overlap.pitchedNotes[0].push_back({0,160,61});
        const auto melodyFit = ChordAnalysis(overlap, 0).review({{0,480}});
        const auto keysFit = ChordAnalysis(overlap, 2).review({{0,480}});
        const auto silentFit = ChordAnalysis(overlap, 3).review({{0,480}});
        if (melodyFit.size() != 1 || keysFit.size() != 1 || silentFit.size() != 1
            || melodyFit[0].candidates != keysFit[0].candidates || melodyFit[0].candidates[0] != "C"
            || melodyFit[0].trackFit[1] != 75 || keysFit[0].trackFit[1] != 100
            || silentFit[0].trackFit[1] != -1) return 241;
        overlap.pitchedNotes[0].pop_back();
        PitchedNote noise{0,1920,37,100};
        for (const auto i : {3,4,5}) overlap.pitchedNotes[i].push_back(noise);
        noise.fixedTrigger = true;
        overlap.pitchedNotes[0].push_back(noise);
        noise.fixedTrigger = false;
        noise.enabled = false;
        overlap.pitchedNotes[0].push_back(noise);
        noise.enabled = true;
        noise.clipId = "disabled-clip";
        overlap.pitchedNotes[0].push_back(noise);
        const ChordAnalysis ensemble(overlap);
        const auto decisions=ensemble.review({{0,1440}});
        if(decisions.size()!=2 || decisions[0].range!=ReviewRange(0,480) || decisions[1].range!=ReviewRange(480,1440)
            || decisions[0].candidates[0]!="C" || decisions[1].candidates[0]!="F") return 218;
        if (clean.size() != 2 || clean[0].candidates != decisions[0].candidates ||
            clean[1].candidates != decisions[1].candidates || !ensemble.rank({1440,1920}).isEmpty()) return 220;
        const auto touched = ensemble.review({{40,70}});
        if (touched.size() != 1 || touched.front().range != decisions.front().range) return 222;
        const auto cropped = ensemble.review({{420,510}}, {}, true);
        if (cropped.size() != 2 || cropped[0].candidates != decisions[0].candidates ||
            cropped[1].candidates != decisions[1].candidates) return 221;
        ChordReviewLane lane;
        lane.timeline=[] {return std::pair{juce::Rectangle<int>(40,0,144,42),juce::Range<double>(0,1440)};};
        lane.setBounds(0,0,184,44);lane.display(decisions,*main.project_);
        if(lane.intervalBounds(0).getX()!=40 || lane.intervalBounds(0).getWidth()!=48 ||
            lane.intervalBounds(1).getX()!=88 || lane.intervalBounds(1).getWidth()!=96) return 219;
        lane.setVisible(true);
        auto* second = lane.findChildWithID("chord-decision-1");
        if (!second || !second->isVisible() || !lane.intervalBounds(1).contains(second->getBounds())
            || lane.getComponentAt(second->getBounds().getCentre()) != second) return 232;
        int decisionsMade = 0;
        lane.decide = [&](bool all, ChordReviewAction action) {
            if (!all && action == ChordReviewAction::keep && lane.selected() == 1) ++decisionsMade;
        };
        auto menu = lane.decisionMenu(1);
        int actions = 0;
        for (juce::PopupMenu::MenuItemIterator item(menu); item.next();) {
            if (item.getItem().subMenu) return 233;
            if (item.getItem().action) ++actions;
            if (item.getItem().text == TRANS("Keep")) item.getItem().action();
        }
        if (actions != 3 || decisionsMade != 1) return 233;
        remove.clear(); insert.clear();
        ChordDecision middle{{120,360},"C",{"Dm"},{},1};
        if(chordDecisionEdits(score,{middle},remove,insert).failed() || remove.size()!=1 || insert.size()!=3
            || insert[0]["label"]!="Dm" || insert[1]["id"]!="a" || int(insert[2]["start"])!=360) return 212;
        remove.clear(); insert.clear();
        auto defaultScale=juce::JSON::parse(R"({"song":{"scale":{"id":"sm","label":"Major","tonic":{"step":"C","alter":0},"intervals":[0,2,4,5,7,9,11]}}})");
        if(globalBoundaryEdit(defaultScale,TimelineLane::scale,240,1440,true,false,remove,insert).failed() ||
            !remove.isEmpty() || insert.size()!=2 || int(insert[1]["duration"])!=1200 || insert[0]["id"]==insert[1]["id"]) return 215;
        auto moved=notes.front(); moved.id="moved"; auto shifted=moved; shifted.startTick+=480; shifted.endTick+=480;
        if(changedNoteRanges({moved},{{NoteEdit::change,shifted}}).size()!=2) return 213;
    }
    std::unique_ptr<ostfstudio::OstfpPreview> source;
    juce::String details;
    if (ostfstudio::prepareMediaImport(temporary.getFile(), source, details).failed()) return 190;
    ostfstudio::SessionMix materialMix;
    materialMix.tracks.resize(source->sourceTrackCount());
    for (const auto kind : source->trackKinds) materialMix.audioTracks.push_back(kind == ostfstudio::TrackKind::audio);
    for (bool packed : {false, true}) {
        juce::TemporaryFile material(packed ? ".ostfp" : ".ostf");
        {
            auto out = material.getFile().createOutputStream();
            if (!out || (packed ? ostfstudio::writeOstfpPreview(*source, materialMix, *out)
                                : ostfstudio::writeOstfPreview(*source, *out)).failed()) return 191;
        }
        const auto tracks = main.project_->sourceTrackCount();
        main.revealRow(main.trackRows_[0]);
        const auto dropTick = main.arrangementTickAt(x);
        main.filesDropped({material.getFile().getFullPathName()}, x, main.trackRows_[0].getCentreY());
        if (main.project_->sourceTrackCount() != tracks + 1 || main.project_->pitchedNotes[tracks].size() != 3
            || main.project_->programChanges[tracks].size() != 1 || main.project_->programChanges[tracks][0].program != 33) return 192;
        if (main.pendingReview_.empty() || !main.chordReview_.isVisible() || main.pendingReview_.front().range.getStart() != dropTick
            || main.pendingReview_.front().sourceChord["label"] != "Dm") return 201;
        main.selectTrack(0);
        if (main.selectedTrack_ != tracks) return 202;
        auto button = [&](const char* id) {
            return dynamic_cast<juce::TextButton*>(main.chordReview_.findChildWithID(id));
        };
        auto* decision = button("chord-confirm-all");
        auto choose = [&](const char* label, bool all = false) {
            if (all) {
                auto* batch = button(juce::String(label) == "Confirm" ? "chord-confirm-all"
                                   : juce::String(label) == "Keep" ? "chord-keep-all" : "chord-cancel-all");
                if (!batch || !batch->isVisible() || !batch->isEnabled()) return false;
                batch->onClick();
                return true;
            }
            auto menu = main.chordReview_.decisionMenu(main.chordReview_.selected());
            for (juce::PopupMenu::MenuItemIterator it(menu); it.next();)
                if (it.getItem().text == juce::translate(label) && it.getItem().action) {
                    it.getItem().action(); return true;
                }
            return false;
        };
        if (!decision || !decision->isEnabled()) return 223;
        const auto imported = main.project_->sourceScore;
        const auto pendingCount = main.pendingReview_.size();
        main.leadButton_.onClick();
        if (!main.scoreView_ || !main.scoreView_->isVisible() || !main.scoreView_->showsLeadSheet()
            || main.scoreView_->getBounds().isEmpty() || main.chordReview_.isVisible()) return 234;
        main.scoreButton_.onClick();
        if (!main.scoreView_->isVisible() || main.scoreView_->showsLeadSheet()) return 235;
        main.mixerButton_.onClick();
        if (!main.mixer_.isVisible() || main.scoreView_->isVisible() || main.chordReview_.isVisible()
            || main.chordReviewHeight() != 0) return 236;
        main.pianoButton_.onClick();
        if (!main.chordReview_.isVisible() || main.pendingReview_.size() != pendingCount ||
            main.project_->sourceScore != imported || main.selectedTrack_ != tracks) return 237;
        for (auto id : {"chord-confirm-all", "chord-keep-all", "chord-cancel-all"})
            if (!button(id) || button(id)->getRight() > main.chordReview_.timeline().first.getX()) return 238;
        main.setSize(680, 550);
        if (main.systemUsage_.getBounds().isEmpty() || main.historyButton_.getY() != main.undoButton_.getY()
            || main.statusLabel_.getRight() > main.systemUsage_.getX()
            || !main.menuBar_.getBounds().contains(main.statusLabel_.getBounds())
            || !main.menuBar_.getBounds().contains(main.systemUsage_.getBounds())
            || !main.basics_.getLocalBounds().contains(main.projectNotes_.openButton().getBounds())
            || main.projectNotes_.openButton().getButtonText().isEmpty()
            || main.getWorkspace().getBottom()!=main.getHeight()-18) return 244;
       #if JUCE_WINDOWS || JUCE_MAC
        if (!main.systemUsage_.getTooltip().contains("GiB")) return 245;
       #endif
        if (main.pianoGrid_.getHeight() < 10 || main.chordReview_.getHeight() < 36
            || decision->getHeight() < 16 || main.chordReview_.getBottom() > main.pianoGrid_.getY()) return 239;
        main.setSize(1650, 1400);
        if (!choose("Keep", true)) return 223;
        main.selectTrack(0);
        if (main.selectedTrack_ != 0 || !main.pendingReview_.empty()) return 203;
        main.selectTrack(tracks);
        if (main.chordReview_.isVisible() || main.chordReviewHeight() != 0 || main.project_->sourceScore != imported
            || !main.undoButton_.isEnabled() || !main.historyButton_.isEnabled()) return 224;
        auto history = main.editHistoryMenu();
        bool restoredPending = false;
        size_t state = 0;
        for (juce::PopupMenu::MenuItemIterator it(history); it.next();) {
            if (it.getItem().action && state++ == main.noteHistoryCursor_ - 1) {
                it.getItem().action();
                restoredPending = main.chordReview_.isVisible() && main.pendingReview_.size() == pendingCount;
                break;
            }
        }
        if (!restoredPending || !main.redoButton_.isEnabled()) return 242;
        main.redoButton_.onClick();
        if (main.chordReview_.isVisible() || !main.pendingReview_.empty() || main.project_->sourceScore != imported) return 243;
        auto note = main.project_->pitchedNotes[tracks].front();
        note.pitch += 1;
        main.applyNoteGesture({{ostfstudio::NoteEdit::change,note}});
        if (main.pendingReview_.empty() || main.pendingReview_.at(size_t(main.chordReview_.selected())).candidates.size()!=3) return 204;
        main.undoPianoEdit(false);
        if (!main.pendingReview_.empty()) return 205;
        main.undoPianoEdit(true);
        if (main.pendingReview_.empty()) return 206;
        if (!decision->isEnabled()) return 225;
        if (packed) {
            const auto edited = main.project_->sourceScore;
            if (!choose("Cancel chord", true) || !main.pendingReview_.empty()) return 226;
            const auto notesOf = [tracks](const juce::MemoryBlock& score) {
                return juce::JSON::toString(juce::JSON::parse(score.toString())["tracks"][int(tracks)]["clips"]);
            };
            if (notesOf(main.project_->sourceScore) != notesOf(imported)) return 226;
            main.undoPianoEdit(false);
            if (main.project_->sourceScore != edited || main.pendingReview_.empty()) return 227;
            if (!choose("Keep", true) || main.project_->sourceScore != edited) return 228;
            // One note moves across clips, a second is deleted, and a copy is inserted elsewhere.
            // Cancelling the batch must restore the original note IDs, attributes and clip inventory.
            const auto originalNotes = main.project_->pitchedNotes[tracks];
            auto shifted = originalNotes[0];
            shifted.startTick += main.project_->ticksPerBar;
            shifted.endTick += main.project_->ticksPerBar;
            auto copied = originalNotes[2];
            copied.startTick = shifted.startTick;
            copied.endTick = shifted.endTick;
            main.applyNoteGesture({{ostfstudio::NoteEdit::change, shifted},
                                   {ostfstudio::NoteEdit::erase, originalNotes[1]},
                                   {ostfstudio::NoteEdit::duplicate, copied}});
            if (main.pendingReview_.size() < 2 || !choose("Cancel chord", true) ||
                notesOf(main.project_->sourceScore) != notesOf(edited) || !main.pendingReview_.empty()) return 229;
            auto repitched = originalNotes[0];
            ++repitched.pitch;
            main.applyNoteGesture({{ostfstudio::NoteEdit::change, repitched}, {ostfstudio::NoteEdit::duplicate, copied}});
            if (main.pendingReview_.size() < 2 || !choose("Cancel chord") || main.pendingReview_.empty()) return 230;
            const auto& remainingNotes = main.project_->pitchedNotes[tracks];
            const auto restored = std::find_if(remainingNotes.begin(), remainingNotes.end(),
                [&](const auto& n) { return n.id == repitched.id; });
            if (remainingNotes.size() != originalNotes.size() + 1 || restored == remainingNotes.end() ||
                restored->pitch != originalNotes[0].pitch || !choose("Keep", true)) return 231;
            main.selectTrack(0);
            if (main.selectedTrack_ != 0) return 228;
            continue;
        }
        auto& firstDecision=main.pendingReview_.at(size_t(main.chordReview_.selected()));
        firstDecision.choice = firstDecision.candidates[0] == firstDecision.current ? 2 : 1;
        const auto expected=firstDecision.candidates[firstDecision.choice-1];
        const auto at=firstDecision.range.getStart();
        const auto remaining=main.pendingReview_.size()-1;
        if (!choose("Confirm")) return 225;
        const auto updated=juce::JSON::parse(main.project_->sourceScore.toString());
        if(main.pendingReview_.size()!=remaining || ostfstudio::globalEventAt(updated,ostfstudio::TimelineLane::chord,at)["label"]!=expected) return 214;
        if (!main.pendingReview_.empty()) {
            main.selectTrack(0);
            if(main.selectedTrack_ != tracks) return 217;
            if (!choose("Confirm", true)) return 225;
        }
        if (!main.pendingReview_.empty()) return 207;
    }
    {
        juce::MemoryInputStream input(BinaryData::neonplatforms_ostfp,BinaryData::neonplatforms_ostfpSize,false);
        std::unique_ptr<ostfstudio::OstfpPreview> song;
        if (ostfstudio::readOstfpPreview(input,song).failed()) return 336;
        song->savedMix.reset();
        main.openImportedSong(std::move(song));
        main.setVisible(true);
        using ostfstudio::TimelineLane;
        if (!main.splitTool_.getToggleState()) main.splitTool_.onClick();
        for (auto lane : {TimelineLane::section,TimelineLane::chord,TimelineLane::scale,TimelineLane::tempo,TimelineLane::key,TimelineLane::meter}) {
            const auto coarse = lane == TimelineLane::section || lane == TimelineLane::meter;
            const auto target = coarse ? main.project_->ticksPerBar : main.project_->ppq;
            int cutX = main.rowOverlay_.getX() + main.trackHeaderWidth;
            while (cutX < main.rowOverlay_.getRight() && main.arrangementTickAt(cutX) < target) ++cutX;
            if (cutX >= main.rowOverlay_.getRight()) return 337;
            int y=main.rowOverlay_.getY();
            while (y<main.rowOverlay_.getBottom() && main.globalLaneAt({cutX,y})!=lane) ++y;
            if(y==main.rowOverlay_.getBottom()) return 337;
            auto* hit=main.getComponentAt(cutX,y);
            if(hit!=&main) {std::cerr<<"Global click target "<<(hit?typeid(*hit).name():"outside")<<" at "<<cutX<<","<<y<<" lane "<<int(lane)<<"\n"; return 338;}
            const auto original=main.project_->sourceScore;
            main.mouseDown(drag({cutX,y},false));
            if(original==main.project_->sourceScore) {std::cerr<<"Scissors: "<<main.statusLabel_.getText()<<"\n"; return 339;}
            if (lane == TimelineLane::chord) {
                const auto split = main.project_->sourceScore;
                // The new handle must be draggable with the scissors still active.
                int movedX = cutX;
                while (movedX > main.rowOverlay_.getX() + main.trackHeaderWidth
                       && main.arrangementTickAt(movedX) > main.project_->ppq / 2) --movedX;
                const auto now = juce::Time::getCurrentTime();
                auto event = [&](int x) {
                    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), {float(x),float(y)},
                        juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &main, &main, now,
                        {float(cutX),float(y)}, now, 1, x != cutX);
                };
                main.mouseDown(event(cutX));
                main.mouseDrag(event(movedX));
                main.mouseUp(event(movedX));
                const auto moved = juce::JSON::parse(main.project_->sourceScore.toString());
                const auto chord = ostfstudio::globalEventAt(moved, lane, main.project_->ppq / 2);
                if (juce::int64(chord["start"]) != main.project_->ppq / 2) return 395;
                main.undoPianoEdit(false);
                if (main.project_->sourceScore != split) return 396;
            }
            main.undoPianoEdit(false);
        }
        main.setWorkspaceMode(MainComponent::WorkspaceMode::live);
        const auto rows=main.live_.sections.size();
        main.liveSectionAction(true);
        if(main.live_.sections.size()!=rows+1 || main.live_.selected!=int(rows)) return 340;
        main.undoPianoEdit(false);
        if(main.live_.sections.size()!=rows) return 341;
        const auto beforeSplit=main.pianoDivider_.getY();
        main.pianoDivider_.resizeAt(beforeSplit+50);
        if(main.pianoDivider_.getY()-beforeSplit<30) return 342;
        main.pianoDivider_.resizeAt(beforeSplit);
        const bool muted=main.mixer_.channel(0).muted;
        main.liveMatrix_.trackAction(0,4,nullptr);
        if(main.mixer_.channel(0).muted==muted) return 343;
        main.liveMatrix_.trackAction(0,4,nullptr);
    }
    {
        MainComponent stems;
        stems.setSize(1650, 1400);
        stems.newProject();
        for (int track=0; track<3; ++track) stems.editTracks(ostfstudio::TrackKind::audio);
        const int origin=stems.rowOverlay_.getX()+stems.trackHeaderWidth+40;
        for (int track=0; track<3; ++track)
            stems.filesDropped({file.getFullPathName()},origin+(track==2 ? 120 : 0),stems.trackRows_[track].getCentreY());
        if (!stems.clipOn(0) || !stems.clipOn(1) || !stems.clipOn(2)
            || stems.clipOn(0)->startTick==stems.clipOn(2)->startTick) return 370;
        stems.selectTrack(1);
        auto pitched=stems.clipOn(1)->timing;
        pitched.pitches.push_back({.1,.3,2});
        stems.audioEditor_.onEdit(pitched);
        stems.selectTrack(0);
        for (auto* child:stems.audioEditor_.getChildren())
            if (auto* button=dynamic_cast<juce::Button*>(child); button && button->getButtonText()==TRANS("Link aligned stems"))
                button->setToggleState(true,juce::dontSendNotification);
        if (!stems.audioEditor_.linkWarp()) return 371;
        auto warp=stems.clipOn(0)->timing;
        warp.cycleTicks=stems.clipOn(0)->durationTicks;
        warp.preservePitch=true;
        warp.markers.push_back({.65,.5});
        stems.audioEditor_.onEdit(warp);
        if (stems.clipOn(0)->timing!=warp || stems.clipOn(1)->timing.markers!=warp.markers
            || stems.clipOn(1)->timing.pitches!=pitched.pitches || stems.clipOn(2)->timing.cycleTicks!=0) return 372;
        stems.undoPianoEdit(false);
        if (stems.clipOn(0)->timing.cycleTicks!=0 || stems.clipOn(1)->timing!=pitched) return 373;
    }
    {
        auto ownedSession=std::make_unique<MainComponent>();
        auto& session=*ownedSession;
        session.newProject();
        session.editTracks(ostfstudio::TrackKind::audio);
        session.editTracks(ostfstudio::TrackKind::audio);
        session.placeWav(file,0,0,false);
        session.placeWav(file,1,0,false);
        const auto wait=[&]{
            if(!session.rendering_ || !session.renderJob_->waitForThreadToExit(60000))return false;
            for(int i=0;i<30 && session.rendering_;++i){
                juce::Thread::sleep(15);
                juce::Timer::callPendingTimersSynchronously();
            }
            return !session.rendering_;
        };
        session.renderAudio(0,{},0);
        if(!wait() || session.project_->sourceTrackCount()!=3 || !session.mixer_.channel(2).muted)return 379;
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> one;
        juce::int64 bounceFrames=0, endTick=0;
        int bounceParts=0;
        for(const auto& part:session.project_->audio){
            if(part.track!=2)continue;
            if(part.startTick!=endTick || part.embedded.isEmpty())return 380;
            std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(new juce::MemoryInputStream(part.embedded.read(),false),true));
            if(!reader || reader->sampleRate!=48000 || reader->bitsPerSample!=24)return 380;
            endTick+=part.durationTicks;
            bounceFrames+=reader->lengthInSamples;
            ++bounceParts;
            if(!one)one=std::move(reader);
        }
        if(bounceParts<2 || endTick!=session.project_->playbackEndTick())return 380;
        juce::TemporaryFile mix(".wav");
        session.renderAudio({}, {},2,mix.getFile());
        if(!wait())return 381;
        std::unique_ptr<juce::AudioFormatReader> two(wav.createReaderFor(mix.getFile().createInputStream().release(),true));
        if(!two || two->lengthInSamples-bounceFrames!=96000 || two->sampleRate!=48000){
            std::cerr<<"Bounce frames "<<bounceFrames<<", mix frames "<<(two?two->lengthInSamples:-1)
                     <<", rate "<<(two?two->sampleRate:0)<<", status "<<session.statusLabel_.getText()<<'\n';
            return 382;
        }
        juce::AudioBuffer<float> a(2,4096),b(2,4096);
        double sum=0,difference=0;
        for(int pos=0;pos<std::min<juce::int64>(one->lengthInSamples,48000);pos+=4096){
            one->read(&a,0,4096,pos,true,true);
            two->read(&b,0,4096,pos,true,true);
            for(int ch=0;ch<2;++ch)for(int j=0;j<4096;++j){
                const auto single=a.getSample(ch,j);
                if(std::abs(single)<.45f){sum+=std::abs(single);difference+=std::abs(2*single-b.getSample(ch,j));}
            }
        }
        if(sum<1 || difference>sum*.001)return 383;
        juce::MemoryOutputStream projectBytes;
        if(ostfstudio::writeOstfpPreview(*session.project_,session.sessionMix(),projectBytes).failed())return 384;
        std::unique_ptr<ostfstudio::OstfpPreview> loaded;
        juce::MemoryInputStream stream(projectBytes.getData(),projectBytes.getDataSize(),false);
        if(ostfstudio::readOstfpPreview(stream,loaded).failed() || loaded->audio.size()!=size_t(2+bounceParts))return 385;
        session.bounceTracks_.add(session.project_->trackIds[0]);
        session.bounceTracks_.add(session.project_->trackIds[1]);
        session.bounceTracks(1);
        if(!wait() || session.project_->sourceTrackCount()!=4) return 390;
        auto* combined=session.clipOn(3);
        std::unique_ptr<juce::AudioFormatReader> group(combined ? wav.createReaderFor(new juce::MemoryInputStream(combined->embedded.read(),false),true) : nullptr);
        if (!group || !group->read(&a,0,4096,0,true,true) || !two->read(&b,0,4096,0,true,true)) return 391;
        a.addFrom(0,0,b,0,0,4096,-1.f);
        if (a.getMagnitude(0,0,4096)>.00001f) return 392;
        const auto tick=session.project_->ticksPerBar;
        session.placeWav(file,0,tick,false);
        auto hit=session.clipsOn(0).back();
        session.renderAudio(0,{},0,{}, {},{hit});
        if(!wait() || session.project_->sourceTrackCount()!=5) return 393;
        auto* excerpt=session.clipOn(4);
        if (!excerpt || excerpt->startTick!=tick || excerpt->durationTicks!=hit.end-hit.start) return 394;
        std::unique_ptr<juce::AudioFormatReader> sliced(wav.createReaderFor(new juce::MemoryInputStream(excerpt->embedded.read(),false),true));
        if(!sliced || !sliced->read(&b,0,4096,0,true,true) || !one->read(&a,0,4096,0,true,true)) return 395;
        a.addFrom(0,0,b,0,0,4096,-1.f);
        if(a.getMagnitude(0,0,4096)>.00001f) return 396;
    }
    {
        MainComponent view;
        view.setSize(1650, 1000);
        std::unique_ptr<ostfstudio::OstfpPreview> song;
        const auto demo=file.getParentDirectory().getParentDirectory().getChildFile("blue-hour-waltz.ostfp");
        juce::FileInputStream input(demo);
        if (!input.openedOk() || ostfstudio::readOstfpPreview(input,song).failed()) return 374;
        song->savedMix.reset();
        view.openImportedSong(std::move(song));
        view.selectTrack(0);
        view.scoreButton_.onClick(); view.pianoButton_.onClick();
        if(!view.scoreView_->isVisible() || !view.pianoGrid_.isVisible() || !view.pianoGrid_.editable
            || view.scoreView_->getBounds().intersects(view.pianoGrid_.getBounds())) return 397;
        const auto originalNotes=view.project_->sourceScore;
        if(view.pianoGrid_.notes.empty()) return 399;
        auto note=view.pianoGrid_.notes.front();
        const auto oldPitch=note.pitch;
        ++note.pitch;
        view.pianoGrid_.commit({{ostfstudio::NoteEdit::change,note}});
        if(view.project_->sourceScore==originalNotes || view.pianoGrid_.notes.front().pitch!=oldPitch+1
           || !view.scoreView_->isVisible()) return 400;
        view.undoPianoEdit(false);
        if(view.project_->sourceScore!=originalNotes) return 401;
        view.pianoButton_.onClick();
        if(!view.scoreView_->isVisible() || view.pianoGrid_.isVisible()) return 398;
        view.arrangementButton_.onClick();
        view.setVisible(true);
        const auto area=view.rowOverlay_.getBounds();
        const int x=area.getX()+view.trackHeaderWidth+20;
        int y=area.getY();
        while (y<area.getBottom() && view.globalLaneAt({x,y})!=ostfstudio::TimelineLane::scale) ++y;
        if (y==area.getBottom()) return 375;
        const auto png=juce::SystemStats::getEnvironmentVariable("OSTF_GLOBAL_SCALE_PNG",{});
        if (png.isNotEmpty()) {
            const auto crop=area.withWidth(std::min(area.getWidth(),view.trackHeaderWidth+520))
                .withBottom(std::min(area.getBottom(),y+view.timelineRowHeight()*3));
            juce::FileOutputStream output{juce::File(png)};
            if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed()
                || !juce::PNGImageFormat{}.writeImageToStream(view.createComponentSnapshot(crop),output)) return 376;
        }
        auto clickLane=[&](ostfstudio::TimelineLane lane) {
            auto r=view.rowOverlay_.getBounds();
            const int px=r.getX()+view.trackHeaderWidth+20;
            int py=r.getY();
            while(py<r.getBottom() && view.globalLaneAt({px,py})!=lane) ++py;
            if(py==r.getBottom())return false;
            const juce::Point<float> pos(float(px),float(py)+0.5f);
            const auto now=juce::Time::getCurrentTime();
            view.mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pos,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,now,pos,now,1,false));
            if (lane == ostfstudio::TimelineLane::chord && view.project_->chordVoicingTrack)
                return view.pianoGrid_.isVisible() && !view.globalEditor_.isVisible() && view.pianoGrid_.lockedLength();
            return view.globalEditor_.isVisible() && !view.pianoGrid_.isVisible()
                && !view.audioEditor_.isVisible() && view.selectedGlobal_==lane;
        };
        for(auto lane:{ostfstudio::TimelineLane::section,ostfstudio::TimelineLane::key,ostfstudio::TimelineLane::meter,
                       ostfstudio::TimelineLane::chord,ostfstudio::TimelineLane::scale})
            if(!clickLane(lane)) return 386;
        juce::ComboBox* preset=nullptr;
        for(auto* child:view.globalEditor_.getChildren())
            if(child->getTitle()==TRANS("Preset")) preset=dynamic_cast<juce::ComboBox*>(child);
        auto* apply=findControl<juce::TextButton>(view.globalEditor_,TRANS("Apply"));
        if(!preset || !apply || !apply->isEnabled())return 387;
        const auto before=view.project_->sourceScore;
        preset->setSelectedId(2,juce::sendNotificationSync);
        apply->onClick();
        auto score=juce::JSON::parse(view.project_->sourceScore.toString());
        auto scale=ostfstudio::globalEventAt(score,ostfstudio::TimelineLane::scale,view.selectedGlobalTick_);
        auto chord=ostfstudio::globalEventAt(score,ostfstudio::TimelineLane::chord,view.selectedGlobalTick_);
        if(!scale["label"].toString().endsWith("Dorian") || scale["duration"]!=chord["duration"])return 388;
        view.undoPianoEdit(false);
        if(view.project_->sourceScore!=before)return 389;
        view.selectTrack(0);
        if(view.globalEditor_.isVisible() || !view.pianoGrid_.isVisible())return 390;
        view.selectedGlobal_=ostfstudio::TimelineLane::scale;
        view.selectedGlobalTick_=view.project_->ticksPerBar;
        view.globalCommand(1);
        auto* dialog=dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
        if (!dialog || !dialog->getComboBoxComponent("scale-mode")) return 377;
        dialog->getComboBoxComponent("scale-mode")->setSelectedId(2,juce::sendNotificationSync);
        const bool matches=dialog->getTextEditorContents("intervals")=="0 2 3 5 7 9 10"
            && dialog->getTextEditorContents("value")=="Dorian";
        dialog->exitModalState(0);
        if (!matches) return 378;
    }
    return 0;
}

int checkLiveSession(const juce::File& fixture) {
    static_assert(ostfstudio::surfaceBankWidth(true, true) == 16);
    static_assert(ostfstudio::surfaceBankWidth(false, true) == 8);
    static_assert(ostfstudio::surfaceChannel(16, 0, 7, true) == 23);
    static_assert(ostfstudio::surfaceChannel(16, 1, 0, true) == 24);
    static_assert(ostfstudio::surfaceChannel(0, 1, 0, false) == 0);
    MainComponent main;
    main.setSize(1536,970);
    main.setVisible(true);
    main.setWorkspaceMode(MainComponent::WorkspaceMode::arrangement);
    if (!main.openDocument(fixture)) return 1;
    const auto* transportSection = main.deck_.findChildWithID("section");
    const auto* transportChord = main.deck_.findChildWithID("chord");
    const auto* transportScale = main.deck_.findChildWithID("scale");
    if (!transportSection || !transportChord || !transportScale
        || transportSection->getX() >= transportChord->getX() || transportChord->getX() >= transportScale->getX()) return 73;
    const bool guitarDemo = fixture.getFileNameWithoutExtension() == "copper-mile";
    const bool openingDemo = guitarDemo || fixture.getFileNameWithoutExtension() == "paper-lantern-replies";
    const int demoTrack = guitarDemo ? 0 : 1;
    if (openingDemo) {
        main.showTakeLanes_ = true;
        main.resized();
        std::map<juce::String, int> expected;
        std::map<juce::String, int> nextNumber;
        for (const auto& choice : main.project_->compChoices)
            if (choice.comp.isNotEmpty()) expected.emplace(choice.comp, ++nextNumber[choice.group]);
        int checked = 0;
        for (const auto& track : main.takeLanes_)
            for (const auto& lane : track.choices) {
                const auto number = expected.find(lane.choice.comp);
                if (number == expected.end() || number->second != lane.number) return 69;
                ++checked;
            }
        if (checked == 0) return 69;
    }
    auto capture = [&](const char* variable, juce::Component* subject=nullptr) {
        const auto path = juce::SystemStats::getEnvironmentVariable(variable,{});
        if (path.isEmpty()) return true;
        juce::FileOutputStream out{juce::File(path)};
        return out.openedOk() && out.setPosition(0) && out.truncate().wasOk()
            && juce::PNGImageFormat().writeImageToStream((subject?*subject:main).createComponentSnapshot(subject?subject->getLocalBounds():main.getLocalBounds()),out);
    };
    if (fixture.getFileNameWithoutExtension() == "four-notes-pitch-study") {
        auto* strips = main.mixer_.findChildWithID("mixer-output-strips");
        auto* master = main.mixer_.findChildWithID("mixer-master-strip");
        if (!strips || !master) return 66;
        const auto masterDb = main.mixer_.outputVolume(0);
        main.mixer_.setOutputVisibility(0);
        if (strips->isVisible() || !master->isVisible() || main.mixer_.outputVolume(0) != masterDb) return 67;
        main.mixer_.setOutputVisibility(7);
        if (!strips->isVisible()) return 68;
        if (!main.selectedTrack_ || !main.audioEditor_.isVisible()) return 21;
        const auto selected = *main.selectedTrack_;
        const auto channelDb = main.mixer_.channel(selected).volumeDb;
        main.mixer_.setTrackStripVisible(selected, false);
        if (main.mixer_.trackStripVisible(selected) || main.mixer_.channel(selected).volumeDb != channelDb
            || !master->isVisible()) return 75;
        main.mixerSelected_ = true;
        main.refreshEditor();
        const auto* trackVisibility = main.mixer_.findChildWithID("mixer-track-visibility");
        if (!main.mixer_.isVisible() || main.trackPicker_.isVisible()
            || !trackVisibility || !trackVisibility->isVisible()) return 76;
        main.mixerSelected_ = false;
        main.mixer_.resetTrackVisibility();
        main.refreshEditor();
        if (!main.mixer_.trackStripVisible(selected) || !main.audioEditor_.isVisible()) return 77;
        const auto* clip=main.clipOn(*main.selectedTrack_);
        if (!clip || clip->regionId!="r-output" || clip->muted || clip->startTick!=1920) return 22;
        const auto deadline=juce::Time::getMillisecondCounterHiRes()+30000;
        while (!main.waveforms_.thumbnailReady(*clip) && juce::Time::getMillisecondCounterHiRes()<deadline)
            juce::Thread::sleep(10);
        if (!main.waveforms_.thumbnailReady(*clip)) return 29;
        // Read live spectra while rendering the same source through a bus, return and Cue.
        // Byte comparison catches changes to either channel, including sample alignment.
        const size_t track = *main.selectedTrack_;
        const auto waitForFreeze = [&] {
            const auto deadline = juce::Time::getMillisecondCounterHiRes() + 20000;
            while (main.rendering_ && juce::Time::getMillisecondCounterHiRes() < deadline) {
                juce::Thread::sleep(10);
                juce::Timer::callPendingTimersSynchronously();
            }
            return !main.rendering_;
        };
        const auto scoreBytes = main.project_->sourceScore;
        const auto regions = main.project_->audio;
        auto& freeze = main.trackControls_[track]->freeze;
        if (!main.canFreeze(track) || !freeze.isEnabled()
            || !main.freezeAllButton_.isEnabled() || !main.unfreezeAllButton_.isEnabled()) return 58;
        main.transportActive_ = true;
        main.freezeAllButton_.onClick();
        main.transportActive_ = false;
        if (main.rendering_ || main.statusLabel_.getText() !=
            TRANS("Stop playback, recording or the Live session before changing track freeze.")) return 58;
        main.unfreezeAllButton_.onClick();
        if (main.statusLabel_.getText() != TRANS("There are no frozen tracks.")) return 58;
        freeze.onClick();
        if (!waitForFreeze() || !main.trackFrozen(track) || main.frozenTracks_.size() != 1
            || !freeze.getToggleState() || !main.unfreezeAllButton_.isEnabled()) return 59;
        const auto frozen = main.frozenTracks_.at(track);
        if (frozen->stereo.getMagnitude(0, frozen->stereo.getNumSamples()) <= .001f) return 60;
        if (main.project_->sourceScore != scoreBytes || main.project_->audio != regions) return 61;
        freeze.onClick();
        if (main.trackFrozen(track) || freeze.getToggleState()) return 62;

        main.freezeAllButton_.onClick();
        if (!main.rendering_ || !main.statusLabel_.getText().startsWith(TRANS("Preparing track freeze"))) return 63;
        if (!waitForFreeze() || !main.trackFrozen(track)) return 63;
        if (!capture("OSTF_TRACK_FREEZE_PNG")) return 64;
        main.freezeAllButton_.onClick();
        if (main.statusLabel_.getText() != TRANS("There are no additional tracks to freeze.")) return 64;
        main.unfreezeAllButton_.onClick();
        if (!main.frozenTracks_.empty()) return 65;

        const auto bus = PreviewTransport::maxTracks + ostfstudio::busOutput(0);
        const auto send = PreviewTransport::maxTracks + ostfstudio::returnOutput(0);
        const auto cue = PreviewTransport::cueSpectrumSlot;
        auto reference = std::make_unique<PreviewTransport>();
        auto measured = std::make_unique<PreviewTransport>();
        measured->enableChannelSpectra();
        const auto mask = (std::uint64_t{1}<<track) | (std::uint64_t{1}<<bus)
                        | (std::uint64_t{1}<<send) | (std::uint64_t{1}<<cue);
        std::vector<PreviewTransport::TrackSetup> tracks(main.project_->trackLanes.size());
        constexpr int block = 257;
        for (auto* transport : {reference.get(),measured.get()}) {
            if (transport->preparePlayback(*main.project_,tracks,{},48000,block).failed()) return 50;
            ostfstudio::ChannelMix channel;
            channel.outputBus=0; channel.returnSends[0]=.25f; channel.pan=.3f; channel.cue=true;
            for (size_t i=0;i<tracks.size();++i) transport->setChannelMix(i,channel,i==track,0);
            transport->setOutputMix({});
            transport->seekToTick(clip->startTick);
        }
        juce::AudioBuffer<float> a(2,block), b(2,block);
        std::uint64_t heard = 0;
        for (int n=0;n<64;++n) {
            measured->setSpectrumMask(n>=16 && n<56 ? mask : 0);
            reference->renderBlock(a.getArrayOfWritePointers(),2,block);
            measured->renderBlock(b.getArrayOfWritePointers(),2,block);
            for (int ch=0;ch<2;++ch)
                if (std::memcmp(a.getReadPointer(ch),b.getReadPointer(ch),block*sizeof(float))!=0) return 51;
            for (auto slot : {track,bus,send,cue}) {
                std::array<float,31> bands{};
                if (measured->readChannelSpectrum(slot,bands) && *std::max_element(bands.begin(),bands.end())>.0001f)
                    heard |= std::uint64_t{1}<<slot;
            }
        }
        if (heard!=mask || measured->takeMeters().rms[track][0]<=0.f) return 52;
        auto frozenTransport = std::make_unique<PreviewTransport>();
        auto frozenRoutes = tracks;
        frozenRoutes[track].playSource = false;
        frozenRoutes[track].frozen = frozen;
        const auto freezeRate = frozen->sampleRate;
        reference->stop();
        for (auto* transport : {reference.get(), frozenTransport.get()}) {
            if (transport->preparePlayback(*main.project_, transport == reference.get() ? tracks : frozenRoutes,
                                           {}, freezeRate, block).failed()) return 66;
            ostfstudio::ChannelMix mix;
            mix.volumeDb = -6.0;
            mix.pan = .31f;
            for (size_t i = 0; i < tracks.size(); ++i) transport->setChannelMix(i, mix, i == track, 0);
            transport->setOutputMix({});
            transport->seekToTick(clip->startTick);
        }
        bool audible = false;
        for (int n = 0; n < 64; ++n) {
            reference->renderBlock(a.getArrayOfWritePointers(), 2, block);
            frozenTransport->renderBlock(b.getArrayOfWritePointers(), 2, block);
            audible |= b.getMagnitude(0, block) > .001f;
            for (int ch = 0; ch < 2; ++ch)
                for (int sample = 0; sample < block; ++sample)
                    if (std::abs(a.getSample(ch, sample) - b.getSample(ch, sample)) > .00002f) return 67;
        }
        if (!audible) return 68;

        const auto savedMode = main.trackDisplayMode_.getSelectedId();
        main.trackDisplayMode_.setSelectedId(1,juce::dontSendNotification); main.resized();
        auto& strip = *main.trackControls_[track];
        if (!strip.recordingMeter.isVisible() || strip.meter.isVisible() || strip.recordingMeter.getWidth() < 140) return 53;
        main.trackDisplayMode_.setSelectedId(2,juce::dontSendNotification); main.resized();
        if (strip.recordingMeter.isVisible() || !strip.meter.isVisible() || strip.meter.getWidth() < 140) return 54;
        if (!strip.size.compact()) {
            if (!strip.inputBar || strip.inputBar->levels.getBounds().isEmpty()
                || strip.plugin.getComponentAt(strip.plugin.getLocalBounds().getCentre())!=&strip.plugin || !strip.plugin.onClick) return 84;
            strip.inputBar->levels.update({.75f,.25f},1.);
            if (strip.inputBar->levels.peak()[0]!=.75f || strip.inputBar->levels.peak()[1]!=.25f) return 85;
            if (!capture("OSTF_INPUT_HEADER_PNG",&strip.plugin)) return 86;
        }
        const auto trackId = main.project_->trackIds[int(track)];
        const auto originalGain = main.audioInputs_[trackId].gainDb;
        main.mixer_.inputGainChanged(track, 6.5);
        if (main.audioInputs_[trackId].gainDb != 6.5) return 54;
        main.mixer_.inputGainChanged(track, originalGain);
        if (!capture("OSTF_AUDIO_PITCH_DEMO_PNG")) return 23;
        main.trackDisplayMode_.setSelectedId(savedMode,juce::dontSendNotification); main.resized();
        auto& editor = main.audioEditor_;
        auto* pitchMode = dynamic_cast<juce::Button*>(editor.findChildWithID("audio-pitch-view"));
        if (!pitchMode || !pitchMode->getToggleState()) return 25;
        const auto image = editor.createComponentSnapshot(editor.getLocalBounds());
        const auto ruler = editor.recordRuler.getBounds();
        const auto bars = editor.recordRuler.visibleBars();
        const double bar = 1.0 + (clip->startTick + main.project_->ppq*2.5)/main.project_->ticksPerBar;
        const auto pos = juce::Point<float>(float(ruler.getX()+(bar-bars.getStart())*ruler.getWidth()/bars.getLength()),
                                            float(ruler.getBottom()+12));
        auto event = [&](int delta) {
            auto t = juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.translated(0,float(delta)),
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&editor,&editor,t,pos,t,1,delta!=0);
        };
        editor.mouseDown(event(0));
        editor.mouseDrag(event(-40)); editor.mouseUp(event(-40));
        const auto* changed = main.clipOn(*main.selectedTrack_);
        if (!changed || changed->timing.pitches.size()!=1 || changed->timing.pitches.front().semitones<=0) return 26;
        main.undoPianoEdit(false);
        auto* range=dynamic_cast<juce::ComboBox*>(editor.findChildWithID("audio-pitch-range"));
        if (!range || !range->isVisible()) return 30;
        range->setSelectedId(24,juce::sendNotificationSync);
        if (!editor.keyPressed(juce::KeyPress('A',juce::ModifierKeys::commandModifier,0))
            || !editor.keyPressed(juce::KeyPress(juce::KeyPress::upKey,juce::ModifierKeys::shiftModifier,0))) return 31;
        changed=main.clipOn(*main.selectedTrack_);
        if (!changed || changed->timing.pitches.size()!=4) return 32;
        for (const auto& pitch:changed->timing.pitches) if (pitch.semitones!=12) return 33;
        main.undoPianoEdit(false);

        // Exercise the actual resize handle and the same DSP and package reader as playback.
        range->setSelectedId(1,juce::sendNotificationSync);
        editor.createComponentSnapshot(editor.getLocalBounds());
        if (editor.noteBoxes.size()!=4) return 55;
        const auto note=editor.noteBoxes[1];
        const auto from=juce::Point<float>(float(note.bounds.getRight()-2),float(note.bounds.getCentreY()));
        const int dx=std::max(4,note.bounds.getWidth()/2);
        const auto dragEdge=[&](juce::Point<float> origin,juce::Point<float> finish) {
            const auto t=juce::Time::getCurrentTime();
            auto ev=[&](juce::Point<float> p,bool drag) {
                return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),p,
                    juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&editor,&editor,t,origin,t,1,drag);
            };
            editor.mouseDown(ev(origin,false)); editor.mouseDrag(ev(finish,true)); editor.mouseUp(ev(finish,true));
        };
        const auto empty=juce::Point<float>(float(ruler.getX()+5),float(note.bounds.getCentreY()));
        dragEdge(empty,empty);
        dragEdge(from,from.translated(float(dx),0));
        changed=main.clipOn(track);
        if (!changed->timing.preservePitch || changed->timing.timelinePhase(.5)<=.54 ||
            std::abs(changed->timing.timelinePhase(.75)-.75)>1.e-5) return 56;
        auto roundTrip=[&](bool exportFixture=false) -> std::unique_ptr<ostfstudio::OstfpPreview> {
            juce::MemoryOutputStream bytes;
            const auto saved=ostfstudio::writeOstfpPreview(*main.project_,*main.project_->savedMix,bytes);
            if (saved.failed()) { std::cerr<<saved.getErrorMessage()<<std::endl; return {}; }
            if (exportFixture) {
                auto path=juce::SystemStats::getEnvironmentVariable("OSTF_AUDIO_NOTE_ROUNDTRIP",{});
                if (path.isNotEmpty() && !juce::File(path).replaceWithData(bytes.getData(),bytes.getDataSize())) return {};
            }
            juce::MemoryInputStream in(bytes.getData(),bytes.getDataSize(),false);
            std::unique_ptr<ostfstudio::OstfpPreview> result;
            if (ostfstudio::readOstfpPreview(in,result).failed()) return {};
            return result;
        };
        auto loaded=roundTrip();
        if (!loaded || loaded->audio.back().timing!=changed->timing) return 57;
        ostfstudio::AudioRegionPlayback edited;
        if (edited.load(loaded->audio.back(),loaded->clock,48000,480000).failed()) return 58;
        const auto& samples=edited.source->samples;
        // After lengthening D4, the middle of its added time must still sound D4.
        const double sampleRate=edited.source->rate;
        const int centre=juce::roundToInt((.5+changed->timing.timelinePhase(.5))*.5*samples.getNumSamples());
        const int half=juce::roundToInt(sampleRate*.03125);
        int crossings=0;
        for (int n=centre-half+1;n<centre+half;++n)
            crossings+=samples.getSample(0,n-1)<=0 && samples.getSample(0,n)>0;
        const double hz=crossings*sampleRate/(2*half);
        if (std::abs(hz-juce::MidiMessage::getMidiNoteInHertz(62))>18) return 59;
        main.undoPianoEdit(false);
        editor.createComponentSnapshot(editor.getLocalBounds());
        if (!editor.separateNotes.isEnabled()) return 60;
        editor.separateNotes.onClick();
        if (main.project_->audio.size()!=7 || !main.project_->audio[2].muted) return 61;
        editor.createComponentSnapshot(editor.getLocalBounds());
        if (editor.noteBoxes.size()!=1) return 62;
        const auto independent=editor.noteBoxes.front();
        const auto left=juce::Point<float>(float(independent.bounds.getRight()-2),float(independent.bounds.getCentreY()));
        const auto neighbour=main.project_->audio[4];
        dragEdge(left,left.translated(float(dx),0));
        if (main.project_->audio[3].durationTicks<=neighbour.durationTicks ||
            main.project_->audio[4]!=neighbour) return 63;
        loaded=roundTrip();
        if (!loaded || loaded->audio.size()!=7 || !loaded->audio[2].muted ||
            loaded->audio[3].timing!=main.project_->audio[3].timing ||
            loaded->audio[3].durationTicks!=main.project_->audio[3].durationTicks ||
            loaded->audio[3].sha256!=loaded->audio[2].sha256) return 64;
        editor.createComponentSnapshot(editor.getLocalBounds());
        const auto root=editor.noteBoxes.front();
        const auto layer=juce::Point<float>(float(root.bounds.getX()+1),
            root.bounds.getCentreY()-3.f*editor.rowHeight());
        const auto t=juce::Time::getCurrentTime();
        editor.mouseDoubleClick(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),layer,
            juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&editor,&editor,t,layer,t,2,false));
        loaded=roundTrip(true);
        if (!loaded || loaded->audio.size()!=8) return 65;
        const auto& voice=loaded->audio.back();
        if (voice.startTick!=loaded->audio[3].startTick || voice.startFrame!=loaded->audio[3].startFrame ||
            voice.sha256!=loaded->audio[3].sha256 || voice.timing.pitches.size()!=1 ||
            voice.timing.pitches.front().semitones!=3) return 66;
        main.undoPianoEdit(false);
        main.undoPianoEdit(false);
        main.undoPianoEdit(false);
        return 0;
    }
    if (fixture.getFileNameWithoutExtension() == "blue-hour-waltz-shared-gm") {
        const auto track = size_t(main.project_->trackIds.indexOf("keys"));
        const auto label = main.performanceLane_.getText();
        if (main.selectedTrack_ != track || !label.startsWith("CC 11") || !main.controllerEditor_.isVisible()
            || main.controllerEditor_.points.size() != 24 || main.automationLanes_.at(track).empty()) return 15;
        const auto first = main.controllerEditor_.points.front();
        if (first.tick != 0 || juce::roundToInt(first.value * 127) != 66) return 16;
        const auto& icon=main.projectNotes_.openButton();
        auto* details=main.basics_.findChildWithID("song-details");
        if (icon.getButtonText()!=TRANS("Project memo") || !icon.isVisible() || icon.getParentComponent()!=&main.basics_
            || !details || details->getRight()>icon.getX() || icon.getY()!=details->getY()
            || main.statusLabel_.getRight()>main.systemUsage_.getX()
            || !main.menuBar_.getBounds().contains(main.systemUsage_.getBounds())
            || main.getWorkspace().getBottom()!=main.getHeight()-18) return 210;
        for (auto* item:main.menuBar_.getChildren()) if (item->getRight()>main.statusLabel_.getX()) return 211;
        if (!capture("OSTF_CC_DEMO_PNG")) return 17;
        const auto oldScroll=main.verticalScroll_.getCurrentRangeStart();
        main.verticalScroll_.setCurrentRangeStart(0,juce::sendNotificationSync);
        const bool hadTheory=main.theoryVisible_;
        if (!hadTheory) main.theoryButton_.onClick();
        main.resized();
        const auto degree=main.globalRows_[MainComponent::degreeRack];
        {
            using namespace ostfstudio;
            auto headerPoint=[&](size_t rack) {
                return timelineInput::valueBounds(main.globalRows_[rack].withWidth(main.trackHeaderWidth),8).getCentre();
            };
            if (main.beginTimelineInput(headerPoint(MainComponent::degreeRack))
                || main.beginTimelineInput(headerPoint(MainComponent::functionRack))) return 181;
            const auto point=headerPoint(main.rackIndex(TimelineLane::section));
            main.mouseDoubleClick(pointer(main,2).withNewPosition(point.toFloat()));
            if (!main.timelineInput_) {
                std::cerr<<"Missing section editor at "<<point.toString()<<" in "<<main.rowOverlay_.getBounds().toString()
                         <<" tick "<<main.cursorTick_<<" rack "<<int(main.globalRackAt(point).value_or(99))<<std::endl;
                return 182;
            }
            auto* input=dynamic_cast<juce::TextEditor*>(main.timelineInput_->findChildWithID("timeline-value"));
            if (!input || !main.timelineInput_->isVisible()) return 183;
            const auto old=input->getText();
            const auto tick=main.cursorTick_;
            input->setText("   ",false);
            input->onReturnKey();
            if (!main.timelineInput_->isVisible()) return 184;
            input->setText("Verse 99",false);
            main.cursorTick_=main.project_->durationTicks-1;
            input->onReturnKey();
            main.cursorTick_=tick;
            const auto section=[&] { return globalEventAt(juce::JSON::parse(main.project_->sourceScore.toString()),TimelineLane::section,tick)["name"].toString(); };
            if (main.timelineInput_->isVisible() || section()!="Verse 99") return 185;
            main.undoPianoEdit(false);
            if (section()!=old) return 186;
            auto accepts=[](TimelineLane lane,juce::String s) {
                juce::var obj(new juce::DynamicObject());
                return timelineInput::parse(lane,s,obj,"C").wasOk();
            };
            if (!accepts(TimelineLane::chord,"F#7") || accepts(TimelineLane::chord,"H7")
                || !accepts(TimelineLane::key,juce::String::fromUTF8("\xe3\x82\xa4\xe7\x9f\xad\xe8\xaa\xbf")) || !accepts(TimelineLane::key,"Am") || accepts(TimelineLane::key,"A bogus")
                || !accepts(TimelineLane::scale,juce::String::fromUTF8("\xe3\x83\x89\xe3\x83\xaa\xe3\x82\xa2\xe3\x83\xb3")) || !accepts(TimelineLane::scale,"Dorian") || accepts(TimelineLane::scale,"xyz")
                || accepts(TimelineLane::meter,"3/0") || accepts(TimelineLane::meter,"7/3") || !accepts(TimelineLane::meter,"7/8")
                || accepts(TimelineLane::tempo,"12.3.4") || accepts(TimelineLane::tempo,"0") || !accepts(TimelineLane::tempo,"128.5")
                || accepts(TimelineLane::none,"IV")) return 187;
        }
        if (degree.getHeight()<=main.timelineRowHeight() || main.globalRackAt(degree.getCentre())!=MainComponent::degreeRack
            || main.rowOverlay_.findChildWithID("lane-tools-scale")!=nullptr || !capture("OSTF_TIMELINE_PNG")) return 69;
        const auto scroll = main.arrangementScroll_.getCurrentRangeStart();
        main.arrangementScroll_.setCurrentRangeStart(scroll + 0.5, juce::sendNotificationSync);
        const auto scrolled = main.createComponentSnapshot(main.getLocalBounds());
        const auto edge = main.rowOverlay_.getX() + main.trackHeaderWidth;
        for (const auto* kind : {"section", "chord"}) {
            const auto hit = std::find_if(main.objectMemoHits_.begin(), main.objectMemoHits_.end(),
                [&](const auto& item) { return item.key[0] == kind; });
            if (!scrolled.isValid() || hit == main.objectMemoHits_.end() ||
                hit->bounds.getX() < edge || hit->bounds.getX() > edge + 4) return 231;
        }
        main.arrangementScroll_.setCurrentRangeStart(scroll, juce::sendNotificationSync);
        const auto chordRow = main.globalRows_[main.rackIndex(ostfstudio::TimelineLane::chord)];
        main.mouseDown(pointer(main,2).withNewPosition(juce::Point<int>(chordRow.getX()+main.trackHeaderWidth+28,chordRow.getCentreY())));
        if (main.globalEditor_.isVisible() || !main.pianoGrid_.isVisible() || !main.performanceLane_.isVisible() ||
            !main.pianoGrid_.editable || !main.pianoRuler_.isVisible() || !main.pianoVelocity_.isVisible() ||
            !main.pianoGrid_.lockedLength() || main.selectedTrack_ != main.project_->chordVoicingTrack ||
            !capture("OSTF_CHORD_ROLL_PNG")) return 208;
        {
            auto& roll = main.pianoGrid_;
            auto& height = main.globalSizes_[main.rackIndex(ostfstudio::TimelineLane::chord)];
            const int originalHeight = height.height();
            height.assignHeight(88);
            main.resized();
            if (!capture("OSTF_VOICING_PREVIEW_PNG")) return 210;
            height.assignHeight(originalHeight);
            main.resized();
            const auto firstChord = [&] {
                return juce::JSON::parse(main.project_->sourceScore.toString())["harmony"]["chords"][0].clone();
            };
            const auto before = firstChord();
            const auto fit = [&] { return main.globalFit(ostfstudio::TimelineLane::chord,0).percent(); };
            const int aggregate = fit();
            auto gesture = [&](juce::Component& control, juce::Point<float> start, float dx, float dy) {
                const auto now = juce::Time::getCurrentTime();
                auto event = [&](bool drag) {
                    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),drag ? start.translated(dx,dy) : start,
                        juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&control,&control,now,start,now,1,drag);
                };
                control.mouseDown(event(false));
                control.mouseDrag(event(true));
                control.mouseUp(event(true));
            };
            auto& vel = main.pianoVelocity_;
            if (roll.notes.size()<4 || roll.notes[0].id.isEmpty()) return 225;
            gesture(vel, {roll.box(roll.notes[0]).getX(), vel.getHeight()-1.f-62.f*(vel.getHeight()-3)/127.f},0,-10);
            const auto edited = firstChord();
            if (int(edited["voicing"]["velocities"][0]) <= int(before["voicing"]["velocities"][0]) ||
                edited["voicing"]["velocities"][1] != before["voicing"]["velocities"][1] ||
                edited["start"] != before["start"] || edited["duration"] != before["duration"] ||
                fit()!=aggregate) return 211;
            juce::MemoryOutputStream package;
            if (ostfstudio::writeOstfpPreview(*main.project_,main.sessionMix(),package).failed()) return 212;
            juce::MemoryInputStream saved(package.getData(),package.getDataSize(),false);
            std::unique_ptr<ostfstudio::OstfpPreview> reopened;
            if (ostfstudio::readOstfpPreview(saved,reopened).failed() ||
                juce::JSON::parse(reopened->sourceScore.toString())["harmony"]["chords"][0]["voicing"]["velocities"][0] !=
                    edited["voicing"]["velocities"][0]) return 213;
            main.undoPianoEdit(false);
            if (juce::JSON::toString(firstChord()) != juce::JSON::toString(before)) return 224;
            // Move the highest Dm7 voice up one semitone. Only its own score changes.
            const auto box = roll.box(roll.notes[3]);
            gesture(roll, box.getCentre(), 0, -float(roll.getHeight()) / roll.rowCount());
            if (int(firstChord()["voicing"]["pitches"][3]) != 70 || fit()!=aggregate ||
                main.theoryTracks_.at(*main.project_->chordVoicingTrack).at(0).chord.percent()!=75 ||
                main.regionFits_.at(*main.project_->chordVoicingTrack).chords.at(0).percent()!=75) return 226;
            main.undoPianoEdit(false);
            gesture(roll, {box.getRight()-1.f,box.getCentreY()},-12,0);
            if (roll.notes[3].startTick != 0 || roll.notes[3].endTick != juce::int64(before["duration"])) return 227;
            auto extra = roll.notes[3];
            extra.pitch = 73;
            extra.startTick = 10;
            extra.endTick = 11;
            roll.commit({{ostfstudio::NoteEdit::insert,extra}});
            if (firstChord()["voicing"]["pitches"].size()!=5 || roll.notes[4].endTick != juce::int64(before["duration"])) return 228;
            roll.commit({{ostfstudio::NoteEdit::erase,roll.notes[4]}});
            if (juce::JSON::toString(firstChord()) != juce::JSON::toString(before)) return 229;
        }
        auto& resize=main.globalSizes_[MainComponent::degreeRack];
        resize.mouseDown(pointer(resize,2));
        resize.mouseDrag(pointer(resize,40));
        const auto expanded=main.globalRows_[MainComponent::degreeRack];
        if (expanded.getHeight()!=degree.getHeight()+38 || main.globalRows_[MainComponent::functionRack].getY()!=expanded.getBottom()) return 80;
        const auto point=juce::Point<float>(float(expanded.getX()+main.trackHeaderWidth+12),float(expanded.getCentreY()));
        main.mouseDown(pointer(main,2).withNewPosition(point));
        if (main.pianoGrid_.isVisible() || !main.noNoteEditor() || !capture("OSTF_EXPANDED_PNG")) return 81;
        if (!main.details_ || main.details_->ticks.isEmpty()) return 87;
        if (main.displayedLane_!=MainComponent::degreeRack) return 88;
        auto* globalStack = main.inspectorView_.getViewedComponent();
        if (main.clipCard_.getParentComponent()!=globalStack || !main.clipCard_.isVisible() || globalStack->findChildWithID("inspector-tools") ||
            globalStack->findChildWithID("inspector-instrument") || globalStack->findChildWithID("inspector-fx") ||
            main.globalToolDropAt(expanded.getCentre())) return 209;
        main.inspectorNotes_.setMarkdown("Degree observations");
        if (main.laneMemos_.objects[{"global",{},"degree"}]!="Degree observations") return 207;
        resize.assignHeight(degree.getHeight());
        main.selectTrack(track);
        if (!hadTheory) main.theoryButton_.onClick();
        const auto hadOutputs=main.showOutputTracks_;
        main.showOutputTracks_=true;
        main.resized();
        main.verticalScroll_.setCurrentRangeStart(main.verticalScroll_.getMaximumRangeLimit(),juce::sendNotificationSync);
        const auto selectedOutput=main.mixer_.routing().outputAt(main.visibleOutputCount()-1);
        const auto outputPoint=main.outputRows_[selectedOutput].withWidth(100).getCentre().toFloat();
        main.mouseDown(pointer(main,2).withNewPosition(outputPoint));
        if (main.displayedOutput_!=selectedOutput || main.inspectedTrack_ || main.pianoGrid_.isVisible()
            || !main.outputFader_.isVisible() || !main.inspectorView_.getViewedComponent()->findChildWithID("inspector-fx")
            || !capture("OSTF_OUTPUT_PNG")) return 86;
        if (main.inspectorNotes_.markdown().isNotEmpty()) return 208;
        main.inspectorNotes_.setMarkdown("Monitor post FX");
        if (!main.inspectorMemoTarget_ || main.inspectorMemoTarget_->key[0]!="output") return 209;
        const auto original=main.outputFader_.getValue();
        main.outputFader_.setValue(original>-50?original-1:original+1,juce::sendNotificationSync);
        if (main.outputControls_[selectedOutput].volume.getValue()!=main.outputFader_.getValue()) return 90;
        main.outputFader_.setValue(original,juce::sendNotificationSync);
        main.selectTrack(track);
        for (size_t n=0;n<main.visibleOutputCount();++n) {
            auto& strip=main.outputControls_[main.mixer_.routing().outputAt(n)];
            if (strip.effects.button.getParentComponent()==&main.rowOverlay_ || !strip.meter.hasAnalyzerSpace() || strip.meter.getBounds().intersects(strip.volume.getBounds())) return 87;
        }
        main.showOutputTracks_=hadOutputs;
        main.resized();
        main.verticalScroll_.setCurrentRangeStart(oldScroll,juce::sendNotificationSync);
        auto* stack = main.inspectorView_.getViewedComponent();
        if (!stack || !main.inspectorView_.isVisible() || main.inspectedTrack_ != track
            || main.inspectorView_.getRight() > main.rowOverlay_.getX()
            || juce::Component::getCurrentlyModalComponent()) return 40;
        auto* instrument = stack->findChildWithID("inspector-instrument");
        auto& strip = *main.trackControls_[track];
        if (!instrument || strip.plugin.getParentComponent()!=instrument || strip.velocity.getParentComponent()!=&main.rowOverlay_
            || !strip.velocity.isVisible() || strip.velocity.getWidth()<60 || !strip.meter.isVisible()) return 50;
        const auto id = main.project_->trackIds[int(track)];
        main.midiOutputs_[id] = {"Test MIDI", "test-output"};
        main.resized();
        if (strip.polarity.isEnabled() || strip.meter.isVisible() || !strip.velocity.isVisible() || strip.velocity.getWidth()<main.trackHeaderWidth-25
            || !strip.midiOut.isVisible() || strip.editInstrument.isEnabled() || strip.choose.isEnabled()) return 51;
        strip.velocity.strike(97);
        if (!capture("OSTF_HARDWARE_MIDI_PNG")) return 52;
        strip.velocity.clear();
        main.midiOutputs_.erase(id);
        main.updatePresetLabel(track);
        main.resized();
        if (!strip.meter.isVisible() || strip.midiOut.isVisible()) return 53;
        auto* clip = stack->findChildWithID("clip-display");
        if (!clip || !strip.instrumentBrowser.isVisible() || !main.inspectorPolarity_.isEnabled()) return 54;
        auto* velocity = dynamic_cast<juce::Button*>(clip->findChildWithID("clip-display-Velocity"));
        auto* off = dynamic_cast<juce::Button*>(clip->findChildWithID("clip-display-Off"));
        if (!velocity || !off) return 55;
        const auto previousOverlay = main.midiOverlays_;
        velocity->onClick();
        if (!velocity->getToggleState() || off->getToggleState() || main.displayedMidiOverlay(track)!="Velocity") return 56;
        off->onClick();
        if (velocity->getToggleState() || !off->getToggleState()) return 57;
        main.midiOverlays_=previousOverlay;
        main.saveMidiRoutes();
        main.refreshClipDisplay(track);
        const auto before = main.mixer_.channel(track);
        main.inspectorMute_.onClick();
        main.inspectorSolo_.onClick();
        main.inspectorCue_.onClick();
        main.inspectorPolarity_.onClick();
        if (strip.mute.getToggleState()==before.muted || strip.solo.getToggleState()==before.soloed
            || strip.cue.getToggleState()==before.cue || main.mixer_.channel(track).invertPolarity==before.invertPolarity) return 58;
        main.mixer_.setMuted(track,before.muted);
        main.mixer_.setSoloed(track,before.soloed);
        main.mixer_.setCue(track,before.cue);
        if (!strip.polarity.isVisible() || !strip.polarity.isEnabled() || strip.polarity.getX()<strip.cue.getRight()
            || strip.polarity.getToggleState()==before.invertPolarity) return 61;
        strip.polarity.onClick();
        if (main.inspectorMute_.getToggleState()!=before.muted || main.inspectorSolo_.getToggleState()!=before.soloed
            || main.inspectorCue_.getToggleState()!=before.cue || main.inspectorPolarity_.getToggleState()!=before.invertPolarity) return 59;
        auto* panel = stack->findChildWithID("inspector-mixer");
        auto* fx = stack->findChildWithID("inspector-fx");
        auto* tools = stack->findChildWithID("inspector-tools");
        if (!panel || !fx || !tools || instrument->getBottom()>panel->getY() || !panel->isVisible() || !fx->isVisible() || !tools->isVisible()
            || panel->getBottom() > fx->getY() || fx->getBottom() > tools->getY()
            || tools->getBottom() > stack->getHeight()) return 40;
        auto* pan = dynamic_cast<juce::Slider*>(panel->findChildWithID("inspector-pan"));
        if (!pan || pan->getSliderStyle()!=juce::Slider::LinearHorizontal) return 60;
        juce::PluginDescription type;
        type.manufacturerName = "Example Audio";
        type.name = "Spring Echo";
        type.category = "Fx|Delay";
        if (!PluginPicker::matches(type, "example audio", "Delay", {"echo", "AUDIO"})
            || PluginPicker::matches(type, "Other", {}, {})
            || PluginPicker::matches(type, {}, "Del", {})
            || PluginPicker::matches(type, {}, {}, {"echo", "compressor"})) return 42;
        if (!panel || panel->getHeight()>285 || !findControl<juce::TextButton>(*panel,
                juce::String::fromUTF8(main.project_->trackLanes[track].label) + " module input")) return 40;
        const auto children=panel->getChildren();
        if (std::none_of(children.begin(),children.end(),[](const auto* item) {
                auto* slider=dynamic_cast<const juce::Slider*>(item);
                return slider && slider->getSliderStyle()==juce::Slider::LinearVertical;
            }) || !capture("OSTF_MIX_MODULE_PNG",panel)) return 41;
        if (main.performanceLane_.getText()!=label || !main.controllerEditor_.isVisible() ||
            main.controllerEditor_.points.empty() || main.pianoGrid_.lockedLength()) return 230;
        main.editPerformancePoint(first.id, 0, 42.0 / 127);
        if (juce::roundToInt(main.controllerEditor_.points.front().value * 127) != 42) return 18;
        juce::Array<juce::PluginDescription> catalog;
        for (int i=0; i<300; ++i) {
            auto copy = type;
            copy.name += " " + juce::String(i);
            copy.manufacturerName = i%2 ? "North" : "South";
            copy.category = i%3 ? "Fx|Delay" : "Fx|Reverb";
            catalog.add(copy);
        }
        juce::String chosen;
        PluginPicker picker(TRANS("Add effect"), std::move(catalog), [&](const auto& item){ chosen=item.name; });
        auto* search=findControl<juce::TextEditor>(picker, TRANS("Search plug-ins"));
        auto* maker=findControl<juce::ComboBox>(picker, TRANS("All manufacturers"));
        auto* category=findControl<juce::ComboBox>(picker, TRANS("All categories"));
        if (!search || !maker || !category) return 43;
        maker->setText("North", juce::sendNotificationSync);
        category->setText("Reverb", juce::sendNotificationSync);
        search->setText("echo 29",false);
        search->onTextChange();
        if (!capture("OSTF_PICKER_PNG",&picker)) return 44;
        search->onReturnKey();
        if (chosen!="Spring Echo 129") return 45;
        if (!main.inspectorTitle_.isVisible() || main.findChildWithID("inspector-rename")) return 62;

        // Exercise the same drag path with two saved FX references, without needing a vendor binary.
        for (size_t i=0; i<main.project_->sourceTrackCount(); ++i) {
            auto& chain = main.trackControls_[i]->effects;
            if (i==track || chain.loading || chain.slots.size()>6) continue;
            const auto start = chain.slots.size();
            chain.slots.emplace_back().id="test|A|1";
            chain.slots.emplace_back().id="test|B|2";
            main.selectTrack(i);
            auto* rack=main.inspectorView_.getViewedComponent()->findChildWithID("inspector-fx");
            if (!rack) return 46;
            auto* from=rack->findChildWithID("chain-handle-"+juce::String(int(start+1)));
            auto* to=rack->findChildWithID("chain-handle-"+juce::String(int(start+2)));
            if (!from || !to || !from->isEnabled()) return 47;
            const auto time=juce::Time::getCurrentTime();
            const auto drag=[&](float dy) {
                return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),{4.f,4.f+dy},
                    juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,from,from,time,{4.f,4.f},time,1,dy!=0);
            };
            rack->mouseDown(drag(0));
            const auto dy=float(to->getY()-from->getY());
            rack->mouseDrag(drag(dy)); rack->mouseUp(drag(dy));
            if (chain.slots[start].id!="test|B|2" || chain.slots[start+1].id!="test|A|1") return 48;
            chain.slots.resize(start);
            return 0;
        }
        return 49;
    }
    if (openingDemo) {
        if (main.selectedTrack_ != size_t(demoTrack) || main.takeLanes_.at(size_t(demoTrack)).rows != 2) return 9;
        const auto bottom = main.trackRows_.at(size_t(demoTrack)).getBottom() + TrackRowSize::grip + 2 * main.takeLaneHeight(size_t(demoTrack));
        if (bottom > main.rowOverlay_.getBottom() || bottom - 2 * main.takeLaneHeight(size_t(demoTrack)) < main.rowOverlay_.getY()) return 13;
        if (main.takeLaneHeight(size_t(demoTrack)) != main.trackRows_[size_t(demoTrack)].getHeight()+TrackRowSize::grip
            || !main.trackControls_[size_t(demoTrack)]->clipDisplay.isVisible()) return 34;
        auto& notebook=main.inspectorNotes_;
        auto* noteButton=dynamic_cast<juce::Button*>(main.findChildWithID("open-inspector-notes"));
        auto* preview=notebook.findChildWithID("inspector-notes-preview");
        if (!noteButton || !preview || !notebook.isVisible() || preview->isVisible()
            || main.inspectorTitle_.getRight()>noteButton->getX()
            || !main.inspectorTitle_.getBounds().contains(main.inspectorTitle_.getX(),noteButton->getBounds().getCentreY())) return 201;
        const auto switches=main.inspectorMute_.getBounds();
        const auto emptyView=main.inspectorView_.getBounds();
        noteButton->onClick();
        notebook.setMarkdown("**Intro**\n- [ ] Check timing");
        const MainComponent::ObjectMemoKey ownerKey{"track",main.project_->trackIds[demoTrack],"notes"};
        if (!preview->isVisible() || !noteButton->getToggleState() || !main.laneMemos_.objects.contains(ownerKey)
            || main.inspectorMute_.getBounds()!=switches || main.inspectorView_.getBounds()!=emptyView) return 202;
        auto* stack=main.inspectorView_.getViewedComponent();
        auto* tools=stack ? stack->findChildWithID("inspector-tools") : nullptr;
        if (!tools || notebook.getParentComponent()!=stack || notebook.getY()!=tools->getBottom()+5
            || notebook.getBottom()!=stack->getHeight()) return 212;
        main.inspectorView_.setViewPosition(0,stack->getHeight());
        if (main.inspectorView_.getViewArea().getBottom()<notebook.getBottom()
            || !capture("OSTF_OPENING_TAKES_PNG")) return 10;
        main.inspectorView_.setViewPosition(0,0);
        const auto alternative = main.project_->compChoices.at(1);
        const auto takeOwner=size_t(demoTrack);
        const auto beforeHeight=main.takeLaneHeight(takeOwner);
        auto& grip=*main.childSizes_.at({takeOwner,0});
        grip.mouseDown(pointer(grip,2));
        grip.mouseDrag(pointer(grip,12));
        if (main.takeLaneHeight(takeOwner)!=beforeHeight+10 || main.childHeight(takeOwner,1)!=beforeHeight) return 82;
        grip.assignHeight(beforeHeight);
        main.resized();
        main.selectChildClip({TRANS("Takes"),alternative.label,{},alternative.ticks,MainComponent::ChildKey{takeOwner,0},alternative});
        if (!main.showingChild_ || !main.clipEdit_.isVisible() || !main.details_->take) return 83;
        const MainComponent::MemoKey memoKey{alternative.track, alternative.group, alternative.comp};
        if (findControl<juce::TextEditor>(main,TRANS("Take notes"))) return 67;
        if (notebook.markdown().isNotEmpty() || preview->isVisible()) return 203;
        notebook.setMarkdown("Keep this voicing");
        if (!preview->isVisible() || main.laneMemos_.takes[memoKey]!="Keep this voicing") return 204;
        for (const auto& item:main.takeLanes_[takeOwner].choices) {
            if (!main.takeStrips_.at({takeOwner,item.row})->velocity.isVisible()) return 91;
            int peak=0;
            for (const auto& id:item.choice.outputClipIds)
                for (const auto& note:main.project_->compOutputNotes.at(id))
                    if (note.enabled) peak=std::max(peak,note.velocity.value_or(96));
            if (!peak || main.takeVelocity(takeOwner,item.row,item.choice.ticks.getStart(),item.choice.ticks.getEnd()-1)!=peak) return 92;
        }
        main.selectTrack(takeOwner);
        if (notebook.markdown()!="**Intro**\n- [ ] Check timing" || !preview->isVisible()) return 205;
        main.clipMemoVisible_=true;
        const auto shot = main.createComponentSnapshot(main.getLocalBounds());
        const auto clip = std::find_if(main.objectMemoHits_.begin(), main.objectMemoHits_.end(),
            [](const auto& hit) { return hit.key[0] == "clip"; });
        if (!shot.isValid() || clip == main.objectMemoHits_.end()) return 72;
        const auto clipKey = clip->key;
        const int clipTrack = main.project_->trackIds.indexOf(clipKey[1]);
        if (clipTrack < 0 || clip->bounds.getY() > main.trackRows_[size_t(clipTrack)].getY() + 20) return 78;
        main.openObjectMemo(clipKey, clip->title);
        main.objectMemoEditor_->setMarkdown("Check the timing.");
        const auto previousScroll = main.verticalScroll_.getCurrentRangeStart();
        main.verticalScroll_.setCurrentRangeStart(0, juce::dontSendNotification);
        main.resized();
        const auto global = main.createComponentSnapshot(main.getLocalBounds());
        const auto object = std::find_if(main.objectMemoHits_.begin(), main.objectMemoHits_.end(),
            [](const auto& hit) { return hit.key[0] == "chord"; });
        if (!global.isValid() || object == main.objectMemoHits_.end()) return 74;
        const auto objectKey = object->key;
        main.mouseDown(pointer(main,2).withNewPosition(object->bounds.getCentre()));
        if (main.activeObjectMemo_ != objectKey || !main.objectMemoEditor_) return 232;
        main.objectMemoEditor_->setMarkdown("**Try** a different voicing.");
        main.verticalScroll_.setCurrentRangeStart(previousScroll, juce::dontSendNotification);
        main.resized();
        main.projectNotes_.setMarkdown("Chorus arrangement");
        if (notebook.markdown()==main.projectNotes_.markdown()) return 206;
        main.showTakeLanes_ = false;
        main.resized();
        if (main.takeLanes_[size_t(demoTrack)].rows) return 68;
        auto originalMix = main.sessionMix();
        juce::MemoryOutputStream written;
        if (ostfstudio::writeOstfpPreview(*main.project_, originalMix, written).failed()) return 69;
        juce::MemoryInputStream input(written.getData(), written.getDataSize(), false);
        std::unique_ptr<ostfstudio::OstfpPreview> reopened;
        const auto read = ostfstudio::readOstfpPreview(input, reopened);
        if (read.failed()) { std::cerr << "Read take memo project: " << read.getErrorMessage() << '\n'; return 70; }
        if (!reopened->savedMix || reopened->savedMix->memos != originalMix.memos ||
            reopened->savedMix->memos.song != "Chorus arrangement" ||
            reopened->savedMix->memos.objects[ownerKey] != "**Intro**\n- [ ] Check timing" ||
            reopened->savedMix->memos.takes[memoKey] != "Keep this voicing" ||
            reopened->savedMix->memos.objects[objectKey] != "**Try** a different voicing." ||
            reopened->savedMix->memos.objects[clipKey] != "Check the timing.") {
            std::cerr << "Memo round trip, saved song: " << originalMix.memos.song
                      << ", take count: " << originalMix.memos.takes.size() << '\n';
            return 70;
        }
        main.showTakeLanes_ = true;
        main.resized();
        main.locateTransport(alternative.ticks.getStart());
        main.refreshTakeTargets();
        auto& strip=*main.takeStrips_.at({takeOwner,1});
        if (!strip.target || strip.target->group!=alternative.group || strip.target->comp!=alternative.comp
            || !strip.adopt.isEnabled() || strip.meter.getHeight()<20) return 84;
        // Exercise a second section occupying the same take row, including the exact boundary.
        auto later=alternative;
        later.group+="-next";
        later.ticks={alternative.ticks.getEnd(),alternative.ticks.getEnd()+alternative.ticks.getLength()};
        auto& layout=main.takeLanes_[takeOwner].choices;
        layout.insert(layout.begin(),{later,1});
        const auto previousTick=main.cursorTick_;
        main.cursorTick_=later.ticks.getStart();
        main.refreshTakeTargets();
        if (!strip.target || strip.target->group!=later.group) return 88;
        main.cursorTick_=previousTick;
        main.refreshTakeTargets();
        layout.erase(layout.begin());
        if (!strip.target || strip.target->group!=alternative.group) return 89;
        const auto beforeChoices=main.project_->compChoices;
        strip.adopt.onClick();
        for (const auto& prior:beforeChoices) {
            if (prior.group==alternative.group) continue;
            const auto& choices=main.project_->compChoices;
            if (std::none_of(choices.begin(),choices.end(),[&](const auto& c){
                return c.track==prior.track && c.group==prior.group && c.comp==prior.comp && c.active==prior.active;
            })) return 85;
        }
        if (main.sessionMix().memos.takes.at(memoKey) != "Keep this voicing") return 71;
        const auto& lanes = main.takeLanes_.at(size_t(demoTrack));
        if (!main.project_->compChoices.at(1).active || lanes.rows != 2 || !lanes.choices.front().choice.active
            || lanes.choices.front().choice.comp != alternative.comp) return 19;
        for (const auto& lane : lanes.choices) {
            if (lane.choice.outputClipIds.isEmpty() || main.project_->compOutputNotes.at(lane.choice.outputClipIds[0]).empty()) return 24;
        }
        main.undoPianoEdit(false);
        if (!main.project_->compChoices.front().active) return 20;
        if (guitarDemo) {
            main.selectedGlobal_ = ostfstudio::TimelineLane::chord;
            main.selectedGlobalTick_ = 0;
            const auto boundary = main.nextGlobalBoundary();
            const auto score = main.project_->sourceScore.toString();
            main.editGlobalBoundary(false);
            if (!boundary || !main.boundarySelected_ || main.selectedGlobalTick_!=*boundary ||
                main.project_->sourceScore.toString()!=score) return 55;
            juce::PopupMenu::dismissAllActiveMenus();
            main.selectedGlobal_.reset(); main.boundarySelected_=false;
            const auto track=size_t(demoTrack);
            auto& slots=main.toolChain(track).toolSlots;
            const auto first=slots.size();
            main.restoreTools(track,juce::JSON::parse(R"([{"class":"test-a","name":"First"},{"class":"test-b","name":"Second"}])"));
            main.showToolMenu(track);
            auto* panel=main.inspectorView_.getViewedComponent()->findChildWithID("inspector-tools");
            if (!panel) return 35;
            auto* from=panel->findChildWithID("chain-handle-"+juce::String(int(first+1)));
            auto* to=panel->findChildWithID("chain-handle-"+juce::String(int(first+2)));
            if (!from || !to) return 36;
            const auto time=juce::Time::getCurrentTime();
            auto drag=[&](float dy) {
                return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),{4.f,4.f+dy},
                    juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,from,from,time,{4.f,4.f},time,1,dy!=0);
            };
            panel->mouseDown(drag(0));
            const auto dy=float(to->getY()-from->getY());
            panel->mouseDrag(drag(dy)); panel->mouseUp(drag(dy));
            if (slots[first]->key!="test-b") return 37;
            auto* bypass=dynamic_cast<juce::Button*>(panel->findChildWithID("chain-bypass-"+juce::String(int(first+1))));
            if (!bypass || !bypass->onClick) return 38;
            bypass->onClick();
            const auto saved=main.saveTools(track);
            if (saved[int(first)]["class"]!="test-b" || bool(saved[int(first)]["enabled"])) return 39;
            slots.resize(first);
        }
    }
    main.setWorkspaceMode(MainComponent::WorkspaceMode::live);
    if (openingDemo) {
        const auto firstTake = main.liveMatrix_.takeCaption(demoTrack,0);
        if (firstTake.badge != "T1/2" || firstTake.name != (guitarDemo ? "Original riff" : "Warm chords")) return 11;
        const auto& alternate = main.project_->compChoices.at(1);
        main.auditionComps_[alternate.group] = alternate.comp;
        if (main.liveMatrix_.takeCaption(demoTrack,0).badge != "T2/2") return 12;
        main.auditionComps_.erase(alternate.group);
        if (!capture("OSTF_TAKE_DEMO_SESSION_PNG")) return 14;
    }
    main.setVisible(true);
    if (main.live_.sections.size()<3 || !main.liveMatrix_.isVisible()) return 2;
    const auto tick=main.cursorTick_;
    auto& matrix=main.liveMatrix_;
    matrix.launchRow(1);
    matrix.launchRow(0);
    matrix.launchRow(1);
    if (main.cursorTick_!=tick || main.transportActive_ || main.stagedCues_.size()!=3 || !matrix.isQueued(0)
        || main.stagedCues_[0].serial==main.stagedCues_[2].serial || main.stagedCues_[0].takes.empty()) return 3;
    const auto& first=main.live_.sections[1];
    const auto chord=main.project_->contextAt(ostfstudio::TimelineLane::chord,first.ticks.getStart());
    if (chord.isEmpty() || !main.liveGuide_.getDescription().contains(first.name+" / "+chord+" / ")) return 4;
    matrix.toggleCellLoop(0,1);
    if (!matrix.cellLoops(0,1) || matrix.cellLoops(0,0)) return 5;
    main.performer_.onClick();
    if (!main.liveGuide_.isVisible() || matrix.isVisible() || main.liveGuide_.getHeight()<150) return 6;
    main.performer_.onClick();
    if (!matrix.isVisible() || main.liveGuide_.getHeight()<20) return 7;
    if (!capture("OSTF_LIVE_MATRIX_PNG")) return 8;
    return 0;
}

class ProjectNotesProbe final : public juce::Timer {
public:
    ProjectNotesProbe(const juce::File& compact, const juce::File& expanded, std::function<void(int)> complete)
        : compact_(compact), expanded_(expanded), complete_(std::move(complete)), studio_(&audio_) {
        studio_.setBounds(-10000, -10000, 1440, 900);
        studio_.newProject();
        studio_.resized();
        // Mount the retained notebook component only in its standalone test.
        studio_.projectNotes_.setBounds(0,0,450,240);
        studio_.projectNotes_.setVisible(true);
        startTimer(45);
    }

private:
    static bool capture(const juce::File& path, juce::Component& component) {
        if (path == juce::File{}) return true;
        juce::MemoryOutputStream bytes;
        return juce::PNGImageFormat().writeImageToStream(component.createComponentSnapshot(component.getLocalBounds()), bytes)
            && path.replaceWithData(bytes.getData(), bytes.getDataSize());
    }

    static void click(juce::ToggleButton& button) {
        button.setToggleState(!button.getToggleState(), juce::dontSendNotification);
        button.onClick();
    }

    juce::ToggleButton* firstTask(juce::Component& component) const {
        return descendant<juce::ToggleButton>(component);
    }

    int next() {
        auto& pane = studio_.projectNotes_;
        const auto editorId = "project-notes-source";
        switch (step_++) {
            case 0: {
                if (!pane.isVisible() || descendant<juce::TextEditor>(pane)) return 1;
                using namespace ostfstudio::note_file;
                const juce::TemporaryFile markdown{".md"}, plain{".txt"};
                juce::String fileText;
                const auto japanese = juce::String::fromUTF8("\xe3\x83\xa1\xe3\x83\xa2");
                if (!write(markdown.getFile(), "# " + japanese + "\n" + original_)
                    || read(markdown.getFile(), fileText) != ReadResult::ok
                    || fileText != "# " + japanese + "\n" + original_) return 15;
                const unsigned char utf16[] = {0xff, 0xfe, 0xe1, 0x30, 0xe2, 0x30};
                if (!plain.getFile().replaceWithData(utf16, sizeof utf16)
                    || read(plain.getFile(), fileText) != ReadResult::ok || fileText != japanese) return 16;
                if (!write(plain.getFile(), {}) || read(plain.getFile(), fileText) != ReadResult::ok
                    || fileText.isNotEmpty()) return 17;
                pane.setMarkdown(original_);
                auto* task = firstTask(pane);
                auto* open = dynamic_cast<juce::Button*>(studio_.basics_.findChildWithID("open-project-notes"));
                if (!task || !open || !task->isEnabled() || task->getToggleState()) return 2;
                if (!capture(compact_, pane)) return 3;
                click(*task);
                return -1;
            }
            case 1: {
                if (pane.markdown() != checked_ || studio_.sessionMix().memos.song != checked_) {
                    std::cerr << "Compact task source: " << pane.markdown() << "\nSaved memo: "
                              << studio_.sessionMix().memos.song << '\n';
                    return 4;
                }
                auto* open = dynamic_cast<juce::Button*>(studio_.basics_.findChildWithID("open-project-notes"));
                auto view=studio_.getMenuForIndex(1,{});
                int command=0;
                for (juce::PopupMenu::MenuItemIterator it(view);it.next();)
                    if (it.getItem().text==TRANS("Project notes") && it.getItem().isEnabled) command=it.getItem().itemID;
                if (!command || !open || !open->isVisible() || !open->isEnabled() || !open->getToggleState()
                    || !studio_.basics_.getLocalBounds().contains(open->getBounds())) return 21;
                const bool clips=studio_.clipMemoVisible_;
                open->onClick();
                if (studio_.clipMemoVisible_!=clips || open->getButtonText()!=TRANS("Project memo")) return 22;
                auto& desktop = juce::Desktop::getInstance();
                for (int i = 0; i < desktop.getNumComponents(); ++i) {
                    auto* window = dynamic_cast<juce::DocumentWindow*>(desktop.getComponent(i));
                    if (!window || window->getName() != TRANS("Project notes")) continue;
                    expandedContent_ = window->getContentComponent();
                    break;
                }
                auto* source = expandedContent_
                    ? dynamic_cast<juce::TextEditor*>(expandedContent_->findChildWithID(editorId)) : nullptr;
                if (!source || source->isReadOnly() || source->getText() != checked_) return 5;
                auto* preview = expandedContent_->findChildWithID("project-notes-expanded-preview");
                const auto* stats = dynamic_cast<juce::Label*>(expandedContent_->findChildWithID("project-notes-statistics"));
                if (!stats || !stats->getText().contains(juce::String(source->getText().length()) + " " + TRANS("characters"))
                    || !expandedContent_->findChildWithID("project-notes-menu")
                    || !expandedContent_->findChildWithID("project-notes-outline")) return 18;
                auto* task = preview ? firstTask(*preview) : nullptr;
                if (!task || !task->getToggleState() || !capture(expanded_, *expandedContent_)) return 6;
                return -1;
            }
            case 2: {
                auto* preview = expandedContent_->findChildWithID("project-notes-expanded-preview");
                auto* scroll = descendant<juce::Viewport>(*preview);
                auto* page = scroll ? scroll->getViewedComponent() : nullptr;
                if (!page) return 19;
                juce::Button* jump = nullptr;
                std::set<juce::String> linkNames;
                for (auto* component : page->getChildren()) {
                    if (component->getComponentID() != "project-note-link") continue;
                    linkNames.insert(component->getTitle());
                    if (component->getTitle() == "Jump to ending") jump = dynamic_cast<juce::Button*>(component);
                }
                if (!jump || !linkNames.contains("Project website") || !linkNames.contains("Reference")
                    || !linkNames.contains("https://example.com/automatic")) return 20;
                jump->onClick();
                if (scroll->getViewPositionY() <= 0) {
                    std::cerr << "Anchor jump: viewport " << scroll->getHeight() << ", page " << page->getHeight()
                              << ", " << jump->getTooltip() << '\n';
                    for (auto* component : page->getChildren())
                        if (component->getTitle().contains("Ending"))
                            std::cerr << component->getTitle() << " at " << component->getY() << '\n';
                    return 25;
                }
                return -1;
            }
            case 3: {
                auto* preview = expandedContent_->findChildWithID("project-notes-expanded-preview");
                auto* source = expandedContent_->findChildWithID(editorId);
                auto* task = firstTask(*preview);
                auto* window = dynamic_cast<juce::DocumentWindow*>(expandedContent_->getTopLevelComponent());
                if (!window || window->getConstrainer()->getMaximumWidth() <= 1800) return 21;
                auto* previewViewport = descendant<juce::Viewport>(*preview);
                if (previewViewport->getViewPositionY() <= 0) return 22;
                auto* sourceViewport = descendant<juce::Viewport>(*source);
                sourceViewport->setViewPosition(0, 120);
                sourcePosition_ = sourceViewport->getViewPosition();
                previewPosition_ = previewViewport->getViewPosition();
                if (!task || sourcePosition_.y <= 0) return 24;
                click(*task);
                return -1;
            }
            case 4: {
                auto* source = dynamic_cast<juce::TextEditor*>(expandedContent_->findChildWithID(editorId));
                if (source->getText() != original_ || pane.markdown() != original_) return 7;
                auto* preview = expandedContent_->findChildWithID("project-notes-expanded-preview");
                if (descendant<juce::Viewport>(*preview)->getViewPosition() != previewPosition_
                    || descendant<juce::Viewport>(*source)->getViewPosition() != sourcePosition_) return 23;
                auto findControl = [this](const char* id) { return expandedContent_->findChildWithID(id); };
                auto* find = dynamic_cast<juce::Button*>(findControl("project-notes-find"));
                auto* query = dynamic_cast<juce::TextEditor*>(findControl("project-notes-find-text"));
                auto* replacement = dynamic_cast<juce::TextEditor*>(findControl("project-notes-replacement"));
                auto* replaceAll = dynamic_cast<juce::Button*>(findControl("project-notes-replace-all"));
                if (!find || !query || !replacement || !replaceAll) return 13;
                find->setToggleState(true, juce::dontSendNotification);
                find->onClick();
                query->setText("vocal double", false);
                replacement->setText("lead vocal", false);
                replaceAll->onClick();
                if (!source->getText().contains("Check the lead vocal")) return 14;
                find->setToggleState(false, juce::dontSendNotification);
                find->onClick();
                source->setText(edited_, true);
                return -1;
            }
            case 5: {
                if (pane.markdown() != edited_ || studio_.sessionMix().memos.song != edited_) {
                    // TextEditor reports source edits on the message queue.
                    if (++editorWait_ < 20) { --step_; return -1; }
                    std::cerr << "Edited memo source: " << pane.markdown() << '\n';
                    return 8;
                }
                juce::MemoryOutputStream bytes;
                if (ostfstudio::writeOstfpPreview(*studio_.project_, studio_.sessionMix(), bytes).failed()) return 9;
                juce::MemoryInputStream input(bytes.getData(), bytes.getDataSize(), false);
                std::unique_ptr<ostfstudio::OstfpPreview> reopened;
                if (ostfstudio::readOstfpPreview(input, reopened).failed() || !reopened->savedMix
                    || reopened->savedMix->memos.song != edited_) return 10;
                pane.loadDocument(original_, false);
                auto* task = firstTask(pane);
                return task && !task->isEnabled() && !expandedContent_ ? 0 : 11;
            }
        }
        return 12;
    }

    void timerCallback() override {
        const auto result = next();
        if (result < 0) return;
        stopTimer();
        complete_(result);
    }

    const juce::String original_ = R"NOTE(# Chorus TODO
- [ ] Check the vocal double
- [x] Print the drum edit

## Arrangement notes
> Let the piano carry the pickup.
- Keep the **bass** open in bar 12.
- Try `Dm9` at the turnaround.
- [Project website](https://example.com "Website") / [Reference][ref] / [Jump to ending](#ending)
- https://example.com/automatic

[ref]: https://example.com/reference "Reference title"

| Track | Next edit |
| --- | --- |
| Lead \| Double | Balance the chorus |
| Drums | Print the edit |

```
- [ ] Example task in a code block
```)NOTE" + juce::String::repeatedString("\n- Listen through the transition.", 45) + "\n\n## Ending\n- Last chorus";
    const juce::String checked_ = original_.replaceSection(original_.indexOf("[ ]") + 1, 1, "x");
    const juce::String edited_ = original_ + R"NOTE(

1. [ ] Compare the final take)NOTE";
    const juce::File compact_, expanded_;
    std::function<void(int)> complete_;
    ostfstudio::HostAudio audio_;
    MainComponent studio_;
    juce::Component::SafePointer<juce::Component> expandedContent_;
    juce::Point<int> previewPosition_, sourcePosition_;
    int step_ = 0;
    int editorWait_ = 0;
};

std::unique_ptr<juce::Timer> startProjectNotesCheck(const juce::File& compact, const juce::File& expanded,
                                                  std::function<void(int)> complete) {
    return std::make_unique<ProjectNotesProbe>(compact, expanded, std::move(complete));
}

int checkClapBrowserScan(const juce::File& fixture) {
    const auto token = juce::Uuid().toString();
    const juce::TemporaryFile temporary;
    const auto directory = temporary.getFile();
    const juce::ScopeGuard cleanup{[&] { directory.deleteRecursively(); }};
    if (const auto result = PluginBrowser::runScanWorker(token, fixture.getFullPathName(), directory))
        return result;
    juce::KnownPluginList list;
    const auto saved = juce::XmlDocument::parse(directory.getChildFile("vst3-cache.xml"));
    if (!saved) return 4;
    list.recreateFromXml(*saved);
    const auto types = list.getTypes();
    if (types.size() != 1 || types[0].pluginFormatName != "CLAP"
        || types[0].fileOrIdentifier != fixture.getFullPathName()
        || types[0].name.isEmpty() || types[0].isInstrument) return 5;
    const auto custom = directory.getChildFile("Custom plug-ins");
    if (custom.createDirectory().failed()) return 6;
    const auto copy = custom.getChildFile(fixture.getFileName());
    if (!(fixture.isDirectory() ? fixture.copyDirectoryTo(copy) : fixture.copyFileTo(copy))) return 6;
    const auto package = custom.getChildFile("org.example.scan-test/1.2.0");
    const auto descriptor = package.getChildFile("ostf-tool.json");
    if (package.createDirectory().failed() || !package.getChildFile("tool.exe").replaceWithText("not a runnable program")
        || !descriptor.replaceWithText(R"({
            "manifestVersion":1,"toolId":"org.example.scan-test","version":"1.2.0","displayName":"Scanner test",
            "capabilities":{"revisions":[1],"operations":[{"operation":"edit-scale","target":"harmony-range","requiredHostFeatures":[]}]},
            "settingsSchemas":[],"entryPoints":[{"os":"windows","arch":"x86_64","transport":"framed-json-stdio-v1","executable":"tool.exe"}]
        })")) return 26;
    const auto invalidPackage = custom.getChildFile("org.example.scan-test/2.0.0");
    if (invalidPackage.createDirectory().failed()
        || !descriptor.copyFileTo(invalidPackage.getChildFile(descriptor.getFileName()))) return 27;
    const auto duplicate = custom.getChildFile("org.example.scan-test/3.0.0");
    const auto repeatedName = descriptor.loadFileAsString().replace("1.2.0", "3.0.0")
        .replace("\"displayName\":", "\"displayName\":\"Duplicate\",\"displayName\":");
    if (duplicate.createDirectory().failed()
        || !duplicate.getChildFile(descriptor.getFileName()).replaceWithText(repeatedName)) return 29;
    const auto customCache = directory.getChildFile("custom-scan");
    if (customCache.createDirectory().failed()) return 7;
    juce::XmlElement folders("scan-folders");
    folders.setAttribute("defaults", false);
    folders.createNewChildElement("folder")->setAttribute("path", custom.getFullPathName());
    if (!folders.writeTo(customCache.getChildFile("scan-folders.xml"))) return 7;
    if (const int result = PluginBrowser::runScanWorker(token, {}, customCache)) return 10 + result;
    const auto customSaved = juce::XmlDocument::parse(customCache.getChildFile("vst3-cache.xml"));
    if (!customSaved) return 8;
    juce::KnownPluginList customList;
    customList.recreateFromXml(*customSaved);
    if (customList.getTypes().size() != 1 || customList.getTypes()[0].fileOrIdentifier != copy.getFullPathName()) return 9;
    const auto scopedCache = directory.getChildFile("selected-folder-scan");
    if (const int result = PluginBrowser::runScanWorker(token, "--folder=" + custom.getFullPathName(), scopedCache))
        return 20 + result;
    const auto scopedSaved = juce::XmlDocument::parse(scopedCache.getChildFile("vst3-cache.xml"));
    if (!scopedSaved) return 24;
    juce::KnownPluginList scopedList;
    scopedList.recreateFromXml(*scopedSaved);
    if (scopedList.getTypes().size() != 1 || scopedList.getTypes()[0].fileOrIdentifier != copy.getFullPathName()) return 25;
    for (const auto& cache : {customCache, scopedCache}) {
        const auto inventory = juce::XmlDocument::parse(cache.getChildFile("ostf-tools-discovery.xml"));
        if (!inventory || inventory->getNumChildElements() != 1
            || inventory->getFirstChildElement()->getStringAttribute("path") != descriptor.getFullPathName()) return 28;
    }
    return 0;
}

int checkNativeTools() {
    using namespace ostfstudio::tools;
    ostfstudio::HostAudio audio;
    auto studio = std::make_unique<MainComponent>(&audio);
    studio->setBounds(-10000, -10000, 1440, 900);
    studio->newProject();
    studio->editTracks(ostfstudio::TrackKind::pitched);
    studio->selectTrack(0);
    auto& browser = studio->ensurePluginBrowser();
    for (const auto& entry : nativeTools) {
        const auto description = nativeToolDescription(entry);
        const auto found = browser.find(description.createIdentifierString());
        if (!found || found->pluginFormatName != nativeToolFormat) return 1;
        studio->addTool(0, *found);
        const auto& slots = studio->toolChain(0).toolSlots;
        if (slots.empty()) return 2;
        const auto& slot = slots.back();
        if (slot->key != "ostf-tool:" + juce::String(entry.id) || !slot->native || slot->plugin || !slot->editor) return 3;
        slot->editor->setVisible(false);
    }
    const auto saved = studio->saveTools(0);
    if (saved.size() != int(std::size(nativeTools))) return 4;
    studio->toolChain(0).toolSlots.clear();
    studio->restoreTools(0, saved);
    auto& split = *studio->toolChain(0).toolSlots.front();
    studio->openTool(0, split);
    if (!split.native || !split.editor || split.plugin || split.key != "ostf-tool:note-split") return 5;

    studio->applyNoteGesture({{ostfstudio::NoteEdit::insert, {0, studio->project_->ppq, 60, 83}}});
    auto& grid = studio->pianoGrid_;
    if (grid.notes.size() != 1) return 6;
    grid.selection = {grid.notes.front().id};
    const auto original = studio->project_->sourceScore;
    const auto snapshot = split.sectionRequest(toolObject({{"action","read"},{"section","selected"}}));
    const auto* notes = snapshot["notes"].getArray();
    if (!notes || notes->size() != 1) return 7;
    const auto intervals = ostfstudio::sdkSplitIntervals(*notes);
    auto& nativeSplit = static_cast<NativeTool&>(*split.native);
    std::string request, proposal;
    if (ostfstudio::sdktool::encodeRequest(nativeSplit.descriptor(), "split-notes", "note-selection",
            juce::JSON::toString(intervals, true).toStdString(), request).failed()
        || nativeSplit.propose(request, proposal).failed()) return 7;
    const auto reply = split.sectionRequest(toolObject({{"action","split"},{"section","selected"},
        {"stamp",snapshot["stamp"]},{"editRevision",snapshot["editRevision"]},
        {"proposal",juce::String::fromUTF8(proposal.data(), int(proposal.size()))}}));
    if (!bool(reply["ok"]) || grid.notes.size() < 2) return 8;
    studio->undoPianoEdit(false);
    if (studio->project_->sourceScore != original) return 9;

    for (const auto& slot : studio->toolChain(0).toolSlots) {
        if (!slot->key.startsWith("ostf-tool:velocity-")) continue;
        studio->openTool(0, *slot);
        if (!slot->native || slot->plugin || !slot->sectionRequest) return 10;
        grid.selection = {grid.notes.front().id};
        const auto velocity = slot->sectionRequest(toolObject({{"action","previewVelocityProposal"}}));
        if (velocity.hasProperty("error") || !velocity.hasProperty("stamp")
            || studio->project_->sourceScore != original) return 11;
    }
    const auto& guideSlots = studio->toolChain(0).toolSlots;
    const auto guideSlot = std::find_if(guideSlots.begin(), guideSlots.end(), [](const auto& slot) {
        return slot->key == "ostf-tool:scale-guide";
    });
    const auto cagedSlot = std::find_if(guideSlots.begin(), guideSlots.end(), [](const auto& slot) {
        return slot->key == "ostf-tool:caged-guide";
    });
    const auto voicingSlot = std::find_if(guideSlots.begin(), guideSlots.end(), [](const auto& slot) {
        return slot->key == "ostf-tool:chord-voicing-guide";
    });
    if (guideSlot == guideSlots.end() || cagedSlot == guideSlots.end() || voicingSlot == guideSlots.end()) return 24;
    auto& guide = **guideSlot;
    auto& caged = **cagedSlot;
    auto& voicing = **voicingSlot;
    studio->openTool(0, voicing);
    if (!voicing.learning || !voicing.editor || !voicing.sectionRequest) return 30;
    if (!voicing.sectionRequest(toolObject({{"action","read"}})).hasProperty("error")) return 31;
    studio->openTool(0, caged);
    if (!caged.learning || !caged.editor || !caged.sectionRequest) return 25;
    if (!caged.sectionRequest(toolObject({{"action","read"}})).hasProperty("error")) return 26;
    studio->openTool(0, guide);
    if (guide.key != "ostf-tool:scale-guide" || !guide.learning || !guide.sectionRequest) return 12;
    const auto context = guide.sectionRequest(toolObject({{"action","guideContext"}}));
    if (!context.hasProperty("ready") || bool(context["ready"])) return 13;
    const auto audioUnavailable = guide.sectionRequest(toolObject({{"action","guideListen"}}));
    const auto editRejected = guide.sectionRequest(toolObject({{"action","read"}}));
    if (!audioUnavailable.hasProperty("error") || !editRejected.hasProperty("error")
        || studio->project_->sourceScore != original) return 14;
    for (const auto* learning : {&guide, &caged, &voicing}) {
        studio->sessionEdited_ = false;
        const auto revision = studio->historyRevision_;
        if (!bool(learning->sectionRequest(toolObject({{"action","settingsChanged"}}))["ok"])
            || !studio->sessionEdited_ || studio->historyRevision_ != revision
            || studio->project_->sourceScore != original) return 35;
    }

    const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    const auto synth = executable.getSiblingFile("OSTF Studio Effects").getChildFile("OSTF FM Synth.vst3");
    if (!synth.exists()) return 0;
    juce::OwnedArray<juce::PluginDescription> types;
    studio->pluginFormats_.getFormat(0)->findAllTypesForFile(types,synth.getFullPathName());
    if (types.size() != 1) return 15;
    auto& track = *studio->trackControls_[0];
    juce::String error;
    track.instance = studio->pluginFormats_.createPluginInstance(*types[0],audio.rate,audio.block,error);
    if (!track.instance) return 16;
    track.playableInstrument = true;
    const auto listen = [&](juce::String json) { return guide.sectionRequest(juce::JSON::parse(json)); };
    if (!bool(listen(R"({"action":"guideContext"})")["ready"])) return 17;
    track.instrumentPower.toggle();
    if (bool(listen(R"({"action":"guideContext"})")["ready"])) return 22;
    track.instrumentPower.toggle();
    if (!listen(R"({"action":"guideListen","notes":[[128,0,300]]})").hasProperty("error")) return 18;
    const auto cursor = studio->cursorTick_;
    const auto revision = studio->historyRevision_;
    const auto result = listen(R"({"action":"guideListen","notes":[[60,0,700],[64,0,700],[67,0,700]]})");
    if (!bool(result["ok"])) { std::cerr << result["error"].toString(); return 19; }
    if (studio->cellPlayers_.size() != 1
        || studio->cellPlayers_.begin()->second->score->pitchedNotes[0].size() != 3) return 23;
    juce::AudioBuffer<float> preview(2,8192);
    audio.render(preview,{},audio.rate);
    if (preview.getMagnitude(0,preview.getNumSamples()) <= 1.e-6f) return 20;
    track.instrumentPower.toggle();
    if (bool(listen(R"({"action":"guideContext"})")["ready"]) || !studio->cellPlayers_.empty()) return 36;
    track.instrumentPower.toggle();
    if (!bool(listen(R"({"action":"stop"})")["ok"]) || !studio->cellPlayers_.empty()
        || studio->project_->sourceScore != original || studio->cursorTick_ != cursor
        || studio->historyRevision_ != revision) return 21;
    const auto chord = caged.sectionRequest(juce::JSON::parse(
        R"({"action":"guideListen","notes":[[48,0,700],[52,0,700],[55,0,700],[60,0,700],[64,0,700]]})"));
    if (!bool(chord["ok"]) || studio->cellPlayers_.size() != 1
        || studio->cellPlayers_.begin()->second->score->pitchedNotes[0].size() != 5) return 27;
    audio.render(preview,{},audio.rate);
    if (preview.getMagnitude(0,preview.getNumSamples()) <= 1.e-6f) return 28;
    caged.editor->closeButtonPressed();
    if (!studio->cellPlayers_.empty() || studio->project_->sourceScore != original
        || studio->cursorTick_ != cursor || studio->historyRevision_ != revision) return 29;
    const auto compare = voicing.sectionRequest(juce::JSON::parse(
        R"({"action":"guideListen","notes":[[48,0,675],[52,0,675],[55,0,675],[52,925,675],[55,925,675],[60,925,675]]})"));
    if (!bool(compare["ok"]) || studio->cellPlayers_.size() != 1
        || studio->cellPlayers_.begin()->second->score->pitchedNotes[0].size() != 6) return 32;
    audio.render(preview,{},audio.rate);
    if (preview.getMagnitude(0,preview.getNumSamples()) <= 1.e-6f) return 33;
    voicing.editor->closeButtonPressed();
    if (!studio->cellPlayers_.empty() || studio->project_->sourceScore != original
        || studio->cursorTick_ != cursor || studio->historyRevision_ != revision) return 34;
    juce::MemoryInputStream source(BinaryData::neonplatforms_ostfp,BinaryData::neonplatforms_ostfpSize,false);
    std::unique_ptr<ostfstudio::OstfpPreview> demo;
    if (ostfstudio::readOstfpPreview(source,demo).failed()) return 38;
    auto auditionInstrument=std::move(track.instance);
    demo->savedMix.reset();
    demo->lyricTrackIds.clear();
    studio->adoptProject(std::move(demo), "Neon Platforms",false,{});
    const auto keys=studio->project_->trackIds.indexOf("keys");
    if (keys<0) return 39;
    const auto target=size_t(keys);
    studio->selectTrack(target);
    studio->trackControls_[target]->instance=std::move(auditionInstrument);
    studio->trackControls_[target]->playableInstrument=true;
    const auto* sequenceType=findNativeTool("sequence-generator");
    if (!sequenceType) return 40;
    const auto listed=studio->ensurePluginBrowser().find(nativeToolDescription(*sequenceType).createIdentifierString());
    if (!listed) return 40;
    studio->addTool(target,*listed);
    const auto& sequence=studio->toolChain(target).toolSlots.back();
    if (!sequence || !sequence->editor || !sequence->sectionRequest) return 41;
    auto& sequenceEditor=*sequence->editor->getContentComponent();
    auto* compareButton=dynamic_cast<juce::TextButton*>(sequenceEditor.findChildWithID("sequence-compare"));
    if (!compareButton || !compareButton->isEnabled()
        || !sequenceEditor.findChildWithID("sequence-bank") || !sequenceEditor.findChildWithID("sequence-section")
        || !sequenceEditor.findChildWithID("sequence-listenSong")) return 51;
    const auto sequenceRequest=[&](const juce::String& action,const juce::var& context={},bool mix=false,bool loop=false) {
        return sequence->sectionRequest(toolObject({{"action",action},{"section",context["section"]},{"bank",context["bank"]},
            {"revision",context["revision"]},{"mix",mix},{"loop",loop},{"seed",42},{"compare",action=="generate"},
            {"options",toolObject({{"density",100},{"chance",100}})}}));
    };
    const auto selectSection=[&](const char* id) {return sequenceRequest("section",toolObject({{"section",id}}));};
    const auto selectBank=[&](const juce::String& id) {return sequenceRequest("bank",toolObject({{"bank",id}}));};
    const auto beforeSequence=studio->project_->sourceScore;
    if (const auto image=juce::SystemStats::getEnvironmentVariable("OSTF_SEQUENCE_WORKSPACE_PNG",{});image.isNotEmpty()) {
        const auto file=juce::File(image).getSiblingFile("sequence-generator-initial.png");
        juce::FileOutputStream out{file};
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat{}.writeImageToStream(
                sequenceEditor.createComponentSnapshot(sequenceEditor.getLocalBounds(),true,1.25f),out)) return 60;
    }
    const auto hasKeyTakes=[&] {
        const auto& choices=studio->project_->compChoices;
        return std::any_of(choices.begin(),choices.end(),[](const auto& c){return c.track=="keys";});
    };
    const auto originalSection=selectSection("part-1");
    if (originalSection["notes"].size()==0 || originalSection["banks"].size()!=1 || bool(originalSection["canAdopt"])) return 62;
    const auto ideas=sequenceRequest("compare");
    if (ideas.hasProperty("error") || ideas["candidates"].size()!=4 || ideas["banks"].size()!=1
        || studio->project_->sourceScore!=beforeSequence || !bool(ideas["canUseIdea"])) return 43;
    if (sequenceRequest("listen").hasProperty("error") || studio->cellPlayers_.size()!=1
        || studio->cellPlayers_.begin()->second->score->pitchedNotes[target].size()!=size_t(ideas["notes"].size())) return 45;
    audio.render(preview,{},audio.rate);
    if (preview.getMagnitude(0,preview.getNumSamples())<=1.e-6f || !bool(sequenceRequest("stop")["ok"])) return 46;
    const auto first=sequenceRequest("useIdea");
    if (first.hasProperty("error")) {std::cerr << first["error"].toString();return 42;}
    if (first["banks"].size()!=1 || bool(first["canAdopt"]) || hasKeyTakes()
        || first["notes"]!=ideas["notes"] || studio->project_->sourceScore==beforeSequence) return 44;

    const auto firstScore=studio->project_->sourceScore;
    const auto empty=sequenceRequest("newTake");
    if (empty["banks"].size()!=2 || empty["notes"].size()!=0 || bool(empty["canAdopt"])
        || !bool(empty["canDelete"]) || studio->project_->sourceScore!=firstScore
        || hasKeyTakes()) return 47;
    const auto removedEmpty=sequenceRequest("deleteTake",empty);
    if (removedEmpty.hasProperty("error") || removedEmpty["banks"].size()!=1
        || studio->project_->sourceScore!=firstScore) return 48;
    if (sequenceRequest("newTake")["banks"].size()!=2) return 49;
    const auto alternate=sequenceRequest("generate");
    if (alternate.hasProperty("error")) {std::cerr << alternate["error"].toString();return 50;}
    if (alternate["banks"].size()!=2 || !bool(alternate["canAdopt"]) || !bool(alternate["banks"][0]["active"])) return 52;
    const auto alternateId=alternate["bank"].toString(), firstId=alternate["banks"][0]["id"].toString();
    if (selectBank(firstId)["notes"]!=first["notes"]) return 53;
    const auto chosen=selectBank(alternateId);
    if (sequenceRequest("adoptTake",chosen).hasProperty("error")) return 54;
    const auto production=selectBank(alternateId);
    if (bool(production["canDelete"]) || bool(production["canAdopt"]) || !bool(production["banks"][1]["active"])) return 61;
    const auto back=selectBank(firstId);
    if (sequenceRequest("adoptTake",back).hasProperty("error")) return 63;
    const auto dropped=sequenceRequest("deleteTake",selectBank(alternateId));
    if (dropped.hasProperty("error") || dropped["banks"].size()!=1 || bool(dropped["canAdopt"])
        || !selectBank(alternateId).hasProperty("error")) return 64;
    studio->undoPianoEdit(false);
    if (selectBank(alternateId)["notes"]!=alternate["notes"]) return 65;

    const auto song=sequenceRequest("generateSong");
    if (song.hasProperty("error")) {std::cerr << song["error"].toString();return 55;}
    const auto second=selectSection("part-2");
    if (second["banks"].size()!=1 || second["notes"].size()==0 || bool(second["canAdopt"])) return 56;
    const auto beforePlayback=studio->project_->sourceScore;
    if (sequenceRequest("listenSong").hasProperty("error") || studio->cellPlayers_.size()!=1
        || studio->cellPlayers_.begin()->second->score->pitchedNotes[target].size()<=size_t(second["notes"].size())) return 57;
    if (selectSection("part-1")["section"]!="part-1" || studio->cellPlayers_.size()!=1) return 58;
    sequenceRequest("stop");
    selectSection("part-2");
    const auto verifyMix=[&](bool songMode,bool loop=false) {
        const auto mixed=sequenceRequest(songMode?"listenSong":"listen",{},true,loop);
        if (mixed.hasProperty("error")) {std::cerr << mixed["error"].toString();return false;}
        const auto mixRange=studio->sequenceMixAudition_?studio->sequenceMixAudition_->range:juce::Range<juce::int64>{};
        const auto rangeStart=songMode?juce::int64(0):juce::int64(second["start"]);
        const auto rangeEnd=songMode?studio->project_->playbackEndTick():rangeStart+juce::int64(second["span"]);
        if (!studio->transportActive_ || !studio->listeningScore_ || !studio->cellPlayers_.empty()
            || mixRange!=juce::Range<juce::int64>{rangeStart,rangeEnd}
            || studio->listeningScore_->pitchedNotes.size()!=studio->project_->pitchedNotes.size()
            || std::abs(studio->transport_.positionTick()-rangeStart)>1) return false;
        const auto& other=studio->listeningScore_->pitchedNotes;
        bool hasOtherTrack=false;
        for (size_t i=0;i<other.size();++i) if (i!=target && !other[i].empty()) hasOtherTrack=true;
        studio->transport_.seekToTick(rangeEnd-(loop?1:0));
        audio.render(preview,{},audio.rate);
        if (!hasOtherTrack || studio->transport_.isRunning()!=loop
            || (loop && studio->transport_.positionTick()>=rangeEnd-1)) return false;
        return bool(sequenceRequest("stop")["ok"]) && !studio->sequenceMixAudition_ && studio->project_->sourceScore==beforePlayback;
    };
    if (!verifyMix(false) || !verifyMix(false,true) || !verifyMix(true)) return 59;

    selectSection("part-1");
    const auto unchanged=selectBank(firstId);
    const auto beforeScatter=selectBank(alternateId);
    const auto scattered=sequenceRequest("scatter");
    if (scattered.hasProperty("error") || scattered["bank"]!=beforeScatter["bank"]
        || scattered["banks"].size()!=2 || scattered["notes"]==beforeScatter["notes"]
        || selectBank(firstId)["notes"]!=unchanged["notes"]) return 78;
    const auto blank=sequenceRequest("newTake");
    if (blank.hasProperty("error") || blank["notes"].size()!=0 || bool(blank["canAdopt"])) return 71;
    const auto editRoll=[&](const juce::var& state,const juce::String& action,int note,juce::int64 tick,int pitch) {
        return sequence->sectionRequest(toolObject({{"action",action},{"section",state["section"]},{"revision",state["revision"]},
            {"bank",state["bank"]},{"note",note},{"at",tick},{"pitch",pitch},{"length",juce::int64(120)}}));
    };
    const auto drawn=editRoll(blank,"rollInsert",-1,120,64);
    if (drawn.hasProperty("error") || drawn["notes"].size()!=1 || int(drawn["notes"][0][2])!=64
        || drawn["bank"]==blank["bank"]) return 72;
    const auto moved=editRoll(drawn,"rollMove",0,240,67);
    if (moved.hasProperty("error") || int(moved["notes"][0][0])!=240 || int(moved["notes"][0][2])!=67) return 73;
    const auto duplicated=sequenceRequest("copyTake");
    if (duplicated.hasProperty("error") || duplicated["bank"]==drawn["bank"] || duplicated["notes"]!=moved["notes"]) return 74;
    const auto reselected=selectBank(drawn["bank"].toString());
    const auto erased=editRoll(reselected,"rollErase",0,0,0);
    if (erased.hasProperty("error") || erased["notes"].size()!=0) return 76;
    if (selectBank(duplicated["bank"].toString())["notes"]!=moved["notes"]) return 77;
    std::unique_ptr<ostfstudio::OstfpPreview> reopened;
    juce::MemoryInputStream bankScore(studio->project_->sourceScore,false);
    if (ostfstudio::readOstfPreview(bankScore,reopened).failed()
        || std::none_of(reopened->compChoices.begin(),reopened->compChoices.end(),[&](const auto& c) {
            return c.track=="keys" && c.comp==duplicated["bank"].toString() && !c.active;
        })) return 67;
    if (auto* cursorButton=dynamic_cast<juce::TextButton*>(sequenceEditor.findChildWithID("sequence-cursor")))
        cursorButton->onClick();
    if (const auto image=juce::SystemStats::getEnvironmentVariable("OSTF_SEQUENCE_WORKSPACE_PNG",{});image.isNotEmpty()) {
        juce::FileOutputStream out{juce::File(image)};
        const auto capture=sequenceEditor.createComponentSnapshot(sequenceEditor.getLocalBounds(),true,1.25f);
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat{}.writeImageToStream(capture,out)) return 60;
    }
    const auto hook=studio->project_->trackIds.indexOf("hook");
    if (hook<0) return 79;
    studio->addTool(size_t(hook),*listed);
    const auto& emptyTrackTool=studio->toolChain(size_t(hook)).toolSlots.back();
    if (!emptyTrackTool || !emptyTrackTool->sectionRequest) return 80;
    const auto hookPhrase=[&](const char* action) {
        return emptyTrackTool->sectionRequest(toolObject({{"action",action},{"section","part-1"},{"seed",17}}));
    };
    const auto emptyHook=hookPhrase("section");
    if (emptyHook["banks"].size()!=1 || emptyHook["notes"].size()!=0 || bool(emptyHook["canAdopt"])) return 81;
    const auto generatedHook=hookPhrase("generate");
    if (generatedHook.hasProperty("error")) {std::cerr << generatedHook["error"].toString();return 82;}
    if (generatedHook["banks"].size()!=1 || generatedHook["notes"].size()==0 || bool(generatedHook["canAdopt"])
        || std::any_of(studio->project_->compChoices.begin(),studio->project_->compChoices.end(),
                       [](const auto& choice){return choice.track=="hook";})) return 83;
    return 0;
}

int checkBundledToolsBrowser() {
    PluginBrowser browser;
    browser.setBounds(0, 0, 410, 900);
    auto* tree = descendant<juce::TreeView>(browser);
    auto* tools = dynamic_cast<juce::Button*>(browser.findChildWithID("plugin-type-tools"));
    if (!tree || !tools) return 1;
    auto displayedTools = [&] {
        juce::StringArray names;
        auto* root = tree->getRootItem();
        for (int i = 0; i < root->getNumSubItems(); ++i) {
            auto* manufacturer = root->getSubItem(i);
            for (int j = 0; j < manufacturer->getNumSubItems(); ++j)
                if (const auto type = browser.find(manufacturer->getSubItem(j)->getUniqueName());
                    type && type->manufacturerName == "OSTF Studio" && advertisesTrackTool(*type))
                    names.add(type->name);
        }
        return names;
    };
    if (!displayedTools().isEmpty()) return 2;
    tools->setToggleState(true, juce::dontSendNotification);
    tools->onClick();
    const auto names = displayedTools();
    for (const auto* name : {"Arpeggiator", "Chord Trigger", "Guitar Voicer", "Legato", "Motif Expander", "Note Split",
                             "Practice Drummer", "Quantize", "Rhythm Generator", "Scale Editor", "Scale Guide", "Transpose",
                             "Velocity Range", "Velocity Shaper", "CAGED Guitar Chord Scale Guide", "Chord Voicing Guide", "Sequence Generator"}) {
        if (std::count(names.begin(), names.end(), juce::String(name)) != 1) {
            std::cerr << "Missing or duplicate bundled tool: " << name << '\n';
            return 3;
        }
    }
    const auto generator = ostfstudio::projectgenerator::generatorDescription();
    const auto installed = ostfstudio::projectgenerator::generatorModuleFile().existsAsFile();
    const auto shown = names.contains(generator.name);
    if (installed != shown) return 4;
    if (installed) {
        auto* root = tree->getRootItem();
        bool draggable = false;
        for (int i = 0; i < root->getNumSubItems(); ++i) {
            auto* group = root->getSubItem(i);
            for (int j = 0; j < group->getNumSubItems(); ++j) {
                auto* item = group->getSubItem(j);
                if (item->getUniqueName() == generator.createIdentifierString())
                    draggable = item->getDragSourceDescription().toString() == "ostf-tool:" + generator.createIdentifierString();
            }
        }
        if (!draggable) return 6;
    }
    if (const auto path = juce::SystemStats::getEnvironmentVariable("OSTF_BROWSER_PNG", {}); path.isNotEmpty()) {
        juce::FileOutputStream image{juce::File(path)};
        if (!image.openedOk() || !image.setPosition(0) || image.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(browser.createComponentSnapshot(browser.getLocalBounds()), image)) return 5;
    }
    return 0;
}

int checkFlagshipBrowser() {
    auto legacy = retiredPadDescription();
    legacy.name = "Legacy Pad";
    auto reference = juce::var(new juce::DynamicObject);
    auto* fields = reference.getDynamicObject();
    fields->setProperty("format", "vst3");
    fields->setProperty("name", legacy.name);
    fields->setProperty("vendor", legacy.manufacturerName);
    fields->setProperty("namespace", "org.juce.vst3.uid");
    fields->setProperty("pluginId", juce::String::toHexString(legacy.uniqueId));
    if (!isRetiredPadAssignment(reference) || !pluginCatalog({legacy}, {}).isEmpty()) return 13;
    ++legacy.uniqueId;
    fields->setProperty("pluginId", juce::String::toHexString(legacy.uniqueId));
    if (isRetiredPadAssignment(reference) || pluginCatalog({legacy}, {}).size() != 1) return 14;
    PluginBrowser browser;
    browser.setBounds(0, 0, 410, 900);
    juce::TreeView* tree = nullptr;
    // Traverse the actual visible browser groups and use the same ID as a drag to a track.
    for (auto* child : browser.getChildren())
        if (auto* view = dynamic_cast<juce::TreeView*>(child)) tree = view;
    if (!tree) return 1;
    auto* maker = dynamic_cast<juce::ComboBox*>(browser.findChildWithID("plugin-manufacturer"));
    auto* search = dynamic_cast<juce::TextEditor*>(browser.findChildWithID("plugin-search"));
    if (!maker || !search) return 1;
    for (int i=0; i<maker->getNumItems(); ++i)
        if (maker->getItemText(i)=="OSTF Studio") { maker->setSelectedItemIndex(i,juce::sendNotificationSync); break; }
    juce::AudioPluginFormatManager formats;
    formats.addFormat(std::make_unique<juce::VST3PluginFormat>());
    for (const auto* filter : {"plugin-type-all", "plugin-type-instruments", "plugin-type-effects", "plugin-type-tools"}) {
        auto* button = dynamic_cast<juce::Button*>(browser.findChildWithID(filter));
        if (!button) return 2;
        button->setToggleState(true, juce::dontSendNotification);
        button->onClick();
        auto* root = tree->getRootItem();
        juce::StringArray seen;
        for (int i=0; i<root->getNumSubItems(); ++i) {
            auto* group = root->getSubItem(i);
            if (group->getUniqueName() != "OSTF Studio") continue;
            for (int j=0; j<group->getNumSubItems(); ++j) {
                const auto type = browser.find(group->getSubItem(j)->getUniqueName());
                if (!type) return 3;
                seen.add(type->name);
            }
        }
        const bool tools = juce::String(filter) == "plugin-type-tools";
        const bool instruments = !tools && juce::String(filter) != "plugin-type-effects";
        const bool effects = !tools && juce::String(filter) != "plugin-type-instruments";
        if (tools && !seen.contains("Note Split")) return 12;
        for (const auto* name : {"AN Synth", "WT Synth", "Asterism", "PM Synth Piano", "PM Synth Organ",
                                 "PM Synth Guitar", "Visual Reverb", "Visual Mic", "Visual Pickup", "Visual Noise Gate", "Visual Noise Cancel", "Visual Rider"}) {
            const bool effect = juce::String(name).startsWith("Visual ");
            if (std::count(seen.begin(), seen.end(), juce::String(name)) != int(effect ? effects : instruments)) {
                std::cerr << "Browser filter " << filter << " missing or duplicate: " << name << '\n';
                return 4;
            }
            if (instruments && effects) {
                const auto& types = browser.types();
                const auto it = std::find_if(types.begin(), types.end(), [&](const auto& type) {
                    return type.manufacturerName=="OSTF Studio" && type.name==name;
                });
                juce::String error;
                if (it==types.end() || !formats.createPluginInstance(*it, 44100, 256, error)) return 5;
                for (const auto& device : ostfstudio::stockInstruments) {
                    if (!device.label || it->name != device.label) continue;
                    juce::StringArray legacyNames{device.name, device.originalDisplayName()};
                    if (it->name.startsWith("PM Synth ")) {
                        const auto instrument = it->name.substring(9);
                        legacyNames.add("Physical Modeling Synth - " + instrument);
                        legacyNames.add("PM " + instrument);
                    }
                    for (const auto& legacyName : legacyNames) {
                        auto legacy = *it;
                        legacy.name = legacyName;
                        const auto found = browser.find(legacy.createIdentifierString());
                        if (!found || !sameVst3Class(*found, *it)) return 9;
                        auto reference = juce::var(new juce::DynamicObject);
                        auto* fields = reference.getDynamicObject();
                        fields->setProperty("format", "vst3");
                        fields->setProperty("name", legacyName);
                        fields->setProperty("vendor", it->manufacturerName);
                        fields->setProperty("namespace", "org.juce.vst3.uid");
                        fields->setProperty("pluginId", juce::String::toHexString(it->uniqueId));
                        if (!matchesVst3Instrument(reference, *it)) return 10;
                        fields->setProperty("pluginId", juce::String::toHexString(it->uniqueId ^ 1));
                        if (matchesVst3Instrument(reference, *it)) return 11;
                    }
                }
                const auto local = developmentDeviceDirectory(studioBundleDirectory(
                    juce::File::getSpecialLocation(juce::File::currentExecutableFile)));
                if (local.isDirectory() && juce::File(it->fileOrIdentifier).getParentDirectory()!=local) return 8;
            }
        }
        const auto capture=juce::SystemStats::getEnvironmentVariable(tools ? "OSTF_TOOLS_BROWSER_PNG" : instruments ? "OSTF_INSTRUMENT_BROWSER_PNG"
                                                                                : "OSTF_REVERB_BROWSER_PNG",{});
        if ((!instruments || !effects) && capture.isNotEmpty()) {
            if (!instruments && !tools) {
                search->setText("Visual Reverb",false);
                search->onTextChange();
            }
            const auto crop = browser.getLocalBounds().withHeight(instruments || tools ? 450 : 245);
            juce::Image image(juce::Image::RGB,crop.getWidth(),crop.getHeight(),true);
            {
                juce::Graphics graphics(image);
                graphics.fillAll(juce::Colour(0xff191f24));
                graphics.drawImageAt(browser.createComponentSnapshot(crop),0,0);
            }
            juce::FileOutputStream out{juce::File(capture)};
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(image,out)) return 7;
            search->setText({}, false);
            search->onTextChange();
        }
        for (const auto& name : seen)
            if (name=="Legacy Pad" || name.startsWith("SUPER KNOBBER ")) return 6;
    }
    return 0;
}

int checkTrackView(const juce::File& fixture) {
    const auto wave = fixture.getParentDirectory().getParentDirectory().getParentDirectory()
        .getChildFile("examples/demo-songs/assets/glass-lantern-chimes.wav");
    if (const auto result = checkSamplePlacement(wave)) return result;
    using namespace ostfstudio;
    using A = SurfaceAction;
    {
        juce::FileInputStream stream(fixture);
        std::unique_ptr<OstfpPreview> song, added;
        if (readOstfpPreview(stream,song).failed() || song->editTracks(TrackKind::pitched,{},added).failed()) return 322;
        const auto index = added->sourceTrackCount()-1;
        const auto bar = added->ticksPerBar;
        const juce::Range<juce::int64> section{bar, 3*bar};
        juce::MemoryBlock previous;
        juce::StringArray ids;
        if (added->editNotes(index,{{NoteEdit::insert,{bar,bar+1,60,85,true,{}}}},previous,ids,section).failed()
            || added->editNotes(index,{{NoteEdit::insert,{2*bar,2*bar+1,64,85,true,{}}}},previous,ids,section).failed()) return 323;
        const auto clips = juce::JSON::parse(added->sourceScore.toString())["tracks"][int(index)]["clips"];
        if (clips.size()!=1 || juce::int64(clips[0]["start"])!=bar || juce::int64(clips[0]["duration"])!=2*bar
            || clips[0]["notes"].size()!=2) return 324;
        const auto originalNotes = added->pitchedNotes[index];
        auto check = [](const juce::Result& result) {
            if (result.failed()) std::cerr << "MIDI takes: " << result.getErrorMessage() << '\n';
            return result.wasOk();
        };
        if (!check(added->addMidiTake(index, previous)) || added->takes(index).count != 2
            || !added->pitchedNotes[index][0].enabled) return 351;
        if (!check(added->editNotes(index, {{NoteEdit::insert,{bar,bar+10,76,88,true,{}}}}, previous, ids,section,2))) return 352;
        const auto alternative = ids[0];
        auto audible = [index](const OstfpPreview& p, const juce::String& id) {
            for (const auto& n : p.pitchedNotes[index]) if (n.id == id) return n.enabled;
            return false;
        };
        if (added->takes(index).takeOf(alternative)!=2 || audible(*added, alternative)) return 353;
        if (!check(added->adoptMidiTakes({{index,{bar,2*bar},2}},previous))) return 354;
        if (audible(*added,originalNotes[0].id) || !audible(*added,originalNotes[1].id)
            || !audible(*added,alternative)) return 355;
        const auto exportedNotes = [&] {
            juce::MemoryOutputStream bytes;
            std::vector<int> pitches;
            if (!check(writeSongMidi(*added,SmfFormat::multitrack,{},bytes,index))) return pitches;
            juce::MemoryInputStream input(bytes.getData(),bytes.getDataSize(),false);
            juce::MidiFile midi;
            if (!midi.readFrom(input)) return pitches;
            for (int t=0;t<midi.getNumTracks();++t)
                for (const auto* e : *midi.getTrack(t))
                    if (e->message.isNoteOn()) pitches.push_back(e->message.getNoteNumber());
            return pitches;
        };
        if (exportedNotes()!=std::vector<int>{76,64}) return 365;
        const auto adopted = added->sourceScore;
        if (!check(added->restoreNoteScore(previous)) || !audible(*added,originalNotes[0].id)
            || audible(*added,alternative) || !check(added->restoreNoteScore(adopted))) return 356;
        SessionMix mix;
        mix.tracks.resize(added->sourceTrackCount());
        for (auto kind : added->trackKinds) mix.audioTracks.push_back(kind==TrackKind::audio);
        for (bool package : {false,true}) {
            juce::MemoryOutputStream output;
            if (!check(package ? writeOstfpPreview(*added,mix,output) : writeOstfPreview(*added,output))) return 357;
            juce::MemoryInputStream input(output.getData(),output.getDataSize(),false);
            std::unique_ptr<OstfpPreview> restored;
            if (!check(package ? readOstfpPreview(input,restored) : readOstfPreview(input,restored))
                || restored->takes(index).count!=2 || restored->takes(index).takeOf(alternative)!=2
                || restored->takes(index).adoptedAt(bar)!=2 || restored->takes(index).adoptedAt(2*bar)!=1
                || audible(*restored,originalNotes[0].id) || !audible(*restored,alternative)) return 358;
        }
        std::unique_ptr<OstfpPreview> cloned;
        if (!check(added->editTracks(TrackKind::pitched,{},cloned,index))) return 359;
        const auto copy = cloned->sourceTrackCount()-1;
        if (cloned->takes(copy).count!=2 || cloned->takes(copy).owners.size()!=1
            || cloned->takes(copy).owners.begin()->first==alternative || cloned->takes(copy).adoptedAt(bar)!=2) return 360;
        const auto end=added->playbackEndTick();
        if (!check(added->appendSection(section,"Take copy",true,previous))
            || added->takes(index).adoptedAt(end)!=2 || added->takes(index).adoptedAt(end+bar)!=1
            || added->takes(index).owners.size()!=2) return 361;
    }
    {
        juce::MemoryInputStream input(BinaryData::neonplatforms_ostfp,BinaryData::neonplatforms_ostfpSize,false);
        std::unique_ptr<OstfpPreview> song;
        if (readOstfpPreview(input,song).failed()) return 329;
        for (auto lane : {TimelineLane::section,TimelineLane::chord,TimelineLane::key,TimelineLane::scale,TimelineLane::meter,TimelineLane::tempo}) {
            const auto score=juce::JSON::parse(song->sourceScore.toString());
            const auto tick=song->ppq;
            juce::Array<juce::var> removed,added;
            juce::MemoryBlock before;
            auto r=globalBoundaryEdit(score,lane,tick,song->durationTicks,true,false,removed,added);
            if(r.wasOk()) r=song->changeGlobalEvents(lane,removed,added,before);
            if(r.failed()) {std::cerr<<globalSource(lane).events<<": "<<r.getErrorMessage()<<"\n"; return 330;}
            const auto after=juce::JSON::parse(song->sourceScore.toString());
            if(juce::int64(globalEventAt(after,lane,tick)[globalSource(lane).span?"start":"at"])!=tick ||
               song->restoreNoteScore(before).failed()) return 331;
        }
        // A meter boundary edits the grid; both choices preserve the authored performance.
        for (const bool later : {false, true}) {
            const auto original = song->sourceScore;
            const auto tick = song->ticksPerBar;
            const auto score = juce::JSON::parse(original.toString());
            auto meter = globalEventAt(score, TimelineLane::meter, 0).clone();
            if (meter.hasProperty("id")) meter.getDynamicObject()->setProperty("id", "test-meter-change");
            meter.getDynamicObject()->setProperty("at", tick);
            const int initial = int(meter["numerator"]);
            const int other = initial == 3 ? 4 : 3;
            meter.getDynamicObject()->setProperty("numerator", other);
            juce::MemoryBlock before, split;
            const auto edit = song->changeGlobalEvents(TimelineLane::meter, {}, {meter}, before);
            if (edit.failed()) { std::cerr << edit.getErrorMessage() << '\n'; return 403; }
            const auto thirdBar = tick + song->ppq * other;
            if (song->measureStart(3) != thirdBar || song->measureNumber(thirdBar - 1) != 2 ||
                song->measureNumber(thirdBar) != 3) return 408;
            const auto notation = notationScore(*song);
            if (notation.barStart(2) != thirdBar || notation.barAt(thirdBar) != 2) return 409;
            const auto withBoundary = juce::JSON::parse(song->sourceScore.toString());
            const auto& edges = song->globalEdges.at(TimelineLane::meter);
            if (!std::binary_search(edges.begin(), edges.end(), tick)) return 404;
            juce::Array<juce::var> removed, added;
            if (removeGlobalBoundary(withBoundary, TimelineLane::meter, tick + 1, song->durationTicks,
                                     later, removed, added).wasOk()) return 405;
            if (removeGlobalBoundary(withBoundary, TimelineLane::meter, tick, song->durationTicks,
                                     later, removed, added).failed() ||
                song->changeGlobalEvents(TimelineLane::meter, removed, added, split).failed()) return 406;
            const auto result = juce::JSON::parse(song->sourceScore.toString());
            if (int(globalEventAt(result, TimelineLane::meter, 0)["numerator"]) != (later ? other : initial) ||
                juce::JSON::toString(result["tracks"]) != juce::JSON::toString(score["tracks"]) ||
                juce::JSON::toString(result["timeline"]["tempoChanges"]) != juce::JSON::toString(score["timeline"]["tempoChanges"]) ||
                song->restoreNoteScore(split).failed() || song->restoreNoteScore(before).failed() ||
                song->sourceScore != original) return 407;
        }
        const auto bar=song->ticksPerBar, end=song->playbackEndTick();
        const auto count = song->pitchedNotes;
        juce::MemoryBlock before;
        const auto result=song->appendSection({0,4*bar},"Intro copy",true,before);
        if(result.failed()) {std::cerr<<result.getErrorMessage()<<"\n"; return 332;}
        const auto section=globalEventAt(juce::JSON::parse(song->sourceScore.toString()),TimelineLane::section,end);
        if(section["name"]!="Intro copy" || juce::int64(section["duration"])!=4*bar) return 333;
        for(size_t i=0;i<song->sourceTrackCount();++i) for(const auto& note:count[i]) if(note.startTick<4*bar &&
            std::none_of(song->pitchedNotes[i].begin(),song->pitchedNotes[i].end(),[&](const auto& n){
                return n.startTick==note.startTick+end && n.pitch==note.pitch && n.id!=note.id;})) return 334;
        if(song->restoreNoteScore(before).failed() || song->playbackEndTick()!=end ||
           song->appendSection({0,4*bar},"Break",false,before).failed() || song->playbackEndTick()!=end+4*bar) return 335;
    }
    if (mackieAction(juce::MidiMessage::pitchWheel(8,16383)).index != 7
        || mackieAction(juce::MidiMessage::controllerEvent(1,16,65)).value != -1
        || mackieAction(juce::MidiMessage::pitchWheel(9,8192)).kind != A::none) return 95;
    auto note = [](int n) { return mackieAction(juce::MidiMessage::noteOn(1,n,juce::uint8(127))); };
    if (note(0x5e).kind != A::play || note(0x5f).kind != A::record || note(0x2f).kind != A::bankRight
        || note(0x13).kind != A::mute || note(0x13).index != 3
        || mackieAction(juce::MidiMessage::noteOff(1,0x5e)).kind != A::none) return 93;
    MidiInputRoute route{"selected-port", "Selected keyboard", 2};
    if (!route.accepts("selected-port", 2) || route.accepts("selected-port", 1) || route.accepts("other-port", 2)) return 101;
    route.enabled = false;
    if (route.accepts("selected-port", 2)) return 102;
    route = {};
    if (!route.accepts("other-port", 16) || route.accepts("other-port", 0) || route.accepts("other-port", 17)) return 103;
    PianoNoteGrid grid;
    PianoInspector colours(grid);
    colours.showLegend = true;
    colours.setSize(492, 285);
    for (int i = 0; i < static_cast<int>(pianoHarmony::Theme::count); ++i) {
        colours.theme = static_cast<pianoHarmony::Theme>(i);
        const auto legend = colours.createComponentSnapshot(colours.getLocalBounds());
        for (int pc = 0; pc < 12; ++pc)
            if (legend.getPixelAt(8 + 40 * pc, PianoInspector::controlsHeight + 20) != pianoHarmony::degreeColour(pc + 60, 0)) return 67;
        if (legend.getPixelAt(7, PianoInspector::controlsHeight + 67) != pianoHarmony::toneColour(pianoHarmony::Tone::root)) return 68;
    }
    double scrolled = 0;
    grid.setSize(200, 90);
    grid.viewportPan.scroll = [&](double fraction) { scrolled += fraction; };
    const auto when = juce::Time::getCurrentTime();
    const auto panEvent = [&](float x, int modifiers) {
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), {x, 30}, modifiers,
            1.f, 0, 0, 0, 0, &grid, &grid, when, {100, 30}, when, 1, x != 100);
    };
    constexpr int left = juce::ModifierKeys::leftButtonModifier;
    grid.mouseDown(panEvent(100, left | juce::ModifierKeys::altModifier | juce::ModifierKeys::shiftModifier));
    grid.mouseDrag(panEvent(60, left));
    grid.mouseUp(panEvent(60, 0));
    if (std::abs(scrolled - .2) > .0001 || !grid.selection.isEmpty()) return 134;
    // Sample-placement checks above also instantiate Studio. Leave the GUI thread stack free for the renderer.
    auto window = std::make_unique<MainComponent>();
    auto& main = *window;
    main.setVisible(true);
    main.setSize(1450, 1200);
    auto* tracks = findControl<juce::ComboBox>(main, TRANS("Arrangement track"));
    juce::MenuBarComponent* menus = nullptr;
    for (auto* child : main.getChildren())
        if (auto* bar = dynamic_cast<juce::MenuBarComponent*>(child)) menus = bar;
    if (!main.getName().contains(TRANS("Unsaved project"))
        || !tracks || tracks->getNumItems() != 0 || !menus || !menus->getModel()) return 13;
    auto& model = *menus->getModel();
    const juce::StringArray names {TRANS("File"), TRANS("View"), TRANS("Edit"), TRANS("Track"), TRANS("Convert"), TRANS("Settings"), TRANS("Help")};
    if (model.getMenuBarNames() != names) return 38;
    const auto edit = model.getMenuForIndex(2, {});
    juce::StringArray editActions;
    for (juce::PopupMenu::MenuItemIterator item(edit); item.next();)
        if (!item.getItem().isSeparator) editActions.add(item.getItem().text);
    juce::StringArray expectedEdits{TRANS("Song information..."),TRANS("Transpose and tempo"),TRANS("Undo"),TRANS("Redo"),TRANS("Edit history")};
    if (juce::SystemClipboard::getTextFromClipboard().startsWith(ostfstudio::scale::clipboardReturnPrefix))
        expectedEdits.add(TRANS("Paste scales from Scale Editor"));
    if (editActions!=expectedEdits) return 246;
    const auto settings = model.getMenuForIndex(5, {});
    juce::StringArray performanceOptions;
    for (juce::PopupMenu::MenuItemIterator item(settings, true); item.next();) performanceOptions.add(item.getItem().text);
    for (auto label : {"Performance", "History entries", "History memory", "Meter refresh rate"})
        if (!performanceOptions.contains(juce::translate(label))) return 247;
    const auto external = model.getMenuForIndex(6, {});
    juce::StringArray actions;
    for (juce::PopupMenu::MenuItemIterator it(external); it.next();) actions.add(it.getItem().text);
    if (!actions.contains(TRANS("About OSTF Studio"))) return 121;
    auto* connection = main.findChildWithID("chatgpt-connection");
    if (!connection || !connection->isVisible()
        || findControl<juce::TextEditor>(main, TRANS("Example prompts"))) return 122;
    if (!findControl<EditorClipLane>(main, TRANS("Clips"))) return 123;
    EditorClipLane exampleLane;
    exampleLane.clips = {{{1, 2}, "A"}, {{3, 5}, "B"}};
    if (exampleLane.at(1.5) != 1. || exampleLane.at(2.) || exampleLane.at(3.) != 3. || exampleLane.at(5.)) return 124;
    const auto help = model.getMenuForIndex(6, {});
    bool hasShortcuts = false;
    for (juce::PopupMenu::MenuItemIterator it(help); it.next();)
        if (it.getItem().text == TRANS("Shortcuts...")) hasShortcuts = it.getItem().isEnabled;
    if (!hasShortcuts) return 39;
    const auto fileMenu = model.getMenuForIndex(0, {});
    const auto convertMenu = model.getMenuForIndex(4, {});
    const auto containsCommand=[](const juce::PopupMenu& menu,const juce::String& name) {
        for (juce::PopupMenu::MenuItemIterator it(menu);it.next();)
            if (it.getItem().text==name) return true;
        return false;
    };
    for (const auto* command:{"Import DAWproject...", "Export DAWproject...", "Import and transcription",
                             "Export mix as audio...", "Save as MIDI (SMF)", "Print", "Export MusicXML...",
                             "Export ChordPro...", "Export Synthesizer V (.svp)", "Export VOCALOID (.vsqx)", "Export OpenUtau (.ustx)"})
        if (!containsCommand(convertMenu,juce::translate(command)) || containsCommand(fileMenu,juce::translate(command))) return 248;
    bool newEnabled = false, saveScoreEnabled = false, savePackageEnabled = false;
    juce::StringArray songs;
    for (juce::PopupMenu::MenuItemIterator it(fileMenu, true); it.next();) {
        const auto& item = it.getItem();
        if (item.text == TRANS("New project")) newEnabled = item.isEnabled;
        if (item.text == TRANS("Save as OSTF...")) saveScoreEnabled = item.isEnabled;
        if (item.text == TRANS("Save as OSTFP...")) savePackageEnabled = item.isEnabled;
        if (item.text == TRANS("Demo songs") && item.subMenu)
            for (juce::PopupMenu::MenuItemIterator demo(*item.subMenu); demo.next();)
                songs.add(demo.getItem().text);
    }
    if (!newEnabled || !saveScoreEnabled || !savePackageEnabled || songs.size() != 9 || !songs.contains("Blue Hour Waltz (Shared GM / CC Expression)")
        || !songs.contains("Copper Mile (Rock / Guitar Takes)") || !songs.contains("First Light Vector (Trance)")) return 14;
    auto* group = findControl<juce::ComboBox>(main, TRANS("Track height group"));
    auto* height = findControl<juce::Slider>(main, TRANS("Group track height"));
    if (!group || !height) return 16;
    const auto choose = [&](const juce::String& title) {
        for (int i = 0; i < group->getNumItems(); ++i)
            if (group->getItemText(i) == title) {
                group->setSelectedItemIndex(i, juce::sendNotificationSync);
                return true;
            }
        return false;
    };
    if (!choose(TRANS("Pitched tracks"))) return 17;
    height->setValue(84, juce::sendNotificationSync);
    const auto trackMenu = model.getMenuForIndex(3, {});
    for (juce::PopupMenu::MenuItemIterator it(trackMenu); it.next();)
        if (it.getItem().text == TRANS("Add pitched track") && it.getItem().isEnabled)
            model.menuItemSelected(it.getItem().itemID, 2);
    if (tracks->getNumItems() != 1 || tracks->getSelectedId() != 1) return 15;
    const auto renameMenu = model.getMenuForIndex(3, {});
    int renameId = 0;
    for (juce::PopupMenu::MenuItemIterator it(renameMenu); it.next();)
        if (it.getItem().text == TRANS("Rename track...")) renameId = it.getItem().itemID;
    if (!renameId) return 126;
    model.menuItemSelected(renameId, 2);
    auto* inlineName = dynamic_cast<juce::TextEditor*>(main.findChildWithID("inline-track-name"));
    if (!inlineName || !inlineName->isVisible()) return 127;
    const auto originalName = tracks->getText();
    inlineName->setText("Keep original", false);
    inlineName->onEscapeKey();
    if (inlineName->isVisible() || tracks->getText() != originalName) return 128;
    auto* title=main.findChildWithID("inspector-name");
    if (!title || !title->isVisible() || main.findChildWithID("inspector-rename")) return 263;
    title->mouseDoubleClick(pointer(*title,2));
    if (!inlineName->isVisible() || !title->getBounds().contains(inlineName->getBounds())) {
        std::cerr << "Inspector rename visible " << inlineName->isVisible() << ", title " << title->getBounds().toString()
                  << ", editor " << inlineName->getBounds().toString() << '\n';
        return 264;
    }
    inlineName->setText("Focus commit",false);
    inlineName->onFocusLost();
    if (tracks->getText()!="Focus commit" || inlineName->isVisible()) return 266;
    title->mouseDoubleClick(pointer(*title,2));
    inlineName->setText("Inspector keys", false);
    inlineName->onReturnKey();
    if (tracks->getText()!="Inspector keys" || inlineName->isVisible()) return 265;
    model.menuItemSelected(renameId, 2);
    inlineName->setText("Inline track", false);
    inlineName->onReturnKey();
    if (inlineName->isVisible() || tracks->getText() != "Inline track") return 129;
    auto* addedGrip = findControl<TrackRowSize>(main, tracks->getText() + " " + TRANS("track height"));
    if (!addedGrip || addedGrip->height() != 84) return 18;
    auto* info = findControl<ViewButton>(main, TRANS("Song information"));
    if (!info || !info->isEnabled() || info->getTooltip().isEmpty() || !info->onClick) return 37;
    const auto click = [&](const char* label) {
        auto* button = findControl<ViewButton>(main, juce::translate(label));
        if (!button || !button->isEnabled() || button->getTooltip().isEmpty() || !button->onClick) return false;
        button->onClick();
        return true;
    };
    main.setSize(680, 570);
    juce::RectangleList<int> icons;
    icons.add(connection->getBounds());
    for (auto* child : main.getChildren()) {
        if (auto* button = dynamic_cast<ViewButton*>(child)) {
            if (button->getTooltip().isEmpty() || icons.intersectsRectangle(button->getBounds())
                || !main.getLocalBounds().contains(button->getBounds())) return 33;
            icons.add(button->getBounds());
        }
    }
    auto* display = findControl<juce::ComboBox>(main,TRANS("Track display mode"));
    auto* meterMode = findControl<MeterSelector>(main,TRANS("Mixer meter mode"));
    if (!display || !meterMode) return 430;
    display->setSelectedId(1,juce::dontSendNotification);
    auto* console = dynamic_cast<MixerPanel*>(meterMode->getParentComponent());
    if (!console) return 430;
    auto* spectrum=dynamic_cast<juce::Button*>(meterMode->getChildComponent(1));
    auto* vu=dynamic_cast<juce::Button*>(meterMode->getChildComponent(0));
    if (!spectrum || !vu) return 430;
    spectrum->onClick();
    if (meterMode->selected()!=MeterSelector::Mode::spectrum || display->getSelectedId()!=1) return 431;
    vu->onClick();
    if (meterMode->selected()!=MeterSelector::Mode::vu) return 431;
    if (!click("Add melody track")) return 91;
    auto* melody = findControl<TrackRowSize>(main, tracks->getText() + " " + TRANS("track height"));
    if (!melody || melody->height() != 100) return 92;
    auto* arm = findControl<juce::TextButton>(main, tracks->getText() + " record arm");
    auto* input = findControl<juce::TextButton>(main, tracks->getText() + " MIDI input");
    if (!arm || !arm->isVisible() || input) return 105;
    auto* mixerArm = findControl<juce::TextButton>(main, tracks->getText() + " mixer record arm");
    if (!mixerArm) return 106;
    arm->onClick();
    if (!arm->getToggleState() || !mixerArm->getToggleState()) return 106;
    auto* mixIn = findControl<juce::TextButton>(main,tracks->getText()+" mixer input");
    auto* panel = descendant<MixerPanel>(main);
    auto* capture = panel ? dynamic_cast<juce::TextButton*>(panel->findChildWithID("mixer-capture-midi")) : nullptr;
    if (!mixIn || !mixIn->getButtonText().startsWith("IN") || !capture || !capture->isVisible() || capture->isEnabled()) return 270;
    auto* mixOut = findControl<juce::ComboBox>(main, tracks->getText() + " output");
    if (!mixOut || mixIn->getWidth() < 200 || mixIn->getHeight() < 26
        || mixOut->getBounds().getX() != mixIn->getX() || mixOut->getWidth() != mixIn->getWidth()
        || mixOut->getHeight() != mixIn->getHeight() || mixOut->getY() < mixIn->getBottom()) return 271;
    if (const auto path=juce::SystemStats::getEnvironmentVariable("OSTF_MIXER_ROUTE_PNG",{}); path.isNotEmpty()) {
        auto* strip=mixIn->getParentComponent();
        const auto crop=strip->getLocalBounds().withBottom(mixOut->getBottom()+4);
        juce::FileOutputStream out{juce::File(path)};
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(strip->createComponentSnapshot(crop,true,1.5f),out)) return 260;
    }
    {
        ostfstudio::MidiPerformanceBuffer recent;
        recent.push({1.,-1,1,60,1,85}); recent.push({1.25,-1,1,60,1,0});
        recent.push({1.5,-1,1,64,1,92}); recent.push({1.75,-1,1,64,1,0});
        std::vector<ostfstudio::MidiPerformanceBuffer::Edge> edges;
        auto end=recent.snapshot(edges);
        ostfstudio::TempoMap tempo(480); tempo.append(0,120);
        auto notes=recent.notes(edges,tempo,1920,8192,2.,-1);
        if(notes.size()!=2 || notes[0].startTick!=1920 || notes[0].endTick!=2160 || notes[1].startTick!=2400 || notes[1].velocity!=92) return 261;
        recent.push({3.,512,1,67,1,91}); recent.push({3.25,752,1,67,1,0});
        recent.consume(end); edges.clear(); recent.snapshot(edges);
        notes=recent.notes(edges,tempo,0,8192,4.,-1);
        if(notes.size()!=1 || notes[0].startTick!=512 || notes[0].endTick!=752) return 262;
    }
    mixerArm->onClick();
    if (arm->getToggleState() || mixerArm->getToggleState()) return 107;
    if (!click("Add chorus vocal track") || !click("Add drum / percussion track")
        || !click("Add audio track") || tracks->getNumItems() != 5) return 34;
    auto* audioEditor = dynamic_cast<AudioClipEditor*>(main.findChildWithID("audio-clip-editor"));
    if (!audioEditor || !audioEditor->isVisible() || audioEditor->getWidth() < 200) return 51;
    if (!audioEditor->recordRuler.chooseCycle || !audioEditor->recordRuler.cycleBars) return 67;
    audioEditor->recordRuler.chooseCycle(.12, .39);
    if (audioEditor->recordRuler.cycleBars().isEmpty()) return 68;
    audioEditor->channels.setSelectedId(2, juce::sendNotificationSync);
    const auto audioTrack = tracks->getSelectedId();
    auto* mixGain = findControl<juce::Slider>(main, tracks->getText() + " mixer input gain");
    auto* trackGain = findControl<juce::Slider>(main, tracks->getText() + " input gain");
    if (!mixGain || trackGain) {
        std::cerr << "Mixer / header input gain present " << bool(mixGain) << " / " << bool(trackGain) << '\n';
        return 264;
    }
    mixGain->setValue(6.5,juce::sendNotificationSync);
    tracks->setSelectedId(1, juce::sendNotificationSync);
    tracks->setSelectedId(audioTrack, juce::sendNotificationSync);
    // Snapping to tenths can round differently with fused multiply-add on arm64.
    if (std::abs(mixGain->getValue() - 6.5) > 1.0e-9) {
        std::cerr << "Restored mixer input gain " << mixGain->getValue() << " dB\n";
        return 264;
    }
    mixGain->setValue(0,juce::sendNotificationSync);
    tracks->setSelectedId(1, juce::sendNotificationSync);
    if (audioEditor->isVisible()) return 52;
    tracks->setSelectedId(audioTrack, juce::sendNotificationSync);
    if (audioEditor->channels.getSelectedId() != 2) return 69;
    if (!audioEditor->isVisible() || !main.isInterestedInFileDrag({"Splice sample.wav"})
        || !main.isInterestedInFileDrag({"notes.mid"})) return 53;
    main.setSize(1450, 1200);
    const auto sample = fixture.getParentDirectory().getParentDirectory().getParentDirectory()
        .getChildFile("examples/demo-songs/assets/glass-lantern-chimes.wav");
    const auto drop = audioEditor->getBounds().getCentre();
    auto* pane = descendant<PluginBrowser>(main);
    if (!click("Media library")) return 140;
    pane = descendant<PluginBrowser>(main);
    if (!pane) return 140;
    auto* assets = dynamic_cast<juce::Button*>(pane->findChildWithID("browser-samples"));
    auto* plugins = dynamic_cast<juce::Button*>(pane->findChildWithID("browser-plugins"));
    if (!assets || !plugins) return 141;
    if (!assets->getToggleState() || !pane->isVisible()) return 141;
    auto* files = descendant<juce::FileBrowserComponent>(*pane);
    if (!files || !files->isVisible() || !files->getDisplayComponent()) return 142;
    files->setRoot(sample.getParentDirectory());
    const juce::DragAndDropTarget::SourceDetails dragging("ostf-media:" + sample.getFullPathName(),files,drop);
    auto* dropTarget = dynamic_cast<juce::DragAndDropTarget*>(static_cast<juce::Component*>(&main));
    if (!dropTarget || !dropTarget->isInterestedInDragSource(dragging)) return 143;
    dropTarget->itemDropped(dragging);
    plugins->onClick();
    if (files->isVisible() || !plugins->getToggleState()) return 144;
    auto* search = dynamic_cast<juce::TextEditor*>(pane->findChildWithID("plugin-search"));
    auto* tree = descendant<juce::TreeView>(*pane);
    if (!search || !search->isVisible() || !tree || !tree->getRootItem()) return 362;
    // Exercise multiple manufacturers even on a clean machine with no installed VST3s.
    const auto appDir=studioBundleDirectory(juce::File::getSpecialLocation(juce::File::currentExecutableFile));
    const auto devices=developmentDeviceDirectory(appDir);
    if (devices!=juce::File{}) {
        for (const auto& def : ostfstudio::stockInstruments) {
            if (!def.label) continue;
            const auto bundle=devices.getChildFile(juce::String(def.name)+".vst3");
            if (!bundle.isDirectory()) continue;
            const auto found=std::find_if(pane->catalog_.begin(),pane->catalog_.end(),[&](const auto& type) {
                return type.name==def.displayName() && juce::File(type.fileOrIdentifier)==bundle;
            });
            if (found==pane->catalog_.end()) return 266;
            auto old=*found;
            old.name=def.originalDisplayName();
            auto restored=pane->find(old.createIdentifierString());
            if (!restored || !sameVst3Class(*found,*restored)) return 267;
        }
    }
    pane->catalog_.clear();
    for (auto manufacturer : {"Fixture Audio", "Fixture Instruments"}) {
        juce::PluginDescription instrument;
        instrument.pluginFormatName = "VST3";
        instrument.manufacturerName = manufacturer;
        instrument.name = instrument.manufacturerName + " Piano";
        instrument.isInstrument = true;
        pane->catalog_.add(instrument);
    }
    juce::PluginDescription tool;
    tool.pluginFormatName="VST3";
    tool.manufacturerName="Fixture Audio";
    tool.name="Phrase Mapper";
    tool.category="Instrument|OstfTool";
    tool.isInstrument=true;
    pane->catalog_.add(tool);
    auto second=tool;
    second.name="Beat Mapper";
    second.manufacturerName="Fixture Instruments";
    second.category="Fx|OstfTool";
    second.isInstrument=false;
    pane->catalog_.add(second);
    auto fx=second;
    fx.name="OSTF Tool Echo";
    fx.category="Fx|OstfToolbox";
    pane->catalog_.add(fx);
    pane->discovered_ = pane->catalog_;
    pane->refreshTree();
    const auto makers = tree->getRootItem()->getNumSubItems();
    auto* vendor = dynamic_cast<juce::ComboBox*>(pane->findChildWithID("plugin-manufacturer"));
    if (!vendor || vendor->getNumItems()<2) return 365;
    vendor->setSelectedId(2,juce::sendNotificationSync);
    if (tree->getRootItem()->getNumSubItems()!=1 || tree->getRootItem()->getSubItem(0)->getUniqueName()!=vendor->getText()) return 366;
    search->setText("no-match-9b218b8a",false); search->onTextChange();
    if (tree->getRootItem()->getNumSubItems()!=0) return 363;
    search->setText({},false); search->onTextChange();
    if (tree->getRootItem()->getNumSubItems()!=1) return 367;
    vendor->setSelectedId(1,juce::sendNotificationSync);
    if (tree->getRootItem()->getNumSubItems()!=makers) return 364;
    auto selectKind=[&](const char* id) {
        auto* button=dynamic_cast<juce::TextButton*>(pane->findChildWithID(id));
        if (!button || !button->isVisible() || button->getWidth()<=0) return false;
        button->setToggleState(true,juce::sendNotificationSync);
        return true;
    };
    auto visibleKinds=[&] {
        juce::StringArray ids;
        auto* root=tree->getRootItem();
        for (int i=0;i<root->getNumSubItems();++i) {
            auto* group=root->getSubItem(i);
            for (int j=0;j<group->getNumSubItems();++j) ids.add(group->getSubItem(j)->getUniqueName());
        }
        return ids;
    };
    if (!selectKind("plugin-type-tools") || visibleKinds()!=juce::StringArray{tool.createIdentifierString(),second.createIdentifierString()}) return 518;
    const auto expectedToolTip = tool.name + " [" + TRANS("Legacy VST3") + "] · " + TRANS("OSTF Tools") + "\n" + TRANS("Right-click for OSTF SDK proposals.");
    if (tree->getRootItem()->getSubItem(0)->getSubItem(0)->getTooltip() != expectedToolTip) return 513;
    vendor->setSelectedId(2,juce::sendNotificationSync);
    search->setText("mapper",false); search->onTextChange();
    if (visibleKinds()!=juce::StringArray{tool.createIdentifierString()}) return 514;
    vendor->setSelectedId(1,juce::sendNotificationSync);
    search->setText({},false); search->onTextChange();
    if (!selectKind("plugin-type-effects") || visibleKinds()!=juce::StringArray{fx.createIdentifierString()}) return 515;
    search->setText("no-match-9b218b8a",false);
    vendor->setSelectedId(2,juce::dontSendNotification);
    pane->showInstruments();
    if (visibleKinds().size()!=2 || search->getText().isNotEmpty() || vendor->getSelectedId()!=1
        || visibleKinds().contains(fx.createIdentifierString())) return 519;
    if (!selectKind("plugin-type-instruments") || visibleKinds().size()!=2 || visibleKinds().contains(tool.createIdentifierString())) return 516;
    // The plug-in list keeps OSTF Tools on their own tab.
    if (!selectKind("plugin-type-all") || visibleKinds().size()!=3 || !visibleKinds().contains(fx.createIdentifierString())
        || visibleKinds().contains(tool.createIdentifierString()) || visibleKinds().contains(second.createIdentifierString())) return 517;
    const auto* imported = audioEditor->sourceClip();
    if (!imported || imported->localFile != sample || imported->durationTicks <= 0) return 54;
    auto* loopButton = dynamic_cast<juce::Button*>(audioEditor->findChildWithID("audio-loop"));
    auto* warpButton = dynamic_cast<juce::Button*>(audioEditor->findChildWithID("audio-warp"));
    if (!loopButton || !warpButton || !loopButton->isEnabled() || !warpButton->isEnabled()) return 55;
    loopButton->setToggleState(true, juce::sendNotificationSync);
    if (!audioEditor->sourceClip()->timing.loop) return 56;
    warpButton->setToggleState(true, juce::sendNotificationSync);
    imported = audioEditor->sourceClip();
    if (!imported->timing.loop || !imported->timing.cycleTicks) return 368;
    if (!imported->timing.preservePitch) return 369;
    auto* clipLane = findControl<EditorClipLane>(main, TRANS("Clips"));
    const auto audioGrid = audioEditor->recordRuler.getBounds();
    if (!clipLane || clipLane->clips.empty()
        || main.getLocalArea(&audioEditor->recordRuler, audioEditor->recordRuler.getLocalBounds()).getX() != clipLane->getX()
        || audioGrid.getWidth() != clipLane->getWidth() || audioEditor->channels.getRight() > audioGrid.getX()) return 132;
    auto* audioGrip = findControl<TrackRowSize>(main, tracks->getText() + " " + TRANS("track height"));
    auto* upperRuler = audioGrip ? dynamic_cast<ArrangementRuler*>(audioGrip->getParentComponent()->findChildWithID("arrangement-ruler")) : nullptr;
    if (!upperRuler) return 138;
    const auto upperArea = main.getLocalArea(upperRuler, upperRuler->getLocalBounds()).withTrimmedLeft(upperRuler->headerWidth);
    if (upperArea.getX() != clipLane->getX() || upperArea.getRight() != clipLane->getRight()) return 139;
    const auto bars = audioEditor->recordRuler.visibleBars();
    const auto shown = bars.getIntersectionWith(clipLane->clips.front().bars);
    if (shown.isEmpty()) return 133;
    const auto editorPoint = juce::Point<float>(
        float(audioGrid.getX() + ((shown.getStart() + shown.getLength() * .25) - bars.getStart()) * audioGrid.getWidth() / bars.getLength()),
        float(audioGrid.getBottom() + (audioEditor->getHeight() - audioGrid.getBottom()) / 4));
    const auto gesture = [](juce::Component* target, juce::Point<float> from, juce::Point<float> to) {
        const auto time = juce::Time::getCurrentTime();
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), to,
            juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, target, target, time, from, time, 1, from != to);
    };
    audioEditor->mouseDoubleClick(gesture(audioEditor, editorPoint, editorPoint));
    if (imported->timing.markers.size() != 1) return 57;
    auto later = editorPoint.translated(65, 0);
    audioEditor->mouseDown(gesture(audioEditor, editorPoint, editorPoint));
    audioEditor->mouseDrag(gesture(audioEditor, editorPoint, later));
    audioEditor->mouseUp(gesture(audioEditor, editorPoint, later));
    if (imported->timing.markers[0].position <= imported->timing.markers[0].source) return 58;
    auto* grip = findControl<TrackRowSize>(main, tracks->getText() + " " + TRANS("track height"));
    if (!grip) return 59;
    const auto row = main.getLocalArea(grip, grip->getLocalBounds());
    const auto timeline = main.getLocalArea(&main, main.getLocalBounds());
    // Ask the hit-tested right edge (the amber grip) for its actual pixel, regardless of saved zoom or UI scale.
    const auto snapshot = main.createComponentSnapshot(timeline);
    int edge = -1;
    const int rowY = row.getY() - 6;
    for (int x = row.getX() + 150; x < row.getRight(); ++x)
        if (snapshot.getPixelAt(x, rowY).getARGB() == 0xffffc479) edge = x;
    if (edge < 0) return 60;
    const juce::Point<float> edgePoint{float(edge), float(rowY)};
    const auto extendTo = edgePoint.translated(50, 0);
    const auto length = imported->durationTicks;
    main.mouseDown(gesture(&main, edgePoint, edgePoint));
    main.mouseDrag(gesture(&main, edgePoint, extendTo));
    main.mouseUp(gesture(&main, edgePoint, extendTo));
    if (imported->durationTicks <= length) return 61;
    const auto selected = tracks->getText();
    auto trackActions = model.getMenuForIndex(3, {});
    for (juce::PopupMenu::MenuItemIterator it(trackActions); it.next();)
        if (it.getItem().text == TRANS("Duplicate track") && it.getItem().isEnabled)
            model.menuItemSelected(it.getItem().itemID, 2);
    if (tracks->getNumItems() != 6 || !tracks->getText().startsWith(selected)) return 35;
    auto enableClipFit = [&model] {
        juce::Array<int> toggled;
        for (const auto* caption : {"Chord fit", "Scale fit"}) {
            auto viewMenu = model.getMenuForIndex(1, {});
            for (juce::PopupMenu::MenuItemIterator it(viewMenu, true); it.next();)
                if (it.getItem().text == juce::translate(caption) && !it.getItem().isTicked) {
                    toggled.add(it.getItem().itemID);
                    model.menuItemSelected(it.getItem().itemID, 1);
                    break;
                }
        }
        return toggled;
    };
    const auto audioToggles = enableClipFit();
    auto* firstAudio = findControl<TrackRowSize>(main, selected + " " + TRANS("track height"));
    auto* copiedAudio = findControl<TrackRowSize>(main, tracks->getText() + " " + TRANS("track height"));
    if (!firstAudio || !copiedAudio || copiedAudio->getY() - firstAudio->getY() != copiedAudio->height()) return 108;
    for (int i = audioToggles.size(); --i >= 0;) model.menuItemSelected(audioToggles[i], 1);
    if (!click("Add bus track") || !click("Add return track")) return 36;
    const auto* busC = findControl<TrackRowSize>(main, "Bus 3 track height");
    const auto* return2 = findControl<TrackRowSize>(main, "Return 2 track height");
    if (!busC || !busC->isVisible() || !return2 || !return2->isVisible()) return 37;
    auto& desktop = juce::Desktop::getInstance();
    const auto scale = desktop.getGlobalScaleFactor();
    const bool atMaxScale = scale >= 1.5f;
    if (!click(atMaxScale ? "Zoom out interface" : "Zoom in interface") || scale == desktop.getGlobalScaleFactor()
        || !click(atMaxScale ? "Zoom in interface" : "Zoom out interface") || scale != desktop.getGlobalScaleFactor()) return 38;
    main.setSize(1450, 1200);
    {
        std::unique_ptr<OstfpPreview> source;
        juce::FileInputStream input(fixture);
        if (readOstfpPreview(input,source).failed()) return 96;
        auto it = std::find_if(source->pitchedNotes.begin(), source->pitchedNotes.end(), [](const auto& n){ return !n.empty(); });
        if (it == source->pitchedNotes.end()) return 97;
        const int index = int(it - source->pitchedNotes.begin());
        ImportResultRow importedRow("Drop test",*source,index);
        auto* dropRuler = busC->getParentComponent()->findChildWithID("arrangement-ruler");
        if (!dropRuler) return 98;
        const auto pos = main.getLocalPoint(dropRuler,juce::Point<int>(12,4));
        const auto count = tracks->getNumItems();
        // Resolve the receiving component from the arrangement position, just as JUCE
        // does when a row from a separate drag container is released over a child.
        struct Review : juce::Component, juce::DragAndDropContainer {} review;
        juce::Viewport viewport;
        juce::Component rows;
        rows.addAndMakeVisible(importedRow);
        viewport.setViewedComponent(&rows, false);
        review.addAndMakeVisible(viewport);
        if (!importedRow.getViewportIgnoreDragFlag()
            || juce::DragAndDropContainer::findParentDragContainerFor(&importedRow) != &review) return 99;
        juce::DragAndDropTarget::SourceDetails details("ostf-import-result", &importedRow, {});
        juce::DragAndDropTarget* receiver = nullptr;
        for (auto* hit = main.getComponentAt(pos); hit != nullptr; hit = hit->getParentComponent()) {
            auto* target = dynamic_cast<juce::DragAndDropTarget*>(hit);
            if (target && target->isInterestedInDragSource(details)) {
                receiver = target;
                details.localPosition = hit->getLocalPoint(&main, pos);
                break;
            }
        }
        if (!receiver) return 99;
        receiver->itemDragMove(details);
        receiver->itemDropped(details);
        if (tracks->getNumItems() != count+1 || tracks->getText()!=juce::String::fromUTF8(source->trackLanes[index].label)) return 100;
    }
    {
        if (!click("Mixer")) return 251;
        auto* mixer = descendant<MixerPanel>(main);
        if (!mixer || !mixer->isVisible()) return 251;
        auto* listen = findControl<juce::TextButton>(*mixer, TRANS("Monitor Cue on the selected Master output"));
        auto* cueStatus = findControl<juce::Label>(*mixer, TRANS("Cue output"));
        if (!listen || !cueStatus || listen->getToggleState()) return 254;
        mixer->setHardwareOutputLabels({},{},false);
        mixer->setActiveOutputCount(2);
        if (cueStatus->getText() != TRANS("Out 3-4 inactive")) return 254;
        listen->setToggleState(true, juce::sendNotificationSync);
        if (cueStatus->getText() != TRANS("Out 1-2")) return 254;
        mixer->setActiveOutputCount(4);
        if (cueStatus->getText() != TRANS("Out 1-2 + 3-4")) return 254;
        listen->setToggleState(false, juce::sendNotificationSync);
        if (cueStatus->getText() != TRANS("Out 3-4")) return 254;
        auto* addBus = findControl<juce::TextButton>(*mixer, TRANS("Add bus track"));
        auto* addReturn = findControl<juce::TextButton>(*mixer, TRANS("Add return track"));
        auto* output = findControl<juce::ComboBox>(*mixer, tracks->getItemText(0) + " output");
        if (!addBus || !addReturn || !output || addBus->getRight() > addReturn->getX()
            || main.getComponentAt(main.getLocalPoint(addBus, addBus->getLocalBounds().getCentre())) != addBus) return 251;
        auto* masterMute = findControl<juce::TextButton>(*mixer, TRANS("Master") + " mute");
        auto* masterMeter = findControl<LevelMeter>(*mixer,"Master stereo peak meter");
        if (!masterMute || !masterMeter || !masterMeter->isVisible() || masterMeter->getWidth()<34
            || masterMeter->getHeight()<65) return 258;
        const auto masterArea = mixer->getLocalArea(masterMute->getParentComponent(),masterMute->getParentComponent()->getLocalBounds());
        const auto trackArea = mixer->getLocalArea(output->getParentComponent(),output->getParentComponent()->getLocalBounds());
        auto* masterOut=findControl<juce::TextButton>(*mixer,"Master hardware output");
        auto* cueOut=findControl<juce::TextButton>(*mixer,"Cue hardware output");
        if (!masterOut || !cueOut || !masterOut->isVisible() || !cueOut->isVisible()) {
            std::cerr << "Missing Master or Cue hardware output selector\n";
            return 264;
        }
        auto* outputViewport = cueStatus->findParentComponentOfClass<juce::Viewport>();
        auto* sourceViewport = output->findParentComponentOfClass<juce::Viewport>();
        if (!sourceViewport || !outputViewport || masterArea.getWidth() <= trackArea.getWidth()
            || mixer->getLocalArea(sourceViewport, sourceViewport->getLocalBounds()).getRight() > outputViewport->getX()
            || mixer->getLocalArea(outputViewport, outputViewport->getLocalBounds()).getRight() > masterArea.getX()) return 258;
        const auto masterPoint = mixer->getLocalPoint(masterOut,masterOut->getLocalBounds().getCentre());
        if (mixer->dropTargetAt(masterPoint,true)!=0) {
            std::cerr << "Master drop point " << masterPoint.toString() << " in mixer " << mixer->getLocalBounds().toString() << '\n';
            return 265;
        }
        const auto viewPosition = outputViewport->getViewPosition();
        outputViewport->setViewPositionProportionately(1.,0.);
        const auto cuePoint = mixer->getLocalPoint(cueOut,cueOut->getLocalBounds().getCentre());
        if (mixer->dropTargetAt(cuePoint,true)) {
            std::cerr << "Cue drop point " << cuePoint.toString() << ", viewport " << outputViewport->getBounds().toString() << '\n';
            return 266;
        }
        outputViewport->setViewPosition(viewPosition);
        const auto returns = mixer->returnCount();
        for (auto bus = mixer->routing().busCount; bus < ostfstudio::maxMixerBuses; ++bus) {
            if (!addBus->isEnabled()) return 252;
            addBus->onClick();
            if (mixer->routing().busCount != bus + 1 || mixer->returnCount() != returns
                || !findControl<juce::TextButton>(*mixer, MixerPanel::busName(bus) + " mute")) return 252;
            output->setSelectedId(int(bus) + 2, juce::sendNotificationSync);
            if (output->getText() != TRANS("Out: ") + MixerPanel::busName(bus)
                || mixer->channel(size_t(tracks->getItemId(0) - 1)).outputBus != int(bus)) return 253;
        }
        if (addBus->isEnabled() || !addReturn->isEnabled()) return 254;
        const auto firstTrack = tracks->getItemText(0);
        const auto* pan = findControl<juce::Slider>(*mixer, firstTrack + " mixer pan");
        if (!pan || pan->getSliderStyle() != juce::Slider::RotaryHorizontalVerticalDrag
            || findControl<juce::Slider>(main,firstTrack + " pan")) return 259;
        const size_t selected = size_t(tracks->getItemId(0) - 1);
        auto sendTitle = [&](size_t r) {
            return firstTrack + " / " + TRANS("Send: ") + mixer->outputName(ostfstudio::returnOutput(r));
        };
        for (auto r = returns; r < ostfstudio::maxMixerReturns; ++r) {
            const auto placeholder = firstTrack + " / " + TRANS("Send: ") + TRANS("Return ") + juce::String(int(r + 1));
            auto* inactive = findControl<juce::Slider>(*mixer, placeholder);
            if (!inactive || inactive->isEnabled() || !inactive->isVisible()) return 259;
            if (!addReturn->isEnabled()) return 259;
            addReturn->onClick();
            auto* knob = findControl<juce::Slider>(*mixer, sendTitle(r));
            if (!knob || !knob->isEnabled() || mixer->returnCount() != r+1) return 259;
            knob->setValue(34, juce::sendNotificationSync);
            if (std::abs(mixer->channel(selected).returnSends[r] - .34f) > .001f) return 259;
        }
        auto module = mixer->channelModule(selected, [] { return true; });
        auto* sends = dynamic_cast<juce::Viewport*>(module->findChildWithID("inspector-sends"));
        if (!sends || !sends->getViewedComponent() || module->getHeight()>330
            || sends->getHeight()<4*46 || sends->getViewedComponent()->getHeight()!=int(ostfstudio::maxMixerReturns)*46) return 260;
        sends->setViewPosition(0, sends->getViewedComponent()->getHeight());
        if (sends->getViewArea().getBottom()!=sends->getViewedComponent()->getHeight()) return 261;
        const auto snapshot=juce::SystemStats::getEnvironmentVariable("OSTF_INSPECTOR_RETURNS_PNG",{});
        if (snapshot.isNotEmpty()) {
            juce::FileOutputStream out{juce::File(snapshot)};
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(module->createComponentSnapshot(module->getLocalBounds()),out)) return 262;
        }
        if (addReturn->isEnabled() || !click("Piano Roll")) return 254;
    }
    if (!main.openDocument(fixture)) return 1;
    {
        auto* divider = dynamic_cast<EditorDivider*>(main.findChildWithID("piano-divider"));
        auto menu = model.getMenuForIndex(1, {});
        int mixerId = 0, pianoId = 0;
        for (juce::PopupMenu::MenuItemIterator it(menu); it.next();) {
            if (it.getItem().text == TRANS("Mixer")) mixerId = it.getItem().itemID;
            if (it.getItem().text == TRANS("Piano Roll")) pianoId = it.getItem().itemID;
        }
        if (!divider || !mixerId || !pianoId) return 135;
        model.menuItemSelected(mixerId,1);
        if (!divider->isVisible() || !divider->resizeAt) return 136;
        const int y = divider->getY();
        divider->resizeAt(y + (y > main.getHeight()/2 ? -46 : 46));
        if (std::abs(divider->getY() - y) < 20) return 137;
        divider->resizeAt(y);
        model.menuItemSelected(pianoId,1);
    }
    auto* guitar = findControl<TrackRowSize>(main, "Lead Guitar track height");
    auto* bass = findControl<TrackRowSize>(main, "Bass track height");
    auto* master = findControl<TrackRowSize>(main, "Master track height");
    auto* scroll = dynamic_cast<juce::ScrollBar*>(main.findChildWithID("arrangement-vertical-scroll"));
    if (!guitar || !bass || !master || !scroll) return 2;
    auto reachable = [&](TrackRowSize& row) {
        return main.getComponentAt(main.getLocalPoint(&row, juce::Point<int>{10, 2})) == &row;
    };
    if (master->height() != 100 || bass->height() != 100) return 70;
    auto* tempo = dynamic_cast<TempoEditor*>(main.findChildWithID("tempo-editor"));
    auto* barRuler = guitar->getParentComponent()->findChildWithID("arrangement-ruler");
    auto* topRuler = dynamic_cast<ArrangementRuler*>(barRuler);
    if (!tempo || !topRuler || main.getName().contains(TRANS("Unsaved changes"))) return 75;
    const auto rulerArea = main.getLocalArea(barRuler, barRuler->getLocalBounds());
    for (int y = rulerArea.getBottom() + 2; y < main.getLocalPoint(guitar, juce::Point<int>{0, 0}).y && !tempo->isVisible(); y += 10) {
        const juce::Point<float> header{float(rulerArea.getX() + topRuler->headerWidth - 12), float(y)};
        main.mouseDown(gesture(&main, header, header));
    }
    if (!tempo->isVisible() || tracks->isVisible() || audioEditor->isVisible()) return 76;
    using ostfstudio::commonKeyTones;
    if (commonKeyTones(20,8)!=7 || commonKeyTones(20,21)!=6 || commonKeyTones(20,14)!=2
        || commonKeyTones(12,1)!=6 || commonKeyTones(0,2)!=-1) return 141;
    auto* picker = findControl<juce::ComboBox>(main, TRANS("Analysis model"));
    auto* refresh = findControl<juce::TextButton>(main, TRANS("Refresh models"));
    auto* deck = dynamic_cast<TransportPanel*>(main.findChildWithID("transport"));
    if (!deck || !deck->click.getClickingTogglesState() || deck->countIn.getNumItems() != 9
        || !picker || !refresh || picker->getParentComponent() != &main || refresh->getParentComponent() != &main
        || connection->getY() < menus->getBottom() || connection->getBottom() > deck->getY()
        || connection->getX() < main.getWidth() / 2) return 140;
    if (findControl<juce::Component>(main,TRANS("Prompt guide")) || findControl<juce::TextEditor>(main,TRANS("Project notes"))) return 141;
    const auto columns = tempo->timelineColumns();
    if (tempo->getX() + columns.getStart() != rulerArea.getX() + topRuler->headerWidth
        || tempo->getX() + columns.getEnd() != rulerArea.getRight()) return 82;
    const juce::Point<float> rampStart{float(columns.getStart() + columns.getLength()/8), 100.f},
                            rampEnd{float(columns.getStart() + columns.getLength()/2), 75.f};
    tempo->mouseDown(gesture(tempo, rampStart, rampStart));
    tempo->mouseDrag(gesture(tempo, rampStart, rampEnd));
    tempo->mouseUp(gesture(tempo, rampStart, rampEnd));
    if (!main.getName().contains(TRANS("Unsaved changes"))) return 77;
    if (!main.keyPressed(juce::KeyPress('Z', juce::ModifierKeys::commandModifier, 0))
        || main.getName().contains(TRANS("Unsaved changes"))) return 78;
    if (!reachable(*guitar))
        scroll->setCurrentRangeStart(scroll->getCurrentRangeStart() + guitar->getBottom()
            - guitar->getParentComponent()->getHeight() + 4, juce::sendNotificationSync);
    const auto trackPoint = main.getLocalPoint(guitar, juce::Point<int>{12, -8}).toFloat();
    main.mouseDown(gesture(&main, trackPoint, trackPoint));
    if (tempo->isVisible() || !tracks->isVisible()) return 79;
    if (!reachable(*guitar)) return 3;
    auto& overlay = *guitar->getParentComponent();
    const std::array<juce::Button*, 4> headerButtons{
        findControl<juce::TextButton>(overlay, "Lead Guitar mute"),
        findControl<juce::TextButton>(overlay, "Lead Guitar solo"),
        findControl<juce::TextButton>(overlay, "Lead Guitar record arm"),
        findControl<ViewButton>(overlay, "Lead Guitar Cue")
    };
    for (const int rowHeight : {TrackRowSize::normal, TrackRowSize::minimum, guitar->height()}) {
        guitar->assignHeight(rowHeight);
        guitar->changed();
        int previousRight = 0;
        for (auto* button : headerButtons) {
            if (!button || !button->isVisible() || button->getX() < previousRight
                || main.getComponentAt(main.getLocalPoint(button, button->getLocalBounds().getCentre())) != button)
                return 250;
            previousRight = button->getRight();
        }
    }
    const int bassY = bass->getY();
    const int fitHeight = bassY - guitar->getY() - bass->height();
    if (fitHeight != 0 && fitHeight != 16 && fitHeight != 32) return 72;
    const auto bassPosition = [&](int h) { return bassY + h - 100; };
    guitar->mouseDown(pointer(*guitar, 2));
    guitar->mouseDrag(pointer(*guitar, 82));
    if (!guitar->expanded() || guitar->height() != 100 + 80
        || bass->getY() != bassPosition(180) || bass->height() != 100) return 4;
    // The guitar enters at bar 11, just past the default ten-bar viewport.
    auto* horizontal = dynamic_cast<juce::ScrollBar*>(main.findChildWithID("arrangement-horizontal-scroll"));
    if (!horizontal || std::abs(horizontal->getCurrentRange().getLength() - 10.0) > 0.1) return 71;
    horizontal->setCurrentRangeStart(11.0, juce::sendNotificationSync);
    const auto image = main.createComponentSnapshot(main.getLocalBounds());
    const juce::Image::BitmapData pixels(image, juce::Image::BitmapData::readOnly);
    bool hasNotePreview = false;
    for (int y = 0; y < image.getHeight() && !hasNotePreview; ++y)
        for (int x = 425; x < image.getWidth(); ++x)
            if (pixels.getPixelColour(x, y) == juce::Colour(0xffb3ebdc)) { hasNotePreview = true; break; }
    if (!hasNotePreview) return 5;
    guitar->mouseDoubleClick(pointer(*guitar, 2));
    if (!guitar->compact() || bass->getY() != bassPosition(TrackRowSize::minimum)) return 6;
    guitar->mouseDoubleClick(pointer(*guitar, 2));
    if (guitar->height() != 100 + 80) return 7;
    main.setSize(790, 570);
    if (!scroll->isVisible()) return 8;
    scroll->setCurrentRangeStart(scroll->getMaximumRangeLimit(), juce::sendNotificationSync);
    auto* lastReturn = findControl<TrackRowSize>(main, "Return 1 track height");
    auto* ruler = master->getParentComponent()->findChildWithID("arrangement-ruler");
    if (!lastReturn || !reachable(*lastReturn) || reachable(*guitar) || !ruler || ruler->getY() != 0) return 9;
    // A short viewport can fit fewer than four output strips beneath the pinned ruler.
    if (master->getY() < ruler->getBottom())
        scroll->setCurrentRangeStart(scroll->getCurrentRangeStart() + master->getY() - ruler->getBottom(), juce::sendNotificationSync);
    if (!reachable(*master)) return 43;
    master->mouseDown(pointer(*master, 2));
    master->mouseDrag(pointer(*master, 55));
    if (!master->expanded() || !guitar->expanded()) return 10;

    auto* busA = findControl<TrackRowSize>(main, "Bus 1 track height");
    auto* busB = findControl<TrackRowSize>(main, "Bus 2 track height");
    auto* drums = findControl<TrackRowSize>(main, "Drums track height");
    if (!busA || !busB || !drums || !choose(TRANS("Output tracks"))) return 19;
    if (height->getTextFromValue(height->getValue()) != TRANS("Mixed")) return 20;
    height->setValue(94, juce::sendNotificationSync);
    if (master->height() != 94 || busA->height() != 94 || busB->height() != 94 || !guitar->expanded()) return 21;
    if (!choose(TRANS("Buses"))) return 22;
    height->setValue(38, juce::sendNotificationSync);
    if (master->height() != 94 || busA->height() != 38 || busB->height() != 38) return 23;
    if (!choose(TRANS("Drum tracks"))) return 24;
    height->setValue(79, juce::sendNotificationSync);
    if (drums->height() != 79 || bass->height() != 100) return 25;
    if (!choose(TRANS("Timeline lanes"))) return 26;
    scroll->setCurrentRangeStart(0, juce::sendNotificationSync);
    const int beforeLanes = bass->getY();
    height->setValue(62, juce::sendNotificationSync);
    if (bass->getY() <= beforeLanes || bass->height() != 100) return 27;
    if (ruler->getHeight() != 62 || group->getLookAndFeel().getPopupMenuFont().getHeight() < 15.f) return 62;
    auto* basics = dynamic_cast<SongBasicsPanel*>(main.findChildWithID("song-basics-strip"));
    if (!basics || !basics->isVisible() || !basics->advanced || !basics->commit ||
        basics->getHeight() != SongBasicsPanel::stripHeight || basics->getBottom() > scroll->getY()) return 63;
    basics->commit(SongBasicsPanel::title, "Edited title", 0);
    if (!main.getName().contains("Edited title") || !main.getName().contains(TRANS("Unsaved changes"))) return 65;
    basics->commit(SongBasicsPanel::key, {}, 10 + 8 * 3 + 1);
    auto* keys = dynamic_cast<juce::ComboBox*>(basics->findChildWithID("song-base-key"));
    if (!keys || keys->getText() != "Eb minor") return 66;
    if (!choose(TRANS("All tracks"))) return 28;
    height->setValue(35, juce::sendNotificationSync);
    if (!guitar->compact() || !drums->compact() || !master->compact() || !bass->compact()) return 29;

    // Fit badges must not add space between neighbouring pitched tracks.
    const auto toggled = enableClipFit();
    if (!choose(TRANS("Arrangement tracks"))) return 73;
    for (int h : {100, 155, 42}) {
        height->setValue(h, juce::sendNotificationSync);
        if (guitar->height() != h || bass->height() != h || bass->getY() - guitar->getY() != h) return 74;
    }
    for (int i = toggled.size(); --i >= 0;) model.menuItemSelected(toggled[i], 1);

    // Paint independent L/R peaks and confirm silence and overload colours in both orientations.
    for (bool vertical : {false, true}) {
        LevelMeter meter(vertical);
        meter.setSize(vertical ? 16 : 120, vertical ? 120 : 16);
        meter.update({1.1f, 0.f}, 1.0);
        const auto lit = meter.createComponentSnapshot(meter.getLocalBounds());
        if (lit.getPixelAt(vertical ? 4 : 118, vertical ? 1 : 4) != juce::Colour(0xffff5654)
            || lit.getPixelAt(vertical ? 12 : 60, vertical ? 60 : 12) != juce::Colour(0xff152026)) return 11;
        meter.clear();
        meter.update({juce::Decibels::decibelsToGain(-12.f),0.f},2.);
        meter.update({},3.);
        const auto heldImage = meter.createComponentSnapshot(meter.getLocalBounds());
        if (heldImage.getPixelAt(vertical?4:97,vertical?25:4) != juce::Colour(0xfff6ecc5)) {
            std::cerr << "Missing held peak on " << (vertical ? "vertical" : "horizontal") << " meter\n";
            return 263;
        }
        meter.update({}, 8.0);
        const auto silent = meter.createComponentSnapshot(meter.getLocalBounds());
        if (silent.getPixelAt(vertical ? 4 : 60, vertical ? 60 : 4) != juce::Colour(0xff152026)) return 12;
    }
    tracks->setSelectedItemIndex(0,juce::sendNotificationSync);
    if (!click("Live session")) return 284;
    auto* matrix = descendant<LiveSectionMatrix>(main);
    auto* session = descendant<LiveSections>(main);
    auto* sectionGrid = descendant<PianoNoteGrid>(main);
    auto* selector = descendant<LiveTrackSelector>(main);
    if (!matrix || !matrix->isVisible() || !session || session->sections.empty() || !sectionGrid || !selector) return 285;
    const auto last = int(session->sections.size()) - 1;
    session->list.selectRow(last);
    session->changeRepeats(last, 1);
    if (!click("Arrangement") || !click("Live session") || session->selected != last || session->sections.back().repeats != 2) return 287;
    int guitarItem = -1;
    for (int i=0; i<tracks->getNumItems(); ++i) if (tracks->getItemText(i)=="Lead Guitar") guitarItem=i;
    if (guitarItem<0) return 291;
    const int other = (guitarItem+1)%tracks->getNumItems();
    juce::PropertySet livePrefs;
    selector->openDocument("smoke-live",livePrefs);
    selector->toggleTrack(other);
    if (selector->includesTrack(other) || !selector->includesTrack(guitarItem)) return 303;
    selector->openDocument("different-song",livePrefs);
    if (!selector->includesTrack(other)) return 306;
    selector->openDocument("smoke-live",livePrefs);
    if (selector->includesTrack(other)) return 307;
    selector->toggleTrack(other);
    const auto previousSize = main.getLocalBounds();
    main.setSize(1450,1000);
    const auto firstName = session->sections[0].name;
    auto* firstSlot = findControl<juce::TextButton>(*matrix, firstName + " / Lead Guitar");
    auto* moreRepeats = findControl<juce::TextButton>(*matrix, TRANS("Loop count") + " + / " + firstName);
    if (!matrix->isVisible() || session->isVisible() || !firstSlot || !moreRepeats) return 314;
    const auto beforeRepeats = session->sections[0].repeats;
    moreRepeats->onClick();
    if (session->selected != last || session->sections[0].repeats != beforeRepeats+1) return 315;
    firstSlot->onClick();
    if (tracks->getSelectedItemIndex()!=guitarItem || session->selected!=0
        || descendant<PianoNoteGrid>(main)!=sectionGrid || !sectionGrid->editable
        || !main.findChildWithID("piano-ruler")->isVisible()) return 316;
    const auto tick = session->range().getStart();
    const auto beforeInsert = sectionGrid->notes.size();
    sectionGrid->commit({{NoteEdit::insert,{tick,tick+1,51,90,true,{}}}});
    if (sectionGrid->notes.size()!=beforeInsert+1) return 317;
    const auto editId = sectionGrid->selection[0];
    const auto hasInserted = [&]{return std::any_of(sectionGrid->notes.begin(),sectionGrid->notes.end(),[&](const auto& n){return n.id==editId;});};
    if (editId.isEmpty() || !click("Arrangement") || !hasInserted()) return 318;
    sectionGrid->undoRedo(false);
    if (hasInserted() || !click("Live session") || !matrix->isVisible() || hasInserted()) return 319;
    const auto boundary = session->range().getEnd();
    sectionGrid->commit({{NoteEdit::insert,{boundary-1,boundary+32,54,90,true,{}}}});
    const auto crossing = sectionGrid->selection[0];
    if (crossing.isEmpty() || !std::any_of(sectionGrid->notes.begin(),sectionGrid->notes.end(),[&](const auto& n){
        return n.id==crossing && n.endTick==boundary+32; })) return 326;
    session->list.selectRow(1);
    if (sectionGrid->acceptsOnset(boundary-1)) return 327;
    sectionGrid->commit({{NoteEdit::erase,{boundary-1,boundary+32,54,90,true,crossing}}});
    if (!std::any_of(sectionGrid->notes.begin(),sectionGrid->notes.end(),[&](const auto& n){return n.id==crossing;})) return 328;
    session->list.selectRow(0);
    sectionGrid->undoRedo(false);
    if (const auto path = juce::SystemStats::getEnvironmentVariable("OSTF_LIVE_MATRIX_PNG",{}); path.isNotEmpty()) {
        juce::FileOutputStream out{juce::File(path)};
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(main.createComponentSnapshot(main.getLocalBounds()),out)) return 320;
    }
    auto* lowerMixer = dynamic_cast<juce::TextButton*>(main.findChildWithID("live-mixer"));
    auto* lowerPiano = dynamic_cast<juce::TextButton*>(main.findChildWithID("live-piano"));
    if (!lowerMixer || !lowerPiano) return 321;
    lowerMixer->onClick();
    if (!matrix->isVisible() || sectionGrid->isVisible()) return 322;
    lowerPiano->onClick();
    session->list.selectRow(last);
    main.setSize(previousSize.getWidth(), previousSize.getHeight());
    const auto area=session->range();
    const auto countBefore=sectionGrid->notes.size();
    sectionGrid->commit({{NoteEdit::insert,{area.getStart(),area.getStart()+1,47,93,true,{}}}});
    if(sectionGrid->notes.size()!=countBefore+1) return 292;
    sectionGrid->commit({{NoteEdit::insert,{area.getEnd(),area.getEnd()+1,47,93,true,{}}}});
    if(sectionGrid->notes.size()!=countBefore+1) return 293;
    matrix->editCell(size_t(other),last);
    if(tracks->getSelectedItemIndex()!=other) return 294;
    if (!click("Print lead sheet")) return 288;
    auto* sheet=descendant<ScoreView>(main);
    if (!sheet || !sheet->isVisible() || !sheet->showsLeadSheet() || !click("Print score") || sheet->showsLeadSheet()) return 289;
    if (!click("Arrangement")) return 290;
    if (!main.keyPressed(juce::KeyPress(juce::KeyPress::F1Key))) return 40;
    auto* guide = dynamic_cast<juce::DialogWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!guide || guide->getName() != TRANS("Shortcuts") || !guide->getContentComponent()) return 41;
    bool listsPlayback = false, listsRuler = false;
    for (auto* child : guide->getContentComponent()->getChildren())
        if (auto* label = dynamic_cast<juce::Label*>(child)) {
            listsPlayback |= label->getText() == TRANS("Play / stop");
            listsRuler |= label->getText() == TRANS("Click the bar ruler");
        }
    guide->exitModalState(0);
    if (!listsPlayback || !listsRuler) return 42;
    // A dropped AIFF must become a self-contained WAV asset with the same samples.
    juce::TemporaryFile aiffFile(".aiff");
    std::unique_ptr<juce::OutputStream> stream = aiffFile.getFile().createOutputStream();
    juce::AiffAudioFormat aiff;
    auto writer = aiff.createWriterFor(stream,juce::AudioFormatWriterOptions{}.withSampleRate(44100)
        .withNumChannels(1).withBitsPerSample(16));
    juce::AudioBuffer<float> source(1,128);
    source.clear();
    source.setSample(0,32,.5f);
    if (!writer || !writer->writeFromAudioSampleBuffer(source,0,128)) return 145;
    writer.reset();
    if (!click("Add audio track")) return 146;
    const auto position = audioEditor->getBounds().getCentre();
    main.filesDropped({aiffFile.getFile().getFullPathName()},position.x,position.y);
    const auto* decoded = audioEditor->sourceClip();
    if (!decoded || decoded->embedded.isEmpty() || !decoded->path.endsWith(".wav")) return 147;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(new juce::MemoryInputStream(decoded->embedded,false),true));
    if (!reader || reader->sampleRate != 44100 || reader->lengthInSamples != 128 || reader->numChannels != 1
        || !reader->read(&source,0,128,0,true,false) || std::abs(source.getSample(0,32)-.5f) > .0001f) return 148;
    return 0;
}
