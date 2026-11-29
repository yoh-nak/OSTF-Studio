#include "ui/SdkExchangeView.h"

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;
class ExchangeWindow final : public juce::AlertWindow {
public:
    ExchangeWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
                   juce::MemoryBlock record, juce::File source, juce::File python, Schedule schedule, std::function<void(bool)> opened)
        : AlertWindow(TRANS("Project exchange"), {}, juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), source_(source), python_(python), schedule_(std::move(schedule)), opened_(std::move(opened)) {
        catalog_->bytes = std::move(record);
        if (project_) {
            addComboBox("scope", {TRANS("Full project"), TRANS("Musical snapshot")}, TRANS("Exchange contents"));
            auto* scope = getComboBoxComponent("scope");
            scope->setSelectedId(1, juce::dontSendNotification);
            scope->onChange = [this] {
                catalog_ = std::make_shared<SdkExchangeFile>();
                getComboBoxComponent("member")->clear(juce::dontSendNotification);
                run("inventory", {});
            };
        }
        addComboBox("member", {}, TRANS("Project member"));
        addTextEditor("offset", "0", TRANS("Start byte"));
        addTextEditor("length", "0", TRANS("Bytes to request (up to 1048576)"));
        for (auto field : {"length", "offset"}) getTextEditor(field)->setInputRestrictions(8, "0123456789");
        if (project_) {
            addButton(TRANS("Save inventory..."), 1);
            getButton(TRANS("Save inventory..."))->onClick = [this] { save("inventory", catalog_, {}); };
            addButton(TRANS("Answer request..."), 2);
            getButton(TRANS("Answer request..."))->onClick = [this] { pick(false); };
            addButton(TRANS("Save musical snapshot..."), 5);
            getButton(TRANS("Save musical snapshot..."))->onClick = [this] { run("snapshot", {}); };
        }
        addButton(TRANS("Save range request..."), 3);
        getButton(TRANS("Save range request..."))->onClick = [this] { run("request", {}); };
        addButton(TRANS("Recover member..."), 4);
        getButton(TRANS("Recover member..."))->onClick = [this] { pick(true); };
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        getComboBoxComponent("member")->onChange = [this] {
            const auto row = selected();
            const auto length = juce::int64(row["byteLength"]);
            getTextEditor("offset")->setText("0");
            getTextEditor("length")->setText(juce::String(juce::jmin<juce::int64>(1048576, length)));
            setMessage(length > (64 << 20) ? TRANS("This member exceeds the 64 MiB transfer limit.") : row["path"].toString());
            updateButtons(false);
        };
        run("inventory", {});
    }
private:
    juce::var selected() {
        const int index = getComboBoxComponent("member")->getSelectedItemIndex();
        if (auto* rows = catalog_->report["members"].getArray(); rows && juce::isPositiveAndBelow(index, rows->size()))
            return rows->getReference(index);
        return {};
    }
    void updateButtons(bool busy) {
        const auto row = selected();
        const bool hasMember = row.isObject() && juce::int64(row["byteLength"]) <= (64 << 20);
        const bool ready = catalog_->report.isObject();
        for (int i = 0; i < getNumButtons(); ++i) {
            auto* button = getButton(i);
            const int id = button->getCommandID();
            const bool available = id == 5 ? ready && catalog_->report["kind"].toString() == "musical-snapshot"
                                           : id == 1 ? ready : hasMember;
            button->setEnabled(id == 0 || (!busy && available));
        }
        if (project_) getComboBoxComponent("scope")->setEnabled(!busy);
        getComboBoxComponent("member")->setEnabled(!busy);
        for (auto field : {"offset", "length"}) getTextEditor(field)->setEnabled(!busy && hasMember);
    }
    void pick(bool recover) {
        using Browser = juce::FileBrowserComponent;
        picker_ = std::make_unique<juce::FileChooser>(recover ? TRANS("Select all requests and matching replies")
                                                               : TRANS("Choose the request for this member"), source_.getParentDirectory(), "*.json");
        picker_->launchAsync(Browser::openMode | Browser::canSelectFiles | (recover ? Browser::canSelectMultipleItems : 0),
            [self = juce::Component::SafePointer(this), recover](const juce::FileChooser& picker) {
                if (self && !picker.getResults().isEmpty()) self->run(recover ? "recover" : "reply", picker.getResults());
            });
    }
    void run(juce::String action, juce::Array<juce::File> messages) {
        const auto row = selected();
        const auto offset = getTextEditorContents("offset"), length = getTextEditorContents("length");
        if (action == "request" && (offset.isEmpty() || length.isEmpty())) {
            setMessage(TRANS("Enter a start byte and a byte count.")); return;
        }
        setMessage(TRANS("Checking exchange data..."));
        updateButtons(true);
        schedule_([self = juce::Component::SafePointer(this), action, messages, path = row["path"].toString(),
                   project = (action == "inventory" || action == "reply" || action == "snapshot") ? project_ : nullptr,
                   musical = project_ && getComboBoxComponent("scope")->getSelectedId() == 2,
                   catalog = catalog_, python = python_, offset, length] {
            auto file = std::make_shared<SdkExchangeFile>();
            auto status = prepareSdkExchange(project.get(), catalog->bytes, python, action, path,
                                             offset.getIntValue(), length.getIntValue(), messages, *file, musical);
            juce::MessageManager::callAsync([self, status, action, messages, path, file] {
                if (!self) return;
                if (status.failed()) self->setMessage(status.getErrorMessage());
                else if (action == "inventory") {
                    self->catalog_ = file;
                    auto* choices = self->getComboBoxComponent("member");
                    if (auto* rows = file->report["members"].getArray())
                        for (const auto& item : *rows) choices->addItem(item["path"].toString() + "  (" + item["byteLength"].toString() + " B)", choices->getNumItems() + 1);
                    auto summary = file->report["project"].toString() + "  /  " + file->report["kind"].toString();
                    if (const auto* omitted = file->report["omitted"].getArray(); omitted && !omitted->isEmpty())
                        summary += "  /  " + TRANS("Files omitted") + " " + juce::String(omitted->size());
                    self->setMessage(summary + "\n" + TRANS("Select a project member."));
                } else {
                    auto description = path;
                    if (action == "reply") description += "  /  " + TRANS("Start byte") + " " + file->report["offset"].toString()
                        + "  /  " + file->report["length"].toString() + " B";
                    self->setMessage(description);
                    self->save(action, file, messages, description);
                }
                self->updateButtons(false);
                if (action == "inventory" && self->opened_) {
                    auto opened = std::move(self->opened_);
                    opened(status.wasOk());
                }
            });
        });
    }
    void save(const juce::String& action, std::shared_ptr<const SdkExchangeFile> file, juce::Array<juce::File> inputs,
              juce::String description = {}) {
        const auto leaf = action == "snapshot" ? source_.getFileNameWithoutExtension() + "-musical.ostfp"
            : action == "recover" ? juce::File::createLegalFileName(selected()["path"].toString().fromLastOccurrenceOf("/", false, false))
            : action + ".json";
        auto target = source_.getSiblingFile(leaf.isEmpty() || leaf == "." || leaf == ".." ? "member.bin" : leaf).getNonexistentSibling();
        picker_ = std::make_unique<juce::FileChooser>(TRANS("Save exchange file") + "  " + description, target, "*");
        using Browser = juce::FileBrowserComponent;
        picker_->launchAsync(Browser::saveMode | Browser::canSelectFiles | Browser::warnAboutOverwriting,
            [self = juce::Component::SafePointer(this), file, inputs, action](const juce::FileChooser& picker) {
                if (!self || picker.getResult() == juce::File{}) return;
                self->updateButtons(true);
                self->schedule_([self, file, inputs, action, source = self->source_, destination = picker.getResult()] {
                    auto status = saveSdkExchange(*file, destination, source, inputs);
                    juce::MessageManager::callAsync([self, status, destination, action, file] {
                        if (self) {
                            if (status.wasOk() && action == "request") {
                                const int next = int(file->report["offset"]) + int(file->report["length"]);
                                const int remaining = int(self->selected()["byteLength"]) - next;
                                if (remaining > 0) {
                                    self->getTextEditor("offset")->setText(juce::String(next));
                                    self->getTextEditor("length")->setText(juce::String(juce::jmin(1048576, remaining)));
                                }
                            }
                            self->setMessage(status.wasOk() ? TRANS("Saved") + "  " + destination.getFileName() : status.getErrorMessage());
                            self->updateButtons(false);
                        }
                    });
                });
            });
    }
    std::shared_ptr<const SdkScoreInspection> project_;
    std::shared_ptr<SdkExchangeFile> catalog_ = std::make_shared<SdkExchangeFile>();
    juce::File source_, python_;
    Schedule schedule_;
    std::function<void(bool)> opened_;
    std::unique_ptr<juce::FileChooser> picker_;
};
}

void showSdkExchange(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
        juce::MemoryBlock inventory, juce::File source, juce::File python, Schedule schedule, std::function<void(bool)> opened) {
    auto* window = new ExchangeWindow(owner, std::move(project), std::move(inventory), source, python, std::move(schedule), std::move(opened));
    window->enterModalState(true, nullptr, true);
}
}
