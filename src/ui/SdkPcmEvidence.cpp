#include "ui/SdkPerformanceTools.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;

class PcmWindow final : public juce::AlertWindow {
public:
    PcmWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project, juce::File python,
              juce::File source, Schedule schedule)
        : AlertWindow(TRANS("Compare WAV evidence..."), TRANS("Choose the Implementation Profile for this project."),
                      juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), python_(python), source_(source), schedule_(std::move(schedule)) {
        addComboBox("observation", {}, TRANS("Recorded observation"));
        choicesBox()->onChange = [this] { clearResult(); setMessage(choicesBox()->getText()); controls(true); };
        addButton(TRANS("Choose profile..."), 1);
        getButton(0)->onClick = [this] {
            choose(TRANS("Choose Implementation Profile JSON"), source_.getParentDirectory(), "*.json", false,
                   [this](juce::File file) { loadProfile(file); });
        };
        addButton(TRANS("Compare samples"), 2);
        getButton(1)->onClick = [this] { prepare({}); };
        addButton(TRANS("Verify audit..."), 3);
        getButton(2)->onClick = [this] {
            choose(TRANS("Choose PCM audit JSON"), profile_.getParentDirectory(), "*.json", false,
                   [this](juce::File file) { prepare(file); });
        };
        addButton(TRANS("Save audit..."), 4);
        getButton(3)->onClick = [this] {
            auto target = source_.getSiblingFile(source_.getFileNameWithoutExtension() + "-pcm-audit.json").getNonexistentSibling();
            choose(TRANS("Save audit..."), target, "*.json", true, [this](juce::File file) {
                auto protectedFiles = files_;
                protectedFiles.add(source_);
                const auto status = saveSdkPcmAudit(auditResult_, file, protectedFiles);
                setMessage(status.failed() ? status.getErrorMessage() : TRANS("Saved") + "  " + file.getFullPathName());
                controls(true);
            });
        };
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        controls(true);
    }
private:
    juce::ComboBox* choicesBox() { return getComboBoxComponent("observation"); }
    void controls(bool idle) {
        const bool selected = choicesBox()->getSelectedItemIndex() >= 0;
        choicesBox()->setEnabled(idle && choicesBox()->getNumItems() > 0);
        getButton(0)->setEnabled(idle);
        getButton(1)->setEnabled(idle && selected);
        getButton(2)->setEnabled(idle && selected);
        getButton(3)->setEnabled(idle && auditResult_.isObject());
    }
    void clearResult() {
        auditResult_ = juce::var{};
        files_.clear();
        external_.clear();
    }
    void choose(juce::String title, juce::File start, juce::String pattern, bool save,
                std::function<void(juce::File)> selected) {
        controls(false);
        chooser_ = std::make_unique<juce::FileChooser>(title, start, pattern);
        const int mode = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode;
        chooser_->launchAsync(mode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), selected](const juce::FileChooser& dialog) {
                juce::MessageManager::callAsync([self, file = dialog.getResult(), selected] {
                    if (!self) return;
                    if (file != juce::File{}) selected(file);
                    else self->controls(true);
                });
            });
    }
    void run(juce::String phase, std::function<void(juce::var)> done) {
        controls(false);
        setMessage(TRANS("Checking evidence..."));
        auto* args = new juce::DynamicObject;
        juce::var parameters(args);
        args->setProperty("phase", phase);
        if (choicesBox()->getSelectedItemIndex() >= 0)
            args->setProperty("selection", choices_[choicesBox()->getSelectedItemIndex()]);
        args->setProperty("audit", auditFile_ != juce::File{});
        args->setProperty("auditSha", auditSha_);
        args->setProperty("external", external_);
        schedule_([self = juce::Component::SafePointer(this), project = project_, python = python_, files = files_, parameters, done] {
            juce::var report;
            const auto status = sdkPcmEvidence(*project, python, parameters, files, report);
            juce::MessageManager::callAsync([self, status, report, done] {
                if (!self) return;
                if (status.failed()) { self->setMessage(status.getErrorMessage()); self->controls(true); }
                else done(report);
            });
        });
    }
    void loadProfile(juce::File file) {
        clearResult();
        profile_ = file;
        auditFile_ = juce::File{};
        choicesBox()->clear(juce::dontSendNotification);
        choices_ = juce::var{};
        files_.add(file);
        run("catalog", [this](juce::var report) {
            choices_ = report["choices"];
            if (auto* rows = choices_.getArray())
                for (const auto& row : *rows) choicesBox()->addItem(row["label"].toString(), choicesBox()->getNumItems() + 1);
            choicesBox()->setSelectedItemIndex(0, juce::dontSendNotification);
            setMessage(choicesBox()->getNumItems() ? profile_.getFileName() : TRANS("No matching PCM observations in this profile and project."));
            controls(true);
        });
    }
    void prepare(juce::File audit) {
        clearResult();
        auditFile_ = audit;
        files_.add(profile_);
        if (audit != juce::File{}) files_.add(audit);
        run("prepare", [this](juce::var report) {
            auditSha_ = report["auditSha"].toString();
            if (auto* rows = report["external"].getArray()) external_ = *rows;
            nextResource(0);
        });
    }
    void nextResource(int index) {
        if (index < external_.size()) {
            choose(TRANS("Choose file for resource") + "  " + external_[index].toString(), profile_.getParentDirectory(), "*", false,
                   [this, index](juce::File file) { files_.add(file); nextResource(index + 1); });
            return;
        }
        run("run", [this](juce::var result) {
            const auto outcome = result["outcome"].toString();
            if (outcome == "measured") {
                const auto tolerance = [](const juce::var& value) {
                    return value.toString() == "met" ? TRANS("Within tolerance") : TRANS("Exceeds tolerance");
                };
                const auto consistency = result["measurementConsistency"]["status"].toString();
                setMessage(result["criterion"].toString() + "  " + result["computedValue"].toString() + "\n"
                    + TRANS("Computed") + "  " + tolerance(result["computedStatus"]) + "    " + TRANS("Reported") + "  " + tolerance(result["observedStatus"])
                    + "    " + TRANS("Recorded measurement") + "  " + (consistency == "missing" ? TRANS("No recorded value") : juce::translate(consistency)) + "\n"
                    + result["comparedFrames"].toString() + " frames  /  " + result["comparedChannels"].toString() + " ch  /  "
                    + result["sampleRateHz"].toString() + " Hz");
            } else if (outcome == "verified") {
                const auto scope = result["scope"];
                juce::StringArray checked{TRANS("Direct evidence")};
                if (bool(scope["includeDependencies"])) checked.add(TRANS("Dependencies"));
                if (bool(scope["includeProcessResources"])) checked.add(TRANS("Process resources"));
                if (bool(scope["includeObservationEnvironmentResources"])) checked.add(TRANS("Observation environment"));
                setMessage(TRANS("Audit evidence and origins verified.") + "  " + TRANS("Verified resources") + "  " + result["resources"].toString()
                    + "\n" + checked.joinIntoString(" / ")
                    + "\n" + (bool(result["archivePinned"]) ? TRANS("Archive identity checked.") : TRANS("This audit contains no archive identity.")));
            } else {
                auditResult_ = result["audit"];
                setMessage(TRANS("Comparison unavailable") + "\n" + result["detail"].toString());
            }
            controls(true);
        });
    }
    std::shared_ptr<const SdkScoreInspection> project_;
    juce::File python_, source_, profile_, auditFile_;
    Schedule schedule_;
    juce::var choices_, auditResult_;
    juce::String auditSha_;
    juce::Array<juce::var> external_;
    juce::Array<juce::File> files_;
    std::unique_ptr<juce::FileChooser> chooser_;
};
}

void showSdkPcmEvidence(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project, juce::File python,
                        juce::File source, Schedule schedule) {
    (new PcmWindow(owner, std::move(project), python, source, std::move(schedule)))->enterModalState(true, nullptr, true);
}
}
