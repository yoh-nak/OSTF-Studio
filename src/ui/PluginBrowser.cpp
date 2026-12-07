#include "ui/OptionalToolModule.h"
#include "ui/PluginBrowser.h"
#include "ui/ClapDiscovery.h"
#include "ui/PluginLibrary.h"
#include "ui/PluginRoles.h"
#include "StockEffects.h"
#include <algorithm>
#include <cstring>
#include <regex>
#include <set>
#include <jsoncons/json_cursor.hpp>
#if JUCE_WINDOWS
#include <shlobj.h>
#endif

namespace {
enum class Kind { all, instrument, effect, tool };

Kind browserCategory(const juce::PluginDescription& plugin) {
    return advertisesTrackTool(plugin) ? Kind::tool : plugin.isInstrument ? Kind::instrument : Kind::effect;
}

juce::String kindLabel(Kind kind) {
    switch (kind) {
        case Kind::instrument: return TRANS("Instruments");
        case Kind::effect: return TRANS("Effects");
        case Kind::tool: return TRANS("OSTF Tools");
        default: return TRANS("All plug-ins");
    }
}

juce::String displayManufacturer(const juce::PluginDescription& plugin) {
    return plugin.manufacturerName.isEmpty() ? TRANS("Unknown manufacturer") : plugin.manufacturerName;
}

juce::File statusFile(const juce::String& token) {
    return pluginDataDirectory().getChildFile("vst3-scan-" + token + ".xml");
}

bool writeXml(const juce::File& file, const juce::XmlElement& xml) {
    juce::TemporaryFile temporary(file);
    return xml.writeTo(temporary.getFile()) && temporary.overwriteTargetFileWithTemporary();
}

void writeStatus(const juce::File& file, const juce::String& message, double progress,
                 const juce::String& candidate = {}) {
    juce::XmlElement state("SCAN");
    state.setAttribute("message", message);
    state.setAttribute("progress", progress);
    state.setAttribute("candidate", candidate);
    writeXml(file, state);
}

class BrowserStyle final : public juce::LookAndFeel_V4 {
public:
    void setFinish(const ostfstudio::console::Finish& finish) {
        panel = juce::Colour(finish.panel);
        accent = juce::Colour(finish.accent);
        background = juce::Colour(finish.background);
        setColour(juce::PopupMenu::backgroundColourId, background);
        setColour(juce::PopupMenu::textColourId, ostfstudio::console::controlText);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, panel.interpolatedWith(accent, .25f));
        setColour(juce::ComboBox::textColourId, ostfstudio::console::controlText);
        setColour(juce::TextButton::textColourOffId, ostfstudio::console::controlText);
        setColour(juce::TextButton::textColourOnId, ostfstudio::console::controlText);
        setColour(juce::TextEditor::backgroundColourId, background.brighter(.08f));
        setColour(juce::TextEditor::outlineColourId, panel.brighter(.32f));
        setColour(juce::TextEditor::focusedOutlineColourId, accent);
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                              bool hover, bool down) override {
        surface(g, button.getLocalBounds().toFloat(), button.getToggleState(), hover, down,
                button.hasKeyboardFocus(false), button.isEnabled());
    }
    void drawComboBox(juce::Graphics& g, int width, int height, bool down,
                      int, int, int, int, juce::ComboBox& box) override {
        surface(g, {0.f, 0.f, float(width), float(height)}, box.isPopupActive(), box.isMouseOver(),
                down, box.hasKeyboardFocus(true), box.isEnabled());
        const float x = width - 15.f, y = height * .5f;
        g.setColour(accent.withMultipliedAlpha(box.isEnabled() ? 1.f : .4f));
        juce::Path chevron;
        chevron.startNewSubPath(x - 4.f, y - 2.f);
        chevron.lineTo(x, y + 2.f);
        chevron.lineTo(x + 4.f, y - 2.f);
        g.strokePath(chevron, juce::PathStrokeType(1.4f));
    }
private:
    void surface(juce::Graphics& g, juce::Rectangle<float> frame, bool active, bool hover, bool down,
                 bool focus, bool enabled) const {
        const auto body = frame.reduced(1.f);
        const auto tint = background.interpolatedWith(active ? accent : panel, active ? .28f : hover ? .65f : .42f);
        if (!enabled) g.beginTransparencyLayer(.45f);
        g.setColour(juce::Colours::black.withAlpha(.55f));
        g.fillRoundedRectangle(body.translated(0.f, 1.f), 5.f);
        g.setGradientFill({tint.brighter(down ? .02f : .11f), 0.f, body.getY(),
                           tint.darker(down ? .09f : .12f), 0.f, body.getBottom(), false});
        g.fillRoundedRectangle(body, 5.f);
        g.setColour(focus || active ? accent.withAlpha(.85f) : tint.brighter(.44f));
        g.drawRoundedRectangle(body.reduced(.4f), 5.f, .9f);
        g.setColour(juce::Colours::white.withAlpha(.14f));
        g.drawHorizontalLine(int(body.getY()) + 2, body.getX() + 6.f, body.getRight() - 6.f);
        if (!enabled) g.endTransparencyLayer();
    }
    juce::Colour panel, accent, background;
};

class Item final : public juce::TreeViewItem {
public:
    Item(juce::String label, juce::String id = {}, Kind category = Kind::all, bool loadable = true, bool native = false)
        : label_(std::move(label)), id_(std::move(id)), category_(category), loadable_(loadable), native_(native) {}
    bool mightContainSubItems() override { return id_.isEmpty(); }
    std::function<void()> openMenu, activate;
    void itemDoubleClicked(const juce::MouseEvent& event) override {
        if (activate) activate();
        else juce::TreeViewItem::itemDoubleClicked(event);
    }
    void itemClicked(const juce::MouseEvent& e) override {
        if (e.mods.isPopupMenu() && openMenu) openMenu();
        else juce::TreeViewItem::itemClicked(e);
    }
    juce::String getUniqueName() const override { return id_.isEmpty() ? label_ : id_; }
    juce::var getDragSourceDescription() override {
        return id_.isEmpty() || !loadable_ ? juce::var{} : juce::var((native_ ? "ostf-tool:" : "ostf-vst3:") + id_);
    }
    void paintItem(juce::Graphics& g, int width, int height) override {
        if (isSelected()) g.fillAll(juce::Colour(0xff364e61));
        g.setFont(juce::FontOptions(13.0f, id_.isEmpty() ? juce::Font::bold : juce::Font::plain));
        g.setColour(id_.isEmpty() ? juce::Colour(0xffe7b46c) : juce::Colours::white);
        const int textX = id_.isEmpty() ? 3 : 22;
        if (id_.isNotEmpty()) {
            const float y = static_cast<float>(height) / 2.0f;
            g.setColour(juce::Colour(category_ == Kind::instrument ? 0xff73d8cc : 0xffe7b46c));
            if (category_ == Kind::tool) {
                g.setColour(juce::Colour(0xff9fbaff));
                juce::Path wrench;
                wrench.startNewSubPath(16.0f,y-2.0f);
                wrench.quadraticTo(16.5f,y+2.5f,12.0f,y+2.0f);
                wrench.lineTo(6.2f,y+7.2f);
                wrench.quadraticTo(4.0f,y+8.2f,3.4f,y+5.4f);
                wrench.lineTo(9.0f,y-.6f);
                wrench.quadraticTo(7.4f,y-5.8f,13.4f,y-6.2f);
                wrench.lineTo(11.7f,y-3.3f);
                wrench.lineTo(13.5f,y-1.7f);
                wrench.lineTo(16.0f,y-3.0f);
                wrench.closeSubPath();
                g.fillPath(wrench);
            } else if (category_ == Kind::instrument) {
                g.drawRoundedRectangle(3.0f, y - 5.0f, 14.0f, 10.0f, 1.5f, 1.0f);
                for (float x : {7.0f, 12.0f}) g.fillRect(x, y - 4.5f, 2.0f, 7.0f);
            } else {
                juce::Path wave;
                wave.startNewSubPath(3.0f, y);
                wave.lineTo(6.0f, y);
                wave.lineTo(8.0f, y - 5.0f);
                wave.lineTo(12.0f, y + 5.0f);
                wave.lineTo(14.0f, y);
                wave.lineTo(17.0f, y);
                g.strokePath(wave, juce::PathStrokeType(1.4f));
            }
            g.setColour(juce::Colours::white);
        }
        g.drawFittedText(label_, textX, 0, width - textX - 3, height, juce::Justification::centredLeft, 1);
    }
private:
    juce::String label_, id_;
    Kind category_;
    bool loadable_, native_;
};
}

PluginBrowser::PluginBrowser() : browserStyle_(std::make_unique<BrowserStyle>()) {
    setFinish(ostfstudio::console::finishes[0]);
    setLookAndFeel(browserStyle_.get());
    const auto directory = pluginDataDirectory();
    directory.createDirectory();
    cache_ = directory.getChildFile("vst3-cache.xml");
    if (const auto xml = juce::XmlDocument::parse(cache_)) plugins_.recreateFromXml(*xml);
    registerBundledPlugins();
    pluginTab_.setComponentID("browser-plugins");
    sampleTab_.setComponentID("browser-samples");
    addAndMakeVisible(pluginTab_);
    addAndMakeVisible(sampleTab_);
    addChildComponent(folder_);
    pluginTab_.onClick = [this] { showSamples(false); };
    sampleTab_.onClick = [this] { showSamples(true); };
    pluginTab_.setToggleState(true, juce::dontSendNotification);
    folder_.onClick = [this] {
        folderChooser_ = std::make_unique<juce::FileChooser>(TRANS("Select media folder..."), samples_->getRoot());
        folderChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [safe = juce::Component::SafePointer<PluginBrowser>(this)](const juce::FileChooser& chooser) {
                if (safe && chooser.getResult().isDirectory()) safe->samples_->setRoot(chooser.getResult());
            });
    };
    addAndMakeVisible(scanButton_);
    constexpr std::array ids{"plugin-type-all","plugin-type-instruments","plugin-type-effects","plugin-type-tools"};
    for (size_t i=0;i<typeButtons_.size();++i) {
        auto& button=typeButtons_[i];
        const auto label=kindLabel(static_cast<Kind>(i));
        button.setTitle(label);
        button.setComponentID(ids[i]);
        button.setClickingTogglesState(true);
        button.setRadioGroupId(3272);
        button.onClick=[this,i]{ if (typeButtons_[i].getToggleState()) refreshTree(); };
        addAndMakeVisible(button);
    }
    typeButtons_[0].setToggleState(true,juce::dontSendNotification);
    typeButtons_[0].setButtonText(TRANS("All"));
    typeButtons_[1].setButtonText(TRANS("Inst"));
    typeButtons_[2].setButtonText("FX");
    addAndMakeVisible(manufacturer_);
    manufacturer_.setComponentID("plugin-manufacturer");
    manufacturer_.setTitle(TRANS("Manufacturer"));
    manufacturer_.onChange = [this] { refreshTree(); };
    addAndMakeVisible(search_);
    search_.setComponentID("plugin-search");
    search_.setTitle(TRANS("Search plug-ins"));
    search_.setTextToShowWhenEmpty(TRANS("Search by name or manufacturer"),juce::Colours::lightgrey);
    search_.onTextChange = [this] { refreshTree(); };
    search_.onEscapeKey = [this] { search_.clear(); };
    addAndMakeVisible(status_);
    addChildComponent(progress_);
    addAndMakeVisible(tree_);
    tree_.setRootItemVisible(false);
    tree_.setDefaultOpenness(true);
    scanButton_.setComponentID("plugin-scan-menu");
    scanButton_.onClick = [this] {
        if (scanProcess_) {
            if (scanProcess_->kill()) finishScan(TRANS("Scan canceled; saved results retained"));
            else status_.setText(TRANS("Could not stop the scanner"), juce::dontSendNotification);
            return;
        }
        juce::PopupMenu menu;
        menu.addItem(1, TRANS("Scan plug-ins"));
        menu.addItem(2, TRANS("Scan one..."));
        menu.addSeparator();
        menu.addItem(3, TRANS("Scan folders..."));
        menu.showMenuAsync(juce::PopupMenu::Options{}.withTargetComponent(&scanButton_),
            [safe = SafePointer<PluginBrowser>(this)](int choice) {
                if (!safe) return;
                if (choice == 1) safe->scan();
                if (choice == 2) safe->choosePlugin();
                if (choice == 3) safe->showScanFolders(&safe->scanButton_);
            });
    };
    refreshTree();
}

void PluginBrowser::setFinish(const ostfstudio::console::Finish& finish) {
    static_cast<BrowserStyle&>(*browserStyle_).setFinish(finish);
    browserBackground_ = juce::Colour(finish.background);
    browserDivider_ = juce::Colour(finish.panel).brighter(.12f);
    tree_.setColour(juce::TreeView::backgroundColourId, browserBackground_);
    repaint();
}

PluginBrowser::~PluginBrowser() {
    setLookAndFeel(nullptr);
    stopTimer();
    if (samples_) samples_->removeListener(this);
    tree_.setRootItem(nullptr);
    if (scanProcess_ && scanProcess_->isRunning()) scanProcess_->kill();
    if (scanStatus_ != juce::File{}) scanStatus_.deleteFile();
}

void PluginBrowser::showSamples(bool show) {
    if (show && !samples_) {
        using Browser = juce::FileBrowserComponent;
        samples_ = std::make_unique<Browser>(Browser::openMode | Browser::canSelectFiles | Browser::useTreeView
            | Browser::filenameBoxIsReadOnly, juce::File::getSpecialLocation(juce::File::userMusicDirectory), &sampleFilter_, nullptr);
        addChildComponent(*samples_);
        samples_->addListener(this);
        selectionChanged();
    }
    showingSamples_ = show;
    if (onTabChanged) onTabChanged(show);
    sampleTab_.setToggleState(show, juce::dontSendNotification);
    pluginTab_.setToggleState(!show, juce::dontSendNotification);
    resized();
}

void PluginBrowser::selectionChanged() {
    const auto file = samples_->getHighlightedFile();
    if (auto* tree = dynamic_cast<juce::FileTreeComponent*>(samples_->getDisplayComponent()))
        tree->setDragAndDropDescription(file.existsAsFile() && supportsSample(file)
            ? "ostf-media:" + file.getFullPathName() : juce::String{});
}

void PluginBrowser::paint(juce::Graphics& g) {
    g.fillAll(browserBackground_);
    if (!showingSamples_) {
        g.setColour(browserDivider_);
        g.drawHorizontalLine(tree_.getY() - 5, 12.f, float(getWidth() - 12));
        g.drawHorizontalLine(status_.getY() - 3, 12.f, float(getWidth() - 12));
    }
}

void PluginBrowser::resized() {
    auto area = getLocalBounds().reduced(10, 8);
    auto tabs = area.removeFromTop(32);
    pluginTab_.setBounds(tabs.removeFromLeft(tabs.getWidth() / 2).withTrimmedRight(2));
    sampleTab_.setBounds(tabs.withTrimmedLeft(2));
    area.removeFromTop(12);
    for (auto& button : typeButtons_) button.setVisible(!showingSamples_);
    for (juce::Component* control : std::array<juce::Component*,5>{&scanButton_, &manufacturer_, &search_, &status_, &tree_})
        control->setVisible(!showingSamples_);
    progress_.setVisible(!showingSamples_ && scanProcess_ != nullptr);
    folder_.setVisible(showingSamples_);
    if (samples_) samples_->setVisible(showingSamples_);
    if (showingSamples_) {
        folder_.setBounds(area.removeFromTop(30));
        area.removeFromTop(6);
        if (samples_) samples_->setBounds(area);
        return;
    }
    search_.setBounds(area.removeFromTop(32));
    area.removeFromTop(7);
    auto types = area.removeFromTop(28);
    const bool compact = types.getWidth() < 310;
    typeButtons_[1].setButtonText(TRANS(compact ? "Inst" : "Instruments"));
    typeButtons_[3].setButtonText(compact ? TRANS("Tools") : kindLabel(Kind::tool));
    const int unit = types.getWidth() / (compact ? 4 : 5);
    for (size_t i = 0; i < typeButtons_.size(); ++i)
        typeButtons_[i].setBounds(types.removeFromLeft(i == 3 ? types.getWidth() : unit).reduced(1, 0));
    area.removeFromTop(7);
    auto filters = area.removeFromTop(27);
    scanButton_.setBounds(filters.removeFromRight(juce::jmin(118, filters.getWidth() * 2 / 5)));
    filters.removeFromRight(6);
    manufacturer_.setBounds(filters);
    area.removeFromTop(13);
    status_.setBounds(area.removeFromBottom(26));
    if (progress_.isVisible()) progress_.setBounds(area.removeFromBottom(14).reduced(0, 2));
    area.removeFromBottom(6);
    tree_.setBounds(area);
}

std::optional<juce::PluginDescription> PluginBrowser::find(const juce::String& identifier) const {
    for (const auto& plugin : catalog_)
        if (plugin.createIdentifierString() == identifier) return plugin;
    // JUCE identifiers contain the advertised name. Older projects used the bundle stem.
    for (const auto& plugin : catalog_) {
        if (plugin.pluginFormatName != "VST3" || plugin.manufacturerName != "OSTF Studio") continue;
        const auto matchLegacy = [&](const auto& devices) {
            for (const auto& device : devices) {
                if (!device.label || plugin.name != device.label) continue;
                auto legacy=plugin;
                legacy.name=device.name;
                if (legacy.createIdentifierString()==identifier) return true;
                if (plugin.name.startsWith("PM Synth ")) {
                    const auto instrument = plugin.name.substring(9);
                    legacy.name = "PM " + instrument;
                    if (legacy.createIdentifierString()==identifier) return true;
                    legacy.name = "Physical Modeling Synth - " + instrument;
                    if (legacy.createIdentifierString()==identifier) return true;
                }
                legacy.name=device.originalDisplayName();
                if (legacy.createIdentifierString()==identifier) return true;
            }
            return false;
        };
        if (matchLegacy(ostfstudio::stockInstruments) || matchLegacy(ostfstudio::stockEffects)) return plugin;
    }
    if (const auto saved = plugins_.getTypeForIdentifierString(identifier))
        for (const auto& plugin : catalog_)
            if (sameVst3Class(*saved, plugin)) return plugin;
    return std::nullopt;
}

void PluginBrowser::scan() {
    if (scanProcess_) return;
    skipped_ = 0;
    lastSkipped_.clear();
    if (!startScanner()) return;
    scanButton_.setButtonText(TRANS("Cancel scan"));
    progress_.setVisible(true);
    resized();
    startTimer(120);
}

void PluginBrowser::scanLocation(const juce::String& scope) {
    if (scanProcess_) return;
    scanTarget_ = scope;
    scan();
    if (!scanProcess_) scanTarget_.clear();
}

void PluginBrowser::choosePlugin() {
    if (scanProcess_) return;
    const auto locations = juce::VST3PluginFormat{}.getDefaultLocationsToSearch();
    juce::File start;
    for (int i = 0; i < locations.getNumPaths(); ++i) {
        if (locations[i].isDirectory()) {
            start = locations[i];
            break;
        }
    }
    // The Windows native dialog cannot select both files and bundle directories.
    const juce::String extensions = JUCE_INTERNAL_HAS_AU ? "vst3;clap;component;appex" : "vst3;clap";
    const juce::String filter = JUCE_INTERNAL_HAS_AU ? "*.vst3;*.clap;*.component;*.appex" : "*.vst3;*.clap";
    chooser_ = std::make_unique<juce::FileChooser>(TRANS("Select a plug-in file or bundle"), start, filter, useNativeVst3Chooser);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::canSelectDirectories,
                          [safe = juce::Component::SafePointer<PluginBrowser>(this), extensions](const juce::FileChooser& chooser) {
        if (safe == nullptr || safe->scanProcess_) return;
        const auto file = chooser.getResult();
        if (file == juce::File{}) return;
        if (!file.exists() || !file.hasFileExtension(extensions)) {
            safe->status_.setText(TRANS("Select a supported plug-in file or bundle"), juce::dontSendNotification);
            return;
        }
        safe->scanTarget_ = file.getFullPathName();
        safe->scan();
        if (!safe->scanProcess_) safe->scanTarget_.clear();
    });
}

bool PluginBrowser::startScanner() {
    const auto token = juce::Uuid().toString();
    scanStatus_ = statusFile(token);
    auto process = std::make_unique<juce::ChildProcess>();
    const auto scanner = studioToolsExecutable();
    if (!scanner.existsAsFile()) {
        status_.setText(TRANS("Install OSTF Studio to scan new plug-ins."), juce::dontSendNotification);
        return false;
    }
    juce::StringArray command {scanner.getFullPathName(),
                               "--scan-plugins", token};
    if (scanTarget_.isNotEmpty()) command.add(scanTarget_);
    if (!process->start(command, 0)) {
        status_.setText(TRANS("Could not start plug-in scanner"), juce::dontSendNotification);
        return false;
    }
    scanProcess_ = std::move(process);
    lastStatusWrite_ = {};
    progressUpdatedAt_ = juce::Time::getMillisecondCounterHiRes();
    activeCandidate_.clear();
    lastScanMessage_ = skipped_ == 0 ? TRANS("Starting plug-in scan...") : TRANS("Resuming after ") + lastSkippedName_;
    status_.setText(lastScanMessage_, juce::dontSendNotification);
    scanProgress_ = -1.0;
    return true;
}

void PluginBrowser::timerCallback() {
    const auto timestamp = scanStatus_.getLastModificationTime();
    if (timestamp != lastStatusWrite_) {
        if (const auto state = juce::XmlDocument::parse(scanStatus_)) {
            lastStatusWrite_ = timestamp;
            progressUpdatedAt_ = juce::Time::getMillisecondCounterHiRes();
            lastScanMessage_ = state->getStringAttribute("message");
            activeCandidate_ = state->getStringAttribute("candidate");
            status_.setText(lastScanMessage_, juce::dontSendNotification);
            scanProgress_ = state->getDoubleAttribute("progress", -1.0);
        }
    }
    const auto elapsed = juce::Time::getMillisecondCounterHiRes() - progressUpdatedAt_;
    const bool running = scanProcess_->isRunning();
    const bool loadingPlugin = activeCandidate_.isNotEmpty();
    if (running && elapsed < (loadingPlugin ? 25000.0 : 60000.0)) {
        if (loadingPlugin && elapsed >= 6000.0)
            status_.setText(TRANS("Waiting: ") + lastScanMessage_.substring(10), juce::dontSendNotification);
        return;
    }
    if (running && !scanProcess_->kill()) {
        status_.setText(TRANS("Scanner did not respond to stop"), juce::dontSendNotification);
        return;
    }

    const auto exit = scanProcess_->getExitCode();
    if ((scanTarget_.isEmpty() || scanTarget_.startsWith("--")) && exit != 2 && (running || exit != 0) && loadingPlugin && skipped_ < 12
        && lastSkipped_ != activeCandidate_) {
        lastSkipped_ = activeCandidate_;
        lastSkippedName_ = lastScanMessage_.substring(10);
        ++skipped_;
        scanStatus_.deleteFile();
        scanProcess_.reset();
        if (startScanner()) return;
        finishScan(TRANS("Could not restart scanner; saved results retained"));
        return;
    }
    finishScan(exit == 2 ? TRANS("Another plug-in scan is running")
               : exit == 3 && scanTarget_.startsWith("--folder=") ? TRANS("The scan folder is unavailable.")
               : exit == 3 ? TRANS("No plug-in found in ") + juce::File(scanTarget_).getFileName()
               : running || exit != 0 ? TRANS("Scan stopped: ") + lastScanMessage_
               : lastScanMessage_.startsWith("Scan complete") ? lastScanMessage_
               : skipped_ > 0 ? TRANS("Scan complete; skipped ") + juce::String(skipped_) + TRANS(" unresponsive plug-ins") : juce::String{});
}

void PluginBrowser::finishScan(const juce::String& message) {
    stopTimer();
    scanProcess_.reset();
    scanStatus_.deleteFile();
    scanButton_.setButtonText(TRANS("Scan..."));
    scanTarget_.clear();
    progress_.setVisible(false);
    if (const auto xml = juce::XmlDocument::parse(cache_)) plugins_.recreateFromXml(*xml);
    registerBundledPlugins();
    refreshTree();
    if (message.isNotEmpty()) status_.setText(message, juce::dontSendNotification);
    resized();
}

namespace {
juce::FileSearchPath toolLocations(bool user) {
    using F = juce::File;
    juce::FileSearchPath result;
#if JUCE_WINDOWS
    PWSTR path = nullptr;
    const auto status = SHGetKnownFolderPath(user ? FOLDERID_LocalAppData : FOLDERID_ProgramData, 0, nullptr, &path);
    if (SUCCEEDED(status) && path) result.add(F(juce::String(path)).getChildFile("OSTF/Tools"));
    CoTaskMemFree(path);
#elif JUCE_MAC
    result.add(user ? F::getSpecialLocation(F::userHomeDirectory).getChildFile("Library/Application Support/OSTF/Tools")
                    : F("/Library/Application Support/OSTF/Tools"));
#elif JUCE_LINUX
    const auto locations = juce::SystemStats::getEnvironmentVariable(user ? "XDG_DATA_HOME" : "XDG_DATA_DIRS", {});
    if (user) {
        const auto dir = F::isAbsolutePath(locations) ? F(locations) : F::getSpecialLocation(F::userHomeDirectory).getChildFile(".local/share");
        result.add(dir.getChildFile("ostf/tools"));
    } else {
        for (const auto& dir : juce::StringArray::fromTokens(locations.isEmpty() ? "/usr/local/share:/usr/share" : locations, ":", {}))
            if (F::isAbsolutePath(dir)) result.add(F(dir).getChildFile("ostf/tools"));
    }
#endif
    return result;
}

juce::String defaultLocationList() {
    juce::StringArray result;
    const auto add = [&](const juce::String& format, const juce::FileSearchPath& paths) {
        for (int i = 0; i < paths.getNumPaths(); ++i) result.add(format + "   " + paths[i].getFullPathName());
    };
    add("VST3", juce::VST3PluginFormat{}.getDefaultLocationsToSearch());
    add("CLAP", ostfstudio::ClapDiscoveryFormat{}.getDefaultLocationsToSearch());
#if JUCE_INTERNAL_HAS_AU
    result.add("AU   " + juce::File::getSpecialLocation(juce::File::userHomeDirectory)
        .getChildFile("Library/Audio/Plug-Ins/Components").getFullPathName());
    result.add("AU   /Library/Audio/Plug-Ins/Components");
    result.add("AU   " + TRANS("Registered Audio Units"));
#endif
    add("OSTF Tools", toolLocations(true));
    add("OSTF Tools", toolLocations(false));
    return result.joinIntoString("\n");
}

struct InstalledTool {
    juce::String id, version, name;
    bool matchingEntry = false;
};

bool parseToolManifest(const juce::File& file, juce::var& descriptor) {
    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes) || bytes.getSize() > 65536 || bytes.isEmpty()) return false;
    const auto* data = static_cast<const char*>(bytes.getData());
    if (std::memchr(data, 0, bytes.getSize()) || !juce::CharPointer_UTF8::isValidString(data, int(bytes.getSize()))) return false;
    const std::string_view encoded(data, bytes.getSize());
    using Event = jsoncons::staj_event_type;
    std::error_code error;
    jsoncons::json_string_cursor json(encoded, jsoncons::json_options{}.max_nesting_depth(16), error);
    std::vector<std::set<std::string>> fields;
    for (; !error && !json.done(); json.next(error)) {
        const auto& event = json.current();
        if (event.event_type() == Event::begin_object) fields.emplace_back();
        else if (event.event_type() == Event::end_object) fields.pop_back();
        else if (event.event_type() == Event::key && !fields.back().insert(event.get<std::string>()).second) return false;
    }
    return !error && juce::JSON::parse(juce::String::fromUTF8(data, int(bytes.getSize())), descriptor).wasOk();
}

std::optional<InstalledTool> readToolDescriptor(const juce::File& file) {
    if (file.getFileName() != "ostf-tool.json" || !file.existsAsFile() || file.isSymbolicLink()
        || file.getSize() <= 0 || file.getSize() > 65536) return {};
    juce::var value;
    if (!parseToolManifest(file, value)) return {};
    const auto package = file.getParentDirectory();
    const auto id = value["toolId"].toString();
    const auto version = value["version"].toString();
    const auto name = value["displayName"].toString().trim();
    static const std::regex reverseDns(R"([a-z][a-z0-9-]*(\.[a-z][a-z0-9-]*)+)");
    static const std::regex semver(R"((0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[0-9a-zA-Z-]+(\.[0-9a-zA-Z-]+)*)?(\+[0-9a-zA-Z-]+(\.[0-9a-zA-Z-]+)*)?)");
    if (!value.isObject() || !value["manifestVersion"].isInt() || int(value["manifestVersion"]) != 1
        || !value["toolId"].isString() || id != package.getParentDirectory().getFileName()
        || !value["version"].isString() || version != package.getFileName()
        || !value["displayName"].isString() || name.isEmpty() || name.length() > 200
        || id.length() > 200 || version.length() > 100
        || !std::regex_match(id.toStdString(), reverseDns) || !std::regex_match(version.toStdString(), semver)) return {};
    const auto& capabilities = value["capabilities"];
    const auto* revisions = capabilities["revisions"].getArray();
    const auto* operations = capabilities["operations"].getArray();
    const auto* settings = value["settingsSchemas"].getArray();
    const auto* entries = value["entryPoints"].getArray();
    if (!revisions || revisions->isEmpty() || !operations || operations->isEmpty() || !settings || !entries || entries->isEmpty()) return {};
    for (const auto& revision : *revisions) if (!revision.isInt() || int(revision) < 1) return {};
    for (const auto& setting : *settings) if (!setting.isString() || setting.toString().isEmpty()) return {};
    for (const auto& operation : *operations) {
        const auto* features = operation["requiredHostFeatures"].getArray();
        if (!operation["operation"].isString() || operation["operation"].toString().isEmpty()
            || !operation["target"].isString() || operation["target"].toString().isEmpty() || !features) return {};
        for (const auto& feature : *features) if (!feature.isString() || feature.toString().isEmpty()) return {};
    }
#if JUCE_WINDOWS
    constexpr auto os = "windows";
#elif JUCE_MAC
    constexpr auto os = "macos";
#else
    constexpr auto os = "linux";
#endif
#if defined(_M_ARM64) || defined(__aarch64__)
    constexpr auto arch = "arm64";
#else
    constexpr auto arch = "x86_64";
#endif
    InstalledTool result{id, version, name};
    for (const auto& entry : *entries) {
        const auto path = entry["executable"].toString();
        if (!entry["os"].isString() || !entry["arch"].isString() || !entry["transport"].isString()
            || !entry["executable"].isString() || path.isEmpty() || path.containsAnyOf(":\\")
            || juce::File::isAbsolutePath(path)) return {};
        auto executable = package;
        bool linked = false;
        for (const auto& part : juce::StringArray::fromTokens(path, "/", {})) {
            if (part.isEmpty() || part == "." || part == "..") return {};
            executable = executable.getChildFile(part);
            linked = linked || executable.isSymbolicLink();
        }
        if (!linked && executable.existsAsFile() && entry["os"] == os && entry["arch"] == arch
            && entry["transport"] == "framed-json-stdio-v1" && revisions->contains(juce::var(1))) result.matchingEntry = true;
    }
    return result;
}

void findInstalledToolDescriptors(const juce::File& root, juce::StringArray& tools) {
    for (const auto& tool : juce::RangedDirectoryIterator(root, false, "*", juce::File::findDirectories)) {
        if (tool.getFile().isSymbolicLink()) continue;
        for (const auto& version : juce::RangedDirectoryIterator(tool.getFile(), false, "*", juce::File::findDirectories)) {
            if (version.getFile().isSymbolicLink()) continue;
            const auto descriptor = version.getFile().getChildFile("ostf-tool.json");
            if (readToolDescriptor(descriptor)) tools.addIfNotAlreadyThere(descriptor.getFullPathName());
        }
    }
}

struct LocatedPlugins {
    juce::StringArray vst3, clap, au, tools;
};

void locatePlugins(const juce::File& root, LocatedPlugins& found) {
    using F = juce::File;
    std::vector<F> pending{root};
    while (!pending.empty()) {
        auto directory = std::move(pending.back());
        pending.pop_back();
        for (const auto& item : juce::RangedDirectoryIterator(directory, false, "*", F::findFilesAndDirectories)) {
            const auto& file = item.getFile();
            if (file.isSymbolicLink()) continue;
            if (file.hasFileExtension("vst3")) found.vst3.addIfNotAlreadyThere(file.getFullPathName());
            else if (file.hasFileExtension("clap")) found.clap.addIfNotAlreadyThere(file.getFullPathName());
#if JUCE_INTERNAL_HAS_AU
            else if (file.hasFileExtension("component;appex")) found.au.addIfNotAlreadyThere(file.getFullPathName());
#endif
            else if (file.isDirectory()) {
#if JUCE_MAC
                if (file.getFullPathName() == "/Volumes" || file.getFullPathName() == "/dev"
                    || file.getFullPathName() == "/System/Volumes") continue;
#endif
                pending.push_back(file);
            }
        }
    }
}

struct ScanFolders {
    bool defaults = true;
    juce::StringArray custom;
    static ScanFolders read(const juce::File& folder) {
        ScanFolders result;
        if (auto config = juce::XmlDocument::parse(folder.getChildFile("scan-folders.xml"));
            config && config->hasTagName("scan-folders")) {
            result.defaults = config->getBoolAttribute("defaults", true);
            for (auto* child : config->getChildIterator()) {
                const auto path = child->getStringAttribute("path");
                if (juce::File::isAbsolutePath(path)) result.custom.addIfNotAlreadyThere(path);
            }
        }
        return result;
    }
    bool save() const {
        const auto folder = pluginDataDirectory();
        if (folder.createDirectory().failed()) return false;
        juce::XmlElement config("scan-folders");
        config.setAttribute("defaults", defaults);
        for (const auto& path : custom) config.createNewChildElement("folder")->setAttribute("path", path);
        return writeXml(folder.getChildFile("scan-folders.xml"), config);
    }
};

class ScanFoldersPanel final : public juce::Component {
public:
    explicit ScanFoldersPanel(PluginBrowser& browser) : browser_(&browser), paths_(ScanFolders::read(pluginDataDirectory())) {
        for (auto* child : std::array<juce::Component*, 10>{&defaults_, &defaultRoots_, &folders_, &add_, &remove_,
                 &save_, &scan_, &scanFolder_, &scanAll_, &status_})
            addAndMakeVisible(*child);
        defaultRoots_.setMultiLine(true);
        defaultRoots_.setReadOnly(true);
        defaultRoots_.setTitle(TRANS("Standard scan folders"));
        defaultRoots_.setText(defaultLocationList(), false);
        defaults_.setToggleState(paths_.defaults, juce::dontSendNotification);
        folders_.setTitle(TRANS("Additional plug-in folders"));
        folders_.setTextWhenNothingSelected(folders_.getTitle());
        folders_.onChange = [this] { updateSelection(); };
        add_.onClick = [this] {
            if (chooser_) return;
            chooser_ = std::make_unique<juce::FileChooser>(TRANS("Add plug-in folder..."),
                juce::File::getSpecialLocation(juce::File::userHomeDirectory));
            chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [safe = SafePointer<ScanFoldersPanel>(this)](const auto& dialog) {
                    const auto result = dialog.getResult();
                    juce::MessageManager::callAsync([safe, result] {
                        if (!safe) return;
                        safe->chooser_.reset();
                        if (!result.isDirectory()) return;
                        const auto path = result.getFullPathName();
                        safe->paths_.custom.addIfNotAlreadyThere(path, JUCE_WINDOWS != 0);
                        safe->refresh(safe->paths_.custom.indexOf(path, JUCE_WINDOWS != 0));
                    });
                });
        };
        remove_.onClick = [this] {
            const int selected = folders_.getSelectedId() - 1;
            if (juce::isPositiveAndBelow(selected, paths_.custom.size())) paths_.custom.remove(selected);
            refresh(-1);
        };
        save_.onClick = [this] { save(); };
        scan_.onClick = [this] { if (save() && browser_) browser_->scan(); };
        scanFolder_.onClick = [this] {
            const auto index = folders_.getSelectedId() - 1;
            if (juce::isPositiveAndBelow(index, paths_.custom.size()) && save() && browser_)
                browser_->scanLocation("--folder=" + paths_.custom[index]);
        };
        scanAll_.onClick = [this] {
            if (save() && browser_) browser_->scanLocation("--all-local");
        };
        refresh(-1);
        setSize(770, 286);
    }
    void resized() override {
        auto area = getLocalBounds().reduced(12);
        defaults_.setBounds(area.removeFromTop(26));
        defaultRoots_.setBounds(area.removeFromTop(140).reduced(2, 3));
        auto row = area.removeFromTop(34);
        remove_.setBounds(row.removeFromRight(95).reduced(2));
        add_.setBounds(row.removeFromRight(95).reduced(2));
        folders_.setBounds(row.reduced(2));
        auto actions = area.removeFromTop(34);
        scanAll_.setBounds(actions.removeFromRight(190).reduced(2));
        scanFolder_.setBounds(actions.removeFromRight(180).reduced(2));
        scan_.setBounds(actions.removeFromRight(155).reduced(2));
        save_.setBounds(actions.removeFromRight(100).reduced(2));
        status_.setBounds(area);
    }
private:
    void refresh(int selected) {
        folders_.clear(juce::dontSendNotification);
        folders_.addItemList(paths_.custom, 1);
        folders_.setSelectedId(selected + 1, juce::dontSendNotification);
        updateSelection();
    }
    void updateSelection() {
        remove_.setEnabled(folders_.getSelectedId() > 0);
        scanFolder_.setEnabled(folders_.getSelectedId() > 0);
    }
    bool save() {
        paths_.defaults = defaults_.getToggleState();
        const bool saved = paths_.save();
        status_.setText(saved ? TRANS("Scan folders saved") : TRANS("Could not save scan folders."), juce::dontSendNotification);
        return saved;
    }
    juce::Component::SafePointer<PluginBrowser> browser_;
    ScanFolders paths_;
    juce::ToggleButton defaults_{TRANS("Include standard plug-in locations")};
    juce::TextEditor defaultRoots_;
    juce::ComboBox folders_;
    juce::TextButton add_{TRANS("Add folder...")}, remove_{TRANS("Remove")}, save_{TRANS("Save")}, scan_{TRANS("Save and scan")};
    juce::TextButton scanFolder_{TRANS("Scan selected folder")}, scanAll_{TRANS("Scan local drives")};
    juce::Label status_;
    std::unique_ptr<juce::FileChooser> chooser_;
};
}

void PluginBrowser::showScanFolders(juce::Component* owner) {
    juce::DialogWindow::LaunchOptions dialog;
    dialog.dialogTitle = TRANS("Plug-in scan folders");
    dialog.dialogBackgroundColour = juce::Colour(0xff202b32);
    dialog.componentToCentreAround = owner;
    dialog.content.setOwned(new ScanFoldersPanel(*this));
    dialog.useNativeTitleBar = true;
    dialog.escapeKeyTriggersCloseButton = true;
    dialog.launchAsync();
}

int PluginBrowser::runScanWorker(const juce::String& token, const juce::String& target, const juce::File& isolatedDirectory) {
    if (token.length() != 32 || !token.containsOnly("abcdefABCDEF0123456789")) return 1;
    const auto directory = isolatedDirectory == juce::File{} ? pluginDataDirectory() : isolatedDirectory;
    if (directory.createDirectory().failed()) return 1;
    const auto status = statusFile(token);
    juce::InterProcessLock lock(isolatedDirectory == juce::File{} ? juce::String("OSTFStudio-VST3-library-scan") : token);
    if (!lock.enter(1000)) return 2;
    const auto cache = directory.getChildFile("vst3-cache.xml");
    juce::KnownPluginList library;
    if (const auto xml = juce::XmlDocument::parse(cache)) library.recreateFromXml(*xml);
    juce::VST3PluginFormat vst3;
    ostfstudio::ClapDiscoveryFormat clap;
#if JUCE_INTERNAL_HAS_AU
    juce::AudioUnitPluginFormat au;
#endif
    const bool wholeComputer = target == "--all-local";
    const bool oneFolder = target.startsWith("--folder=");
    const bool scoped = wholeComputer || oneFolder;
    const bool single = target.isNotEmpty() && !scoped;
    const auto folders = ScanFolders::read(directory);
    const juce::File targetFile = single ? juce::File(target) : juce::File{};
    if (single && !targetFile.exists()) return 3;
    LocatedPlugins located;
    if (oneFolder) {
        const auto path = target.substring(9);
        if (!juce::File::isAbsolutePath(path) || !juce::File(path).isDirectory()) return 3;
        writeStatus(status, "Finding plug-ins in " + path, -1.0);
        const juce::File root(path);
        locatePlugins(root, located);
        findInstalledToolDescriptors(root, located.tools);
    } else if (wholeComputer) {
        juce::Array<juce::File> roots;
        juce::File::findFileSystemRoots(roots);
        for (const auto& root : roots) if (root.isOnHardDisk()) {
            writeStatus(status, "Finding plug-ins on " + root.getFullPathName(), -1.0);
            locatePlugins(root, located);
        }
    }
    if (!single && !oneFolder) {
        const auto findStandardTools = [&](bool user) {
            const auto roots = toolLocations(user);
            for (int i = 0; i < roots.getNumPaths(); ++i) findInstalledToolDescriptors(roots[i], located.tools);
        };
        if (folders.defaults || wholeComputer) findStandardTools(true);
        for (const auto& folder : folders.custom) findInstalledToolDescriptors(juce::File(folder), located.tools);
        if (folders.defaults || wholeComputer) findStandardTools(false);
    }
    int skipped = 0;
    auto scan = [&](juce::AudioPluginFormat& format, const juce::String& key,
                    const juce::StringArray& detected, bool allowAsync = false) {
        auto paths = !oneFolder && (folders.defaults || wholeComputer) ? format.getDefaultLocationsToSearch() : juce::FileSearchPath{};
        if (!oneFolder && key != "au") {
            for (const auto& root : folders.custom)
                if (juce::File(root).isDirectory()) paths.add(juce::File(root));
        }
        const auto guard = directory.getChildFile(key + "-scan-in-progress.txt");
        if (single) {
            library.removeFromBlacklist(target);
            auto previous = juce::StringArray::fromLines(guard.loadFileAsString());
            previous.removeString(target);
            if (!guard.replaceWithText(previous.joinIntoString("\n"))) return 1;
        }
        writeStatus(status, "Finding installed " + format.getName() + " plug-ins...", -1.0);
        juce::PluginDirectoryScanner scanner(library, format, paths, true,
                                             guard, allowAsync);
        if (single) scanner.setFilesOrIdentifiersToScan({target});
        else if (scoped) {
            auto candidates = oneFolder ? juce::StringArray{} : format.searchPathsForPlugins(paths, true, allowAsync);
            for (const auto& candidate : detected) candidates.addIfNotAlreadyThere(candidate);
            scanner.setFilesOrIdentifiersToScan(candidates);
        }
        int blocked = 0;
        bool more;
        do {
            const auto next = scanner.getNextPluginFileThatWillBeScanned();
            if (library.getBlacklistedFiles().contains(next)) {
                ++blocked;
                more = scanner.skipNextFile();
                continue;
            }
            if (next.isNotEmpty())
                writeStatus(status, "Scanning: " + format.getNameOfPluginFromIdentifier(next), scanner.getProgress(), next);
            juce::String scanned;
            more = scanner.scanNextFile(!single, scanned);
            if (const auto xml = library.createXml(); xml && !writeXml(cache, *xml)) return 1;
        } while (more);
        skipped += blocked + scanner.getFailedFiles().size();
        if (single && (library.getBlacklistedFiles().contains(target) || !scanner.getFailedFiles().isEmpty())) return 3;
        return 0;
    };
    if (single && !targetFile.hasFileExtension(JUCE_INTERNAL_HAS_AU ? "vst3;clap;component;appex" : "vst3;clap"))
        return 3;
    if (!single || targetFile.hasFileExtension("vst3"))
        if (const auto result = scan(vst3, "vst3", located.vst3)) return result;
    if (!single || targetFile.hasFileExtension("clap"))
        if (const auto result = scan(clap, "clap", located.clap)) return result;
#if JUCE_INTERNAL_HAS_AU
    if ((!single && (folders.defaults || scoped)) || (single && targetFile.hasFileExtension("component;appex")))
        if (const auto result = scan(au, "au", located.au, true)) return result;
#endif
    if (!single) {
        const auto inventory = directory.getChildFile("ostf-tools-discovery.xml");
        if (oneFolder) {
            const auto root = juce::File(target.substring(9));
            if (const auto prior = juce::XmlDocument::parse(inventory))
                for (const auto* item : prior->getChildIterator()) {
                    const auto path = item->getStringAttribute("path");
                    if (juce::File::isAbsolutePath(path) && !juce::File(path).isAChildOf(root))
                        located.tools.addIfNotAlreadyThere(path);
                }
        }
        juce::XmlElement tools("OSTF_TOOLS_DISCOVERY");
        for (const auto& path : located.tools) tools.createNewChildElement("manifest")->setAttribute("path", path);
        if (!writeXml(inventory, tools)) return 1;
    }
    writeStatus(status, "Scan complete; " + juce::String(skipped) + " skipped; "
                        + juce::String(located.tools.size()) + " OSTF Tool descriptors", 1.0);
    return 0;
}

void PluginBrowser::registerBundledPlugins() {
    registerBundledVst3(plugins_, "OSTF GM Sound Module.vst3");
    for (auto* bundle : {"OSTF Note Split.vst3", "OSTF Scale Editor.vst3"})
        registerBundledVst3(plugins_, bundle);
    for (const auto& instrument : ostfstudio::stockInstruments) registerBundledVst3(plugins_, juce::String(instrument.name) + ".vst3");
    for (const auto& fx : ostfstudio::stockEffects) registerBundledVst3(plugins_, juce::String(fx.name) + ".vst3");
    discovered_ = pluginCatalog(plugins_.getTypes(),
        studioBundleDirectory(juce::File::getSpecialLocation(juce::File::currentExecutableFile)));
    catalog_.clear();
    for (const auto& plugin : discovered_)
        if (plugin.pluginFormatName != "CLAP") catalog_.add(plugin);
    for (const auto& tool : ostfstudio::tools::nativeTools) {
        auto type = ostfstudio::tools::nativeToolDescription(tool);
        catalog_.add(type);
        discovered_.add(std::move(type));
    }
    if (ostfstudio::projectgenerator::generatorModuleFile().existsAsFile()) {
        const auto tool = ostfstudio::projectgenerator::generatorDescription();
        catalog_.add(tool);
        discovered_.add(tool);
    }
}

void PluginBrowser::refreshTree() {
    juce::StringArray allMakers;
    const bool showingTools = typeButtons_[3].getToggleState();
    for (const auto& type : discovered_)
        if (!ostfstudio::tools::isReplacedTool(type) && (browserCategory(type) == Kind::tool) == showingTools)
            allMakers.addIfNotAlreadyThere(displayManufacturer(type), true);
    allMakers.sort(true);
    const auto selected = manufacturer_.getSelectedId() > 1 ? manufacturer_.getText() : juce::String{};
    manufacturer_.clear(juce::dontSendNotification);
    manufacturer_.addItem(TRANS("All manufacturers"), 1);
    manufacturer_.addItemList(allMakers, 2);
    const auto index = allMakers.indexOf(selected, true);
    manufacturer_.setSelectedId(index + 2, juce::dontSendNotification);
    auto types = discovered_;
    const auto words = juce::StringArray::fromTokens(search_.getText().trim()," \t",{});
    for (int i = types.size(); --i >= 0;) {
        const auto& plugin = types.getReference(i);
        const bool bundled = plugin.pluginFormatName=="VST3" && plugin.manufacturerName=="OSTF Studio";
        // Keep compatibility devices loadable and searchable without offering a second Pad bank by default.
        const auto text = plugin.name + " " + displayManufacturer(plugin) + " " + plugin.category + " " + plugin.pluginFormatName
                        + (bundled ? " "+juce::File(plugin.fileOrIdentifier).getFileNameWithoutExtension() : juce::String{});
        if (ostfstudio::tools::isReplacedTool(plugin) || (index >= 0 && !displayManufacturer(plugin).equalsIgnoreCase(selected))
            || (browserCategory(plugin) == Kind::tool ? !typeButtons_[3].getToggleState()
                 : !typeButtons_[0].getToggleState() && !typeButtons_[size_t(browserCategory(plugin))].getToggleState())
            || std::any_of(words.begin(),words.end(),[&](const auto& word){return !text.containsIgnoreCase(word);}))
            types.remove(i);
    }
    auto next = std::make_unique<Item>("Plug-ins");
    juce::StringArray manufacturers;
    for (const auto& plugin : types)
        manufacturers.addIfNotAlreadyThere(displayManufacturer(plugin));
    manufacturers.sort(true);
    for (const auto& maker : manufacturers) {
        auto group = std::make_unique<Item>(maker);
        std::vector<juce::PluginDescription> matches;
        for (const auto& plugin : types)
            if (displayManufacturer(plugin) == maker) matches.push_back(plugin);
        std::sort(matches.begin(), matches.end(), [](const auto& a, const auto& b) { return a.name.compareNatural(b.name) < 0; });
        for (const auto& plugin : matches) {
            const auto category = browserCategory(plugin);
            const auto format = plugin.pluginFormatName == "AudioUnit" ? juce::String("AU") : plugin.pluginFormatName;
            const bool native = format == ostfstudio::tools::nativeToolFormat;
            const auto label = native ? plugin.name : category == Kind::tool ? plugin.name + " [" + TRANS("Legacy VST3") + "]"
                                                       : plugin.name + " [" + format + "]";
            const bool projectTool = ostfstudio::projectgenerator::isProjectGenerator(plugin);
            auto item = std::make_unique<Item>(label, plugin.createIdentifierString(), category, format != "CLAP", native);
            if (projectTool)
                item->activate = item->openMenu = [this, plugin] { if (onProjectTool) onProjectTool(plugin); };
            else if (category == Kind::tool && (!native || plugin.fileOrIdentifier == "scale-editor" || plugin.fileOrIdentifier == "note-split" || plugin.fileOrIdentifier.startsWith("velocity-")))
                item->openMenu = [this, plugin] { if (onToolMenu) onToolMenu(plugin); };
            group->addSubItem(item.release());
        }
        next->addSubItem(group.release());
    }
    int manifestCount = 0;
    if (showingTools && index < 0) {
        auto installed = std::make_unique<Item>(TRANS("Installed tool packages"));
        const auto inventory = juce::XmlDocument::parse(cache_.getSiblingFile("ostf-tools-discovery.xml"));
        if (inventory && inventory->hasTagName("OSTF_TOOLS_DISCOVERY"))
            for (const auto* item : inventory->getChildIterator()) {
                const auto path = item->getStringAttribute("path");
                if (!juce::File::isAbsolutePath(path)) continue;
                const auto tool = readToolDescriptor(juce::File(path));
                if (!tool) continue;
                const auto name = tool->name + " " + tool->version;
                const auto search = name + " " + tool->id;
                if (std::any_of(words.begin(), words.end(), [&](const auto& word) { return !search.containsIgnoreCase(word); })) continue;
                const auto status = tool->matchingEntry ? TRANS("Discovered package") : TRANS("No matching entry point");
                installed->addSubItem(new Item(name + " [" + status + "]", path, Kind::tool, false, false));
                ++manifestCount;
            }
        if (manifestCount > 0) next->addSubItem(installed.release());
    }
    tree_.setRootItem(next.get());
    root_ = std::move(next);
    if (!scanProcess_) {
        const auto count = juce::String(types.size() + manifestCount);
        const auto message = typeButtons_[3].getToggleState() ? count + TRANS(" OSTF Tools")
            : types.isEmpty() ? TRANS("No plug-ins in this view") : count + TRANS(" plug-ins");
        status_.setText(message, juce::dontSendNotification);
    }
}


int checkPortableStockBrowser() {
    PluginBrowser browser;
    const auto directory = studioBundleDirectory(juce::File::getSpecialLocation(juce::File::currentExecutableFile))
        .getChildFile("OSTF Studio Effects");
    const auto bundles = directory.findChildFiles(juce::File::findDirectories, false, "*.vst3");
    if (bundles.size() < 40) return 1;
    const auto& devices = browser.types();
    for (const auto& bundle : bundles)
        if (std::none_of(devices.begin(), devices.end(), [&](const auto& device) {
                return device.manufacturerName == "OSTF Studio" && juce::File(device.fileOrIdentifier) == bundle;
            })) {
            juce::Logger::writeToLog("Stock browser did not resolve " + bundle.getFileName());
            return 2;
        }
    for (const auto* name : {"Asterism", "PM Synth Guitar", "PM Synth Organ", "PM Synth Piano", "AN Synth",
                             "WT Synth", "GM Sound Module", "Core Delay", "Core Reverb", "Visual Reverb",
                             "Visual Mic", "Visual Pickup", "Visual Noise Cancel", "Visual Rider"}) {
        const auto item = std::find_if(devices.begin(), devices.end(), [name](const auto& device) {
            return device.manufacturerName == "OSTF Studio" && device.name == name;
        });
        if (item == devices.end() || juce::File(item->fileOrIdentifier).getParentDirectory() != directory) {
            juce::Logger::writeToLog("Wrong stock bundle for " + juce::String(name));
            return 3;
        }
    }
    return 0;
}
