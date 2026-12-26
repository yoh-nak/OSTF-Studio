#include "ui/SdkPerformanceTools.h"
#include "ui/SdkExchangeView.h"
#include "ui/SdkScoreOverview.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;

class PerformanceWindow final : public juce::AlertWindow {
public:
    PerformanceWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project, juce::File python,
                      juce::File source, Schedule schedule, juce::var catalog, SdkClipDestination destination)
        : AlertWindow(catalog.hasProperty("claims") ? TRANS("Verify project resources...") : TRANS("Expression and Portable DSP"),
                      {}, juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), python_(python), source_(source), schedule_(std::move(schedule)), catalog_(catalog),
          destination_(std::move(destination)) {
        if (addChoices("expression", TRANS("Expression lane"))) {
            addTextEditor("tick", "0", TRANS("Source tick"));
            getTextEditor("tick")->setInputRestrictions(16, "0123456789");
            addButton(TRANS("Read lane value"), 1);
            getButton(TRANS("Read lane value"))->onClick = [this] { sample(); };
        }
        if (addChoices("dsp", TRANS("Portable DSP graph"))) {
            addComboBox("tail", {TRANS("Include the graph tail"), TRANS("Input duration only")}, TRANS("Render duration"));
            getComboBoxComponent("tail")->setSelectedItemIndex(0, juce::dontSendNotification);
            const auto& graphs = *catalog_["dsp"].getArray();
            if (std::any_of(graphs.begin(), graphs.end(), [](const auto& graph) { return graph.hasProperty("sidechain"); })) {
                addComboBox("detector", {TRANS("Use main WAV only"), TRANS("Choose a sidechain WAV")}, TRANS("Sidechain input"));
                getComboBoxComponent("dsp")->onChange = [this] { updateDetectorChoice(false, true); };
                updateDetectorChoice(false, true);
            }
            addButton(TRANS("Render a WAV..."), 2);
            getButton(TRANS("Render a WAV..."))->onClick = [this] { render(); };
        }
        if (addChoices("fallback", TRANS("Stored render alternative"))) {
            addButton(TRANS("Compare stored WAV..."), 8);
            getButton(TRANS("Compare stored WAV..."))->onClick = [this] { chooseFallbackFile(false); };
            addButton(TRANS("Save stored WAV..."), 9);
            getButton(TRANS("Save stored WAV..."))->onClick = [this] { chooseFallbackFile(true); };
            getComboBoxComponent("fallback")->onChange = [this] { setMessage({}); };
        }
        if (addChoices("velocity", TRANS("Velocity interpretation"))) {
            addButton(TRANS("Preview note velocity"), 3);
            getButton(TRANS("Preview note velocity"))->onClick = [this] { previewVelocity(); };
            if (destination_.place && destination_.playheadAndEnd && !destination_.tracks.isEmpty()) {
                addButton(TRANS("Place interpreted clip..."), 6);
                place_ = getButton(TRANS("Place interpreted clip..."));
                place_->setEnabled(false);
                place_->onClick = [this] {
                    if (!interpreted_) return;
                    showSdkClipPlacement(*this, interpreted_, destination_, [self = juce::Component::SafePointer(this)](juce::String message) {
                        if (self) self->setMessage(message);
                    }, trackId_, clipId_);
                };
                getComboBoxComponent("velocity")->onChange = [this] {
                    interpreted_.reset();
                    place_->setEnabled(false);
                    setMessage({});
                };
            }
        }
        if (addChoices("claims", TRANS("Resource comparison"))) {
            addButton(TRANS("Verify and save report..."), 4);
            getButton(TRANS("Verify and save report..."))->onClick = [this] { verifyResources(); };
        }
        if (addChoices("external", TRANS("External asset"))) {
            addButton(TRANS("Check local file..."), 7);
            getButton(TRANS("Check local file..."))->onClick = [this] { chooseExternalFile(); };
            getComboBoxComponent("external")->onChange = [this] { setMessage({}); };
        }
        if (bool(catalog["hasPcm"])) {
            addButton(TRANS("Compare WAV evidence..."), 5);
            getButton(TRANS("Compare WAV evidence..."))->onClick = [this] { showSdkPcmEvidence(*this, project_, python_, source_, schedule_); };
        }
        if (catalog.hasProperty("catalogWarning")) setMessage(catalog["catalogWarning"].toString());
        else if (getNumButtons() == 0) setMessage(catalog.hasProperty("claims") ? TRANS("No supported comparisons in this project.")
            : TRANS("This project has no Expression lanes or Portable DSP graphs."));
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    }

private:
    bool addChoices(const char* key, juce::String title) {
        juce::StringArray labels;
        if (auto* rows = catalog_[key].getArray())
            for (const auto& row : *rows) labels.add(row["label"].toString());
        if (labels.isEmpty()) return false;
        addComboBox(key, labels, title);
        getComboBoxComponent(key)->setSelectedItemIndex(0, juce::dontSendNotification);
        return true;
    }
    juce::String selected(const char* key) {
        return catalog_[key][getComboBoxComponent(key)->getSelectedItemIndex()]["id"].toString();
    }
    juce::var selectedDetector() {
        return catalog_["dsp"][getComboBoxComponent("dsp")->getSelectedItemIndex()]["sidechain"];
    }
    void updateDetectorChoice(bool busy, bool reset = false) {
        if (auto* choice = getComboBoxComponent("detector")) {
            const auto port = selectedDetector();
            const auto required = bool(port["required"]);
            if (reset) choice->setSelectedItemIndex(required ? 1 : 0, juce::dontSendNotification);
            choice->setEnabled(!busy && port.isObject() && !required);
        }
    }
    void setBusy(bool busy) {
        for (int i = 0; i < getNumButtons(); ++i) {
            auto* button = getButton(i);
            if (button != getButton(TRANS("Close"))) button->setEnabled(!busy && (button != place_ || interpreted_));
        }
        if (auto* choice = getComboBoxComponent("velocity")) choice->setEnabled(!busy);
        if (auto* choice = getComboBoxComponent("external")) choice->setEnabled(!busy);
        if (auto* choice = getComboBoxComponent("fallback")) choice->setEnabled(!busy);
        if (auto* choice = getComboBoxComponent("dsp")) choice->setEnabled(!busy);
        if (auto* choice = getComboBoxComponent("tail")) choice->setEnabled(!busy);
        updateDetectorChoice(busy);
    }
    void chooseFallbackFile(bool save) {
        setBusy(true);
        const auto start = save ? source_.getSiblingFile(source_.getFileNameWithoutExtension() + "-fallback.wav").getNonexistentSibling()
                                : source_.getParentDirectory();
        chooser_ = std::make_unique<juce::FileChooser>(save ? TRANS("Save stored WAV...") : TRANS("Choose project to compare"),
                                                      start, save ? "*.wav" : "*.ostfp");
        const auto mode = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                               : juce::FileBrowserComponent::openMode;
        chooser_->launchAsync(mode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), id = selected("fallback"), save](const juce::FileChooser& chooser) {
                if (!self) return;
                const auto file = chooser.getResult();
                if (file == juce::File{}) { self->setBusy(false); return; }
                self->schedule_([self, project = self->project_, python = self->python_, source = self->source_, id, file, save] {
                    juce::var report;
                    const auto status = save ? saveSdkFallbackWave(*project, python, id, source, file)
                                             : compareSdkFallbackWave(*project, python, id, file, report);
                    juce::MessageManager::callAsync([self, id, file, status, report, save] {
                        if (!self) return;
                        self->setBusy(false);
                        if (status.failed()) { self->setMessage(status.getErrorMessage()); return; }
                        if (save) { self->setMessage(TRANS("Saved") + "  " + file.getFullPathName()); return; }
                        self->setMessage(id + "  /  " + file.getFileName() + "\n"
                            + (bool(report["identical"]) ? TRANS("Stored WAV files are byte-identical.") : TRANS("Stored WAV files differ."))
                            + "\n" + TRANS("Current project") + "  /  " + report["original"]["asset"].toString() + "  /  " + report["original"]["sha256"].toString()
                            + "\n" + TRANS("Compared project") + "  /  " + report["compared"]["asset"].toString() + "  /  " + report["compared"]["sha256"].toString());
                    });
                });
            });
    }
    void chooseExternalFile() {
        setBusy(true);
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Check local file..."), source_.getParentDirectory());
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), id = selected("external")](const juce::FileChooser& chooser) {
                if (!self) return;
                const auto file = chooser.getResult();
                if (file == juce::File{}) { self->setBusy(false); return; }
                self->schedule_([self, project = self->project_, python = self->python_, id, file] {
                    juce::var report;
                    const auto status = checkSdkExternalAsset(*project, python, id, file, report);
                    juce::MessageManager::callAsync([self, id, file, status, report] {
                        if (!self) return;
                        self->setBusy(false);
                        const auto label = id + "  /  " + file.getFileName() + "\n";
                        if (status.failed()) {
                            self->setMessage(label + (status.getErrorMessage().startsWith("SDK.STALE_ARTIFACT")
                                ? TRANS("Mismatch") : status.getErrorMessage()));
                            return;
                        }
                        const auto outcome = report["declaredSha256"].isVoid() ? TRANS("No reference hash in project") : TRANS("Match");
                        self->setMessage(label + outcome + "\nSHA-256  " + report["identity"]["sha256"].toString());
                    });
                });
            });
    }
    void sample() {
        setBusy(true);
        schedule_([self = juce::Component::SafePointer(this), project = project_, python = python_,
                   lane = selected("expression"), tick = getTextEditorContents("tick").trim()] {
            juce::var value;
            const auto result = sampleSdkExpression(*project, python, lane, tick, value);
            juce::MessageManager::callAsync([self, lane, tick, result, value] {
                if (!self) return;
                self->setBusy(false);
                if (result.failed()) { self->setMessage(result.getErrorMessage()); return; }
                const auto reading = value["value"].isVoid() ? TRANS("Outside the lane range")
                    : value["value"].toString() + " " + value["unit"].toString();
                self->setMessage(lane + "  /  " + TRANS("Source tick") + " " + tick
                                 + "\n" + value["dimensionId"].toString() + "   " + reading);
            });
        });
    }
    void previewVelocity() {
        interpreted_.reset();
        setBusy(true);
        schedule_([self = juce::Component::SafePointer(this), project = project_, python = python_, plan = selected("velocity"),
                   prepare = place_ != nullptr] {
            juce::var review;
            std::shared_ptr<const SdkScoreInspection> clip;
            const auto status = reviewSdkExpressionVelocity(*project, python, plan, review, prepare ? &clip : nullptr);
            juce::MessageManager::callAsync([self, status, review, plan, clip] {
                if (!self) return;
                self->setBusy(false);
                if (status.failed()) { self->setMessage(status.getErrorMessage()); return; }
                const auto evaluation = review["report"]["evaluations"][0];
                juce::StringArray lines{plan};
                const auto target = review["target"];
                if (target.hasProperty("noteId"))
                    lines.add(target["trackId"].toString() + " / " + target["clipId"].toString() + " / " + target["noteId"].toString()
                              + "  (" + TRANS("Source tick") + " " + target["atTick"].toString() + ")");
                if (evaluation["status"].toString() == "proposed") {
                    const auto before = target["before"].isVoid() ? TRANS("Unspecified") : target["before"].toString();
                    lines.add(TRANS("Saved velocity") + " " + before + "   /   " + TRANS("Proposed velocity") + " " + evaluation["value"].toString());
                    if (clip && self->selected("velocity") == plan) {
                        self->trackId_ = target["trackId"].toString();
                        self->clipId_ = target["clipId"].toString();
                        if (self->trackId_.isNotEmpty() && self->clipId_.isNotEmpty()) {
                            self->interpreted_ = clip;
                            self->place_->setEnabled(true);
                        }
                    }
                } else {
                    lines.add(TRANS("Unresolved") + "  " + evaluation["reasonCodes"][0].toString() + "  " + review["reviewReason"].toString());
                }
                self->setMessage(lines.joinIntoString("\n"));
            });
        });
    }
    void verifyResources() {
        setBusy(true);
        auto path = source_.getSiblingFile(source_.getFileNameWithoutExtension() + "-verification.json").getNonexistentSibling();
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Verify and save report..."), path, "*.json");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting, [self = juce::Component::SafePointer(this), claim = selected("claims")]
            (const juce::FileChooser& chooser) {
                if (!self) return;
                const auto output = chooser.getResult();
                if (output == juce::File{}) { self->setBusy(false); return; }
                self->schedule_([self, project = self->project_, python = self->python_, source = self->source_, claim, output] {
                    juce::var receipt;
                    const auto result = saveSdkEqualityReport(*project, python, claim, source, output, receipt);
                    juce::MessageManager::callAsync([self, result, receipt, claim, output] {
                        if (!self) return;
                        self->setBusy(false);
                        if (result.failed()) { self->setMessage(result.getErrorMessage()); return; }
                        const auto outcome = receipt["observation"]["status"].toString() == "met" ? TRANS("Match") : TRANS("Mismatch");
                        self->setMessage(claim + "  /  " + outcome + "\n" + output.getFullPathName());
                    });
                });
            });
    }
    void render() {
        setBusy(true);
        const auto* choice = getComboBoxComponent("detector");
        const auto port = choice && choice->getSelectedItemIndex() == 1 ? selectedDetector()["id"].toString() : juce::String{};
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Choose input WAV"), source_.getParentDirectory(), "*.wav");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), graph = selected("dsp"), port,
             tail = getComboBoxComponent("tail")->getSelectedItemIndex() == 0](const juce::FileChooser& chooser) {
                juce::MessageManager::callAsync([self, wave = chooser.getResult(), graph, tail, port] {
                    if (!self) return;
                    if (wave == juce::File{}) self->setBusy(false);
                    else if (port.isNotEmpty()) self->chooseDetector(wave, graph, tail, port);
                    else self->chooseOutput(wave, graph, tail);
                });
            });
    }
    void chooseDetector(juce::File wave, juce::String graph, bool tail, juce::String port) {
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Choose a sidechain WAV") + "  /  " + port,
                                                      wave.getParentDirectory(), "*.wav");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), wave, graph, tail, port](const juce::FileChooser& chooser) {
                juce::MessageManager::callAsync([self, wave, graph, tail, port, detector = chooser.getResult()] {
                    if (!self) return;
                    if (detector == juce::File{}) self->setBusy(false);
                    else self->chooseOutput(wave, graph, tail, {port, detector});
                });
            });
    }
    void chooseOutput(juce::File wave, juce::String graph, bool tail, SdkDspSidechain sidechain = {}) {
        auto target = wave.getSiblingFile(wave.getFileNameWithoutExtension() + "-render.wav").getNonexistentSibling();
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Save rendered WAV"), target, "*.wav");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting, [self = juce::Component::SafePointer(this), wave, graph, tail, sidechain]
            (const juce::FileChooser& chooser) {
                if (!self) return;
                const auto output = chooser.getResult();
                if (output == juce::File{}) { self->setBusy(false); return; }
                self->setMessage(TRANS("Rendering WAV..."));
                self->schedule_([self, project = self->project_, python = self->python_, source = self->source_, wave, graph, tail, output, sidechain] {
                    const auto result = renderSdkDspWave(*project, python, graph, source, wave, output, tail, sidechain);
                    juce::MessageManager::callAsync([self, result, output] {
                        if (!self) return;
                        self->setBusy(false);
                        self->setMessage(result.failed() ? result.getErrorMessage() : TRANS("Saved") + "   " + output.getFullPathName());
                    });
                });
            });
    }
    std::shared_ptr<const SdkScoreInspection> project_;
    juce::File python_, source_;
    Schedule schedule_;
    juce::var catalog_;
    SdkClipDestination destination_;
    std::shared_ptr<const SdkScoreInspection> interpreted_;
    juce::String trackId_, clipId_;
    juce::Button* place_ = nullptr;
    std::unique_ptr<juce::FileChooser> chooser_;
};
}

void showSdkPerformanceTools(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
                             juce::File python, juce::File source, Schedule schedule, bool equalityOnly, SdkClipDestination destination,
                             std::function<void()> ready) {
    schedule([owner = juce::Component::SafePointer(&owner), project, python, source, schedule, equalityOnly, destination, ready] {
        juce::var catalog;
        const auto result = sdkPerformanceCatalog(*project, python, catalog, equalityOnly);
        juce::MessageManager::callAsync([owner, project, python, source, schedule, catalog, result, equalityOnly, destination, ready] {
            if (!owner) return;
            if (ready) ready();
            if (result.failed()) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    equalityOnly ? TRANS("Verify project resources...") : TRANS("Expression and Portable DSP"),
                    result.getErrorMessage(), TRANS("Close"), owner.getComponent());
                return;
            }
            (new PerformanceWindow(*owner.getComponent(), project, python, source, schedule, catalog, destination))->enterModalState(true, nullptr, true);
        });
    });
}
}
