#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
inline void drawAiMark(juce::Graphics& g, juce::Rectangle<float> bounds) {
    const auto star = [&](float x, float y, float r) {
        juce::Path path;
        path.startNewSubPath(x,y-r);
        path.quadraticTo(x+r*.25f,y-r*.25f,x+r,y);
        path.quadraticTo(x+r*.25f,y+r*.25f,x,y+r);
        path.quadraticTo(x-r*.25f,y+r*.25f,x-r,y);
        path.quadraticTo(x-r*.25f,y-r*.25f,x,y-r);
        g.fillPath(path);
    };
    const auto centre = bounds.getCentre();
    const auto size = std::min(bounds.getWidth(),bounds.getHeight());
    star(centre.x-size*.09f,centre.y+size*.08f,size*.34f);
    star(centre.x+size*.28f,centre.y-size*.24f,size*.16f);
}

class AiGenerationButton final : public juce::TextButton {
public:
    using TextButton::TextButton;
    void paintButton(juce::Graphics& g, bool hover, bool down) override {
        const auto box = getLocalBounds().toFloat().reduced(1);
        const auto base = juce::Colour(0xff285451);
        g.setOpacity(isEnabled() ? 1.f : .53f);
        g.setColour(down ? base.darker(.17f) : hover ? base.brighter(.17f) : base);
        g.fillRoundedRectangle(box,5.f);
        g.setColour(hasKeyboardFocus(false) ? juce::Colour(0xffadefe3) : juce::Colour(0xff649b94));
        g.drawRoundedRectangle(box.reduced(.5f),5.f,1.f);
        auto content = getLocalBounds().reduced(8,1);
        g.setColour(juce::Colour(0xffdef7f2));
        drawAiMark(g,content.removeFromLeft(19).toFloat().reduced(1.f));
        g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        g.drawFittedText(getButtonText(),content.withTrimmedLeft(4),juce::Justification::centredLeft,1,.76f);
    }
};

class AiGenerationOverlay final : public juce::Component {
public:
    AiGenerationOverlay() {
        indicator.setPercentageDisplay(false);
        setWantsKeyboardFocus(true);
        addAndMakeVisible(indicator);
    }

    void show(const juce::String& operation, const juce::String& providerCaption = TRANS("AI generation")) {
        action = operation;
        provider = providerCaption;
        setTitle(action);
        setVisible(true);
        toFront(false);
        if (isShowing()) grabKeyboardFocus();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::black.withAlpha(.68f));
        const auto bounds = card();
        g.setColour(juce::Colour(0xff23373d));
        g.fillRoundedRectangle(bounds.toFloat(),9.f);
        g.setColour(juce::Colour(0xff6a9a95));
        g.drawRoundedRectangle(bounds.toFloat().reduced(.5f),9.f,1.f);
        auto text = bounds.reduced(18,12);
        auto heading = text.removeFromTop(26);
        g.setColour(juce::Colour(0xffa8e3d7));
        drawAiMark(g,heading.removeFromLeft(28).toFloat());
        g.setFont(juce::FontOptions(16.f,juce::Font::bold));
        g.drawText(provider,heading,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xfff0f6f6));
        g.setFont(juce::FontOptions(14.f));
        g.drawFittedText(action,text.removeFromTop(28),juce::Justification::centredLeft,2);
    }

    void resized() override { indicator.setBounds(card().reduced(20,13).removeFromBottom(8)); }

private:
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre(juce::jlimit(0,470,getWidth()-16),108); }
    juce::String action, provider;
    double progress = -1.;
    juce::ProgressBar indicator{progress};
};
}
