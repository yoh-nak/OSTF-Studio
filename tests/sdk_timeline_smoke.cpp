#include <juce_gui_basics/juce_gui_basics.h>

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
    if (!list || !clips || !rate || !frames || !list->getModel() || list->getModel()->getNumRows() != 7) return 4;
    clips->setSelectedItemIndex(2, juce::sendNotificationSync);
    if (list->getModel()->getNumRows() != 3 || list->getSelectedRow() != 0) return 5;
    list->selectRow(1);
    if (!list->getModel()->getNameForRow(1).contains("77") || !frames->getText().contains("720000 - 765000")) return 6;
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
