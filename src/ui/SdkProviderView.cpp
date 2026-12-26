#include "ui/SdkExchangeView.h"
#include "ui/SdkPerformanceTools.h"
#include "ui/SdkScoreOverview.h"
#include "ostf/ostfp_manifest_json.hpp"

namespace ostfstudio {
namespace {
using Schedule = std::function<void(std::function<void()>)>;

void addFileField(juce::AlertWindow& window, juce::FilenameComponent& field) {
    field.setSize(490, 27);
    window.addCustomComponent(&field);
}

void addReportField(juce::AlertWindow& window, juce::TextEditor& field) {
    field.setReadOnly(true);
    field.setMultiLine(true);
    field.setScrollbarsShown(true);
    field.setSize(490, 150);
    window.addCustomComponent(&field);
}

juce::String offerStatus(const juce::String& status) {
    if (status == "advertised") return TRANS("Advertised");
    if (status == "not-advertised") return TRANS("Not advertised");
    if (status == "incompatible") return TRANS("Incompatible");
    if (status == "unconfirmed") return TRANS("Unconfirmed");
    return status;
}

juce::String describeJob(const juce::var& report) {
    juce::StringArray rows{TRANS("Submission receipt") + "  " + report["disposition"].toString()};
    if (report.hasProperty("job")) {
        rows.add(report["job"].toString() + "  /  " + report["state"].toString() + "  #" + report["sequence"].toString());
        const auto& progress = report["progress"];
        if (progress.isObject()) rows.add(progress["phase"].toString() + "  " + progress["completed"].toString()
            + " / " + progress["total"].toString() + " " + progress["unit"].toString());
        if (bool(report["cancellationRequested"])) rows.add(TRANS("Cancellation requested"));
        if (auto* ids = report["candidates"].getArray())
            for (const auto& id : *ids) rows.add(TRANS("Candidate") + "  " + id.toString());
    }
    if (report.hasProperty("cancellation")) rows.add(TRANS("Cancellation reply") + "  " + report["cancellation"].toString());
    if (auto* diagnostics = report["diagnostics"].getArray())
        for (const auto& entry : *diagnostics) rows.add(entry["code"].toString() + "  " + entry["message"].toString());
    const auto& candidate = report["candidate"];
    if (!candidate.isObject())
        if (auto* checked = report["checkedArchives"].getArray())
            for (const auto& item : *checked)
                rows.add(TRANS("Checked archive") + "  " + item["id"].toString() + "  /  " + item["sha256"].toString());
    if (candidate.isObject()) {
        rows.add(candidate["id"].toString() + "  /  " + candidate["status"].toString());
        rows.add("SHA-256  " + candidate["sha256"].toString());
        if (auto* changes = candidate["changes"].getArray()) {
            rows.add(TRANS("Changed project files") + "  " + juce::String(changes->size()));
            for (const auto& change : *changes) {
                rows.add(change["kind"].toString() + "  " + change["path"].toString());
                if (auto* values = change["values"].getArray())
                    for (const auto& v : *values)
                        rows.add("    " + v["pointer"].toString() + "    " + v["before"].toString() + " -> " + v["after"].toString());
            }
        }
        if (auto* findings = candidate["findings"].getArray())
            for (const auto& item : *findings)
                rows.add(item["severity"].toString() + "  " + item["code"].toString() + "  " + item["status"].toString());
        const auto& comparison = candidate["comparison"];
        if (comparison.isObject()) {
            const auto status = comparison["status"].toString();
            juce::String summary = status;
            if (status == "already-applied") summary = TRANS("The saved project already contains the candidate.");
            else if (status == "use-candidate") summary = TRANS("No local edits since submission.");
            else if (status == "keep-edits") summary = TRANS("The candidate makes no further changes.");
            else if (status == "combined") summary = TRANS("Combined project verified.");
            else if (status == "different-project") summary = TRANS("The project ID differs from the submitted score.");
            else if (status == "conflict") summary = TRANS("Review the competing edits below.");
            else if (status == "review-layout") summary = TRANS("Review changes to project structure or assets.");
            else if (status == "review-dependencies") summary = TRANS("The combined files have unresolved dependencies.");
            rows.add(summary);
            if (auto* files = comparison["localChanges"].getArray())
                for (const auto& file : *files) rows.add(TRANS("Local edit") + "  " + file.toString());
            if (auto* conflicts = comparison["conflicts"].getArray())
                for (const auto& file : *conflicts) rows.add(TRANS("Conflict") + "  " + file.toString());
            if (auto* fields = comparison["parameterConflicts"].getArray())
                for (const auto& f : *fields)
                    rows.add(f["path"].toString() + "  " + f["label"].toString() + "  " + f["pointer"].toString()
                        + "    " + TRANS("Saved value") + " " + f["saved"].toString()
                        + "    " + TRANS("Candidate value") + " " + f["candidate"].toString()
                        + (f.hasProperty("selected") ? "    " + TRANS("Selected value") + " " + f["selected"].toString() : juce::String{}));
            if (auto* history = comparison["omittedHistory"].getArray())
                for (const auto& file : *history) rows.add(TRANS("History kept in source") + "  " + file.toString());
            if (comparison.hasProperty("diagnostic")) rows.add(comparison["diagnostic"].toString());
        }
    }
    return rows.joinIntoString("\n");
}

class JobWindow final : public juce::AlertWindow {
public:
    JobWindow(juce::Component& owner, juce::File python, Schedule schedule, SdkGenerationJob job, juce::File directory,
              SdkClipDestination destination)
        : AlertWindow(TRANS("Generation job"), job.submit.getFileName() + "\n"
            + TRANS("Send transmits the saved Submit JSON. The provider needs access to the parent project separately."),
            juce::MessageBoxIconType::NoIcon, &owner), python_(python), schedule_(std::move(schedule)), job_(std::move(job)),
            directory_(std::move(directory)), destination_(std::move(destination)) {
        addTextEditor("endpoint", job_.endpoint, TRANS("Provider endpoint"));
        addComboBox("action", {TRANS("View saved job"), TRANS("Send saved Submit"), TRANS("Refresh job status"),
            TRANS("Import submission receipt"), TRANS("Import job state"), TRANS("Verify candidate project"),
            TRANS("Request cancellation"), TRANS("Compare candidate with saved edits")}, TRANS("Operation"));
        addFileField(*this, envelope_);
        addFileField(*this, candidate_);
        addFileField(*this, edited_);
        addReportField(*this, result_);
        addButton(TRANS("View saved job"), 1);
        addButton(TRANS("Save output project..."), 2);
        addButton(TRANS("Place MIDI clip..."), 3);
        addButton(TRANS("Expression and Portable DSP"), 4);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        auto* choice = getComboBoxComponent("action");
        choice->setSelectedItemIndex(0, juce::dontSendNotification);
        choice->onChange = [this, choice] {
            const int index = choice->getSelectedItemIndex();
            if (index == selectedAction_) return;
            selectedAction_ = index;
            reviewed_.reset();
            canChoose_ = false;
            result_.clear();
            setBusy(false);
        };
        getButton(0)->onClick = [this] { run(); };
        setBusy(false);
    }
private:
    void setBusy(bool busy) {
        auto* choice = getComboBoxComponent("action");
        const auto index = choice->getSelectedItemIndex();
        choice->setEnabled(!busy);
        getTextEditor("endpoint")->setEnabled(!busy);
        envelope_.setEnabled(!busy && ((index >= 3 && index <= 5) || index == 7));
        candidate_.setEnabled(!busy && (index == 5 || index == 7));
        edited_.setEnabled(!busy && index == 7);
        getButton(0)->setButtonText(choice->getText());
        getButton(0)->setName(choice->getText());
        getButton(0)->setEnabled(!busy);
        const auto save = index == 7 ? TRANS("Save compared project as...") : TRANS("Save output project...");
        const auto secondary = canChoose_ ? TRANS("Choose parameter values...") : save;
        getButton(1)->setButtonText(secondary);
        getButton(1)->setName(secondary);
        getButton(1)->setEnabled(!busy && (reviewed_ != nullptr || canChoose_));
        getButton(2)->setEnabled(!busy && reviewed_ && destination_.place && destination_.playheadAndEnd && !destination_.tracks.isEmpty());
        getButton(3)->setEnabled(!busy && reviewed_);
    }
    void chooseValues(const juce::var& comparison, juce::Array<juce::var> choices) {
        const auto& fields = *comparison["parameterConflicts"].getArray();
        if (choices.size() == fields.size()) {
            auto resolution = std::make_unique<juce::DynamicObject>();
            resolution->setProperty("basis", comparison["choiceBasis"]);
            resolution->setProperty("choices", juce::var(choices));
            run(juce::var(resolution.release()));
            return;
        }
        const auto& f = fields.getReference(choices.size());
        auto* dialog = new juce::AlertWindow(TRANS("Choose parameter values..."),
            juce::String(choices.size() + 1) + " / " + juce::String(fields.size()) + "    " + f["path"].toString()
            + "\n" + f["label"].toString() + "    " + f["pointer"].toString()
            + "\n" + TRANS("Original value") + "  " + f["base"].toString(),
            juce::MessageBoxIconType::QuestionIcon, this);
        dialog->addButton(TRANS("Saved value") + "  " + f["saved"].toString(), 1);
        dialog->addButton(TRANS("Candidate value") + "  " + f["candidate"].toString(), 2);
        dialog->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        dialog->enterModalState(true, juce::ModalCallbackFunction::create(
            [self = juce::Component::SafePointer(this), comparison, choices](int button) mutable {
                if (!self || (button != 1 && button != 2)) return;
                choices.add(button == 1 ? "saved" : "candidate");
                self->chooseValues(comparison, std::move(choices));
            }), true);
    }
    void run(juce::var resolution = {}) {
        reviewed_.reset();
        canChoose_ = false;
        getButton(1)->setEnabled(false);
        getButton(2)->setEnabled(false);
        getButton(3)->setEnabled(false);
        static const juce::StringArray actions{"view", "send", "poll", "receipt", "state", "candidate", "cancel", "compare-edits"};
        const auto index = getComboBoxComponent("action")->getSelectedItemIndex();
        job_.endpoint = getTextEditorContents("endpoint").trim();
        job_.editedProject = index == 7 ? edited_.getCurrentFile() : juce::File{};
        job_.parameterResolution = std::move(resolution);
        if ((index == 1 || index == 2 || index == 6) && job_.endpoint.isEmpty()) {
            result_.setText(TRANS("Enter a provider endpoint.")); return;
        }
        const auto message = envelope_.getCurrentFile(), candidate = candidate_.getCurrentFile();
        if (index == 7 && !job_.editedProject.existsAsFile()) {
            result_.setText(TRANS("Select the OSTFP containing your saved edits.")); return;
        }
        if ((((index >= 3 && index <= 5) || index == 7) && !message.existsAsFile())
            || ((index == 5 || index == 7) && !candidate.existsAsFile())) {
            result_.setText(TRANS("Choose the message JSON and, for candidate verification, its OSTFP.")); return;
        }
        setBusy(true);
        result_.setText(TRANS("Checking exchange data..."));
        schedule_([self = juce::Component::SafePointer(this), python = python_, job = job_, directory = directory_,
                   action = actions[index], message, candidate] {
            juce::var report;
            auto output = std::make_shared<SdkExchangeFile>();
            const auto status = runSdkGenerationJob(python, directory, job, action, message, candidate, report, output.get());
            juce::MessageManager::callAsync([self, report, status, output, job, message, candidate] {
                if (!self) return;
                if (status.wasOk() && !output->bytes.isEmpty()) {
                    self->reviewed_ = output;
                    self->getButton(1)->onClick = [self, job, message, candidate] {
                        if (self && self->selectionMatches(job, message, candidate)) self->saveReviewed(job, message, candidate);
                    };
                    self->getButton(2)->onClick = [self, job, message, candidate] {
                        if (self && self->selectionMatches(job, message, candidate)) self->inspectOutput(job, candidate, false);
                    };
                    self->getButton(3)->onClick = [self, job, message, candidate] {
                        if (self && self->selectionMatches(job, message, candidate)) self->inspectOutput(job, candidate, true);
                    };
                } else if (status.wasOk() && report["candidate"]["status"].toString() == "listed"
                        && report["candidate"]["comparison"]["choiceBasis"].isArray()) {
                    self->canChoose_ = true;
                    self->getButton(1)->onClick = [self, comparison = report["candidate"]["comparison"]] {
                        if (self) self->chooseValues(comparison, {});
                    };
                }
                self->result_.setText(status.wasOk() ? describeJob(report) : status.getErrorMessage());
                self->setBusy(false);
            });
        });
    }
    bool selectionMatches(const SdkGenerationJob& job, const juce::File& message, const juce::File& candidate) {
        if (!reviewed_ || job.endpoint != getTextEditorContents("endpoint").trim()
            || message != envelope_.getCurrentFile() || candidate != candidate_.getCurrentFile()
            || (job.editedProject != juce::File{} && job.editedProject != edited_.getCurrentFile())) {
            reviewed_.reset();
            result_.setText(TRANS("Verify the selected candidate again."));
            setBusy(false);
            return false;
        }
        return true;
    }
    void inspectOutput(const SdkGenerationJob& job, const juce::File& candidate, bool performance) {
        setBusy(true);
        schedule_([self = juce::Component::SafePointer(this), output = reviewed_, job, candidate, performance] {
            std::shared_ptr<const SdkScoreInspection> source;
            auto status = checkReviewedGenerationOutput(*output, job);
            if (status.wasOk()) {
                try {
                    juce::MemoryInputStream input(output->bytes, false);
                    source = std::make_shared<SdkScoreInspection>(inspectSdkPackage(input));
                } catch (const std::exception& e) { status = juce::Result::fail(e.what()); }
            }
            juce::MessageManager::callAsync([self, status, source, candidate, performance] {
                if (!self) return;
                if (status.wasOk() && performance) {
                    showSdkPerformanceTools(*self.getComponent(), source, self->python_, candidate, self->schedule_, false, self->destination_,
                        [self] { if (self) self->setBusy(false); });
                } else {
                    self->setBusy(false);
                    if (status.failed()) self->result_.setText(status.getErrorMessage());
                    else self->chooseClip(source);
                }
            });
        });
    }
    void chooseClip(std::shared_ptr<const SdkScoreInspection> source) {
        showSdkClipPlacement(*this, std::move(source), destination_, [self = juce::Component::SafePointer(this)](juce::String message) {
            if (self) self->result_.setText(message);
        });
    }
    void saveReviewed(const SdkGenerationJob& job, const juce::File& message, const juce::File& candidate) {
        const auto source = job.editedProject == juce::File{} ? candidate : job.editedProject;
        auto target = source.getSiblingFile(source.getFileNameWithoutExtension() + "-output.ostfp").getNonexistentSibling();
        chooser_ = std::make_unique<juce::FileChooser>(getButton(1)->getButtonText(), target, "*.ostfp");
        using Browser = juce::FileBrowserComponent;
        setBusy(true);
        chooser_->launchAsync(Browser::saveMode | Browser::canSelectFiles | Browser::warnAboutOverwriting,
            [self = juce::Component::SafePointer(this), output = reviewed_, job, message, candidate](const juce::FileChooser& picker) {
                if (!self) return;
                const auto destination = picker.getResult();
                if (destination == juce::File{}) { self->setBusy(false); return; }
                self->schedule_([self, output, job, message, candidate, destination] {
                    const auto status = saveSdkGenerationOutput(*output, destination, job, message, candidate);
                    juce::MessageManager::callAsync([self, status, destination] {
                        if (!self) return;
                        self->setMessage(status.wasOk() ? TRANS("Saved") + "  " + destination.getFileName() : status.getErrorMessage());
                        self->setBusy(false);
                    });
                });
            });
    }
    juce::File python_;
    Schedule schedule_;
    SdkGenerationJob job_;
    juce::File directory_;
    SdkClipDestination destination_;
    int selectedAction_ = 0;
    bool canChoose_ = false;
    std::shared_ptr<const SdkExchangeFile> reviewed_;
    std::unique_ptr<juce::FileChooser> chooser_;
    juce::FilenameComponent envelope_{TRANS("Exchange message"), {}, false, false, false, "*.json", {}, TRANS("Select the message JSON")};
    juce::FilenameComponent candidate_{TRANS("Candidate"), {}, false, false, false, "*.ostfp", {}, TRANS("Select the candidate OSTFP")};
    juce::FilenameComponent edited_{TRANS("Saved edits"), {}, false, false, false, "*.ostfp", {}, TRANS("Select the OSTFP containing your saved edits.")};
    juce::TextEditor result_;
};

class OfferWindow final : public juce::AlertWindow {
public:
    OfferWindow(juce::Component& owner, juce::File python, Schedule schedule, std::shared_ptr<const SdkProviderCatalogue> catalogue,
                juce::String endpoint, SdkClipDestination destination)
        : AlertWindow(TRANS("Check a saved Submit"), TRANS("Choose the original parent project and its saved Submit message."),
                      juce::MessageBoxIconType::NoIcon, &owner) {
        addFileField(*this, project_);
        addFileField(*this, submit_);
        addTextEditor("member", {}, TRANS("Request document path inside the parent project"));
        addReportField(*this, result_);
        addButton(TRANS("Check offer"), 1);
        addButton(TRANS("Open generation job"), 2);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        getButton(1)->onClick = [this, python, schedule, endpoint, destination] {
            SdkGenerationJob job{project_.getCurrentFile(), submit_.getCurrentFile(), getTextEditorContents("member").trim(), endpoint};
            if (!job.project.existsAsFile() || !job.submit.existsAsFile() || job.member.isEmpty()) {
                result_.setText(TRANS("Choose both files and enter the request document path.")); return;
            }
            auto directory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                .getChildFile("OSTF Studio").getChildFile("generation-jobs");
            showSdkGenerationJob(*this, python, schedule, std::move(job), directory, destination);
        };
        getButton(0)->setEnabled(catalogue != nullptr);
        getButton(0)->onClick = [this, python, schedule, catalogue] {
            const auto project = project_.getCurrentFile(), submit = submit_.getCurrentFile();
            const auto member = getTextEditorContents("member").trim();
            if (!project.existsAsFile() || !submit.existsAsFile() || member.isEmpty()) {
                result_.setText(TRANS("Choose both files and enter the request document path."));
                return;
            }
            getButton(0)->setEnabled(false);
            project_.setEnabled(false);
            submit_.setEnabled(false);
            getTextEditor("member")->setEnabled(false);
            result_.setText(TRANS("Checking exchange data..."));
            schedule([self = juce::Component::SafePointer(this), python, catalogue, project, submit, member] {
                juce::var report;
                const auto status = compareSdkProviderOffer(python, *catalogue, project, submit, member, report);
                juce::MessageManager::callAsync([self, report, status, submit] {
                    if (!self) return;
                    juce::StringArray rows;
                    if (status.failed()) rows.add(status.getErrorMessage());
                    else {
                        rows.add(submit.getFileName() + "  /  " + offerStatus(report["status"].toString()));
                        rows.add(report["capability"].toString() + "  /  " + report["offer"].toString());
                        for (const auto& finding : *report["findings"].getArray())
                            rows.add(finding["pointer"].toString() + "  " + offerStatus(finding["status"].toString())
                                     + (bool(finding["required"]) ? "  (" + TRANS("Required") + ")" : ""));
                    }
                    self->result_.setText(rows.joinIntoString("\n"));
                    self->project_.setEnabled(true);
                    self->submit_.setEnabled(true);
                    self->getTextEditor("member")->setEnabled(true);
                    self->getButton(0)->setEnabled(true);
                });
            });
        };
    }
private:
    juce::FilenameComponent project_{TRANS("Parent project"), {}, false, false, false, "*.ostfp", {}, TRANS("Select the parent OSTFP")};
    juce::FilenameComponent submit_{TRANS("Saved Submit"), {}, false, false, false, "*.json", {}, TRANS("Select the Submit JSON")};
    juce::TextEditor result_;
};

juce::String displayLabel(const juce::String& value) {
    return value.substring(0, 160).replaceCharacters("\r\n\t", "   ") + (value.length() > 160 ? "..." : "");
}

juce::String listValues(const juce::var& values) {
    juce::StringArray labels;
    if (auto* array = values.getArray())
        for (const auto& item : *array) {
            if (labels.size() == 8) { labels.add("..."); break; }
            if (item.isString()) labels.add(displayLabel(item.toString()));
        }
    return labels.joinIntoString(", ");
}

juce::String describeCatalogue(const SdkProviderCatalogue& catalogue) {
    juce::StringArray rows;
    rows.add(catalogue.report["coverage"] == "complete" ? TRANS("Complete catalogue") : TRANS("Filtered catalogue"));
    for (const auto& capability : *catalogue.report["capabilities"].getArray()) {
        rows.add(displayLabel(capability["id"].toString()));
        for (const auto& offer : *capability["offers"].getArray()) {
            if (rows.size() >= 200) {
                rows.add(TRANS("Catalogue preview truncated. The full reply is used for comparison."));
                return rows.joinIntoString("\n");
            }
            rows.add("    " + displayLabel(offer["id"].toString()) + "    " + listValues(offer["operations"]) + "    " + listValues(offer["modes"]));
        }
    }
    if (rows.size() == 1) rows.add(TRANS("No capabilities in this reply."));
    return rows.joinIntoString("\n");
}

class ProviderWindow final : public juce::AlertWindow {
public:
    ProviderWindow(juce::Component& owner, juce::File python, Schedule schedule, SdkClipDestination destination)
        : AlertWindow(TRANS("Generation providers"), TRANS("Query a provider endpoint or inspect a saved request and reply."),
                      juce::MessageBoxIconType::NoIcon, &owner), python_(python), schedule_(std::move(schedule)) {
        addTextEditor("endpoint", {}, TRANS("Provider endpoint"));
        addFileField(*this, query_);
        addFileField(*this, reply_);
        addReportField(*this, result_);
        addButton(TRANS("Query provider"), 1);
        addButton(TRANS("Inspect files"), 2);
        addButton(TRANS("Check a saved Submit"), 3);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        getButton(0)->onClick = [this] { discover(true); };
        getButton(1)->onClick = [this] { discover(false); };
        getButton(2)->onClick = [this, destination] {
            (new OfferWindow(*this, python_, schedule_, catalogue_, getTextEditorContents("endpoint").trim(), destination))->enterModalState(true, nullptr, true);
        };
        setBusy(false);
    }
private:
    void setBusy(bool busy) {
        getTextEditor("endpoint")->setEnabled(!busy);
        query_.setEnabled(!busy);
        reply_.setEnabled(!busy);
        getButton(0)->setEnabled(!busy);
        getButton(1)->setEnabled(!busy);
        getButton(2)->setEnabled(!busy);
    }
    void discover(bool online) {
        catalogue_.reset();
        const auto endpoint = online ? getTextEditorContents("endpoint").trim() : juce::String();
        juce::Array<juce::File> files;
        if (!online) files = {query_.getCurrentFile(), reply_.getCurrentFile()};
        if ((online && endpoint.isEmpty()) || (!online && (!files[0].existsAsFile() || !files[1].existsAsFile()))) {
            result_.setText(online ? TRANS("Enter a provider endpoint.") : TRANS("Choose the saved discovery request and reply."));
            setBusy(false);
            return;
        }
        setBusy(true);
        result_.setText(TRANS("Checking exchange data..."));
        schedule_([self = juce::Component::SafePointer(this), python = python_, endpoint, files] {
            auto catalogue = std::make_shared<SdkProviderCatalogue>();
            const auto status = discoverSdkProvider(python, endpoint, files, *catalogue);
            juce::MessageManager::callAsync([self, status, catalogue, endpoint, files] {
                if (!self) return;
                if (status.failed()) self->result_.setText(status.getErrorMessage());
                else {
                    self->catalogue_ = catalogue;
                    const auto source = endpoint.isNotEmpty() ? endpoint : files[1].getFileName();
                    self->result_.setText(source + "\n" + describeCatalogue(*catalogue));
                }
                self->setBusy(false);
            });
        });
    }
    juce::File python_;
    Schedule schedule_;
    std::shared_ptr<const SdkProviderCatalogue> catalogue_;
    juce::FilenameComponent query_{TRANS("Discovery request"), {}, false, false, false, "*.json", {}, TRANS("Select the request JSON")};
    juce::FilenameComponent reply_{TRANS("Provider reply"), {}, false, false, false, "*.json", {}, TRANS("Select the reply JSON")};
    juce::TextEditor result_;
};
}

void showSdkClipPlacement(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> source,
                          const SdkClipDestination& destination, std::function<void(juce::String)> feedback,
                          const juce::String& onlyTrack, const juce::String& onlyClip) {
    juce::StringArray names;
    std::vector<std::pair<size_t, size_t>> clips;
    if (source->score) for (size_t t = 0; t < source->score->tracks.size(); ++t) {
        const auto& track = source->score->tracks[t];
        for (size_t c = 0; c < track.clips.size(); ++c) {
            if ((onlyTrack.isNotEmpty() && track.id != onlyTrack.toStdString())
                || (onlyClip.isNotEmpty() && track.clips[c].id != onlyClip.toStdString())) continue;
            if (!canCopySdkClip(*source->score, t, c)) continue;
            const auto& clip = track.clips[c];
            names.add(juce::String(track.name) + " / " + clip.name.value_or(clip.id) + "  [" + clip.id + "]");
            clips.emplace_back(t, c);
        }
    }
    if (clips.empty()) { feedback(TRANS("No pitched MIDI clips in this output.")); return; }
    auto* dialog = new juce::AlertWindow(TRANS("Place MIDI clip..."),
        TRANS("Copy notes and MIDI events to an empty part of the open arrangement. Undo removes the copy."),
        juce::MessageBoxIconType::NoIcon, &owner);
    dialog->addComboBox("clip", names, TRANS("Source clip"));
    dialog->getComboBoxComponent("clip")->setSelectedItemIndex(0, juce::dontSendNotification);
    dialog->addComboBox("track", destination.tracks, TRANS("Destination track"));
    dialog->getComboBoxComponent("track")->setSelectedItemIndex(destination.selected, juce::dontSendNotification);
    const auto positions = destination.playheadAndEnd();
    dialog->addComboBox("position", {TRANS("End of song") + "  (" + juce::String(positions.second) + ")",
        TRANS("Playhead") + "  (" + juce::String(positions.first) + ")"}, TRANS("Position in ticks"));
    dialog->getComboBoxComponent("position")->setSelectedItemIndex(0, juce::dontSendNotification);
    dialog->addButton(TRANS("Place clip"), 1);
    dialog->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog->getButton(0)->onClick = [parent = juce::Component::SafePointer(&owner), dialog, source, positions, destination, feedback, clips = std::move(clips)] {
        if (!parent) return;
        const int index = dialog->getComboBoxComponent("clip")->getSelectedItemIndex();
        if (index < 0 || size_t(index) >= clips.size()) return;
        const auto [track, clip] = clips[size_t(index)];
        const auto tick = dialog->getComboBoxComponent("position")->getSelectedItemIndex() == 0
            ? positions.second : positions.first;
        const auto status = destination.place(*source, track, clip,
            dialog->getComboBoxComponent("track")->getSelectedItemIndex(), tick);
        if (status.failed()) { dialog->setMessage(status.getErrorMessage()); return; }
        feedback(TRANS("Placed MIDI clip in the open arrangement."));
        dialog->exitModalState(1);
    };
    dialog->enterModalState(true, nullptr, true);
}

void showSdkProviders(juce::Component& owner, juce::File python, Schedule schedule, SdkClipDestination destination) {
    (new ProviderWindow(owner, python, std::move(schedule), std::move(destination)))->enterModalState(true, nullptr, true);
}

void showSdkGenerationJob(juce::Component& owner, juce::File python, Schedule schedule, SdkGenerationJob job, juce::File directory,
                          SdkClipDestination destination) {
    (new JobWindow(owner, python, std::move(schedule), std::move(job), std::move(directory), std::move(destination)))->enterModalState(true, nullptr, true);
}
}
