#pragma once
#include "ui/LaneMemo.h"

class PromptGuide final : public juce::Component, private juce::Timer {
public:
    LaneMemoEditor memo{TRANS("Project notes"), TRANS("Write arrangement or recording notes here...")};

    PromptGuide() {
        addAndMakeVisible(memo);
        addAndMakeVisible(switchPage_);
        switchPage_.onClick = [this] { showNotes(!notesVisible_); };
        showNotes(true);
        setTitle(TRANS("Prompt guide"));
        addAndMakeVisible(heading_);
        heading_.setText(TRANS("Prompt guide"), juce::dontSendNotification);
        heading_.setFont(juce::FontOptions(14.f, juce::Font::bold));
        heading_.setColour(juce::Label::textColourId, ostfstudio::console::lcdInk);
        addChildComponent(examples_);
        examples_.setTitle(TRANS("Example prompts"));
        examples_.setMultiLine(true);
        examples_.setReadOnly(true);
        examples_.setCaretVisible(false);
        examples_.setFont(juce::FontOptions(14.f));
        examples_.setColour(juce::TextEditor::textColourId, ostfstudio::console::lcdInk);
        examples_.setIndents(0, 0);
        examples_.setBorder({});
        for (auto colour : {juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId,
                            juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId})
            examples_.setColour(colour, juce::Colours::transparentBlack);
        for (auto* button : {&previous_, &next_}) {
            addAndMakeVisible(*button);
            button->setTitle(button == &previous_ ? TRANS("Previous example") : TRANS("Next example"));
            button->setTooltip(button->getTitle());
        }
        previous_.onClick = [this] { showNotes(false); advance(-1); };
        next_.onClick = [this] { showNotes(false); advance(1); };
        heading_.setInterceptsMouseClicks(false, false);
    }

    void setToolButton(juce::Button& button) {
        tool_=&button; addAndMakeVisible(button); resized();
    }
    void setExamples(const juce::String& mode, const juce::String& first, const juce::String& second, const juce::String& third) {
        mode_ = mode;
        showNotes(notesVisible_);
        prompts_ = juce::StringArray{first, second, third};
        index_ = 0;
        showCurrent();
    }

    void visibilityChanged() override {
        restartCountdown();
    }

    void parentHierarchyChanged() override {
        restartCountdown();
    }

    void paint(juce::Graphics& g) override {
        ostfstudio::console::drawLcd(g, getLocalBounds());
    }

    void resized() override {
        auto area = getLocalBounds().reduced(9, 4);
        const bool compact = area.getWidth() < 190;
        auto heading = area.removeFromTop(22);
        auto navigation = compact ? area.removeFromBottom(20) : heading.removeFromRight(tool_?82:56);
        next_.setBounds(navigation.removeFromRight(26));
        previous_.setBounds(navigation.removeFromRight(26));
        if (tool_) tool_->setBounds(navigation.removeFromRight(26));
        switchPage_.setBounds(heading.removeFromRight(std::min(110, heading.getWidth()/2)));
        heading_.setBounds(heading);
        memo.setBounds(area);
        examples_.setBounds(area.reduced(5, 2));
    }

private:
    juce::TextButton switchPage_;
    juce::String mode_;
    bool notesVisible_ = true;
    void showNotes(bool visible) {
        notesVisible_ = visible;
        heading_.setText(visible ? TRANS("Project notes") : TRANS("Prompt guide") + "  /  " + mode_, juce::dontSendNotification);
        switchPage_.setButtonText(visible ? TRANS("Prompt guide") : TRANS("Project notes"));
        memo.setVisible(visible);
        examples_.setVisible(!visible);
    }
    void restartCountdown() {
        if (isVisible() && prompts_.size() > 1) startTimer(15000);
        else stopTimer();
    }
    void showCurrent() {
        examples_.setText(prompts_[index_], false);
        examples_.setCaretPosition(0);
        restartCountdown();
    }
    void advance(int direction) {
        if (prompts_.isEmpty()) return;
        index_ = (index_ + direction + prompts_.size()) % prompts_.size();
        showCurrent();
    }
    void timerCallback() override {
        if (!isShowing() || notesVisible_) return;
        if (examples_.getHighlightedRegion().isEmpty()) advance(1);
    }
    juce::Component::SafePointer<juce::Button> tool_;
    juce::StringArray prompts_;
    int index_ = 0;
    juce::TextButton previous_ {juce::String::charToString(0x2039)}, next_ {juce::String::charToString(0x203a)};
    juce::Label heading_;
    juce::TextEditor examples_;
};
