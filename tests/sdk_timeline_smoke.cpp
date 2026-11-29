#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/SdkCopyTool.h"
#include <juce_cryptography/juce_cryptography.h>
#include <iostream>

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
        if (score.hasProperty("takeGroups")) {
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
        if (velocities.empty()) proposals.front().newNoteIds.clear();
        else velocities.back().comp = "compA";
        result = saveSdkEditedCopy(destination, input, doc, sdkScoreTitle(doc), velocities,
                                   destination.hasFileExtension("ostfp"), python, proposals);
        return result.failed() && juce::SHA256(destination) == digest ? 0 : 5;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 6; }
}

int checkSdkTimeline(const juce::String& screenshot) {
    auto* overview = dynamic_cast<juce::AlertWindow*>(juce::Component::getCurrentlyModalComponent());
    if (!overview || overview->getNumCustomComponents() == 0) return 1;
    bool hasCopy = false;
    for (int i = 0; i < overview->getNumButtons(); ++i)
        if (overview->getButton(i)->getButtonText() == TRANS("Save score copy...")) hasCopy = true;
    if (overview->getTextEditorContents("copyTitle").isEmpty() || !hasCopy) return 11;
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
    if (screenshot.isNotEmpty()) {
        clips->setSelectedItemIndex(0, juce::sendNotificationSync);
        list->selectRow(1);
        auto pixels = view->createComponentSnapshot(view->getLocalBounds());
        juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile(screenshot));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(pixels, output)) return 8;
    }
    window->exitModalState(0);
    return overview->isShowing() ? 0 : 9;
}
