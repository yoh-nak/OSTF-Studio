#include "app/StudioVersion.h"
#include <JuceHeader.h>
#include <BinaryData.h>
#include "ui/MainComponent.h"
#include "ui/StudioLanguage.h"
#include "ui/PluginLibrary.h"
#include <cmath>
#include <iostream>

int checkFlagshipBrowser();
int checkClapBrowserScan(const juce::File&);
int checkBundledToolsBrowser();
int checkPortableStockBrowser();
int checkNativeTools();
int checkProjectGenerator(bool expectInstalled);
int checkSharedPartEditing(std::unique_ptr<juce::AudioPluginInstance>, std::unique_ptr<juce::AudioPluginInstance>);

namespace {
int checkGmPlugin(const juce::String& plugin, const juce::String& bank) {
    juce::AudioPluginFormatManager formats;
    formats.addFormat(std::make_unique<juce::VST3PluginFormat>());
    juce::OwnedArray<juce::PluginDescription> descriptions;
    formats.getFormat(0)->findAllTypesForFile(descriptions, juce::File(plugin).getFullPathName());
    if (descriptions.size() != 1) return 1;
    // A scanned system copy and its portable copy have distinct JUCE path identifiers.
    auto installed = *descriptions[0], portable = installed, otherClass = installed, retired = installed;
    juce::TemporaryFile portableFile(".vst3");
    if (!portableFile.getFile().create().wasOk()) return 71;
    portable.fileOrIdentifier = portableFile.getFile().getFullPathName();
    otherClass.uniqueId ^= 1;
    retired.name = "OSTF Arranger";
    retired.uniqueId ^= 2;
    for (bool reverse : {false, true}) {
        const auto catalog = pluginCatalog({reverse ? portable : installed, reverse ? installed : portable, otherClass, retired},
                                           portableFile.getFile().getParentDirectory());
        if (catalog.size() != 2 || catalog[0].fileOrIdentifier != portable.fileOrIdentifier
            || catalog[1].uniqueId != otherClass.uniqueId) return 72;
    }
    // Exercise the actual browser (including an existing system cache) in a portable distribution.
    const auto appDirectory = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    if (appDirectory.getChildFile("OSTF Chorus.vst3").isDirectory()) {
        PluginBrowser browser;
        for (const auto& bundle : appDirectory.findChildFiles(juce::File::findDirectories, false, "*.vst3")) {
            const auto name = bundle.getFileName();
            if (name == "OSTF Studio.vst3" || !(name.startsWith("OSTF ") || name.startsWith("SUPER KNOBBER "))) continue;
            const auto& types = browser.types();
            const auto found = std::find_if(types.begin(), types.end(), [&](const auto& type) {
                return type.manufacturerName == "OSTF Studio" && type.fileOrIdentifier == bundle.getFullPathName();
            });
            if (found == types.end()) return 73;
            if (std::count_if(types.begin(), types.end(), [&](const auto& type) {
                return sameVst3Class(type, *found);
            }) != 1) return 73;
        }
        if (std::any_of(browser.types().begin(), browser.types().end(), isOstfArranger)) return 74;
    }
    juce::MemoryInputStream demo(BinaryData::neonplatforms_ostfp, BinaryData::neonplatforms_ostfpSize, false);
    std::unique_ptr<ostfstudio::OstfpPreview> score;
    if (ostfstudio::readOstfpPreview(demo, score).failed() || !score->savedMix || score->savedMix->instruments.empty()
        || !matchesVst3Instrument(score->savedMix->instruments.front(), *descriptions[0])) return 39;
    juce::String error;
    auto instance = formats.createPluginInstance(*descriptions[0], 44100, 256, error);
    if (!instance || !PreviewTransport::supportsInstrument(*instance)) return 2;
    const auto fluid = juce::File(plugin).getChildFile("Contents/Resources/FluidR3_GM.sf2");
    auto second = formats.createPluginInstance(*descriptions[0], 44100, 256, error);
    if (!second) return 2;
    if (const auto result = checkSharedPartEditing(std::move(instance), std::move(second))) return result;
    instance = formats.createPluginInstance(*descriptions[0], 44100, 256, error);
    if (!instance) return 2;
    if (fluid.existsAsFile()) {
        juce::MemoryBlock state, component;
        instance->getStateInformation(state);
        const auto wrapper = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
        const auto* child = wrapper ? wrapper->getChildByName("IComponent") : nullptr;
        if (!child || !component.fromBase64Encoding(child->getAllSubText())) return 40;
        const auto xml = juce::AudioProcessor::getXmlFromBinary(component.getData(), static_cast<int>(component.getSize()));
        if (!xml || xml->getStringAttribute("bankName") != "FluidR3 GM") return 41;
    }
    {
        const auto pitched = std::find(score->trackKinds.begin(), score->trackKinds.end(), ostfstudio::TrackKind::pitched);
        if (pitched == score->trackKinds.end()) return 51;
        const auto track = size_t(pitched - score->trackKinds.begin());
        std::vector<PreviewTransport::TrackSetup> routes(score->trackKinds.size());
        routes[track].instrument = instance.get();
        PreviewTransport monitor;
        if (monitor.preparePlayback(*score, routes, {}, 44100, 512, 0, 1, true).failed()) return 52;
        monitor.prepareRecording(*score, routes, track, false);
        monitor.setChannelMix(track, {}, true, 0);
        monitor.setOutputMix({});
        juce::AudioBuffer<float> block(2,512);
        monitor.renderBlock(block.getArrayOfWritePointers(),2,512);
        if (block.getMagnitude(0,512) > .0001f) return 53;
        monitor.inputFromDevice(juce::MidiMessage::noteOn(1,60,juce::uint8(118)), "test-keys");
        monitor.renderBlock(block.getArrayOfWritePointers(),2,512);
        if (block.getMagnitude(0,512) < .0001f || monitor.takeMeters().tracks[track][0] < .0001f || monitor.positionTick() != 0) return 54;
        monitor.inputFromDevice(juce::MidiMessage::noteOff(1,60), "test-keys");
        monitor.renderBlock(block.getArrayOfWritePointers(),2,512);
        if (!monitor.stop().empty()) return 55;
    }
    instance->prepareToPlay(44100, 2048);
    const auto renderPreview = [&](int channel, int program, int pitch) {
        instance->reset();
        juce::AudioBuffer<float> audio(2, 2048);
        audio.clear();
        juce::MidiBuffer events;
        events.addEvent(juce::MidiMessage::programChange(channel, program), 0);
        events.addEvent(juce::MidiMessage::noteOn(channel, pitch, 0.9f), 1);
        instance->processBlock(audio, events);
        return audio;
    };
    const auto piano = renderPreview(1, 0, 60);
    const auto bass = renderPreview(1, 33, 60);
    const auto kick = renderPreview(10, 0, 36);
    const auto snare = renderPreview(10, 0, 38);
    instance->releaseResources();
    auto differs = [](const auto& a, const auto& b) {
        double squaredDifference = 0.0;
        for (int sample = 0; sample < a.getNumSamples(); ++sample) {
            const auto difference = a.getSample(0, sample) - b.getSample(0, sample);
            squaredDifference += difference * difference;
        }
        return std::sqrt(squaredDifference / a.getNumSamples()) > 0.0005;
    };
    if (piano.getMagnitude(0, 2048) < 0.003f || bass.getMagnitude(0, 2048) < 0.003f || !differs(piano, bass)
        || kick.getMagnitude(0, 2048) < 0.003f || snare.getMagnitude(0, 2048) < 0.003f || !differs(kick, snare))
        return 38;
    // Verify bank latching and the optional second percussion channel through the VST3 host.
    instance->prepareToPlay(44100, 2048);
    const auto bankEvents = [&](int channel, int msb, int lsb) {
        juce::AudioBuffer<float> empty(2, 16);
        juce::MidiBuffer messages;
        messages.addEvent(juce::MidiMessage::controllerEvent(channel, 0, msb), 0);
        messages.addEvent(juce::MidiMessage::controllerEvent(channel, 32, lsb), 1);
        instance->processBlock(empty, messages);
    };
    bankEvents(11, 120, 0);
    const auto secondKick = renderPreview(11, 0, 36);
    if (secondKick.getMagnitude(0, 2048) < .003f || differs(secondKick, kick)) return 56;
    bankEvents(10, 121, 0);
    if (differs(renderPreview(10, 0, 60), piano)) return 57;
    if (fluid.existsAsFile()) {
        const auto electric = renderPreview(2, 4, 60);
        bankEvents(2, 121, 1);
        if (!differs(electric, renderPreview(2, 4, 60))) return 58;
    }
    instance->releaseResources();
    juce::XmlElement state("OSTF_GM");
    state.setAttribute("bank", bank);
    state.setAttribute("p1", 1); // The test bank contains program 0 only.
    juce::MemoryBlock binary, component;
    juce::AudioProcessor::copyXmlToBinary(state, component);
    juce::XmlElement vst3State("VST3PluginState");
    vst3State.createNewChildElement("IComponent")->addTextElement(component.toBase64Encoding());
    juce::AudioProcessor::copyXmlToBinary(vst3State, binary);
    instance->setStateInformation(binary.getData(), static_cast<int>(binary.getSize()));
    instance->prepareToPlay(44100, 256);
    const auto noteSounds = [&](int channel) {
        instance->reset();
        juce::AudioBuffer<float> audio(2, 256);
        audio.clear();
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(channel, 60, 1.0f), 32);
        instance->processBlock(audio, midi);
        return audio.getMagnitude(32, 224) > 0.001f;
    };
    const auto channel1 = noteSounds(1);
    const auto channel2 = noteSounds(2);
    const auto channel3 = noteSounds(3);
    const auto drums = noteSounds(10);
    auto* part = state.createNewChildElement("part");
    part->setAttribute("channel", 0);
    part->setAttribute("c6", 1);
    auto applyState = [&](const juce::XmlElement& settings) {
        juce::AudioProcessor::copyXmlToBinary(settings, component);
        vst3State.getChildByName("IComponent")->deleteAllChildElements();
        vst3State.getChildByName("IComponent")->addTextElement(component.toBase64Encoding());
        juce::AudioProcessor::copyXmlToBinary(vst3State, binary);
        instance->setStateInformation(binary.getData(), static_cast<int>(binary.getSize()));
    };
    applyState(state);
    if (noteSounds(1) || !noteSounds(3)) return 42;
    part->setAttribute("c6", 0);
    applyState(state);
    instance->releaseResources();
    const int failures = (!channel1 ? 1 : 0) | (channel2 ? 2 : 0) | (!channel3 ? 4 : 0) | (drums ? 8 : 0);
    return failures == 0 ? 0 : 16 + failures;
}

class StartupScreen final : public juce::Component {
public:
    StartupScreen() {
        logo_ = juce::ImageCache::getFromMemory(BinaryData::AppIcon_png, BinaryData::AppIcon_pngSize);
        addToDesktop(juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowHasDropShadow);
        centreWithSize(460, 205);
        setVisible(true);
    }

    void setStage(juce::String stage, float progress) {
        stage_ = std::move(stage);
        progress_ = progress;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        const auto area = getLocalBounds();
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff293642), 0, 0, juce::Colour(0xff10151c),
                                              0, static_cast<float>(area.getBottom()), false));
        g.fillAll();
        g.setColour(juce::Colour(0xff52616e));
        g.drawRect(area, 1);
        g.drawImageWithin(logo_, 29, 31, 70, 70, juce::RectanglePlacement::centred);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
        g.drawText("OSTF Studio", 120, 34, 300, 39, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(13.0f));
        g.setColour(juce::Colour(0xffb1bfce));
        g.drawText(ostfstudio::displayVersion(), 121, 75, 300, 22, juce::Justification::centredLeft);
        g.drawText(stage_, 32, 126, 396, 23, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff46545f));
        g.fillRoundedRectangle(32.0f, 162.0f, 396.0f, 4.0f, 2.0f);
        g.setColour(juce::Colour(0xff51c5b4));
        g.fillRoundedRectangle(32.0f, 162.0f, 396.0f * progress_, 4.0f, 2.0f);
    }

private:
    juce::Image logo_;
    juce::String stage_ {TRANS("Starting OSTF Studio...")};
    float progress_ = 0.2f;
};
}

int checkStockEffects(const juce::StringArray&);
int checkStudioInstruments(const juce::StringArray&);
int checkSingerPlayback(const juce::StringArray&);
int checkTrackView(const juce::File&);
void checkSdkTimeline(const juce::String& screenshot, std::function<void(int)> finished);
void checkSdkProvider(juce::Component& studio, const juce::File& root, std::function<void(int)> finished);
int checkSdkCopyTools(const juce::StringArray&);
int checkLiveSession(const juce::File&);
std::unique_ptr<juce::Timer> startPluginFocusCheck(const juce::File&, std::function<void(int)>);
std::unique_ptr<juce::Timer> startProjectNotesCheck(const juce::File&, const juce::File&, std::function<void(int)>);
std::unique_ptr<juce::Timer> startVocalTrackCheck(const juce::File&, const juce::File&, bool, std::function<void(int)>);
int checkPianoEdits(const juce::File&);
int checkNativeComps(const juce::File&);
int checkTheoryGuide(const juce::File&);
int checkNotation(const juce::File&, const juce::File&);
int checkTransport(const juce::File&, const juce::File&);
int checkSingerPlayback(const juce::File&, const juce::File&);

class OSTFStudioApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "OSTF Studio"; }
    const juce::String getApplicationVersion() override { return ostfstudio::displayVersion(); }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise(const juce::String&) override {
        const auto args = getCommandLineParameterArray();
        if (args.size() == 5 && (args[0] == "--sdk-copy-tools-smoke" || args[0] == "--sdk-range-copy-smoke")) {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkSdkCopyTools(args));
                quit();
            });
            return;
        }
        if ((args.size() == 2 || args.size() == 3) && (args[0] == "--vocal-track-smoke" || args[0] == "--vocal-piano-smoke")) {
            windowCheck_ = startVocalTrackCheck(juce::File(args[1]),args.size()==3 ? juce::File(args[2]) : juce::File{}, args[0]=="--vocal-piano-smoke",
                [this](int result) { setApplicationReturnValue(result); quit(); });
            return;
        }
        if (args.size() == 2 && args[0] == "--plugin-focus-smoke") {
            auto finished = [this](int result) {
                setApplicationReturnValue(result);
                quit();
            };
            windowCheck_ = startPluginFocusCheck(juce::File(args[1]), finished);
            return;
        }
        if (args[0] == "--project-notes-smoke") {
            const auto capture = [&](int index) { return args[index].isEmpty() ? juce::File{} : juce::File(args[index]); };
            windowCheck_ = startProjectNotesCheck(capture(1), capture(2),
                [this](int result) { setApplicationReturnValue(result); quit(); });
            return;
        }
#if JUCE_WINDOWS && defined(_MSC_VER)
        if (args.size() == 4 && args[0] == "--render-score-page") {
            ostfstudio::runWindowsScorePageRenderer(juce::File(args[1]), juce::File(args[2]), args[3].getIntValue());
            quit();
            return;
        }
#endif
        if (args.size() == 3 && args[0] == "--sdk-singer-playback") {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkSingerPlayback(juce::File(args[1]), juce::File(args[2])));
                quit();
            });
            return;
        }
        if (args.size() == 3 && args[0] == "--transport-smoke") {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkTransport(juce::File(args[1]), juce::File(args[2])));
                quit();
            });
            return;
        }
        if (args.size()==3 && args[0]=="--notation-smoke") {
            juce::MessageManager::callAsync([this,args]{
                setApplicationReturnValue(checkNotation(juce::File(args[1]),juce::File(args[2])));
                quit();
            });
            return;
        }
        if (args.size() == 2 && (args[0] == "--native-comp-smoke" || args[0] == "--live-session-smoke" || args[0] == "--track-view-smoke" || args[0] == "--piano-edit-smoke" || args[0] == "--theory-guide-smoke")) {
            juce::MessageManager::callAsync([this, args] {
                const juce::File fixture(args[1]);
                if (args[0] == "--native-comp-smoke") setApplicationReturnValue(checkNativeComps(fixture));
                else if (args[0] == "--live-session-smoke") setApplicationReturnValue(checkLiveSession(fixture));
                else if (args[0] == "--theory-guide-smoke") setApplicationReturnValue(checkTheoryGuide(fixture));
                else setApplicationReturnValue(args[0] == "--track-view-smoke" ? checkTrackView(fixture) : checkPianoEdits(fixture));
                quit();
            });
            return;
        }
        if (args.size() == 3 && (args[0] == "--studio-instruments-smoke" || args[0] == "--singer-playback-smoke")) {
            juce::MessageManager::callAsync([this,args] {
                setApplicationReturnValue(args[0] == "--singer-playback-smoke" ? checkSingerPlayback(args) : checkStudioInstruments(args));
                quit();
            });
            return;
        }
        if (args.size() == 4 && args[0] == "--stock-effects-smoke") {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkStockEffects(args));
                quit();
            });
            return;
        }
        if (args.size() == 1 && args[0] == "--flagship-browser-smoke") {
            juce::MessageManager::callAsync([this] { setApplicationReturnValue(checkFlagshipBrowser()); quit(); });
            return;
        }
        if (args.size() == 1 && args[0] == "--asio-backend-smoke") {
            std::unique_ptr<juce::AudioIODeviceType> backend(juce::AudioIODeviceType::createAudioIODeviceType_ASIO());
            setApplicationReturnValue(backend && backend->getTypeName() == "ASIO" ? 0 : 1);
            quit();
            return;
        }
        if (args.size() == 2 && args[0] == "--sdk-provider-smoke") {
            juce::MessageManager::callAsync([this, root = juce::File(args[1])] {
                mainWindow_ = createStudioWindow();
                checkSdkProvider(*mainWindow_->getContentComponent(), root,
                    [this](int code) { setApplicationReturnValue(code); quit(); });
            });
            return;
        }
        if (args.size() == 3 && args[0] == "--gm-plugin-smoke") {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkGmPlugin(args[1], args[2]));
                quit();
            });
            return;
        }
        if (args.size() == 2 && args[0] == "--clap-browser-smoke") {
            juce::MessageManager::callAsync([this, args] {
                setApplicationReturnValue(checkClapBrowserScan(juce::File(args[1])));
                quit();
            });
            return;
        }
        if (args[0] == "--portable-stock-browser-smoke") {
            setApplicationReturnValue(checkPortableStockBrowser());
            quit();
            return;
        }
        if (args[0] == "--bundled-tools-browser-smoke") {
            juce::MessageManager::callAsync([this] {
                setApplicationReturnValue(checkBundledToolsBrowser());
                quit();
            });
            return;
        }
        if (args[0] == "--project-generator-smoke" || args[0] == "--project-generator-missing-smoke") {
            setApplicationReturnValue(checkProjectGenerator(args[0] == "--project-generator-smoke"));
            quit();
            return;
        }
        if (args[0] == "--native-tools-smoke") {
            juce::MessageManager::callAsync([this] {
                setApplicationReturnValue(checkNativeTools());
                quit();
            });
            return;
        }
        if ((args.size() == 2 || args.size() == 3) && (args[0] == "--scan-plugins" || args[0] == "--scan-vst3")) {
            auto scan = [token = args[1], target = args[2]] {
                return PluginBrowser::runScanWorker(token, target);
            };
#if JUCE_INTERNAL_HAS_AU
            if (args[2].isEmpty() || args[2].startsWith("--") || juce::File(args[2]).hasFileExtension("component;appex")) {
                // AUv3 creation completes on the message thread. Keep it dispatching
                // while the scanner waits in the dedicated scan subprocess.
                if (!juce::Thread::launch([scan = std::move(scan)] {
                    const auto result = scan();
                    juce::MessageManager::callAsync([result] {
                        if (auto* app = juce::JUCEApplicationBase::getInstance()) {
                            app->setApplicationReturnValue(result);
                            app->quit();
                        }
                    });
                })) {
                    setApplicationReturnValue(1);
                    quit();
                }
                return;
            }
#endif
            juce::MessageManager::callAsync([this, scan = std::move(scan)] {
                setApplicationReturnValue(scan());
                quit();
            });
            return;
        }
        ostfstudio::loadStudioLanguage();
        const bool timelineSmoke = args[0] == "--sdk-timeline-smoke";
        const bool startupSmoke = timelineSmoke || args[0] == "--startup-smoke";
        const auto screenshot = timelineSmoke ? args[2] : juce::String{};
        if (const auto path = args[startupSmoke ? 1 : 0]; path.isNotEmpty())
            queueDocument(path);
        startup_ = std::make_unique<StartupScreen>();
        juce::Timer::callAfterDelay(45, [this, startupSmoke, timelineSmoke, screenshot] {
            if (!startup_) return;
            startup_->setStage(TRANS("Preparing workspace..."), 0.65f);
            juce::Timer::callAfterDelay(45, [this, startupSmoke, timelineSmoke, screenshot] {
                if (!startup_) return;
                mainWindow_ = createStudioWindow();
                startup_.reset();
                openQueuedDocument([this, startupSmoke, timelineSmoke, screenshot](bool opened) {
                    if (startupSmoke) {
                        const auto finish = [this](int result) { setApplicationReturnValue(result); quit(); };
                        const bool ready = mainWindow_ && mainWindow_->isShowing() && opened;
                        if (timelineSmoke && (ready || (!opened && mainWindow_ && screenshot == "--rejected-ostfp")))
                            checkSdkTimeline(screenshot, finish);
                        else finish(ready ? 0 : 1);
                    }
                });
            });
        });
    }
    void anotherInstanceStarted(const juce::String& commandLine) override {
        const auto args = juce::StringArray::fromTokens(commandLine, true);
        if (!args.isEmpty()) {
            queueDocument(args[0].unquoted());
            if (mainWindow_) openQueuedDocument();
        }
    }
    void shutdown() override {
        if (getApplicationReturnValue() != 0 && getCommandLineParameterArray()[0].endsWith("-smoke"))
            std::cerr << getCommandLineParameterArray()[0] << " failed at check " << getApplicationReturnValue() << '\n';
        windowCheck_.reset();
        startup_.reset();
        mainWindow_.reset();
    }
    void systemRequestedQuit() override { quit(); }

private:
    void queueDocument(const juce::String& path) {
        if (path.startsWith("-")) return;
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(path);
        if (file.hasFileExtension("ostf;ostfp;dawproject;json")) queuedDocument_ = file;
    }

    void openQueuedDocument(std::function<void(bool)> finished = {}) {
        if (queuedDocument_ == juce::File{}) { if (finished) finished(true); return; }
        const auto file = std::exchange(queuedDocument_, juce::File{});
        static_cast<MainComponent*>(mainWindow_->getContentComponent())->openSongFile(file, std::move(finished));
    }

    class MainWindow final : public juce::DocumentWindow {
    public:
        explicit MainWindow(const juce::String& name)
            : DocumentWindow(name, juce::Colour(0xff121822), DocumentWindow::allButtons) {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(), true);
            setResizable(true, true);
            setResizeLimits(680, 550, 8192, 8192);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
#if JUCE_WINDOWS
            if (auto* peer = getPeer()) {
                peer->setIcon(juce::ImageCache::getFromMemory(BinaryData::AppIcon_png,
                                                              BinaryData::AppIcon_pngSize));
            }
#endif
        }
        std::function<void()> close;
        void closeButtonPressed() override {
            if (close)
                close();
        }
    };

    std::unique_ptr<MainWindow> createStudioWindow() {
        auto window = std::make_unique<MainWindow>(getApplicationName());
        window->close = [this] { systemRequestedQuit(); };
        return window;
    }
    std::unique_ptr<MainWindow> mainWindow_;
    std::unique_ptr<StartupScreen> startup_;
    std::unique_ptr<juce::Timer> windowCheck_;
    juce::File queuedDocument_;
};

START_JUCE_APPLICATION(OSTFStudioApplication)
