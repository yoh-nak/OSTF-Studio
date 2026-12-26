#include "ui/SdkExchangeView.h"

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;
class ProposalWindow final : public juce::AlertWindow {
public:
    ProposalWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project, juce::MemoryBlock record,
                   juce::File source, juce::File python, Schedule schedule, std::function<void(bool)> opened = {})
        : AlertWindow(TRANS("Edit proposal"), {}, juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), record_(std::move(record)), source_(source), python_(python),
          schedule_(std::move(schedule)), opened_(std::move(opened)) {
        if (project_) {
            addComboBox("intent", {TRANS("Song title"), TRANS("Use an SDK intent file")}, TRANS("Proposed change"));
            auto* intent = getComboBoxComponent("intent");
            intent->setSelectedId(1, juce::dontSendNotification);
            intent->onChange = [this] {
                prepared_.reset();
                details_.clear();
                setMessage(TRANS("Choose the edited copy to compare with the open project."));
                setBusy(false);
            };
        }
        details_.setReadOnly(true);
        details_.setMultiLine(true);
        details_.setScrollbarsShown(true);
        details_.setSize(520, 200);
        addCustomComponent(&details_);
        if (!project_) {
            decisions_.setSize(520, 28);
            decisions_.addAndMakeVisible(approve_);
            decisions_.addAndMakeVisible(discard_);
            decisions_.addAndMakeVisible(saveReply_);
            approve_.setBounds(0, 0, 160, 26);
            discard_.setBounds(166, 0, 160, 26);
            saveReply_.setBounds(332, 0, 188, 26);
            saveReply_.onClick = [this] { save(true); };
            approve_.onClick = [this] { run("approve-proposal", inputs_); };
            discard_.onClick = [this] {
                juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS("Discard this proposal?"),
                    TRANS("Discarding is permanent for this proposal on this computer."),
                    TRANS("Discard locally"), TRANS("Cancel"), this,
                    juce::ModalCallbackFunction::create([self = juce::Component::SafePointer(this)](int answer) {
                        if (answer && self) self->run("discard-proposal", {});
                    }));
            };
            addCustomComponent(&decisions_);
        }
        addButton(project_ ? TRANS("Choose edited project...") : TRANS("Verify against two projects..."), 1);
        addButton(project_ ? TRANS("Save proposal...") : TRANS("Save verified project copy..."), 2);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        getButton(0)->onClick = [this] { selectInputs(); };
        getButton(1)->onClick = [this] { save(); };
        if (project_) {
            setMessage(TRANS("Choose the edited copy to compare with the open project."));
            setBusy(false);
        } else run("inspect-proposal", {});
    }
private:
    void setBusy(bool busy) {
        getButton(0)->setEnabled(!busy && (project_ || inspected_));
        getButton(1)->setEnabled(!busy && prepared_ != nullptr);
        if (project_) getComboBoxComponent("intent")->setEnabled(!busy);
        else {
            const bool canDecide = !busy && inspected_ && review_ != "discarded" && review_ != "unavailable";
            approve_.setEnabled(canDecide && prepared_ != nullptr && review_ != "ready");
            discard_.setEnabled(canDecide);
            saveReply_.setEnabled(!busy && reply_ != nullptr);
        }
    }
    void choose(juce::String title, juce::String filter, std::function<void(juce::File)> next) {
        chooser_ = std::make_unique<juce::FileChooser>(title, source_.getParentDirectory(), filter);
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), next](const juce::FileChooser& chooser) {
                juce::MessageManager::callAsync([self, next, file = chooser.getResult()] {
                    if (!self) return;
                    if (file != juce::File{}) next(file);
                    else self->setBusy(false);
                });
            });
    }
    void selectInputs() {
        setBusy(true);
        choose(project_ ? TRANS("Choose edited project...") : TRANS("Choose original project..."), "*.ostfp",
            [this](juce::File first) {
                if (project_ && getComboBoxComponent("intent")->getSelectedId() == 1) {
                    run("propose-title", {first});
                    return;
                }
                choose(project_ ? TRANS("Choose SDK intent JSON...") : TRANS("Choose edited project..."),
                       project_ ? "*.json" : "*.ostfp", [this, first](juce::File second) {
                           run(project_ ? "propose-intent" : "verify-proposal", {first, second});
                       });
            });
    }
    void run(juce::String action, juce::Array<juce::File> files) {
        prepared_.reset();
        reply_.reset();
        details_.clear();
        setBusy(true);
        setMessage(TRANS("Checking exchange data..."));
        schedule_([self = juce::Component::SafePointer(this), project = project_, record = record_,
                   python = python_, action, files] {
            auto result = std::make_shared<SdkExchangeFile>();
            const auto database = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                .getChildFile("OSTF Studio").getChildFile("proposal-review.sqlite3");
            auto status = prepareSdkExchange(project.get(), record, python, action, {}, 0, 0, files, *result, false, database);
            juce::MessageManager::callAsync([self, status, result, action, files] {
                if (!self) return;
                if (status.failed()) self->setMessage(status.getErrorMessage());
                else {
                    self->inspected_ = true;
                    self->inputs_ = files;
                    self->review_ = result->report["review"].toString();
                    auto reply = result->statusReplyBytes();
                    if (reply.getSize() != 0) {
                        self->reply_ = std::make_shared<SdkExchangeFile>();
                        self->reply_->bytes.swapWith(reply);
                    }
                    self->display(result->report);
                    if (action == "inspect-proposal")
                        self->setMessage(TRANS("Declared changes. Select both projects to verify their contents."));
                    else if (action != "discard-proposal") {
                        self->prepared_ = result;
                        self->setMessage(TRANS("The SDK verified the change against both projects."));
                    }
                    if (self->review_ == "ready") self->setMessage(TRANS("Approved locally."));
                    else if (self->review_ == "unavailable")
                        self->setMessage(TRANS("Local review unavailable.") + " " + result->report["reviewError"].toString());
                    else if (self->review_ == "discarded") self->setMessage(TRANS("Discarded on this computer."));
                    else if (self->review_ == "awaiting-host")
                        self->setMessage(action == "verify-proposal"
                            ? TRANS("Files rechecked. You can approve this proposal again.")
                            : TRANS("Previously approved here. Verify both projects again to renew approval."));
                }
                self->setBusy(false);
                if (auto opened = std::move(self->opened_)) opened(status.wasOk());
            });
        });
    }
    void display(const juce::var& report) {
        juce::StringArray lines { report["id"].toString() };
        if (report["description"].toString().isNotEmpty()) lines.add(report["description"].toString());
        if (const auto* titles = report["titles"].getArray(); titles && titles->size() == 2 && (*titles)[0] != (*titles)[1])
            lines.add(titles->getReference(0).toString() + "  →  " + titles->getReference(1).toString());
        for (auto key : {"documents", "assets"})
            if (auto* rows = report[key].getArray()) for (const auto& change : *rows) {
                lines.add(change["operation"].toString() + "  " + change["path"].toString());
                for (auto field : {"allowedPointers", "protectedPointers"})
                    if (auto* pointers = change[field].getArray(); pointers && !pointers->isEmpty()) {
                        juce::StringArray paths;
                        for (const auto& ptr : *pointers)
                            paths.add(ptr.toString().isEmpty() ? TRANS("Entire document") : ptr.toString());
                        lines.add("    " + (juce::String(field) == "allowedPointers" ? TRANS("Allowed") : TRANS("Protected"))
                                  + "  " + paths.joinIntoString(", "));
                    }
            }
        details_.setText(lines.joinIntoString("\n"), false);
        details_.setCaretPosition(0);
    }
    void save(bool reply = false) {
        auto prepared = reply ? reply_ : prepared_;
        if (!prepared) return;
        const auto suffix = reply ? "-status.json" : (project_ ? "-proposal.json" : "-verified.ostfp");
        const auto caption = reply ? TRANS("Save status reply...") : (project_ ? TRANS("Save proposal...") : TRANS("Save verified project copy..."));
        auto target = source_.getSiblingFile(source_.getFileNameWithoutExtension() + suffix).getNonexistentSibling();
        chooser_ = std::make_unique<juce::FileChooser>(caption, target, project_ || reply ? "*.json" : "*.ostfp");
        setBusy(true);
        using Browser = juce::FileBrowserComponent;
        chooser_->launchAsync(Browser::saveMode | Browser::canSelectFiles | Browser::warnAboutOverwriting,
            [self = juce::Component::SafePointer(this), prepared](const juce::FileChooser& picker) {
                if (!self) return;
                const auto destination = picker.getResult();
                if (destination == juce::File{}) { self->setBusy(false); return; }
                self->schedule_([self, prepared, source = self->source_, inputs = self->inputs_, destination] {
                    auto status = saveSdkExchange(*prepared, destination, source, inputs);
                    juce::MessageManager::callAsync([self, status, destination] {
                        if (self) {
                            self->setMessage(status.wasOk() ? TRANS("Saved") + "  " + destination.getFileName() : status.getErrorMessage());
                            self->setBusy(false);
                        }
                    });
                });
            });
    }
    std::shared_ptr<const SdkScoreInspection> project_;
    juce::MemoryBlock record_;
    juce::File source_, python_;
    Schedule schedule_;
    std::function<void(bool)> opened_;
    juce::TextEditor details_;
    juce::Component decisions_;
    juce::TextButton approve_ {TRANS("Approve locally")}, discard_ {TRANS("Discard locally")};
    juce::TextButton saveReply_ {TRANS("Save status reply...")};
    juce::String review_;
    juce::Array<juce::File> inputs_;
    std::shared_ptr<SdkExchangeFile> prepared_, reply_;
    std::unique_ptr<juce::FileChooser> chooser_;
    bool inspected_ = false;
};

class StatusWindow final : public juce::AlertWindow {
public:
    StatusWindow(juce::Component& owner, juce::MemoryBlock reply, juce::File source, juce::File python,
                 Schedule schedule, std::function<void(bool)> opened)
        : AlertWindow(TRANS("Proposal status reply"), {}, juce::MessageBoxIconType::NoIcon, &owner),
          current_(std::move(reply)), source_(source), python_(python), schedule_(std::move(schedule)), opened_(std::move(opened)) {
        details_.setMultiLine(true);
        details_.setReadOnly(true);
        details_.setSize(520, 120);
        addCustomComponent(&details_);
        addButton(TRANS("Match original proposal..."), 1);
        addButton(TRANS("Compare another reply..."), 2);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        getButton(0)->onClick = [this] { choose("match-reply", TRANS("Choose the original proposal JSON")); };
        getButton(1)->onClick = [this] { choose("advance-reply", TRANS("Choose another reply from the same reviewer")); };
        run("inspect-reply", {});
    }
private:
    void setBusy(bool busy) {
        getButton(0)->setEnabled(!busy && inspected_);
        getButton(1)->setEnabled(!busy && matched_);
    }
    void choose(juce::String action, juce::String caption) {
        setBusy(true);
        chooser_ = std::make_unique<juce::FileChooser>(caption, source_.getParentDirectory(), "*.json");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [self = juce::Component::SafePointer(this), action](const juce::FileChooser& picker) {
                if (!self) return;
                const auto file = picker.getResult();
                if (file == juce::File{}) self->setBusy(false);
                else self->run(action, {file});
            });
    }
    void run(juce::String action, juce::Array<juce::File> files) {
        setBusy(true);
        schedule_([self = juce::Component::SafePointer(this), record = current_, python = python_, action, files] {
            auto result = std::make_shared<SdkExchangeFile>();
            const auto status = prepareSdkExchange(nullptr, record, python, action, {}, 0, 0, files, *result);
            juce::MessageManager::callAsync([self, status, action, result] {
                if (!self) return;
                if (status.failed()) self->setMessage(status.getErrorMessage());
                else {
                    self->inspected_ = true;
                    if (action == "match-reply") self->matched_ = true;
                    const bool kept = action == "advance-reply" && self->current_ == result->bytes;
                    self->current_.swapWith(result->bytes);
                    const auto& report = result->report;
                    juce::StringArray rows {
                        TRANS("Reported state") + "   " + juce::translate(report["state"].toString()),
                        TRANS("Sequence") + "   " + report["sequence"].toString(),
                        TRANS("Transaction") + "   " + report["transaction"].toString(),
                        "SHA-256   " + report["proposalSha256"].toString()
                    };
                    if (int(report["missing"]) > 0) rows.add(TRANS("Missing resources") + "   " + report["missing"].toString());
                    if (auto* diagnostics = report["diagnostics"].getArray())
                        for (const auto& item : *diagnostics) rows.add(item.toString());
                    self->details_.setText(rows.joinIntoString("\n"), false);
                    self->details_.setCaretPosition(0);
                    self->setMessage(kept ? TRANS("Kept the same or newer reply already displayed.")
                        : self->matched_ ? TRANS("This reply matches the original proposal.")
                                         : TRANS("Choose the original proposal to check which edit this reply concerns."));
                }
                self->setBusy(false);
                if (auto opened = std::move(self->opened_)) opened(status.wasOk());
            });
        });
    }
    juce::MemoryBlock current_;
    juce::File source_, python_;
    Schedule schedule_;
    std::function<void(bool)> opened_;
    juce::TextEditor details_;
    std::unique_ptr<juce::FileChooser> chooser_;
    bool inspected_ = false, matched_ = false;
};

class ExchangeWindow final : public juce::AlertWindow {
public:
    ExchangeWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
                   juce::MemoryBlock record, juce::File source, juce::File python, Schedule schedule, std::function<void(bool)> opened)
        : AlertWindow(TRANS("Project exchange"), {}, juce::MessageBoxIconType::NoIcon, &owner),
          project_(std::move(project)), source_(source), python_(python), schedule_(std::move(schedule)), opened_(std::move(opened)) {
        catalog_->bytes = std::move(record);
        if (project_) {
            createProposal_.setButtonText(TRANS("Create an edit proposal..."));
            createProposal_.setSize(250, 26);
            createProposal_.onClick = [this] {
                auto* dialog = new ProposalWindow(*this, project_, {}, source_, python_, schedule_);
                dialog->enterModalState(true, nullptr, true);
            };
            addCustomComponent(&createProposal_);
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
    juce::TextButton createProposal_;
};
}

void reviewSdkProposal(juce::Component& owner, juce::MemoryBlock proposal, juce::File source, juce::File python,
                       Schedule schedule, std::function<void(bool)> opened) {
    auto* window = new ProposalWindow(owner, {}, std::move(proposal), source, python, std::move(schedule), std::move(opened));
    window->enterModalState(true, nullptr, true);
}

void readSdkProposalStatus(juce::Component& owner, juce::MemoryBlock reply, juce::File source, juce::File python,
                           Schedule schedule, std::function<void(bool)> opened) {
    auto* window = new StatusWindow(owner, std::move(reply), source, python, std::move(schedule), std::move(opened));
    window->enterModalState(true, nullptr, true);
}

void showSdkExchange(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
        juce::MemoryBlock inventory, juce::File source, juce::File python, Schedule schedule, std::function<void(bool)> opened) {
    auto* window = new ExchangeWindow(owner, std::move(project), std::move(inventory), source, python, std::move(schedule), std::move(opened));
    window->enterModalState(true, nullptr, true);
}
}
