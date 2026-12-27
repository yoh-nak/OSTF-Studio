#include "ui/SdkExchangeView.h"
#include "ui/AnalysisService.h"
#include "WriterSdkData.h"
#include "ScaleAssets.h"
#include <filesystem>

namespace SdkStretchData {
extern const unsigned char module[];
extern const std::size_t size;
}

namespace ostfstudio {
namespace {
class ConversionPanel final : public juce::Component, private juce::Timer {
    using File = juce::File;
    using String = juce::String;
    enum class State { starting, selecting, converting, reviewing, saving, finished };
    State state = State::starting;
    AnalysisWorkspace workspace;
    juce::ChildProcess worker;
    juce::ComboBox target, parts;
    juce::Label source, caption;
    juce::TextEditor options, report;
    juce::TextButton action{TRANS("Preview conversion")};
    std::unique_ptr<juce::FileChooser> chooser;
    juce::var routes;
    File input;
    double deadline = 0;

    File file(const String& name) const { return workspace.dir.getChildFile(name); }
    void finish(const String& message) {
        stopTimer();
        state = State::finished;
        action.setEnabled(false);
        report.setText(message, false);
    }
    juce::var route() const { return routes[target.getSelectedItemIndex()]; }
    void selectionChanged() {
        const auto info = route();
        parts.setEnabled(info["profile"].toString() == "voices-v1");
        action.setEnabled(!info.hasProperty("codecInstalled") || bool(info["codecInstalled"]));
        const auto unavailable = TRANS("Optional codec unavailable in the selected Python environment.");
        report.setText((action.isEnabled() ? TRANS("Review the conversion limits below.") : unavailable)
                       + String("\n\n") + juce::JSON::toString(info),false);
        options.setText("{}",false);
    }
    void send(const String& name, juce::DynamicObject::Ptr data, State next) {
        if (!file(name).replaceWithText(juce::JSON::toString(juce::var(data.get())))) {
            finish(TRANS("Could not prepare the SDK writer."));
            return;
        }
        state = next;
        action.setEnabled(false);
        deadline = juce::Time::getMillisecondCounterHiRes() + 120000;
    }
    void proceed() {
        if (state == State::selecting) {
            auto settings = juce::JSON::parse(options.getText());
            if (!settings.isObject()) { report.setText(TRANS("Enter a JSON object for conversion options.")); return; }
            juce::DynamicObject::Ptr data = new juce::DynamicObject();
            data->setProperty("index",target.getSelectedItemIndex());
            data->setProperty("options",settings);
            if (parts.isEnabled()) {
                const char* choices[]{"","all","lead","chorus"};
                data->setProperty("parts",choices[parts.getSelectedItemIndex()]);
            }
            target.setEnabled(false);
            options.setReadOnly(true);
            parts.setEnabled(false);
            report.setText(TRANS("Preparing preview..."));
            send("selection",data,State::converting);
        } else if (state == State::reviewing) {
            const String ext = "." + route()["extension"].toString();
            const auto suggested = input.getParentDirectory().getNonexistentChildFile(input.getFileNameWithoutExtension()+" SDK",ext);
            chooser = std::make_unique<juce::FileChooser>(TRANS("Save a new converted file"),suggested,"*"+ext);
            chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [safe = SafePointer<ConversionPanel>(this),ext](const auto& dialog) {
                    if (!safe || safe->state != State::reviewing) return;
                    auto path = dialog.getResult();
                    if (path == File{}) return;
                    if (path.getFileExtension().isEmpty()) path = path.withFileExtension(ext);
                    if (path.exists() || !path.hasFileExtension(ext)) {
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                            TRANS("SDK file conversion"),TRANS("Choose a new filename with extension") + " " + ext);
                        return;
                    }
                    juce::DynamicObject::Ptr decision = new juce::DynamicObject();
                    decision->setProperty("destination",path.getFullPathName());
                    safe->send("decision",decision,State::saving);
                });
        }
    }
    void timerCallback() override {
        if (file("error").existsAsFile()) {
            finish(juce::JSON::parse("[" + file("error").loadFileAsString() + "]")[0].toString());
            return;
        }
        if (state == State::starting && file("routes").existsAsFile()) {
            routes = juce::JSON::parse(file("routes"));
            if (!routes.isArray() || !routes.size()) { finish("SDK.ROUTES"); return; }
            for (auto& item : *routes.getArray())
                target.addItem(item.getProperty("displayName", item["target"]).toString(),target.getNumItems()+1);
            target.setSelectedId(1,juce::dontSendNotification);
            target.setEnabled(true);
            state = State::selecting;
            selectionChanged();
        } else if (state == State::converting && file("review").existsAsFile()) {
            state = State::reviewing;
            report.setText(TRANS("Check all warnings and omitted data before saving a copy.") + String("\n\n")
                           + file("review").loadFileAsString(),false);
            report.setCaretPosition(0);
            action.setButtonText(bool(route()["report"]) ? TRANS("Save report...")
                                                          : TRANS("Accept losses and save a copy..."));
            action.setEnabled(true);
        } else if (state == State::saving && file("saved").existsAsFile()) {
            finish(TRANS("Saved") + String("\n") + file("saved").loadFileAsString());
        } else if (!worker.isRunning()) {
            if (file("error").existsAsFile() || file("saved").existsAsFile()) return;
            finish(TRANS("Select Python 3.11 or later in Settings > SDK writer Python."));
        } else if (state != State::reviewing && state != State::selecting &&
                   juce::Time::getMillisecondCounterHiRes() > deadline) {
            worker.kill();
            finish("SDK.TIMEOUT");
        }
    }
public:
    ConversionPanel(const File& python, const File& selected) : input(selected) {
        for (auto* control : std::initializer_list<juce::Component*>{&source,&target,&parts,&caption,&options,&report,&action})
            addAndMakeVisible(control);
        source.setText(input.getFileName(),juce::dontSendNotification);
        source.setTooltip(input.getFullPathName());
        caption.setText(TRANS("SDK options (JSON, optional)"),juce::dontSendNotification);
        parts.addItemList({TRANS("Default parts"),TRANS("All parts"),TRANS("Lead"),TRANS("Chorus")},1);
        parts.setSelectedId(1,juce::dontSendNotification);
        parts.setEnabled(false);
        target.setEnabled(false);
        target.onChange = [this]{ selectionChanged(); };
        action.setEnabled(false);
        action.onClick = [this]{ proceed(); };
        report.setMultiLine(true);
        report.setReadOnly(true);
        report.setText(TRANS("Preparing preview..."));
        setSize(590,485);
        auto result = workspace.dir.createDirectory();
        if (result.failed()) { finish(result.getErrorMessage()); return; }
#if ! JUCE_WINDOWS
        std::error_code ec;
        std::filesystem::permissions(std::filesystem::u8path(workspace.dir.getFullPathName().toRawUTF8()),
            std::filesystem::perms::owner_all, std::filesystem::perm_options::replace,ec);
        if (ec) { finish("SDK.WORKSPACE"); return; }
#endif
        // Failure to stage the optional planner must not disable other conversions.
        if (juce::SystemStats::getEnvironmentVariable("OSTF_SDK_NODE", {}).isNotEmpty())
            file("scale-plan.cjs").replaceWithData(ScaleAssets::scaleplan_js, ScaleAssets::scaleplan_jsSize);
        if (input.hasFileExtension("json;zip")) {
            const auto native = file("native");
            if (native.createDirectory().wasOk())
                native.getChildFile("_stretch_v1" OSTF_STRETCH_SUFFIX).replaceWithData(SdkStretchData::module, SdkStretchData::size);
        }
        using namespace WriterSdkData;
        if (!file("sdk.zip").replaceWithData(writersdk_zip,writersdk_zipSize)
            || !file("convert.py").replaceWithData(sdk_conversion_py,sdk_conversion_pySize)
            || !worker.start({python.getFullPathName(),"-I","-B","-X","utf8",file("convert.py").getFullPathName(),
                              input.getFullPathName()},0)) {
            finish(TRANS("Could not prepare the SDK writer."));
            return;
        }
        deadline = juce::Time::getMillisecondCounterHiRes() + 120000;
        startTimer(150);
    }
    ~ConversionPanel() override {
        stopTimer();
        if (worker.isRunning()) {
            file("cancel").create();
            if (!worker.waitForProcessToFinish(250)) worker.kill();
        }
    }
    void resized() override {
        auto r=getLocalBounds().reduced(14);
        source.setBounds(r.removeFromTop(28));
        auto row=r.removeFromTop(32);
        parts.setBounds(row.removeFromRight(195).withTrimmedLeft(8));
        target.setBounds(row);
        caption.setBounds(r.removeFromTop(26));
        options.setBounds(r.removeFromTop(28));
        action.setBounds(r.removeFromBottom(34));
        report.setBounds(r.reduced(0,9));
    }
};
}

void showSdkConversion(juce::Component& owner, const juce::File& python) {
    auto picker=std::make_shared<juce::FileChooser>(TRANS("SDK file conversion"), juce::File{},
        "*.ostf;*.ostfp;*.mid;*.midi;*.dawproject;*.musicxml;*.xml;*.mxl;*.svp;*.vsqx;*.ustx;*.json;*.zip;*.wav;*.aif;*.aiff;*.flac");
    picker->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [picker,python,safe=juce::Component::SafePointer<juce::Component>(&owner)](const auto& dialog) {
            if (!safe || !dialog.getResult().existsAsFile()) return;
            juce::DialogWindow::LaunchOptions open;
            open.dialogTitle=TRANS("SDK file conversion");
            open.content.setOwned(new ConversionPanel(python,dialog.getResult()));
            open.componentToCentreAround=safe.getComponent();
            open.dialogBackgroundColour=juce::Colour(0xff1e272d);
            open.useNativeTitleBar=true;
            open.launchAsync();
        });
}
}
