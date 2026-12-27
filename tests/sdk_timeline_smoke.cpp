#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/SdkCopyTool.h"
#include "ui/SdkTimelineView.h"
#include "ui/SdkExchangeView.h"
#include "ui/SdkPerformanceTools.h"
#include "ui/OstfpPreview.h"
#include "ui/AnalysisService.h"
#include <juce_cryptography/juce_cryptography.h>
#include <iostream>

// Drive the same target, take and velocity controls as File > Open, then save those staged edits.
static bool stageRangeEdits(const ostfstudio::SdkScoreInspection& doc, std::vector<ostfstudio::SdkVelocityEdit>& result) {
    juce::Component owner;
    auto edits = std::make_shared<ostfstudio::SdkCopyEdits>();
    bool copiedFirstClip = false;
    auto overview = ostfstudio::makeSdkOverviewWindow("Range test", doc, owner, edits, {},
        [&](size_t track, size_t clip, juce::AlertWindow&) { copiedFirstClip = track == 0 && clip == 0; });
    auto* open = dynamic_cast<juce::TextButton*>(overview->getCustomComponent(0));
    if (!open) return false;
    open->onClick();
    auto* dialog = dynamic_cast<juce::DialogWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!dialog) return false;
    auto& view = *dialog->getContentComponent();
    auto* range = dynamic_cast<juce::ComboBox*>(view.findChildWithID("velocityTarget"));
    auto* owners = dynamic_cast<juce::ComboBox*>(view.findChildWithID("owners"));
    auto* clips = dynamic_cast<juce::ComboBox*>(view.findChildWithID("clips"));
    auto* offset = dynamic_cast<juce::Slider*>(view.findChildWithID("velocity"));
    auto* apply = dynamic_cast<juce::TextButton*>(view.findChildWithID("setVelocity"));
    auto* reset = dynamic_cast<juce::TextButton*>(view.findChildWithID("resetVelocity"));
    auto* copy = dynamic_cast<juce::TextButton*>(view.findChildWithID("saveEditableClip"));
    if (!range || !owners || !clips || !offset || !apply || !reset || !copy || copy->isEnabled()) return false;
    clips->setSelectedItemIndex(1, juce::sendNotificationSync);
    if (!copy->isEnabled()) return false;
    copy->onClick();
    if (!copiedFirstClip) return false;
    clips->setSelectedItemIndex(0, juce::sendNotificationSync);
    const auto adjust = [&](int delta) {
        if (!apply->isEnabled()) return false;
        offset->setValue(delta, juce::dontSendNotification);
        apply->onClick();
        return true;
    };
    range->setSelectedId(2, juce::sendNotificationSync); // first section
    if (owners->isVisible()) {
        if (apply->isEnabled()) return false;
        owners->setSelectedItemIndex(4, juce::sendNotificationSync); // inactive compB
        if (!adjust(8) || edits->velocities.size() != 2) return false;
        range->setSelectedId(4, juce::sendNotificationSync); // second chord, starts at tick 1920
        if (!adjust(-20) || edits->velocities.size() != 2) return false;
    } else {
        if (!adjust(126) || edits->velocities.size() != 4 || edits->velocities.back().after != 127) return false;
        reset->onClick();
        if (!edits->empty() || !adjust(8)) return false;
        range->setSelectedId(4, juce::sendNotificationSync); // first chord overlaps the verse
        if (!adjust(-3) || edits->velocities.size() != 4) return false;
        range->setSelectedId(3, juce::sendNotificationSync); // chorus begins in clip 2
        clips->setSelectedItemIndex(1, juce::sendNotificationSync);
        if (apply->isEnabled()) return false;
        clips->setSelectedItemIndex(2, juce::sendNotificationSync);
        if (!adjust(-126) || edits->velocities.size() != 6) return false;
    }
    result = edits->velocities;
    dialog->exitModalState(0);
    return true;
}

int checkSdkCopyTools(const juce::StringArray& args) {
    using namespace ostfstudio;
    const juce::File input(args[1]), bundles(args[2]), python(args[3]), destination(args[4]);
    try {
        juce::MemoryBlock bytes;
        if (!input.loadFileAsData(bytes)) return 1;
        juce::MemoryInputStream stream(bytes, false);
        const auto doc = input.hasFileExtension("ostfp") ? inspectSdkPackage(stream) : inspectSdkScore(bytes);
        std::vector<SdkVelocityEdit> velocities;
        std::vector<SdkCopyProposal> proposals;
        const auto score = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(doc.scoreBytes.data()), int(doc.scoreBytes.size())));
        const bool rangeTest = args[0] == "--sdk-range-copy-smoke";
        if (rangeTest) {
            if (!stageRangeEdits(doc, velocities)) return 7;
        } else if (score.hasProperty("takeGroups")) {
            // Edit an input take and the inactive comp. Playback still uses compA.
            velocities = {{"guitar", "source1", "n1", 95, 72, "g1", "t1", {}},
                          {"guitar", "outB", "n6", 95, 103, "g1", {}, "compB"}};
        } else {
            const auto track = score["tracks"][0], clip = track["clips"][0], note = clip["notes"][0];
            juce::AudioPluginFormatManager formats;
            formats.addFormat(std::make_unique<juce::VST3PluginFormat>());
            for (auto kind : {SdkCopyProposal::split, SdkCopyProposal::scales}) {
                juce::OwnedArray<juce::PluginDescription> types;
                const auto name = kind == SdkCopyProposal::split ? "OSTF Note Split.vst3" : "OSTF Scale Editor.vst3";
                formats.getFormat(0)->findAllTypesForFile(types, bundles.getChildFile(name).getFullPathName());
                if (types.size() != 1) return 2;
                SdkCopyProposal edit{kind};
                edit.track = track["id"].toString();
                edit.clip = clip["id"].toString();
                edit.note = note["id"].toString();
                edit.start = juce::int64(clip["start"]) + (kind == SdkCopyProposal::split ? juce::int64(note["start"]) : 0);
                edit.end = edit.start + juce::int64((kind == SdkCopyProposal::split ? note : clip)["duration"]);
                juce::String preview;
                auto r = readSdkCopyTool(formats, *types[0], doc, edit, preview);
                if (r.failed() || preview.isEmpty()) { std::cerr << r.getErrorMessage() << '\n'; return 3; }
                proposals.push_back(std::move(edit));
            }
        }
        auto result = saveSdkEditedCopy(destination, input, doc, sdkScoreTitle(doc), velocities,
                                        destination.hasFileExtension("ostfp"), python, proposals);
        if (result.failed()) { std::cerr << result.getErrorMessage() << '\n'; return 4; }
        const auto digest = juce::SHA256(destination);
        if (rangeTest) {
            velocities.front().rangeKind = "chord";
            velocities.front().rangeId = score.hasProperty("takeGroups") ? "h-g" : "lite.chord.2.1";
        } else if (velocities.empty()) proposals.front().newNoteIds.clear();
        else velocities.back().comp = "compA";
        result = saveSdkEditedCopy(destination, input, doc, sdkScoreTitle(doc), velocities,
                                   destination.hasFileExtension("ostfp"), python, proposals);
        return result.failed() && juce::SHA256(destination) == digest ? 0 : 5;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 6; }
}

static int checkCoreTimeline(const juce::String& screenshot) {
    auto* overview = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!overview || overview->getNumCustomComponents() == 0) return 1;
    bool hasCopy = false;
    for (int i = 0; i < overview->getNumButtons(); ++i)
        if (overview->getButton(i)->getButtonText() == TRANS("Save score copy...")) hasCopy = true;
    if (overview->getTextEditorContents("copyTitle").isEmpty() || !hasCopy) return 11;
    auto* formats = overview->getComboBoxComponent("scoreCopyFormat");
    if (!formats || formats->getSelectedId() != 1 || formats->getNumItems() < 2
        || formats->getItemText(1) != TRANS("Editable arrangement (Core 5.2)")) return 26;
    auto* button = dynamic_cast<juce::TextButton*>(overview->getCustomComponent(0));
    if (!button || !button->onClick) return 2;
    button->onClick();
    auto* window = dynamic_cast<juce::DialogWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!window || !window->isShowing()) return 3;
    auto* view = window->getContentComponent();
    auto* list = dynamic_cast<juce::ListBox*>(view->findChildWithID("events"));
    auto* clips = dynamic_cast<juce::ComboBox*>(view->findChildWithID("clips"));
    auto* rate = dynamic_cast<juce::ComboBox*>(view->findChildWithID("rate"));
    auto* frames = dynamic_cast<juce::Label*>(view->findChildWithID("frames"));
    auto* owners = dynamic_cast<juce::ComboBox*>(view->findChildWithID("owners"));
    if (owners && owners->isVisible() && list && clips) {
        auto* velocity = dynamic_cast<juce::Slider*>(view->findChildWithID("velocity"));
        auto* apply = dynamic_cast<juce::TextButton*>(view->findChildWithID("setVelocity"));
        list->selectRow(1);
        if (!velocity || !apply || apply->isEnabled() || owners->getNumItems() != 5) return 19;
        owners->setSelectedItemIndex(4, juce::sendNotificationSync);
        if (!owners->getText().contains("compB") || clips->getNumItems() != 2 || list->getModel()->getNumRows() != 3) return 20;
        list->selectRow(1);
        if (!apply->isEnabled()) return 21;
        velocity->setValue(103);
        apply->onClick();
        owners->setSelectedItemIndex(1, juce::sendNotificationSync);
        list->selectRow(1);
        if (!apply->isEnabled() || velocity->getValue() != 95) return 22;
        owners->setSelectedItemIndex(4, juce::sendNotificationSync);
        list->selectRow(1);
        if (velocity->getValue() != 103) return 23;
        window->exitModalState(0);
        return 0;
    }
    if (!list || !clips || !rate || !frames || !list->getModel() || list->getModel()->getNumRows() != 7) return 4;
    clips->setSelectedItemIndex(2, juce::sendNotificationSync);
    if (list->getModel()->getNumRows() != 3 || list->getSelectedRow() != 0) return 5;
    list->selectRow(1);
    if (!list->getModel()->getNameForRow(1).contains("77") || !frames->getText().contains("720000 - 765000")) return 6;
    auto* velocity = dynamic_cast<juce::Slider*>(view->findChildWithID("velocity"));
    auto* apply = dynamic_cast<juce::TextButton*>(view->findChildWithID("setVelocity"));
    auto* reset = dynamic_cast<juce::TextButton*>(view->findChildWithID("resetVelocity"));
    if (!velocity || !apply || !reset || !apply->isEnabled() || reset->isEnabled()) return 12;
    auto* split = view->findChildWithID("previewSplit");
    auto* scales = view->findChildWithID("previewScales");
    if (!split || !scales || !split->isEnabled() || !scales->isEnabled()) return 17;
    velocity->setValue(101);
    apply->onClick();
    if (split->isEnabled()) return 18;
    if (!reset->isEnabled() || !button->getButtonText().contains(TRANS("Edited notes"))) return 13;
    list->selectRow(0);
    if (apply->isEnabled()) return 14;
    list->selectRow(1);
    if (velocity->getValue() != 101) return 15;
    reset->onClick();
    if (reset->isEnabled() || button->getButtonText().contains(TRANS("Edited notes"))) return 16;
    rate->setSelectedId(44100, juce::sendNotificationSync);
    if (!frames->getText().contains("661500 - 2811375/4")) return 7;
    auto* inspect = dynamic_cast<juce::TextButton*>(view->findChildWithID("inspectRange"));
    if (!inspect || !inspect->isShowing() || !inspect->onClick) return 30;
    inspect->onClick();
    auto* form = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    auto* kinds = form ? form->getComboBoxComponent("kind") : nullptr;
    bool foundRate = false;
    if (kinds) for (int i = 0; i < kinds->getNumItems(); ++i) foundRate |= kinds->getItemText(i).contains("44100");
    if (!foundRate
        || form->getTextEditorContents("start").getLargeIntValue() >= form->getTextEditorContents("end").getLargeIntValue()) return 31;
    auto* frame = form->getTextEditor("frame");
    if (!frame || frame->isEnabled()) return 33;
    for (int i = 0; i < kinds->getNumItems(); ++i)
        if (kinds->getItemText(i).startsWith(TRANS("Frame from score start")))
            kinds->setSelectedItemIndex(i, juce::sendNotificationSync);
    if (!frame->isEnabled() || form->getTextEditor("start")->isEnabled()
        || form->getTextEditor("end")->isEnabled()) return 34;
    frame->setText("-1");
    form->getButton(TRANS("Inspect"))->onClick();
    if (!form->isCurrentlyModal() || !form->getButton(TRANS("Inspect"))->isEnabled()) return 35;
    kinds->setSelectedItemIndex(0, juce::sendNotificationSync);
    if (frame->isEnabled() || !form->getTextEditor("start")->isEnabled()
        || !form->getTextEditor("end")->isEnabled()) return 36;
    form->getTextEditor("end")->setText(form->getTextEditorContents("start"));
    form->getButton(TRANS("Inspect"))->onClick();
    if (!form->isCurrentlyModal() || !form->getButton(TRANS("Inspect"))->isEnabled()) return 32;
    form->exitModalState(0);
    if (screenshot.isNotEmpty()) {
        clips->setSelectedItemIndex(0, juce::sendNotificationSync);
        auto* range = dynamic_cast<juce::ComboBox*>(view->findChildWithID("velocityTarget"));
        if (!range) return 24;
        range->setSelectedId(2, juce::sendNotificationSync);
        if (!apply->isEnabled()) return 25;
        apply->onClick();
        list->selectRow(1);
        auto pixels = view->createComponentSnapshot(view->getLocalBounds());
        juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile(screenshot));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(pixels, output)) return 8;
    }
    window->exitModalState(0);
    if (!overview->isShowing()) return 9;
    auto* context = dynamic_cast<juce::TextButton*>(overview->getCustomComponent(1));
    if (!context || !context->onClick) return 26;
    context->onClick();
    auto* detailWindow = dynamic_cast<juce::DialogWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!detailWindow) return 27;
    auto* detailView = detailWindow->getContentComponent();
    auto* sections = dynamic_cast<juce::ComboBox*>(detailView->findChildWithID("contextSection"));
    auto* text = dynamic_cast<juce::TextEditor*>(detailView->findChildWithID("contextText"));
    if (!sections || !text || !text->isReadOnly() || !text->getText().contains("Am   [0, 3840)")) return 28;
    for (int i = 0; i < sections->getNumItems(); ++i)
        if (sections->getItemText(i) == TRANS("Melody and lyrics")) sections->setSelectedItemIndex(i, juce::sendNotificationSync);
    if (!text->getText().contains("lite.lyrics")) return 29;
    detailWindow->exitModalState(0);
    return 0;
}

static void checkWindowSearch(juce::Component::SafePointer<juce::AlertWindow> dialog, bool secondSearch,
                            int retries, std::function<void(int)> finished) {
    auto* find = dialog ? dialog->getButton(TRANS("Find notes")) : nullptr;
    auto* rows = dialog ? dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(0)) : nullptr;
    if (!find || !rows || !rows->isReadOnly()) { finished(30); return; }
    if (!find->isEnabled()) {
        if (retries == 0) { finished(31); return; }
        juce::Timer::callAfterDelay(100, [dialog, secondSearch, retries, finished] {
            checkWindowSearch(dialog, secondSearch, retries - 1, finished);
        });
        return;
    }
    const auto text = rows->getText();
    auto* tracks = dialog->getComboBoxComponent("track");
    if (!secondSearch) {
        if (tracks) {
            if (!text.contains("[0, 1920)") || !text.contains("second-out-note") || !text.contains("brush")
                || text.contains("first-out-note") || tracks->getNumItems() != 3) { finished(34); return; }
            tracks->setSelectedItemIndex(2, juce::sendNotificationSync);
            auto* clips = dialog->getComboBoxComponent("clip");
            if (!clips || !clips->isEnabled()) { finished(35); return; }
            clips->setText("fill", juce::sendNotificationSync);
        } else if (!text.contains("[0, 3840)") || !text.contains("3360 - 3840")) { finished(32); return; }
        dialog->getTextEditor("start")->setText(tracks ? "360" : "3600");
        dialog->getTextEditor("end")->setText(tracks ? "600" : "4320");
        find->onClick();
        checkWindowSearch(dialog, true, 450, finished);
        return;
    }
    const auto lines = juce::StringArray::fromLines(text);
    const bool matched = tracks ? lines.size() == 3 && lines[0].contains("[360, 600)") && lines[0].contains("rhythm / fill")
        && lines[1].contains("pickup") && lines[2].contains("brush") && lines[2].contains("50%")
        : lines.size() == 4 && lines[0].contains("[3600, 4320)")
        && lines[1].contains("3360 - 3840") && lines[2].contains("3840 - 4160")
        && lines[2].contains(TRANS("Unspecified")) && lines[3].contains("3840 - 4800");
    dialog->exitModalState(0);
    finished(matched ? 0 : 33);
}

static void checkDurationResult(juce::Component::SafePointer<juce::AlertWindow> dialog, unsigned pass,
                                int retries, std::function<void(int)> finished) {
    auto* check = dialog ? dialog->getButton(TRANS("Compare interval")) : nullptr;
    auto* text = dialog ? dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(1)) : nullptr;
    if (!text || !check) { finished(39); return; }
    if (!check->isEnabled()) {
        if (retries == 0) { finished(40); return; }
        juce::Timer::callAfterDelay(100, [=] { checkDurationResult(dialog, pass, retries - 1, finished); });
        return;
    }
    if (text->getText() != (pass == 0 ? TRANS("Within the offered duration limit.") : TRANS("Exceeds the offered duration limit."))) {
        std::cerr << "Duration check " << pass << ", result [" << text->getText() << "]\n"; finished(41); return;
    }
    if (pass == 0) {
        auto* target = dialog->getComboBoxComponent("target");
        target->setSelectedItemIndex(1, juce::sendNotificationSync);
        if (!target->getText().contains("reversed") || text->getText().isNotEmpty()) { finished(42); return; }
        check->onClick(); // whole B then A visit, 1.44 seconds
        checkDurationResult(dialog, 1, 450, finished);
    } else { dialog->exitModalState(0); finished(0); }
}

static void awaitDialogReport(juce::Component::SafePointer<juce::AlertWindow> dialog, int field, juce::String action,
                                juce::String expected, int retries, std::function<void(bool)> next) {
    auto* button = dialog ? dialog->getButton(action) : nullptr;
    auto* text = dialog ? dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(field)) : nullptr;
    if (!text || !button || retries == 0) { next(false); return; }
    if (!button->isEnabled()) {
        juce::Timer::callAfterDelay(100, [=] { awaitDialogReport(dialog, field, action, expected, retries - 1, next); });
        return;
    }
    if (!text->getText().contains(expected)) std::cerr << "Query result: " << text->getText() << "\n";
    next(text->getText().contains(expected));
}

static void awaitModalButton(juce::String name, int retries, std::function<void(juce::AlertWindow*)> ready,
                             juce::String title = {}) {
    auto* dialog = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (dialog && (title.isEmpty() || dialog->getName() == title) && dialog->getButton(name)
        && dialog->getButton(name)->isEnabled()) { ready(dialog); return; }
    if (retries == 0) { ready(nullptr); return; }
    juce::Timer::callAfterDelay(100, [=] { awaitModalButton(name, retries - 1, ready, title); });
}

static void awaitPackageReadiness(juce::Component::SafePointer<juce::AlertWindow> dialog, int retries, bool external,
                                  bool storedWave, bool rejected,
                                  std::function<void(int)> finished) {
    auto* text = dialog ? dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(0)) : nullptr;
    if (!text || !text->isReadOnly()) { finished(103); return; }
    const auto report = text->getText();
    if (retries > 0 && report == TRANS("Checking OSTFP package...")) {
        juce::Timer::callAfterDelay(100, [=] { awaitPackageReadiness(dialog, retries - 1, external, storedWave, rejected, finished); });
        return;
    }
    const auto* selection = dialog->getComboBoxComponent("external");
    const auto* supply = dialog->getButton(TRANS("Supply local file…"));
    const auto* remove = dialog->getButton(TRANS("Remove supplied file"));
    const auto* saveWave = dialog->getButton(TRANS("Save stored WAV..."));
    const bool validWaveAction = storedWave ? saveWave && saveWave->isEnabled() : !saveWave || !saveWave->isEnabled();
    const bool ready = validWaveAction && (rejected
        ? !selection && !supply && report.contains(TRANS("Read with SDK") + "  /  " + TRANS("Blocked"))
            && report.contains(TRANS("Read score overview") + "  /  " + TRANS("Ready"))
            && report.contains("manifest.json/bindings/1")
        : external
        ? selection && selection->getNumItems() == 2 && supply && supply->isEnabled()
            && remove && !remove->isEnabled()
            && report.contains(TRANS("Read with SDK") + "  /  " + TRANS("Blocked"))
            && report.contains("SDK.UNRESOLVED_RESOURCE")
        : report.contains(TRANS("Read with SDK") + "  /  " + TRANS("Ready"))
            && report.contains(TRANS("Real-time processing") + "  /  " + TRANS("Further checks required")));
    if (!ready) std::cerr << "Package readiness: " << report << "\n";
    if (ready && storedWave) {
        auto* restore = dialog->getButton(TRANS("Check native plug-in restore..."));
        if (!restore || !restore->isEnabled()) { finished(105); return; }
        restore->onClick();
        awaitModalButton(TRANS("No matching plug-in"), 300, [dialog, finished](juce::AlertWindow* check) {
            auto* devices = check ? check->getComboBoxComponent("device") : nullptr;
            const bool available = devices && devices->getText().contains("org.ostf.portable-dsp.gain-preview")
                && check->getTextEditor("format") && check->getTextEditor("pluginId");
            if (!available) { finished(106); return; }
            const auto action = TRANS("No matching plug-in");
            check->getButton(action)->onClick();
            awaitDialogReport(check, 0, action, TRANS("renderer-unavailable"), 300, [=](bool reported) {
                auto* result = dynamic_cast<juce::TextEditor*>(check->getCustomComponent(0));
                const bool policyShown = result && result->getText().contains(TRANS("Saved policy when the plug-in is unavailable"));
                check->exitModalState(0);
                dialog->exitModalState(0);
                finished(reported && policyShown ? 0 : 107);
            });
        }, TRANS("Native plug-in restore check"));
        return;
    }
    dialog->exitModalState(0);
    finished(ready ? 0 : 104);
}

static void chooseCandidateParameter(juce::AlertWindow* job, int index, std::function<void(int)> finished) {
    auto* dialog = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    const auto label = index == 0 ? TRANS("Saved value") + "  0.15" : TRANS("Candidate value") + "  0.8";
    if (!dialog || !dialog->getButton(label)) { finished(61 + index); return; }
    dialog->getButton(label)->triggerClick();
    juce::Timer::callAfterDelay(200, [=] {
        if (index == 0) { chooseCandidateParameter(job, 1, finished); return; }
        awaitDialogReport(job, 3, TRANS("Compare candidate with saved edits"), TRANS("Combined project verified."), 450, [=](bool ok) {
            auto* save = job->getButton(TRANS("Save compared project as..."));
            auto* tools = job->getButton(TRANS("Expression and Portable DSP"));
            if (!ok || !save || !save->isEnabled() || !tools || !tools->isEnabled()) { finished(63); return; }
            tools->onClick();
            awaitModalButton(TRANS("Render a WAV..."), 300, [=](juce::AlertWindow* performance) {
                if (!performance || !performance->getComboBoxComponent("expression")) { finished(70); return; }
                performance->exitModalState(0);
                job->exitModalState(0);
                finished(0);
            });
        });
    });
}

static void checkCandidateStep(juce::AlertWindow* job, const juce::File& root, int step, std::function<void(int)> finished) {
    const juce::StringArray actions{TRANS("Import submission receipt"), TRANS("Verify candidate project"),
                                    TRANS("Import job state"), TRANS("Verify candidate project"), TRANS("Compare candidate with saved edits")};
    const juce::StringArray messages{"job-receipt.json", "job-candidate.json", "job-finished.json", "job-candidate.json", "job-candidate.json"};
    const juce::StringArray expected{"queued", "awaiting-job-state", "succeeded", "0.75 -> 0.8", TRANS("No local edits since submission.")};
    auto* mode = job ? job->getComboBoxComponent("action") : nullptr;
    auto* envelope = job ? dynamic_cast<juce::FilenameComponent*>(job->getCustomComponent(0)) : nullptr;
    auto* archive = job ? dynamic_cast<juce::FilenameComponent*>(job->getCustomComponent(1)) : nullptr;
    auto* edited = job ? dynamic_cast<juce::FilenameComponent*>(job->getCustomComponent(2)) : nullptr;
    if (!mode || !envelope || !archive || !edited) { finished(52); return; }
    constexpr int modes[]{3, 5, 4, 5, 7};
    mode->setSelectedItemIndex(modes[step], juce::sendNotificationSync);
    envelope->setCurrentFile(root.getChildFile("examples/score-interchange").getChildFile(messages[step]), true, juce::sendNotificationSync);
    archive->setCurrentFile(root.getChildFile("tests/fixtures/sdk/12-generation-candidate.ostfp"), true, juce::sendNotificationSync);
    if (step == 4) edited->setCurrentFile(root.getChildFile("tests/fixtures/sdk/10-generative-portable-project.ostfp"),
                                          true, juce::sendNotificationSync);
    auto* run = job->getButton(actions[step]);
    if (!run || !run->isEnabled()) { finished(53); return; }
    run->onClick();
    awaitDialogReport(job, 3, actions[step], expected[step], 450, [=](bool ok) {
        auto* save = job->getButton(step == 4 ? TRANS("Save compared project as...") : TRANS("Save output project..."));
        if (!ok || !save || save->isEnabled() != (step >= 3)) { finished(54 + step); return; }
        auto* place = job->getButton(TRANS("Place MIDI clip..."));
        auto* performance = job->getButton(TRANS("Expression and Portable DSP"));
        if (!place || place->isEnabled() != (step >= 3) || !performance || performance->isEnabled() != (step >= 3)) { finished(67); return; }
        if (step == 3) {
            place->onClick();
            awaitDialogReport(job, 3, actions[step], expected[step], 450, [=](bool ready) {
                auto* picker = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
                auto* clips = picker ? picker->getComboBoxComponent("clip") : nullptr;
                if (!ready || !clips || clips->getNumItems() != 2 || !picker->getButton(TRANS("Place clip"))) { finished(68); return; }
                clips->setSelectedItemIndex(1, juce::dontSendNotification);
                picker->getButton(TRANS("Place clip"))->onClick();
                auto* message = dynamic_cast<juce::TextEditor*>(job->getCustomComponent(3));
                if (!message || message->getText() != TRANS("Placed MIDI clip in the open arrangement.")) { finished(69); return; }
                checkCandidateStep(job, root, step + 1, finished);
            });
        } else if (step < 4) checkCandidateStep(job, root, step + 1, finished);
        else {
            edited->setCurrentFile(root.getChildFile("examples/score-interchange/job-saved-edits.ostfp"), true, juce::sendNotificationSync);
            run->onClick();
            awaitDialogReport(job, 3, actions[step], "energy.main @ 30720", 450, [=](bool conflict) {
                auto* choose = job->getButton(TRANS("Choose parameter values..."));
                if (!conflict || !choose || !choose->isEnabled()) { finished(60); return; }
                choose->onClick();
                chooseCandidateParameter(job, 0, finished);
            });
        }
    });
}

static void checkExpressionPlacement(juce::Component& owner, const juce::File& fixture, const juce::File& python,
                                     std::function<void(int)> finished) {
    const auto path = fixture.getChildFile("03-musical-expression.ostfp");
    juce::FileInputStream input(path);
    auto source = std::make_shared<ostfstudio::SdkScoreInspection>(ostfstudio::inspectSdkPackage(input));
    auto placed = std::make_shared<bool>(false);
    ostfstudio::SdkClipDestination target;
    target.tracks.add("Guitar");
    target.playheadAndEnd = [] { return std::pair<juce::int64, juce::int64>{240, 960}; };
    target.place = [placed](const ostfstudio::SdkScoreInspection& score, size_t track, size_t clip, int dest, juce::int64 tick) {
        const auto json = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(score.scoreBytes.data()),
            int(score.scoreBytes.size())));
        *placed = track == 0 && clip == 0 && dest == 0 && tick == 960
            && int(json["tracks"][0]["clips"][0]["notes"][0]["velocity"]) == 60;
        return *placed ? juce::Result::ok() : juce::Result::fail("Wrong interpreted clip");
    };
    ostfstudio::showSdkPerformanceTools(owner, source, python, path,
        [](std::function<void()> work) { juce::Thread::launch(std::move(work)); }, false, target);
    awaitModalButton(TRANS("Preview note velocity"), 300, [=](juce::AlertWindow* panel) {
        if (!panel) { finished(72); return; }
        auto* place = panel->getButton(TRANS("Place interpreted clip..."));
        if (!place || place->isEnabled()) { finished(73); return; }
        panel->getButton(TRANS("Preview note velocity"))->onClick();
        awaitModalButton(TRANS("Place interpreted clip..."), 300, [=](juce::AlertWindow* verified) {
            if (verified != panel) { finished(74); return; }
            place->onClick();
            auto* picker = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
            auto* clips = picker ? picker->getComboBoxComponent("clip") : nullptr;
            if (!clips || clips->getNumItems() != 1 || !picker->getButton(TRANS("Place clip"))) { finished(75); return; }
            picker->getButton(TRANS("Place clip"))->onClick();
            panel->getComboBoxComponent("velocity")->setSelectedItemIndex(1, juce::sendNotificationSync);
            if (!*placed || place->isEnabled()) { finished(76); return; }
            panel->getButton(TRANS("Preview note velocity"))->onClick();
            awaitModalButton(TRANS("Preview note velocity"), 300, [=](juce::AlertWindow* unresolved) {
                if (unresolved != panel || place->isEnabled()) { finished(77); return; }
                panel->exitModalState(0);
                finished(0);
            });
        });
    });
}

void checkSdkProvider(juce::Component& studio, const juce::File& root, std::function<void(int)> finished) {
    const auto owner = juce::Component::SafePointer(&studio);
    for (auto* child : studio.getChildren())
        if (auto* menu = dynamic_cast<juce::MenuBarComponent*>(child)) {
            const auto settings = menu->getModel()->getMenuForIndex(5, {});
            for (juce::PopupMenu::MenuItemIterator it(settings); it.next();)
                if (it.getItem().text == TRANS("Generation providers...")) {
                    menu->getModel()->menuItemSelected(it.getItem().itemID, 5);
                    break;
                }
        }
    auto* window = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    const auto select = [](juce::AlertWindow* owner, int index, juce::File path) {
        auto* field = owner ? dynamic_cast<juce::FilenameComponent*>(owner->getCustomComponent(index)) : nullptr;
        if (field) field->setCurrentFile(path, true, juce::sendNotificationSync);
        return field != nullptr;
    };
    const auto ex = root.getChildFile("examples/score-interchange");
    if (!select(window, 0, ex.getChildFile("discovery-request.json"))
        || !select(window, 1, ex.getChildFile("discovery-reply.json")) || !window->getButton(TRANS("Inspect files"))) {
        finished(44); return;
    }
    window->getButton(TRANS("Inspect files"))->onClick();
    awaitDialogReport(window, 2, TRANS("Inspect files"), "structured-transform-offer", 450, [=](bool ok) {
        if (!ok || !window->getButton(TRANS("Check a saved Submit"))->isEnabled()) { finished(45); return; }
        window->getButton(TRANS("Check a saved Submit"))->onClick();
        auto* compare = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
        const auto fixture = root.getChildFile("tests/fixtures/sdk");
        if (!select(compare, 0, fixture.getChildFile("10-generative-portable-project.ostfp"))
            || !select(compare, 1, fixture.getChildFile("11-generation-submit.json"))
            || !compare->getTextEditor("member") || !compare->getButton(TRANS("Check offer"))) { finished(46); return; }
        compare->getTextEditor("member")->setText("resources/request.json");
        compare->getButton(TRANS("Check offer"))->onClick();
        awaitDialogReport(compare, 2, TRANS("Check offer"), "/prompt/language", 450, [=](bool verified) {
            auto* open = compare->getButton(TRANS("Open generation job"));
            if (!verified || !open) { finished(47); return; }
            open->onClick();
            auto* job = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
            auto* view = job ? job->getButton(TRANS("View saved job")) : nullptr;
            if (!view || !job->getTextEditor("endpoint")) { finished(48); return; }
            job->getTextEditor("endpoint")->setText("https://example.invalid/" + juce::Uuid().toString());
            view->onClick();
            awaitDialogReport(job, 3, TRANS("View saved job"), "No saved receipt", 450, [=](bool reopened) {
                job->exitModalState(0);
                compare->exitModalState(0);
                window->exitModalState(0);
                if (!reopened || !owner) { finished(49); return; }
                auto workspace = std::make_shared<ostfstudio::AnalysisWorkspace>();
                const juce::File python(juce::SystemStats::getEnvironmentVariable("OSTF_SDK_PYTHON", {}));
                ostfstudio::SdkGenerationJob inputs{fixture.getChildFile("10-generative-portable-project.ostfp"),
                    fixture.getChildFile("11-generation-submit.json"), "resources/request.json", {}};
                ostfstudio::SdkClipDestination destination;
                destination.tracks.add("Guitar");
                destination.playheadAndEnd = [] { return std::make_pair(juce::int64(240), juce::int64(960)); };
                destination.place = [root](const ostfstudio::SdkScoreInspection& source, size_t track, size_t clip, int dest, juce::int64 tick) {
                    if (!source.package || track != 0 || clip != 1 || dest != 0 || tick != 960)
                        return juce::Result::fail("Wrong clip or destination");
                    juce::FileInputStream stream(root.getChildFile("tests/fixtures/ostf52/03-midi-take-comp.ostf"));
                    std::unique_ptr<ostfstudio::OstfpPreview> song;
                    auto status = ostfstudio::readOstfPreview(stream, song);
                    if (status.failed()) return status;
                    juce::MemoryBlock before;
                    return ostfstudio::placeSdkClip(source, track, clip, *song, size_t(dest), song->playbackEndTick(), before);
                };
                ostfstudio::showSdkGenerationJob(*owner, python, [](std::function<void()> work) { juce::Thread::launch(std::move(work)); },
                    inputs, workspace->dir, std::move(destination));
                auto* review = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
                checkCandidateStep(review, root, 0, [workspace, owner, fixture, python, finished](int result) {
                    if (result || !owner) { finished(result ? result : 71); return; }
                    checkExpressionPlacement(*owner.getComponent(), fixture, python, finished);
                });
            });
        });
    });
}

void checkSdkTimeline(const juce::String& screenshot, std::function<void(int)> finished) {
    auto* overview = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (screenshot == "--rejected-ostfp") {
        awaitModalButton(TRANS("Close"), 300, [finished](juce::AlertWindow* dialog) {
            awaitPackageReadiness(dialog, 300, false, false, true, finished);
        }, TRANS("OSTFP readiness"));
        return;
    }
    if (screenshot == "--session-parts") {
        auto* open = overview ? overview->getButton(TRANS("Session parts")) : nullptr;
        if (!open) { finished(82); return; }
        open->onClick();
        awaitModalButton(TRANS("Close"), 300, [finished, owner = juce::Component::SafePointer(overview)](juce::AlertWindow* dialog) {
            auto* visit = dialog ? dialog->getComboBoxComponent("visit") : nullptr;
            auto* people = dialog ? dialog->getComboBoxComponent("participant") : nullptr;
            auto* rows = dialog ? dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(0)) : nullptr;
            if (!visit || !people || !rows || visit->getSelectedItemIndex() != 1 || people->getNumItems() != 4
                || !rows->getText().contains("[720, 1200)") || !rows->getText().contains(TRANS("Silent"))) {
                finished(83); return;
            }
            people->setSelectedItemIndex(2, juce::sendNotificationSync);
            if (people->getText() != "drummer" || !rows->getText().contains("rhythm") || rows->getText().contains("melody")) {
                finished(84); return;
            }
            visit->setSelectedItemIndex(0, juce::sendNotificationSync);
            if (!rows->getText().contains(TRANS("Fixed")) || !rows->getText().contains(TRANS("Plan default"))) {
                finished(84); return;
            }
            people->setSelectedItemIndex(3, juce::sendNotificationSync);
            if (!rows->getText().contains(TRANS("No tracks assigned to this participant.")) || rows->getText().contains("rhythm")) {
                finished(84); return;
            }
            dialog->exitModalState(0);
            auto* audio = owner ? owner->getButton(TRANS("Audio model and comps...")) : nullptr;
            if (!audio) { finished(85); return; }
            audio->onClick();
            awaitModalButton(TRANS("Inspect saved playback"), 300, [finished](juce::AlertWindow* model) {
                auto* selector = model ? model->getComboBoxComponent("visit") : nullptr;
                const bool matched = selector && selector->getText() == "repeat / second";
                if (model) model->exitModalState(0);
                finished(matched ? 0 : 86);
            });
        }, TRANS("Session parts"));
        return;
    }
    if (screenshot == "--audio-note-copy") {
        finished(overview && overview->getButton(TRANS("Align WAV note candidates...")) ? 0 : 101);
        return;
    }
    if (screenshot == "--package-readiness" || screenshot == "--readiness-external-assets" || screenshot == "--readiness-stored-wave") {
        auto* open = overview ? overview->getButton(TRANS("Check OSTFP readiness...")) : nullptr;
        if (!open) { finished(102); return; }
        open->onClick();
        awaitModalButton(TRANS("Close"), 300, [finished, screenshot](juce::AlertWindow* dialog) {
            awaitPackageReadiness(dialog, 300, screenshot == "--readiness-external-assets",
                                  screenshot == "--readiness-stored-wave", false, finished);
        }, TRANS("OSTFP readiness"));
        return;
    }
    if (screenshot == "--dsp-sidechain") {
        auto* open = overview ? overview->getButton(TRANS("Expression and Portable DSP")) : nullptr;
        if (!open) { finished(98); return; }
        open->onClick();
        awaitModalButton(TRANS("Render a WAV..."), 300, [finished](juce::AlertWindow* dialog) {
            auto* graph = dialog ? dialog->getComboBoxComponent("dsp") : nullptr;
            auto* detector = dialog ? dialog->getComboBoxComponent("detector") : nullptr;
            if (!graph || graph->getNumItems() != 3 || !detector) { finished(99); return; }
            const bool required = !detector->isEnabled() && detector->getSelectedItemIndex() == 1;
            graph->setSelectedItemIndex(1, juce::sendNotificationSync);
            const bool optional = detector->isEnabled() && detector->getSelectedItemIndex() == 0;
            graph->setSelectedItemIndex(2, juce::sendNotificationSync);
            const bool plain = !detector->isEnabled() && detector->getSelectedItemIndex() == 0;
            dialog->exitModalState(0);
            finished(required && optional && plain ? 0 : 100);
        });
        return;
    }
    if (screenshot == "--dsp-fallback") {
        auto* open = overview ? overview->getButton(TRANS("Expression and Portable DSP")) : nullptr;
        if (!open) { finished(80); return; }
        open->onClick();
        awaitModalButton(TRANS("Compare stored WAV..."), 300, [finished](juce::AlertWindow* dialog) {
            auto* choices = dialog ? dialog->getComboBoxComponent("fallback") : nullptr;
            const bool found = choices && choices->getText().startsWith("retained-alternative")
                               && dialog->getButton(TRANS("Save stored WAV..."));
            if (dialog) dialog->exitModalState(0);
            finished(found ? 0 : 81);
        });
        return;
    }
    if (screenshot == "--external-asset") {
        auto* open = overview ? overview->getButton(TRANS("Verify project resources...")) : nullptr;
        if (!open) { finished(78); return; }
        open->onClick();
        awaitModalButton(TRANS("Check local file..."), 300, [finished](juce::AlertWindow* resources) {
            auto* assets = resources ? resources->getComboBoxComponent("external") : nullptr;
            const bool found = assets && assets->getNumItems() == 1 && assets->getText().startsWith("reference.wav");
            if (resources) resources->exitModalState(0);
            finished(found ? 0 : 79);
        });
        return;
    }
    if (screenshot == "--duration-offer" || screenshot.endsWith(".offer.json")) {
        const auto offer = screenshot == "--duration-offer"
            ? juce::SystemStats::getEnvironmentVariable("OSTF_TEST_DURATION_OFFER", {}) : screenshot;
        if (!juce::File::isAbsolutePath(offer) || !juce::File(offer).existsAsFile()) {
            std::cerr << "Missing duration Offer fixture: " << offer << '\n';
            finished(38);
            return;
        }
        awaitModalButton(TRANS("Check duration limit"), 100, [offer, finished](juce::AlertWindow* owner) {
            if (!owner) {
                auto* current = juce::Component::getCurrentlyModalComponent();
                std::cerr << "Expected duration action in score overview, modal: "
                          << (current ? current->getName() : juce::String("none")) << '\n';
                finished(37);
                return;
            }
            owner->getButton(TRANS("Check duration limit"))->onClick();
            awaitModalButton(TRANS("Compare interval"), 100, [offer, finished](juce::AlertWindow* dialog) {
                auto* file = dialog ? dynamic_cast<juce::FilenameComponent*>(dialog->getCustomComponent(0)) : nullptr;
                if (!file) { finished(38); return; }
                file->setCurrentFile(juce::File(offer), true, juce::sendNotificationSync);
                dialog->getTextEditor("start")->setText("480", false);
                dialog->getTextEditor("end")->setText("1440", false);
                dialog->getButton(TRANS("Compare interval"))->onClick();
                checkDurationResult(dialog, 0, 450, finished);
            });
        });
        return;
    }
    const bool perTrack = screenshot == "--visit-part-window";
    const bool visits = perTrack || screenshot == "--visit-note-window";
    const bool expectCore = visits || screenshot == "--core-note-window";
    auto* search = overview ? overview->getButton(expectCore ? TRANS("Find Core notes") : TRANS("Find Lite notes")) : nullptr;
    if (!search) { finished(expectCore ? 36 : checkCoreTimeline(screenshot)); return; }
    search->onClick();
    auto* dialog = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (visits) {
        awaitDialogReport(dialog, 0, TRANS("Find notes"), "second-out-note", 450, [=](bool ready) {
            auto* axis = ready ? dialog->getComboBoxComponent("axis") : nullptr;
            if (!axis || axis->getNumItems() != 2) { finished(48); return; }
            axis->setSelectedItemIndex(1, juce::sendNotificationSync);
            if (!axis->getText().contains("repeat") || dialog->getComboBoxComponent("track")->isEnabled()) { finished(49); return; }
            dialog->getTextEditor("end")->setText("1200");
            dialog->getButton(TRANS("Find notes"))->onClick();
            auto* rows = dynamic_cast<juce::TextEditor*>(dialog->getCustomComponent(0));
            awaitDialogReport(dialog, 0, TRANS("Find notes"), "second  960 - 1200", 450, [=](bool ok) {
                const auto text = rows->getText();
                const bool matched = ok && text.contains("first  240 - 720") && text.contains("first-out-note")
                    && (!perTrack || (text.contains(TRANS("Matching notes") + "  4 ") && text.contains("pickup") && text.contains("hit")));
                axis->setSelectedItemIndex(0, juce::sendNotificationSync);
                const bool cleared = rows->getText().isEmpty() && dialog->getComboBoxComponent("track")->isEnabled();
                dialog->exitModalState(0);
                finished(matched && cleared ? 0 : 51);
            });
        });
        return;
    }
    checkWindowSearch(dialog, false, 450, std::move(finished));
}
