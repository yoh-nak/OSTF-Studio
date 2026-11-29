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
        : AlertWindow(TRANS("Expression and Portable DSP"), {}, juce::MessageBoxIconType::NoIcon, &owner),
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
        if (getNumButtons() == 0) setMessage(TRANS("This project has no Expression lanes or Portable DSP graphs."));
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
                             juce::File python, juce::File source, Schedule schedule) {
    schedule([owner = juce::Component::SafePointer(&owner), project, python, source, schedule] {
        juce::var catalog;
        const auto result = sdkPerformanceCatalog(*project, python, catalog);
        juce::MessageManager::callAsync([owner, project, python, source, schedule, catalog, result] {
            if (!owner) return;
            if (result.failed()) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Expression and Portable DSP"),
                    result.getErrorMessage(), TRANS("Close"), owner.getComponent());
                return;
            }
            (new PerformanceWindow(*owner.getComponent(), project, python, source, schedule, catalog))->enterModalState(true, nullptr, true);
        });
    });
}
}
