#include "ui/SdkPerformanceTools.h"
#include "ui/SdkScoreOverview.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;

class PerformanceWindow final : public juce::AlertWindow {
public:
    PerformanceWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project, juce::File python,
                      juce::File source, Schedule schedule, juce::var catalog)
        : AlertWindow(catalog.hasProperty("claims") ? TRANS("Verify project resources...") : TRANS("Expression and Portable DSP"),
                      {}, juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), python_(python), source_(source), schedule_(std::move(schedule)), catalog_(catalog) {
        if (addChoices("expression", TRANS("Expression lane"))) {
            addTextEditor("tick", "0", TRANS("Source tick"));
            getTextEditor("tick")->setInputRestrictions(16, "0123456789");
            addButton(TRANS("Read lane value"), 1);
            getButton(TRANS("Read lane value"))->onClick = [this] { sample(); };
        }
        if (addChoices("dsp", TRANS("Portable DSP graph"))) {
            addComboBox("tail", {TRANS("Include the graph tail"), TRANS("Input duration only")}, TRANS("Render duration"));
            getComboBoxComponent("tail")->setSelectedItemIndex(0, juce::dontSendNotification);
            addButton(TRANS("Render a WAV..."), 2);
            getButton(TRANS("Render a WAV..."))->onClick = [this] { render(); };
        }
        if (addChoices("velocity", TRANS("Velocity interpretation"))) {
            addButton(TRANS("Preview note velocity"), 3);
            getButton(TRANS("Preview note velocity"))->onClick = [this] { previewVelocity(); };
        }
        if (addChoices("claims", TRANS("Resource comparison"))) {
            addButton(TRANS("Verify and save report..."), 4);
            getButton(TRANS("Verify and save report..."))->onClick = [this] { verifyResources(); };
        }
        if (bool(catalog["hasPcm"])) {
            addButton(TRANS("Compare WAV evidence..."), 5);
            getButton(TRANS("Compare WAV evidence..."))->onClick = [this] { showSdkPcmEvidence(*this, project_, python_, source_, schedule_); };
        }
        if (getNumButtons() == 0) setMessage(catalog.hasProperty("claims") ? TRANS("No supported comparisons in this project.")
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
    void setBusy(bool busy) {
        for (int i = 0; i < getNumButtons(); ++i)
            if (auto* button = getButton(i); button->getCommandID() != 0) button->setEnabled(!busy);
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
        setBusy(true);
        schedule_([self = juce::Component::SafePointer(this), project = project_, python = python_, plan = selected("velocity")] {
            juce::var review;
            const auto status = reviewSdkExpressionVelocity(*project, python, plan, review);
            juce::MessageManager::callAsync([self, status, review, plan] {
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
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Choose input WAV"), source_.getParentDirectory(), "*.wav");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), graph = selected("dsp"),
             tail = getComboBoxComponent("tail")->getSelectedItemIndex() == 0](const juce::FileChooser& chooser) {
                juce::MessageManager::callAsync([self, wave = chooser.getResult(), graph, tail] {
                    if (!self) return;
                    if (wave == juce::File{}) self->setBusy(false);
                    else self->chooseOutput(wave, graph, tail);
                });
            });
    }
    void chooseOutput(juce::File wave, juce::String graph, bool tail) {
        auto target = wave.getSiblingFile(wave.getFileNameWithoutExtension() + "-render.wav").getNonexistentSibling();
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Save rendered WAV"), target, "*.wav");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting, [self = juce::Component::SafePointer(this), wave, graph, tail]
            (const juce::FileChooser& chooser) {
                if (!self) return;
                const auto output = chooser.getResult();
                if (output == juce::File{}) { self->setBusy(false); return; }
                self->setMessage(TRANS("Rendering WAV..."));
                self->schedule_([self, project = self->project_, python = self->python_, source = self->source_, wave, graph, tail, output] {
                    const auto result = renderSdkDspWave(*project, python, graph, source, wave, output, tail);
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
    std::unique_ptr<juce::FileChooser> chooser_;
};
}

void showSdkPerformanceTools(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
                             juce::File python, juce::File source, Schedule schedule, bool equalityOnly) {
    schedule([owner = juce::Component::SafePointer(&owner), project, python, source, schedule, equalityOnly] {
        juce::var catalog;
        const auto result = sdkPerformanceCatalog(*project, python, catalog, equalityOnly);
        juce::MessageManager::callAsync([owner, project, python, source, schedule, catalog, result, equalityOnly] {
            if (!owner) return;
            if (result.failed()) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    equalityOnly ? TRANS("Verify project resources...") : TRANS("Expression and Portable DSP"),
                    result.getErrorMessage(), TRANS("Close"), owner.getComponent());
                return;
            }
            (new PerformanceWindow(*owner.getComponent(), project, python, source, schedule, catalog))->enterModalState(true, nullptr, true);
        });
    });
}
}
