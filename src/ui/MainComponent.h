#pragma once

namespace ostfstudio::tools { class NativeTool; }
namespace Steinberg { class FUnknown; }
namespace Steinberg::Vst { class IComponent; }
#include "ui/ControlTargetButton.h"
#include "ui/ConsoleLookAndFeel.h"
#include "ui/EditorClipLane.h"
#include "ui/ChordReview.h"
#include "ui/SystemUsageMeter.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <JuceHeader.h>
#include "ui/DeviceSettingsWindow.h"
#include "ui/TrackSendKnobs.h"
#include "ui/MidiDragButton.h"
#include "ui/MidiPerformanceBuffer.h"
#include "ui/OstfpPreview.h"
#include "ui/PluginBrowser.h"
#include "ui/PreviewTransport.h"
#include "ui/AudioExport.h"
#include "ui/ViewButton.h"
#include "ui/StripButton.h"
#include "ui/ArrangementRuler.h"
#include "ui/AudioClipEditor.h"
#include "ui/TempoEditor.h"
#include "ui/GlobalLaneEditor.h"
#include "ui/PianoInspector.h"
#include "ui/VocalLane.h"
#include "ui/ProjectNotes.h"
#include "ui/LaneMemo.h"
#include "ui/SongLoadingOverlay.h"
#include "ui/PerformanceEditor.h"
#include "ui/DrumSteps.h"
#include "ui/DrumPads.h"
#include "ui/ControllerSurface.h"
#include "ui/MidiActivityLamp.h"
#include "ui/MidiVelocityMeter.h"
#include "ui/LiveSections.h"
#include "ui/LiveTrackSelector.h"
#include "ui/LiveSectionMatrix.h"
#include "ui/LiveChordGuide.h"
#include "ui/TrackRowSize.h"
#include "ui/ScoreView.h"
#include "ui/TransportPanel.h"
#include "ui/SongBasicsPanel.h"
#include "ui/TheoryGuide.h"


struct MotifSession;
namespace ostfstudio { struct SdkClipDestination; struct SdkScoreInspection; struct SequenceSession; }

class MainComponent final : public juce::Component, public juce::TooltipClient, public juce::DragAndDropContainer,
                            public juce::FileDragAndDropTarget, public juce::DragAndDropTarget, private juce::MenuBarModel, private juce::MidiInputCallback, private juce::Timer, private juce::ScrollBar::Listener {
public:
    explicit MainComponent(ostfstudio::HostAudio* host = nullptr);
    bool saveHostProject(juce::MemoryBlock&);
    bool restoreHostProject(const void*, size_t);
    void setHostAudioFormat(double rate, int block);
    bool followHostTransport(bool playing, double seconds);
    ~MainComponent() override;
    bool openDocument(const juce::File& file);
    void openSongFile(const juce::File& file, std::function<void(bool)> finished = {});
    void openImportedSong(std::unique_ptr<ostfstudio::OstfpPreview>);
    void displayTransportPosition(juce::int64 tick, double seconds = -1, const juce::ScrollBar* anchoredView = nullptr);
    void paint(juce::Graphics& g) override;
    void resized() override;
    juce::String getTooltip() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool) override;
    void focusOfChildComponentChanged(FocusChangeType) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    bool shouldDropFilesWhenDraggedExternally(const juce::DragAndDropTarget::SourceDetails&, juce::StringArray&, bool&) override;
    void filesDropped(const juce::StringArray&, int x, int y) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    ostfstudio::HostAudio* hostAudio_;
    ostfstudio::SessionMix sessionMix();
    ostfstudio::console::LookAndFeel consoleStyle_;
    const ostfstudio::console::Finish& finish() const { return ostfstudio::console::finishFor(pianoInspector_.theme); }
    bool isInterestedInDragSource(const SourceDetails& details) override;
    void itemDragMove(const SourceDetails& details) override;
    void itemDragExit(const SourceDetails& details) override;
    void itemDropped(const SourceDetails& details) override;
    std::optional<std::size_t> pluginDropTrack(juce::Point<int> position) const;
    void timerCallback() override;
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage&) override;
    struct PadUpdate final : juce::AsyncUpdater {
        explicit PadUpdate(MainComponent& owner) : editor(owner) {}
        MainComponent& editor;
        void handleAsyncUpdate() override { editor.showPadInput(); }
    } padUpdate_{*this};
    void showPadInput();
    void attachPadInput(bool);
    void openController(bool show);
    void connectController(size_t, juce::MidiDeviceInfo);
    void applySurfaceAction(ostfstudio::SurfaceAction);
    int mackieBank_ = 0;
    void connectMackieOutput(size_t, const juce::String&);
    void updateMackieFeedback();
    std::array<std::unique_ptr<juce::MidiOutput>, 2> mackieOutputs_;
    std::array<std::array<int, 8 * 6 + 3>, 2> mackieFeedback_{};
    std::unique_ptr<juce::DocumentWindow> surfaceWindow_;
    ControllerSurface* surfacePanel_ = nullptr;
    juce::MidiDeviceListConnection surfaceDevices_;
    juce::SpinLock surfaceLock_;
    std::array<juce::String, 2> mackiePorts_;
    std::array<ostfstudio::SurfaceAction, 128> surfaceEvents_{};
    size_t surfaceCount_ = 0;
    std::array<bool, 2> openedSurfacePorts_{};
    void flashPad(int pitch);
    void cancelPadLearn();
    std::array<int, 128> padMapping_{};
    std::array<std::atomic<bool>, 128> padPressed_{};
    std::atomic<int> learnTarget_{-1}, learnedPair_{-1};
    bool padListening_ = false;
    void scrollBarMoved(juce::ScrollBar*, double) override;
    void updateHorizontalRange(bool reset = false);
    enum class HeightGroup { all = 1, global, lanes, voicing, melody, vocal, arrangement, pitched, drums, audio,
                             outputs, master, bus, returns, count };
    HeightGroup trackHeightGroup(std::size_t index) const;
    static HeightGroup outputHeightGroup(std::size_t index);
    static bool includesHeightGroup(HeightGroup scope, HeightGroup group);
    void applyGroupHeight();
    void refreshGroupHeight();
    ostfstudio::TimelineExtent horizontalRange() const;
    void startTransport(bool recording, bool replaceConfirmed = false, bool monitorOnly = false);
    void restartInputMonitor();
    bool monitorActive_ = false, monitorPending_ = false;
    std::map<juce::String, juce::MidiDeviceInfo> midiOutputs_;
    juce::Range<juce::int64> editorCycle_;
    juce::TextButton editorRecord_{TRANS("Record")}, cycleButton_{TRANS("Loop range")};
    std::map<juce::String, int> captureChannels_;
    std::map<juce::String, ostfstudio::AudioTrackInput> audioInputs_;
    void showAudioInput(std::size_t track, juce::Component* anchor);
    void updateInputMeters();
    bool hasAudioInputs_ = false;
    void restoreInstrumentAssignments(const ostfstudio::SessionMix& mix);
    void restoreLocalInstrument(std::size_t index, const juce::Array<juce::PluginDescription>& types);
    void stopTransport();
    void navigateTransport(TransportKey::Action);
    void locateTransport(juce::int64 tick, const juce::ScrollBar* anchoredView = nullptr);
    TimelinePan viewportPan_;
    void panArrangement(double fraction);
    void panTimeline(juce::ScrollBar&, double fraction);
    void showShortcutList();
    void updateTransportMix();
    void togglePluginBrowser(bool samples = false);
    juce::Rectangle<int> getWorkspace() const;
    int getArrangementHeight(int workspaceHeight) const;
    void refreshTimelineLanes();
    std::optional<ostfstudio::TimelineLane> globalLaneAt(juce::Point<int>) const;
    bool globalToolDropAt(juce::Point<int>) const;
    bool globalToolDropHighlight_=false;
    juce::int64 arrangementTickAt(int x, bool endBoundary = false) const;
    void globalCommand(int command);
    void reviewScaleProposal(juce::Range<juce::int64>, const juce::PluginDescription* = nullptr);
    using ReadScaleProposal = std::function<juce::Result(const juce::var&, juce::Range<juce::int64>, juce::int64,
        std::string&, juce::Array<juce::var>&)>;
    void showScaleProposal(juce::Range<juce::int64>, const ReadScaleProposal&);
    void showSdkToolMenu(const juce::PluginDescription&);
    void withSdkTool(std::size_t, const juce::PluginDescription*, const std::function<void(Steinberg::Vst::IComponent&)>&);
    void withNativeSdkTool(std::size_t, const juce::PluginDescription&, const std::function<void(ostfstudio::tools::NativeTool&)>&);
    void editGlobalBoundary(bool split);
    ChordReviewLane chordReview_;
    ostfstudio::ChordDecisions pendingReview_;
    void updateChordReviewLane();
    void refreshChordReview();
    bool chordReviewBlocksSwitch();
    void resolveChordReview(bool all, ostfstudio::ChordReviewAction);
    void reviewDroppedChords(const ostfstudio::OstfpPreview&, int index, juce::int64 tick);
    int chordReviewHeight() const { return chordReview_.isVisible() ? chordReview_.preferredHeight(getWorkspace().getHeight()) : 0; }
    enum class ClipTool { select, split, join };
    ClipTool clipTool_ = ClipTool::select;
    std::optional<juce::int64> nextGlobalBoundary() const;
    ViewButton splitTool_{ViewButton::Icon::scissors}, joinTool_{ViewButton::Icon::join};
    void placeResult(ImportResultRow&, std::optional<std::size_t> track, juce::int64 tick, bool replace,
                     std::shared_ptr<const ostfstudio::OstfpPreview> dropped = {}, bool review = false);
    juce::int64 snapLaneTick(ostfstudio::TimelineLane, juce::int64, juce::int64 ignoredMeter = -1) const;
    struct GlobalEdgeDrag { ostfstudio::TimelineLane lane; juce::int64 from, to; std::size_t generation; };
    std::optional<GlobalEdgeDrag> globalEdgeDrag_;
    bool boundarySelected_ = false;
    std::optional<juce::int64> globalBoundaryAt(ostfstudio::TimelineLane, int x) const;
    void chooseBoundaryValue();
    void insertTimelineBars(juce::int64 at,int count);
    void applyGlobalChange(ostfstudio::TimelineLane, juce::Array<juce::var> remove, juce::Array<juce::var> insert);
    std::optional<ostfstudio::TimelineLane> selectedGlobal_, copiedLane_;
    juce::int64 selectedGlobalTick_ = 0, copiedPpq_ = 0;
    juce::var copiedEvent_;
    ostfstudio::ArrangementView currentArrangement() const;
    juce::StringArray arrangementOrder_;
    std::vector<std::size_t> displayedTrackOrder() const;
    bool canReorderTrack(size_t) const;
    bool canReorderTogether(size_t, size_t) const;
    juce::Rectangle<int> trackOrderHandle(size_t) const;
    int partLyricHeight(size_t) const;
    juce::Rectangle<int> trackGroupBounds(size_t) const;
    std::optional<size_t> reorderTargetAt(juce::Point<int>) const;
    void placeTrackRow(size_t source, size_t target, bool after);
    std::optional<size_t> reorderSource_, reorderTarget_;
    bool reorderAfter_ = false;
    std::optional<size_t> adjacentMovableTrack(size_t, int) const;
    void moveTrackRow(size_t, int);
    juce::String instrumentWindowTitle(size_t) const;
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int index, const juce::String&) override;
    void menuItemSelected(int item, int topLevelMenuIndex) override;
    ostfstudio::SdkClipDestination sdkClipDestination();
    void inspectOSTF(bool dawprojectOnly = false);
    void newProject();
    std::unique_ptr<ostfstudio::tools::NativeTool> createProjectGeneratorTool();
    void adoptProject(std::unique_ptr<ostfstudio::OstfpPreview>, const juce::String&, bool, const juce::File&,
                      const juce::ValueTree& hostState = {});
    bool openPreview(juce::InputStream& input, const juce::String& filename, bool plainScore = false, const juce::File& sourceFolder = {});
    void editSongInformation();
    void updateDocumentLabel();
    enum class SaveFormat { dawproject, score, package, midi0, midi1, musicXml, chordPro, svpLead, svpChorus, svpAll, vsqxLead, vsqxChorus, vsqxAll, ustxLead, ustxChorus, ustxAll };
    void saveDocument(SaveFormat);
    void sendVisitSetup(const juce::MidiBuffer&, juce::AlertWindow&);
    enum class SdkSourceCopy { tempo, repeat, phrase, audioNotes };
    void reviewSdkSourceCopy(juce::Component::SafePointer<juce::AlertWindow>,
                            std::shared_ptr<const ostfstudio::SdkScoreInspection>, const juce::File& source,
                            const juce::File& python, SdkSourceCopy);
    void chooseExtraction(const juce::File&, const juce::String& title, const juce::String& successMessage,
                          std::function<juce::Result(const juce::File&)> save, juce::Component::SafePointer<juce::AlertWindow>);
    juce::PopupMenu timelineMenu() const;
    void selectTrack(std::size_t index, bool keepMixer = false);
    void rebuildTrackControls();
    void showTrackInput(std::size_t, juce::Component* anchor = nullptr);
    void captureArmedMidi(size_t);
    void rememberMidiInput(const juce::String& portId, const juce::MidiMessage&, double seconds);
    void chooseHardwareOutput(bool cue, juce::Component*);
    void refreshHardwareOutputs();
    void setRecordArm(std::size_t, bool);
    bool isArmed(const juce::String& id) const { return id==armedId_ || audioArms_.contains(id); }
    std::set<juce::String> audioArms_;
    void updateLiveAudioInput(size_t track);
    void refreshMidiRoutes();
    void saveMidiRoutes();
    juce::String armedId_, midiDocument_;
    std::map<juce::String, ostfstudio::MidiInputRoute> midiRoutes_;
    struct InputMonitor {
        ostfstudio::MidiInputRoute route;
        int pendingVelocity = 0;
        bool observe(const juce::String& port, const juce::MidiMessage& message) {
            if (!route.accepts(port, message.getChannel())) return false;
            if (message.isNoteOn()) pendingVelocity = std::max(pendingVelocity, int(message.getVelocity()));
            return true;
        }
    };
    std::vector<InputMonitor> inputMonitors_;
    ostfstudio::MidiPerformanceBuffer midiPerformance_;
    std::optional<size_t> captureMonitor_;
    juce::String captureTrackId_;
    ostfstudio::MidiInputRoute captureRoute_;
    std::array<int,128> capturePitchMap_{};
    std::atomic<bool> capturingTake_{false};
    std::optional<std::size_t> drumInputMonitor_;
    struct Bounce { juce::String name; std::vector<ostfstudio::ProjectAudio> clips; };
    struct ClipHit { size_t track; juce::String id; juce::int64 start, end; bool audio; };
    juce::StringArray bounceTracks_;
    std::set<std::pair<juce::String,juce::String>> bounceClipIds_;
    void moveDraggedClip(const ClipHit& grabbed, size_t destination, juce::int64 tick);
    std::vector<ClipHit> bounceClipSelection(const ClipHit&) const;
    std::set<size_t> bounceSelection(size_t clicked) const;
    void bounceTracks(size_t clicked);
    bool canBounce(std::size_t track) const;
    bool canChangeFreeze() const;
    std::size_t freezeOwner(std::size_t track) const;
    bool trackFrozen(std::size_t track) const;
    bool canFreeze(std::size_t track) const;
    void freezeTracks(std::optional<std::size_t> track);
    void unfreezeTracks(std::optional<std::size_t> track);
    void invalidateFrozenTracks();
    void refreshFreezeButtons();
    void verifyFrozenSources();
    void hideFrozenEditors(std::size_t track);
    bool rejectFrozenPluginEdit(std::size_t track);
    std::map<std::size_t, std::shared_ptr<const PreviewTransport::FrozenAudio>> frozenTracks_;
    juce::MemoryBlock frozenScore_;
    std::vector<ostfstudio::ProjectAudio> frozenRegions_;
    std::size_t freezeRevision_ = 0;
    void chooseAudioExport();
    void renderAudio(std::optional<std::size_t> track, ostfstudio::audioexport::Settings,
                     int tailSeconds, const juce::File& target = {}, std::set<size_t> sources = {},
                     std::vector<ClipHit> clips = {}, bool freeze = false);
    std::unique_ptr<juce::ThreadWithProgressWindow> renderJob_;
    bool rendering_ = false;
    void editTracks(ostfstudio::TrackKind kind, std::optional<std::size_t> remove = {},
                    std::optional<std::size_t> duplicate = {}, ostfstudio::MixerTrackGroup group = ostfstudio::MixerTrackGroup::pitched,
                    const ImportResultRow* import = nullptr, juce::int64 tick = 0,
                    std::optional<ostfstudio::SessionMix::MidiRoute> sharedPart = {}, Bounce* bounce = nullptr);
    std::unique_ptr<juce::Component> timelineInput_;
    bool beginTimelineInput(juce::Point<int>, int choice = -1);
    juce::TextEditor renameEditor_{TRANS("Track name")};
    std::size_t renameRow_{};
    bool renameOutput_{}, renameInInspector_{};
    void renameTrack(std::size_t index, bool output = false, bool inInspector = false);
    void showPatch(std::size_t track, juce::int64 tick);
    void showRowMenu(bool output, std::size_t index);
    void confirmRemoval(bool output, std::size_t index);
    void editOutput(bool isReturn, std::optional<std::size_t> source = {}, bool remove = false);
    void refreshTrackActions();
    void changeInterfaceScale(int step);
    void revealRow(juce::Rectangle<int> row);
    void copyEffectChain(bool output, std::size_t from, std::size_t to);
    bool canEditTracks() const;
    void chooseTrackPlugin(std::size_t index, bool bundleDirectory);
    void applyTrackColour(size_t track,int choice);
    void showTrackColourMenu(size_t track, juce::Component* anchor);
    void showTrackPluginMenu(std::size_t index);
    void chooseInstrument(size_t index);
    size_t midiDestination(size_t index) const;
    bool externalMidi(size_t index) const;
    void refreshInstrumentControls(size_t index);
    struct ToolSlot {
        juce::String key,name,state;
        juce::String auditionId=juce::Uuid().toString();
        bool preview=false, enabled=true, learning=false;
        std::function<int(uint64_t&,const std::function<int(double,int,int,int)>&)> velocity;
        std::function<juce::var(const juce::var&)> sectionRequest;
        std::unique_ptr<juce::AudioPluginInstance> plugin;
        std::unique_ptr<juce::AudioProcessor> native;
        juce::AudioProcessor* processor() const { return native ? native.get() : plugin.get(); }
        std::unique_ptr<juce::DocumentWindow> editor;
    };
    juce::String toolOwnerId(std::size_t) const;
    void showToolMenu(std::size_t);
    void openTool(std::size_t,ToolSlot&);
    void addTool(std::size_t,const juce::PluginDescription&,ToolSlot* existing=nullptr);
    juce::var saveTools(std::size_t) const;
    void restoreTools(std::size_t,const juce::var&);
    juce::var runVelocityProposal(const juce::String&, Steinberg::Vst::IComponent*, ostfstudio::tools::NativeTool*, const juce::var&);
    struct VelocityEditProposal {
        uint64_t revision = 0;
        juce::String stamp;
        juce::StringArray examples;
        std::vector<ostfstudio::NoteEdit> edits;
    };
    juce::Result prepareNativeVelocity(const juce::String&, ostfstudio::tools::NativeTool&, VelocityEditProposal&);
    juce::Result prepareVelocityProposalFrom(const juce::String&,
        const std::function<juce::Result(const std::string&, std::string&)>&, VelocityEditProposal&);
    juce::Result prepareVelocityProposal(const juce::String&, Steinberg::FUnknown&, VelocityEditProposal&);
    juce::Result commitVelocityProposal(const juce::String&, const VelocityEditProposal&);
    void reviewSdkVelocity(std::size_t, const juce::PluginDescription&);
    void reviewSdkNoteSplit(std::size_t, const juce::PluginDescription&);
    int toolVelocity(const juce::String&,uint64_t&,const std::function<int(double,int,int,int)>&);
    juce::var learningGuideRequest(const juce::String& trackId,const juce::String& auditionId,const juce::var&);
    juce::var sectionToolRequest(const juce::String& track,const juce::String& auditionId,unsigned flags,const juce::var&,
                                 std::vector<ostfstudio::NoteEdit>* boundaryEdits=nullptr);
    juce::var sequenceToolRequest(const juce::String&,const juce::String&,ostfstudio::SequenceSession&,const juce::var&);
    juce::var motifToolRequest(const juce::String&,const juce::String&,const std::shared_ptr<MotifSession>&,const juce::var&);
    void openToolWindow(std::size_t,ToolSlot&);
    int nextSharedChannel(std::size_t owner) const;
    bool hasSharedParts(std::size_t owner) const;
    void detachSharedPart(std::size_t);
    void offerInstrumentProgram(std::size_t owner, int channel, int program);
    void reviewEmptyMidiTracks();
    bool isEmptyMidiTrack(std::size_t) const;
    void addSharedPart(std::size_t index);
    void routeMidiPart(std::size_t track, std::optional<std::size_t> owner, int channel);
    friend int checkSamplePlacement(const juce::File&);
    friend int checkNativeTools();
    friend int checkProjectGenerator(bool);
    friend int checkLiveSession(const juce::File&);
    friend class PluginFocusProbe;
    friend class VocalTrackProbe;
    friend class ProjectNotesProbe;
    friend int checkSharedPartEditing(std::unique_ptr<juce::AudioPluginInstance>, std::unique_ptr<juce::AudioPluginInstance>);
    void scanTrackPlugin(std::size_t index);
    void discoverTrackPlugin(std::size_t index);
    void loadTrackPlugin(std::size_t index, const juce::PluginDescription& description, bool restoring = false, juce::MemoryBlock state = {}, bool migratingPad = false);
    void openTrackPluginEditor(std::size_t index);
    void useTrackSinger(size_t index, bool automatic);
    void beginReading(juce::String id);
    bool saveReading();
    void advanceReading(int direction);
    bool referenceVoice(size_t track) const;
    void fitVocalPitchRange();
    void editVocalNote(const ostfstudio::PitchedNote&);
    void linkAudio(std::size_t index);
    void setupOutputTracks();
    struct PluginSwitch {
        ostfstudio::SessionMix::DeviceState state;
        std::shared_ptr<std::atomic<bool>> bypassed = std::make_shared<std::atomic<bool>>(false);
        void set(ostfstudio::SessionMix::DeviceState value) {
            state = value;
            bypassed->store(!state.active());
        }
        void toggle() { set({true, state.active()}); }
    };
    struct EffectSlot {
        PluginSwitch power;
        juce::String id;
        juce::String savedState;
        ostfstudio::SessionMix::ParameterValues initialParameters;
        juce::String keyTrackId;
        std::unique_ptr<juce::AudioPluginInstance> effect;
        std::unique_ptr<juce::DocumentWindow> editor;
    };
    struct EffectChain {
        StripButton button {StripButton::effects,"FX"};
        std::vector<EffectSlot> slots;
        std::size_t loading = 0;
    };
    EffectChain& effectChain(bool output, std::size_t index);
    void updateEffectButton(EffectChain& chain);
    void refreshScaleEditors();
    bool applyScaleEdit(std::size_t generation,const char* base,const char* edited,int size);
    void connectScaleTool(ToolSlot&);
    void connectScaleEditor(juce::AudioPluginInstance&);
    bool scaleEditorMonitoring() const;
    void queueMixerPluginRefresh();
    void refreshMixerPlugins();
    bool mixerPluginRefreshQueued_ = false;
    void showEffects(bool output, std::size_t index);
    void appendEffect(bool output, std::size_t index, const juce::PluginDescription& description);
    void loadEffect(bool output, std::size_t index, std::size_t slot, const juce::PluginDescription& description, bool openEditor = false);
    void restoreEffects(bool output, std::size_t index, const juce::StringArray& ids);
    PluginBrowser& ensurePluginBrowser();
    DeviceSettingsWindow& ensureDeviceSettings();
    enum class InspectorSection { mix, effects, tools };
    juce::Viewport inspectorView_;
    struct InspectorTitle : juce::Label {
        std::function<void()> rename;
        void mouseDoubleClick(const juce::MouseEvent&) override { if (rename) rename(); }
    } inspectorTitle_;
    juce::TextButton inspectorMute_{"M"}, inspectorSolo_{"S"}, inspectorArm_{"R"};
    ViewButton inspectorCue_{ViewButton::Icon::headphones};
    juce::TextButton inspectorPolarity_{juce::String::charToString(0xd8)};
    void syncInspectorSwitches();
    std::optional<size_t> inspectedTrack_;
    bool inspectorVisible() const;
    void layoutTrackInspector(juce::Rectangle<int>);
    void addInspectorSection(InspectorSection, std::unique_ptr<juce::Component>);
    void showTrackMix(std::size_t index);
    void updatePresetLabel(std::size_t index);
    void refreshEditor();
    enum class WorkspaceMode { arrangement, leadSheet, score, live };
    void setWorkspaceMode(WorkspaceMode);
    WorkspaceMode workspaceMode_ = WorkspaceMode::arrangement;
    bool canExportTrack(std::size_t track) const;
    bool writeTrackMidi(std::size_t track, juce::OutputStream& stream) const;
    void drawArrangement(juce::Graphics& g, juce::Rectangle<int> area, const ostfstudio::ArrangementView& view);
    void drawPianoRoll(juce::Graphics& g, juce::Rectangle<int> area) const;
    void refreshPianoNotes();
    juce::PopupMenu theoryMenu() const;
    juce::PopupMenu musicMenu() const;
    void editSongMusic(ostfstudio::SongMusicEdit::Mode mode);
    void rememberScoreEdit(juce::MemoryBlock before, const char* label);
    void previewNoteFit(const std::vector<ostfstudio::NoteEdit>&);
    juce::String noteFitReading() const;
    std::vector<ostfstudio::TheoryGuide::TrackCell> previewFits_;
    std::optional<ostfstudio::PitchedNote> inspectedNote_, draggedNote_;
    int auditionShift_ = 0;
    double auditionRate_ = 1;
    std::optional<ostfstudio::TempoMap> auditionClock_;
    void refreshTheory();
    void refreshTrackTheory(std::size_t track);
    std::vector<ostfstudio::TheoryGuide::ClipFits> clipFits_;
    ostfstudio::TheoryGuide::ClipFits previewClipFits_;
    std::vector<ostfstudio::TheoryGuide::RegionFits> regionFits_;
    ostfstudio::TheoryGuide::RegionFits previewRegionFits_;
    ostfstudio::TheoryGuide::Fit globalFit(ostfstudio::TimelineLane, size_t region) const;
    const ostfstudio::TheoryGuide::ClipFit& clipFit(size_t, const char*, size_t chordBegin) const;
    juce::Rectangle<int> drawFitBadges(juce::Graphics&,juce::Rectangle<int>,const ostfstudio::TheoryGuide::ClipFit&,
                                       ostfstudio::TimelineLane lane = ostfstudio::TimelineLane::none) const;
    bool pitchedSelection() const;
    void drawTheoryRows(juce::Graphics&, juce::Rectangle<int>, int labelWidth) const;
    bool theoryVisible_ = false, chordFitVisible_ = true, scaleFitVisible_ = true, clipMemoVisible_ = true;
    int scaleReference_ = -1;
    std::unique_ptr<ostfstudio::TheoryGuide> theory_;
    std::vector<std::vector<ostfstudio::TheoryGuide::TrackCell>> theoryTracks_;
    std::vector<juce::int64> pianoMaxEnds_;
    void applyNoteGesture(const std::vector<ostfstudio::NoteEdit>&);
    void undoPianoEdit(bool redo);
    void pasteScaleChanges(const juce::String&);
    void receiveScaleReturn(const juce::String& baseHash, juce::InputStream&);
    void finishNoteEdit(bool playing);
    PianoNoteGrid pianoGrid_;
    VocalLane vocalLane_{pianoGrid_};
    PianoInspector pianoInspector_ {pianoGrid_};
    bool blueTheme() const { return pianoInspector_.theme == pianoHarmony::Theme::studioBlue; }
    juce::Viewport pianoInspectorView_;
    EditorDivider pianoDivider_, columnDivider_{true}, arrangementColumnDivider_{true}, browserDivider_{true}, parameterDivider_;
    juce::ComboBox pitchZoom_;
    double parameterFraction_ = 0;
    double controllerLaneFraction() const {
        return parameterFraction_ > 0 || !controllerEditor_.isVisible() ? parameterFraction_ : 0.32;
    }
    int parameterBottom_ = 0, parameterHeight_ = 0;
    int preferredHeaderWidth_ = 487, trackHeaderWidth = 487, trackNameWidth = 172;
    int preferredBrowserWidth_ = 230;
    double arrangementFraction_ = 0.6, mixerSplitFraction_ = 0.5;
    PianoVelocityLane pianoVelocity_ {pianoGrid_};
    juce::ComboBox pianoSnap_, pianoColours_, drumMode_;
    DrumSteps drumSteps_;
    DrumPads drumPads_;
    juce::String padTrack_;
    PerformanceEditor controllerEditor_{pianoGrid_};
    std::map<juce::String,ostfstudio::MidiControl> controllerKeys_;
    void refreshControllerLane();
    void enterPerformanceValue();
    void editPerformancePoint(juce::String,juce::int64,std::optional<double>);
    void updateDrumLoop();
    juce::Range<juce::int64> activeLoop_;

    juce::Rectangle<int> functionRow_;
    std::optional<std::size_t> pianoTrack_;
    std::size_t pianoGeneration_ = 0;
    struct NoteRevision { juce::MemoryBlock before, after; juce::String panTrack; ostfstudio::PanEnvelope oldPan, newPan;
        std::optional<std::vector<ostfstudio::ProjectAudio>> beforeAudio, afterAudio;
        std::optional<ostfstudio::PanAutomation> beforePan,afterPan;
        std::optional<ostfstudio::ChordDecisions> reviewBefore, reviewAfter;
        std::optional<size_t> reviewTrack;
        juce::String label;
    };
    std::deque<NoteRevision> noteHistory_;
    std::size_t noteHistoryCursor_ = 0;
    int historyLimit_ = 64, historyMemoryMiB_ = 32, meterRefreshHz_ = 24;
    double nextMeterUpdate_ = 0;
    void trimHistory();
    uint64_t historyRevision_ = 0;
    struct ToolChain {
        StripButton tools{StripButton::tools,TRANS("Tools")};
        std::vector<std::unique_ptr<ToolSlot>> toolSlots;
    };
    static constexpr size_t globalToolOwner=std::numeric_limits<size_t>::max();
    struct GlobalRack {
        const char* key;
        const char* label;
        ostfstudio::TimelineLane kind;
    };
    // Stable Studio rack keys. Old untagged scale audition tools use the first rack.
    static constexpr GlobalRack globalRacks[] {
        {"scale","SCALE",ostfstudio::TimelineLane::scale},
        {"section","SECTION",ostfstudio::TimelineLane::section},
        {"chord","CHORD",ostfstudio::TimelineLane::chord},
        {"key","KEY",ostfstudio::TimelineLane::key},
        {"meter","METER",ostfstudio::TimelineLane::meter},
        {"tempo","BPM",ostfstudio::TimelineLane::tempo},
        {"lyrics","Display lyrics",ostfstudio::TimelineLane::displayLyrics},
        {"pronunciation","Pronunciation",ostfstudio::TimelineLane::pronunciation},
        {"degree","Degree",ostfstudio::TimelineLane::none},
        {"function","Function",ostfstudio::TimelineLane::none}
    };
    static constexpr size_t degreeRack = std::size(globalRacks)-2, functionRack = degreeRack+1;
    static bool acceptsLanePlugins(size_t lane) {
        return lane < std::size(globalRacks) && globalRacks[lane].kind != ostfstudio::TimelineLane::none;
    }
    static bool globalOwner(size_t i) { return globalToolOwner-i < std::size(globalRacks); }
    std::array<ToolChain,std::size(globalRacks)> laneTools_;
    struct LaneAudio {
        std::shared_ptr<std::atomic<float>> gain = std::make_shared<std::atomic<float>>(1.f);
        EffectChain effects;
        std::unique_ptr<juce::AudioPluginInstance> instrument;
        std::unique_ptr<juce::DocumentWindow> editor;
        bool loading = false;
    };
    std::array<LaneAudio,std::size(globalRacks)> laneAudio_;
    juce::Component laneInstrumentPanel_;
    juce::Label laneInstrumentLabel_, laneVolumeLabel_;
    juce::Slider laneVolume_;
    juce::TextButton laneChoose_{TRANS("Choose instrument")}, laneEdit_{TRANS("Edit")},
                     laneClear_{TRANS("Clear assignment")}, laneBrowser_{TRANS("Plug-in Browser")};
    void showLaneAudio(size_t);
    const ostfstudio::ArrangementRegion* lyricCellAt(const ostfstudio::ArrangementLane&, juce::int64) const;
    void loadLaneInstrument(size_t, const juce::PluginDescription&);
    void editLaneInstrument(size_t);
    std::array<juce::Rectangle<int>,std::size(globalRacks)> globalRows_{};
    std::optional<size_t> inspectedOutput_, displayedOutput_;
    juce::Slider outputFader_;
    juce::TextButton outputMute_{"M"};
    bool noNoteEditor() const;
    std::optional<size_t> inspectedLane_, displayedLane_, dropLane_;
    std::array<TrackRowSize,std::size(globalRacks)> globalSizes_;
    static size_t rackIndex(ostfstudio::TimelineLane);
    int theoryRowsHeight() const { return globalSizes_[degreeRack].height()+globalSizes_[functionRack].height(); }
    // Negative keys denote lyric rows. Non-negative keys are take alternatives.
    using ChildKey=std::pair<size_t,int>;
    std::map<ChildKey,std::unique_ptr<TrackRowSize>> childSizes_;
    std::set<ChildKey> customSizes_;
    int childHeight(size_t,int) const;
    int takeOffset(size_t,int) const;
    void placeChildGrip(size_t,int,juce::Rectangle<int>);
    struct ClipDetails {
        juce::String title, value, description;
        juce::Range<juce::int64> ticks;
        std::optional<ChildKey> child;
        std::optional<ostfstudio::ScoreCompChoice> take;
    };
    std::optional<ClipDetails> details_;
    bool showingChild_=false;
    juce::Component clipCard_;
    juce::Label clipValue_, clipRange_, clipDescription_;
    juce::TextButton clipLocate_,clipEdit_,clipAdopt_,rackHeading_;
    void selectGlobalClip(size_t,juce::int64);
    void selectChildClip(ClipDetails);
    void layoutClipCard();
    std::optional<ChildKey> childAt(juce::Point<int>) const;
    std::optional<size_t> globalRackAt(juce::Point<int>) const;
    void inspectGlobalRack(size_t);
    void drawGlobalHeader(juce::Graphics&,juce::Rectangle<int>,const juce::String&,const juce::String&,juce::Colour) const;
    ToolChain& toolChain(size_t i) { return globalOwner(i) ? laneTools_[globalToolOwner-i] : *trackControls_.at(i); }
    struct TrackControls : ToolChain {
        LevelMeter meter, recordingMeter;
        struct InputBar final : juce::Component {
            LevelMeter levels;
            InputBar() {
                setInterceptsMouseClicks(false,false);
                addAndMakeVisible(levels);
            }
            void resized() override {
                auto area=getLocalBounds().reduced(3,2);
                if (getWidth()>=65) area.removeFromLeft(23);
                levels.setBounds(area);
            }
            void paint(juce::Graphics& g) override {
                g.setColour(juce::Colour(0xff152126));
                g.fillRoundedRectangle(getLocalBounds().toFloat(),3.f);
                if (getWidth()<65) return;
                g.setFont(juce::FontOptions(11.f,juce::Font::bold));
                g.setColour(juce::Colour(0xff9be6d9));
                g.drawText("IN",0,0,25,getHeight(),juce::Justification::centred);
            }
        };
        std::unique_ptr<InputBar> inputBar;
        ViewButton cue{ViewButton::Icon::headphones}, freeze{ViewButton::Icon::freeze};
        juce::TextButton polarity{juce::String::charToString(0xd8)};
        MidiActivityLamp inputLamp;
        MidiVelocityMeter velocity;
        juce::Component instrumentPanel, clipDisplay;
        juce::Label clipTitle;
        juce::StringArray clipOptions;
        std::vector<std::unique_ptr<juce::TextButton>> clipButtons;
        juce::TextButton instrumentBrowser{TRANS("Plug-in Browser")};
        juce::Label midiOut;
        juce::TextButton choose{TRANS("Choose instrument")}, editInstrument{TRANS("Open plug-in editor")};
        juce::TextButton arm{"R"};
        TrackRowSize size;
        juce::TextButton mute {"M"};
        juce::TextButton solo {"S"};
        juce::Slider volume, pan;
        StripButton plugin {StripButton::instrument,TRANS("Instrument")};
        juce::TextButton routingMenu {juce::String::charToString(0x25be)};
        StripButton mix {StripButton::mix,TRANS("Mix")};
        EffectChain effects;
        juce::Label preset;
        juce::File pluginPath, candidatePath;
        std::unique_ptr<juce::AudioPluginInstance> instance;
        std::unique_ptr<juce::DocumentWindow> editor;
        bool loading = false;
        bool playableInstrument = false;
        std::optional<std::size_t> outputTrack;
        int midiChannel = 1;
        juce::var instrumentAssignment;
        PluginSwitch instrumentPower;
        std::optional<juce::PluginDescription> inactiveInstrument;
        juce::MemoryBlock inactiveInstrumentState;
    };
    juce::MenuBarComponent menuBar_;
    ViewButton pianoButton_ {ViewButton::Icon::piano}, mixerButton_ {ViewButton::Icon::mixer},
               pluginBrowserButton_ {ViewButton::Icon::plugins}, sampleBrowserButton_ {ViewButton::Icon::samples}, outputButton_ {ViewButton::Icon::outputs},
               songInfoButton_ {ViewButton::Icon::information}, lanesButton_ {ViewButton::Icon::lanes}, arrangementButton_ {ViewButton::Icon::arrangement},
               liveButton_{ViewButton::Icon::liveSession}, printLeadButton_{ViewButton::Icon::printLead}, printScoreButton_{ViewButton::Icon::printScore},
               leadButton_ {ViewButton::Icon::leadSheet}, scoreButton_ {ViewButton::Icon::score};
    ViewButton melodyAdd_ {ViewButton::Icon::melody}, chorusAdd_ {ViewButton::Icon::chorus},
               pitchedAdd_ {ViewButton::Icon::pitched}, drumsAdd_ {ViewButton::Icon::drums},
               audioAdd_ {ViewButton::Icon::audio}, busAdd_ {ViewButton::Icon::bus}, returnAdd_ {ViewButton::Icon::send},
               uiSmaller_ {ViewButton::Icon::zoomOut}, uiLarger_ {ViewButton::Icon::zoomIn};
    ViewButton freezeAllButton_{ViewButton::Icon::freeze}, unfreezeAllButton_{ViewButton::Icon::thaw};
    int interfaceScale_ = 100;
    std::vector<juce::Rectangle<int>> toolbarDividers_;
    ViewButton chordFitButton_{ViewButton::Icon::chordFit}, scaleFitButton_{ViewButton::Icon::scaleFit}, clipMemoButton_{ViewButton::Icon::clipMemo};
    ViewButton theoryButton_ {ViewButton::Icon::theory}, musicButton_ {ViewButton::Icon::songMusic};
    juce::TooltipWindow tooltips_ {nullptr, 350};
    bool trackEditorOpen_ = true, mixerSelected_ = false;
    bool lowerPaneOpen() const { return trackEditorOpen_ || mixerSelected_; }
    LiveSections live_;
    LiveTrackSelector liveTracks_;
    LiveSectionMatrix liveMatrix_;
    LiveChordGuide liveGuide_;
    juce::TextButton performer_{TRANS("Performer display")}, cueList_{TRANS("Queue")};
    bool performerOnly_=false;
    std::vector<PreviewTransport::Cue> stagedCues_;
    unsigned nextCueId_=0;
    void addLiveCue(int row);
    void refreshStagedCues();
    void showLiveQueue();
    void updateLiveGuide();
    using CellKey=std::pair<juce::String,juce::String>;
    std::map<juce::String,juce::String> auditionComps_;
    std::vector<ostfstudio::ScoreCompChoice> cueCompChoices(juce::Range<juce::int64>, int track = -1) const;
    struct CellPlayer {
        std::unique_ptr<ostfstudio::OstfpPreview> score;
        std::vector<std::unique_ptr<juce::AudioPluginInstance>> plugins;
        PreviewTransport transport;
    };
    std::map<CellKey,std::unique_ptr<CellPlayer>> cellPlayers_;
    std::set<CellKey> loopingCells_;
    void toggleCellPlayer(size_t track,int row,bool restart=false);
    juce::Result startCellPlayer(size_t track,const PreviewTransport::LiveSection&,const CellKey&,
                                 std::unique_ptr<ostfstudio::OstfpPreview>,int take,bool loop,bool useSongAudition = true);
    juce::TextButton takeButton_{TRANS("Takes")};
    juce::Range<juce::int64> takeRange() const;
    int editingTake(size_t,juce::Range<juce::int64>) const;
    void showTakes(size_t, juce::Range<juce::int64>, juce::Component*, std::optional<juce::Point<int>> = {});
    void changeScoreTake(size_t track, juce::Range<juce::int64> range, const ostfstudio::ScoreCompChoice* choice);
    void adoptTakes(const std::vector<ostfstudio::TakeSelection>&);
    juce::Result publishLiveNotes();
    unsigned takeRevision_=0;
    std::map<std::pair<juce::String,juce::int64>,int> editTakes_;
    int recordingTake_=0;
    juce::TextButton livePiano_{TRANS("Piano Roll")}, liveMixer_{TRANS("Mixer")}, liveAddTrack_{TRANS("Tracks...")}, liveSectionsMenu_{TRANS("Sections...")};
    bool liveShowsMixer_ = false;
    double liveSplit_ = .43;
    void liveSectionAction(bool duplicate);
    juce::Label fitLegend_;
    juce::ScrollBar livePianoScroll_{false};
    juce::Range<juce::int64> liveScrollSection_;
    juce::Rectangle<int> livePianoPanel_;
    juce::Range<double> pianoBars() const;
    void layoutPianoPanel(juce::Rectangle<int> editor, int inlineReview);
    std::optional<std::size_t> liveGeneration_;
    TransportPanel deck_;
    SongBasicsPanel basics_;
    int topBasicsHeight() const;
    int timelineRowHeight() const;
    void editSongField(SongBasicsPanel::Field, const juce::String&, int);
    void markSessionEdited(bool affectsFreeze = true);
    void refreshWindowTitle();
    void parentHierarchyChanged() override;
    // Plug-ins may notify on the audio thread. Update the document caption on the message thread.
    struct StockEffectChanges final : private juce::AudioProcessorListener, private juce::Timer {
        void observe(juce::AudioProcessor& processor) {
            processor.addListener(this);
            if (!isTimerRunning()) startTimerHz(5);
        }
        void reset() { pending.store(false); }
        std::function<void()> changed;
    private:
        void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override { pending.store(true); }
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override {
            if (details.nonParameterStateChanged) pending.store(true);
        }
        void timerCallback() override { if (pending.exchange(false) && changed) changed(); }
        std::atomic<bool> pending{false};
    } stockEffectChanges_;
    juce::MemoryBlock savedScore_;
    bool sessionEdited_ = false;
    juce::String currentFilename_;
    juce::File legacySourceFile_;
    juce::int64 cursorTick_ = -1;
    juce::ComboBox trackPicker_;
    juce::ComboBox performanceLane_;
    juce::TextButton enterPerformance_ {TRANS("Enter value...")};
    juce::Slider arrangementZoom_, groupHeight_;
    std::vector<std::vector<ostfstudio::PitchedNote>> audioTheoryNotes_;
    juce::ComboBox trackDisplayMode_;
    MeterSelector trackMeterMode_;
    struct HeightMenuStyle : juce::LookAndFeel_V4 {
        juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(16.f); }
        juce::Font getPopupMenuFont() override { return juce::FontOptions(16.f); }
        juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label& label) override {
            return LookAndFeel_V4::getOptionsForComboBoxPopupMenu(box, label).withStandardItemHeight(30).withMinimumWidth(210);
        }
    } heightMenuStyle_;
    juce::ComboBox heightScope_;
    juce::Label heightLabel_, arrangementZoomLabel_;
    std::array<int, static_cast<std::size_t>(HeightGroup::count)> groupDefaults_ {};
    bool mixedHeights_ = false;
    juce::ScrollBar arrangementScroll_ {false};
    juce::Component rowOverlay_;
    ArrangementRuler ruler_, pianoRuler_;
    ostfstudio::ProjectAudio* clipOn(std::size_t track) const;
    void placeWav(const juce::File&, std::size_t track, juce::int64 tick, bool replace);
    void aiConnectionMenu(juce::Component* anchor=nullptr);
    void displayAiState(const juce::String&, juce::uint32);
    juce::String aiModel_;
    ProjectNotesPane projectNotes_;
    juce::ComboBox modelPicker_;
    juce::TextButton fetchModels_{TRANS("Refresh models")};
    void showModelChoices();
    void applyAiSelection();
    void refreshAiModels();
    bool refreshingModels_ = false;
    juce::StringArray aiModels_, aiModelNames_;
    enum class AccountAction { restore, login, logout };
    void updateAiConnection(AccountAction);
    juce::URL signInUrl_;
    bool signInPending_ = false;
    ostfstudio::AnalysisConnection activeAi_;
    struct ConnectionButton final : juce::TextButton {
        void paintButton(juce::Graphics& g, bool hover, bool down) override {
            auto b = getLocalBounds().toFloat().reduced(1);
            auto colour = findColour(buttonColourId);
            g.setColour(down ? colour.darker(.15f) : hover ? colour.brighter(.10f) : colour);
            g.fillRoundedRectangle(b, 7);
            g.setColour(colour.brighter(.48f));
            g.drawRoundedRectangle(b, 7, 1.5f);
            auto light = b.removeFromLeft(26).withSizeKeepingCentre(8, 8);
            g.setColour(juce::Colours::white);
            g.fillEllipse(light);
            g.setFont(juce::FontOptions(15.f, juce::Font::bold));
            g.drawFittedText(getButtonText(), b.toNearestInt().withTrimmedRight(6), juce::Justification::centredLeft, 2);
        }
    } aiButton_;
    juce::ThreadPool aiConnectionWorker_{1};
    EditorClipLane clipLane_;
    void refreshClipLane();
    enum class ClipOp { copy = 10, paste, duplicate, move, split, join };
    std::vector<ClipHit> clipsOn(size_t track) const;
    std::optional<ClipHit> clipAt(size_t track, juce::int64 tick) const;
    void clipCommand(ClipOp, std::optional<ClipHit>, size_t destination, juce::int64 tick);
    void rememberAudioEdit(std::vector<ostfstudio::ProjectAudio> before, juce::MemoryBlock beforeScore = {},
                           const char* label = "Edit audio clip");
    juce::String selectedAudioId_;
    std::optional<ClipHit> draggingMidi_, dragPreview_;
    juce::int64 midiGrabOffset_ = 0, clipInsertionTick_ = 0;
    bool arrangementClipFocus_ = false;
    void setupAudioNoteEditing();
    std::optional<ostfstudio::ProjectAudio> copiedAudio_, copiedAudioNote_;
    ostfstudio::OstfpPreview::MidiClipCopy copiedMidi_;
    void midiClipMenu(std::size_t track, double bar);
    bool beginMidiResize(std::size_t track, double bar, double tolerance);
    void dragMidiResize(double bar, bool finish);
    void editMidiClip(std::size_t track, const juce::String& id, ostfstudio::OstfpPreview::MidiClipEdit, juce::int64 tick);
    struct MidiResize { std::size_t track; juce::String id; juce::int64 firstEnd, end, minEnd, maxEnd; };
    std::optional<MidiResize> resizingMidi_;
    void selectEditorClip(std::optional<double> bar, bool locate);
    void openEffectEditor(bool output, std::size_t index, std::size_t slot);
    AudioClipWaveforms waveforms_;
    AudioClipEditor audioEditor_{waveforms_};
    TempoEditor tempoEditor_;
    GlobalLaneEditor globalEditor_;
    std::optional<std::size_t> resizingAudio_;
    bool resizingAudioStart_ = false, movingAudio_ = false;
    juce::int64 audioGrabOffset_ = 0;
    juce::int64 previewAudioStart_ = 0;
    juce::int64 previewAudioLength_ = 0;
    bool spaceHeld_ = false;
    juce::ScrollBar verticalScroll_ {true};
    juce::StringArray performanceLaneNames_;
    MidiDragButton midiDrag_;
    juce::TemporaryFile trackMidiFile_ {".mid"};
    std::optional<std::size_t> pendingMidiDrag_;
    MixerPanel mixer_;
    std::unique_ptr<DeviceSettingsWindow> deviceSettings_;
    std::unique_ptr<ScoreView> scoreView_;
    bool scorePiano_ = false;
    juce::Rectangle<int> scorePianoBounds_;
    std::unique_ptr<juce::DocumentWindow> importWindow_;
    PreviewTransport transport_;
    bool transportActive_ = false;
    bool livePerformanceActive_ = false;
    std::optional<std::size_t> recordTrack_;
    juce::Label statusLabel_;
    SystemUsageMeter systemUsage_;
    ViewButton undoButton_{ViewButton::Icon::undo}, redoButton_{ViewButton::Icon::redo}, historyButton_{ViewButton::Icon::history};
    juce::PopupMenu editHistoryMenu();
    void refreshHistoryControls();
    std::unique_ptr<juce::FileChooser> chooser_;
    std::unique_ptr<juce::FileChooser> pluginChooser_;
    std::unique_ptr<ostfstudio::OstfpPreview> project_;
    juce::ApplicationProperties viewPreferences_;
    unsigned timelineLaneMask_ = 0x3ff;
    std::vector<ostfstudio::ArrangementLane> displayedGlobalLanes_;
    std::vector<juce::Rectangle<int>> trackRows_;
    struct TakeLane { ostfstudio::ScoreCompChoice choice; int row, number; };
    struct TakeLaneLayout { std::vector<TakeLane> choices; int rows=0, low=127, high=0; };
    std::vector<TakeLaneLayout> takeLanes_;
    bool showTakeLanes_ = true;
    ostfstudio::LaneMemos laneMemos_;
    using MemoKey = ostfstudio::LaneMemos::TakeKey;
    ProjectNotesPane inspectorNotes_;
    struct InspectorMemoTarget {
        bool take;
        MemoKey key;
        bool operator==(const InspectorMemoTarget&) const = default;
    };
    std::optional<InspectorMemoTarget> inspectorMemoTarget_;
    void layoutInspectorNotes(juce::Rectangle<int>&);
    struct TakeStrip {
        juce::Label title;
        juce::TextButton adopt;
        LevelMeter meter;
        MidiVelocityMeter velocity;
        std::optional<ostfstudio::ScoreCompChoice> target;
        bool metering=false;
    };
    std::map<ChildKey,std::unique_ptr<TakeStrip>> takeStrips_;
    bool firstTakeFrame_=true;
    int takeVelocity(size_t track,int row,juce::int64 from,juce::int64 to) const;
    void layoutTakeStrips(int width);
    void refreshTakeTargets();
    void clearTakeMeters();

    int takeLaneHeight(size_t track) const { return childHeight(track,0); }
    using ObjectMemoKey = ostfstudio::LaneMemos::ObjectKey;
    struct ObjectMemoHit { juce::Rectangle<int> bounds; ObjectMemoKey key; juce::String title; };
    std::vector<ObjectMemoHit> objectMemoHits_;
    std::optional<ObjectMemoKey> activeObjectMemo_;
    std::unique_ptr<ProjectNotesPane> objectMemoEditor_;
    void drawObjectMemo(juce::Graphics&, juce::Rectangle<int>, ObjectMemoKey, juce::String);
    void openObjectMemo(const ObjectMemoKey&, const juce::String&);
    bool canEditLaneMemos() const;
    struct SequenceMixAudition {
        CellKey owner;
        juce::Range<juce::int64> range;
        bool loop;
    };
    std::optional<SequenceMixAudition> sequenceMixAudition_;
    std::optional<ostfstudio::ScoreCompChoice> listeningTake_;
    std::unique_ptr<ostfstudio::OstfpPreview> listeningScore_;
    void listenToTake(const ostfstudio::ScoreCompChoice&);
    void refreshClipDisplay(size_t track);
    std::map<juce::String, juce::String> midiOverlays_;
    std::map<juce::String, int> midiRecordModes_;
    std::set<juce::String> sourcePitchAuditions_;
    juce::String takeOrderKey(const juce::String& group) const;
    std::vector<std::vector<size_t>> automationLanes_;
    juce::String displayedMidiOverlay(size_t track) const;
    void openRecordedController(size_t track, juce::String label);
    juce::AudioPluginFormatManager pluginFormats_;
    std::unique_ptr<PluginBrowser> pluginBrowser_;
    std::vector<std::unique_ptr<TrackControls>> trackControls_;
    struct OutputControl {
        LevelMeter meter;
        TrackRowSize size;
        EffectChain effects;
        juce::Slider volume;
        juce::TextButton mute {"M"};
    };
    std::size_t visibleOutputCount() const;
    std::optional<std::size_t> outputDropTrack(juce::Point<int> position) const;
    std::array<juce::Rectangle<int>, PreviewTransport::outputCount> outputRows_;
    std::optional<std::size_t> outputDropHighlight_;
    std::array<OutputControl, PreviewTransport::outputCount> outputControls_;
    bool showOutputTracks_ = true;
    void loadSong(std::function<std::unique_ptr<juce::InputStream>()> openStream, juce::String filename,
                  bool plainScore, juce::File sourceFolder, std::function<void(bool)> finished = {});
    SongLoadingOverlay loadingOverlay_;
    juce::ThreadPool songReader_{1};
    unsigned songRequest_ = 0;
    std::size_t projectGeneration_ = 0;
    std::optional<std::size_t> selectedTrack_;
    juce::Label importTrackDrop_;
    std::optional<std::size_t> pluginDropHighlight_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
