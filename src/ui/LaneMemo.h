#pragma once
#include "ui/ConsoleDisplay.h"

class LaneMemoEditor : public juce::TextEditor {
public:
    LaneMemoEditor(const juce::String& title, const juce::String& placeholder) {
        setTitle(title);
        setMultiLine(true, true);
        setReturnKeyStartsNewLine(true);
        setTextToShowWhenEmpty(placeholder, juce::Colour(0xff839a98));
        setColour(textColourId, ostfstudio::console::lcdInk);
        for (auto id : {backgroundColourId, outlineColourId, focusedOutlineColourId, shadowColourId})
            setColour(id, juce::Colours::transparentBlack);
    }

    void paint(juce::Graphics& g) override {
        ostfstudio::console::drawLcd(g, getLocalBounds());
        juce::TextEditor::paint(g);
    }

    void replaceCharacterUndoably(int index, const juce::String& value) {
        const auto selection = getHighlightedRegion();
        newTransaction();
        setHighlightedRegion({index, index + 1});
        juce::TextEditor::insertTextAtCaret(value);
        setHighlightedRegion(selection);
        newTransaction();
    }
};
