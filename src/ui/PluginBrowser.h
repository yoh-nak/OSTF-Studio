#pragma once

#include "ui/ConsoleLookAndFeel.h"
#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

class PluginBrowser final : public juce::Component, private juce::Timer, private juce::FileBrowserListener {
public:
    PluginBrowser();
    ~PluginBrowser() override;
    void resized() override;
    void paint(juce::Graphics&) override;
    void setFinish(const ostfstudio::console::Finish&);
    std::function<void(const juce::PluginDescription&)> onProjectTool;
    bool hasScanCache() const { return cache_.existsAsFile(); }
    void scan();
    void scanLocation(const juce::String&);
    void showScanFolders(juce::Component* owner);
    void showSamples(bool);
    void showInstruments();
    std::function<void(const juce::PluginDescription&)> onInstrument;
    std::function<void(bool)> onTabChanged;
    std::function<void(const juce::PluginDescription&)> onToolMenu;
    static bool supportsSample(const juce::File& file) { return file.hasFileExtension("wav;aif;aiff;flac;mp3;mid;midi;ostf;ostfp"); }
    std::optional<juce::PluginDescription> find(const juce::String& identifier) const;
    const juce::Array<juce::PluginDescription>& types() const { return catalog_; }
    static int runScanWorker(const juce::String& token, const juce::String& target = {},
                             const juce::File& isolatedDirectory = {});

private:
    friend int checkTrackView(const juce::File&);
    void timerCallback() override;
    void selectionChanged() override;
    void fileClicked(const juce::File&, const juce::MouseEvent&) override {}
    void fileDoubleClicked(const juce::File&) override {}
    void browserRootChanged(const juce::File&) override { selectionChanged(); }
    juce::TextButton pluginTab_ {TRANS("Plug-ins")}, sampleTab_ {TRANS("Media library")}, folder_ {TRANS("Select media folder...")};
    juce::WildcardFileFilter sampleFilter_ {"*.wav;*.aif;*.aiff;*.flac;*.mp3;*.mid;*.midi;*.ostf;*.ostfp", "*", TRANS("Audio, MIDI and OSTF files")};
    std::unique_ptr<juce::FileBrowserComponent> samples_;
    std::unique_ptr<juce::FileChooser> folderChooser_;
    bool showingSamples_ = false;
    void refreshTree();
    void registerBundledPlugins();
    void choosePlugin();
    bool startScanner();
    void finishScan(const juce::String& message = {});

    std::unique_ptr<juce::LookAndFeel_V4> browserStyle_;
    juce::File cache_, scanStatus_;
    juce::KnownPluginList plugins_;
    juce::Array<juce::PluginDescription> catalog_, discovered_;
    std::unique_ptr<juce::ChildProcess> scanProcess_;
    juce::Time lastStatusWrite_;
    double progressUpdatedAt_ = 0.0;
    juce::String lastScanMessage_, lastSkipped_, lastSkippedName_, activeCandidate_;
    int skipped_ = 0;
    juce::TextButton scanButton_ {TRANS("Scan...")};
    juce::Colour browserBackground_, browserDivider_;
    std::array<juce::TextButton,4> typeButtons_;
    juce::ComboBox manufacturer_;
    juce::TextEditor search_;
    std::unique_ptr<juce::FileChooser> chooser_;
    juce::String scanTarget_;
    juce::Label status_;
    double scanProgress_ = -1.0;
    juce::ProgressBar progress_ {scanProgress_};
    std::unique_ptr<juce::TreeViewItem> root_;
    juce::TreeView tree_;
};
