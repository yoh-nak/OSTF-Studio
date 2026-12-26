#pragma once
#include "ConsoleLookAndFeel.h"

namespace ostfstudio::console {
struct ToolPalette {
    explicit ToolPalette(const Finish& finish)
        : background(finish.background), panel(finish.panel), accent(finish.accent),
          surface(background.interpolatedWith(panel,.38f)),
          control(background.interpolatedWith(panel,.66f)),
          input(background.interpolatedWith(panel,.21f)),
          outline(panel.brighter(.32f)),
          selected(control.interpolatedWith(accent,.24f)) {}

    juce::Colour background, panel, accent, surface, control, input, outline, selected;
};

class ToolControlLookAndFeel : public LookAndFeel {
public:
    explicit ToolControlLookAndFeel(const Finish& finish = finishes[0]) : LookAndFeel(finish), palette(finish) {
        setFinish(finish);
    }

    void setFinish(const Finish& finish) {
        LookAndFeel::setFinish(finish);
        palette = ToolPalette(finish);
        setColour(juce::TextButton::buttonColourId,palette.control);
        setColour(juce::TextButton::buttonOnColourId,palette.selected);
        setColour(juce::TextButton::textColourOffId,controlText);
        setColour(juce::TextButton::textColourOnId,controlText);
        setColour(juce::ToggleButton::textColourId,controlText);
        setColour(juce::ToggleButton::tickColourId,palette.accent);
        setColour(juce::ComboBox::backgroundColourId,palette.control);
        setColour(juce::ComboBox::outlineColourId,palette.outline);
        setColour(juce::PopupMenu::backgroundColourId,palette.surface);
        setColour(juce::PopupMenu::highlightedBackgroundColourId,palette.selected);
        setColour(juce::TextEditor::backgroundColourId,palette.input);
        setColour(juce::TextEditor::textColourId,controlText);
        setColour(juce::TextEditor::outlineColourId,palette.outline);
        setColour(juce::TextEditor::focusedOutlineColourId,palette.accent);
        setColour(juce::TextEditor::highlightColourId,palette.selected);
        setColour(juce::TextEditor::highlightedTextColourId,controlText);
        setColour(juce::CaretComponent::caretColourId,palette.accent);
        setColour(juce::Label::textColourId,controlText);
        setColour(juce::ListBox::backgroundColourId,palette.input);
        setColour(juce::Slider::textBoxBackgroundColourId,palette.input);
        setColour(juce::Slider::textBoxOutlineColourId,palette.outline);
        setColour(juce::Slider::textBoxTextColourId,controlText);
    }

    void drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour& colour,
                              bool hover,bool pressed) override {
        const bool active = button.getToggleState();
        const auto base = button.isColourSpecified(active ? juce::TextButton::buttonOnColourId
                                                          : juce::TextButton::buttonColourId)
                            ? colour : active ? palette.selected : palette.control;
        drawSurface(g,button.getLocalBounds().toFloat(),base,active,hover,pressed,
                    button.hasKeyboardFocus(false),button.isEnabled());
    }

    void drawComboBox(juce::Graphics& g,int width,int height,bool pressed,
                      int,int,int,int,juce::ComboBox& box) override {
        const bool active = box.isPopupActive();
        drawSurface(g,{0.f,0.f,float(width),float(height)},active ? palette.selected : palette.control,
                    active,box.isMouseOver(),pressed,box.hasKeyboardFocus(true),box.isEnabled());
        const auto x = float(width) - 15.f, y = height * .5f;
        juce::Path caret;
        caret.startNewSubPath(x-4.f,y-2.f);
        caret.lineTo(x,y+2.f);
        caret.lineTo(x+4.f,y-2.f);
        g.setColour(palette.accent.withMultipliedAlpha(box.isEnabled() ? 1.f : .45f));
        g.strokePath(caret,juce::PathStrokeType(1.4f));
    }

    void fillTextEditorBackground(juce::Graphics& g,int width,int height,juce::TextEditor& editor) override {
        g.setColour(editor.findColour(juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle(1.f,1.f,float(width)-2.f,float(height)-2.f,radius);
    }

    void drawTextEditorOutline(juce::Graphics& g,int width,int height,juce::TextEditor& editor) override {
        const auto colour = editor.findColour(editor.hasKeyboardFocus(true) && !editor.isReadOnly()
            ? juce::TextEditor::focusedOutlineColourId : juce::TextEditor::outlineColourId);
        g.setColour(colour.withMultipliedAlpha(editor.isEnabled() ? 1.f : .55f));
        g.drawRoundedRectangle(.7f,.7f,float(width)-1.4f,float(height)-1.4f,radius,1.f);
    }

private:
    static constexpr float radius = 5.f;
    void drawSurface(juce::Graphics& g,juce::Rectangle<float> frame,juce::Colour fill,
                     bool active,bool hover,bool pressed,bool focus,bool enabled) const {
        const auto body = frame.reduced(1.f);
        if (body.isEmpty()) return;
        if (!enabled) g.beginTransparencyLayer(.45f);
        if (hover && !active && enabled) fill = fill.interpolatedWith(palette.accent,.11f);
        g.setColour(juce::Colours::black.withAlpha(.43f));
        g.fillRoundedRectangle(body.translated(0.f,1.f),radius);
        g.setGradientFill({fill.brighter(pressed ? .02f : .12f),0.f,body.getY(),
                           fill.darker(pressed ? .18f : .10f),0.f,body.getBottom(),false});
        g.fillRoundedRectangle(body,radius);
        g.setColour(focus || active ? palette.accent : palette.outline);
        g.drawRoundedRectangle(body.reduced(.4f),radius,.9f);
        if (!enabled) g.endTransparencyLayer();
    }

    ToolPalette palette;
};
}
