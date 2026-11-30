#include "ui/SdkExchangeView.h"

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

class OfferWindow final : public juce::AlertWindow {
public:
    OfferWindow(juce::Component& owner, juce::File python, Schedule schedule, std::shared_ptr<const SdkProviderCatalogue> catalogue)
        : AlertWindow(TRANS("Check a saved Submit"), TRANS("Choose the original parent project and its saved Submit message."),
                      juce::MessageBoxIconType::NoIcon, &owner) {
        addFileField(*this, project_);
        addFileField(*this, submit_);
        addTextEditor("member", {}, TRANS("Request document path inside the parent project"));
        addReportField(*this, result_);
        addButton(TRANS("Check offer"), 1);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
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
    ProviderWindow(juce::Component& owner, juce::File python, Schedule schedule)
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
        getButton(2)->onClick = [this] {
            if (catalogue_) (new OfferWindow(*this, python_, schedule_, catalogue_))->enterModalState(true, nullptr, true);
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
        getButton(2)->setEnabled(!busy && catalogue_ != nullptr);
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

void showSdkProviders(juce::Component& owner, juce::File python, Schedule schedule) {
    (new ProviderWindow(owner, python, std::move(schedule)))->enterModalState(true, nullptr, true);
}
}
