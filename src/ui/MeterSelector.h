#pragma once
#include "ui/AnalyzerViews.h"

class MeterSelector final : public juce::Component {
public:
    using Mode=ostfstudio::console::ChannelAnalyzer;
    MeterSelector() {
        for (auto* button : {&vu,&spectrum,&history}) {
            addAndMakeVisible(button);
            button->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff23675e));
            button->onClick=[this,button] {
                setMode(button==&vu ? Mode::vu : button==&spectrum ? Mode::spectrum : Mode::spectrogram);
                if (onChange) onChange(mode);
            };
        }
        vu.setConnectedEdges(juce::Button::ConnectedOnRight);
        spectrum.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        history.setConnectedEdges(juce::Button::ConnectedOnLeft);
        history.setTooltip(TRANS("Spectrogram: newest frequencies at the bottom"));
        setMode(Mode::spectrum);
    }
    Mode selected() const { return mode; }
    bool needsBands() const { return mode!=Mode::vu; }
    void setMode(Mode selected) {
        mode=selected;
        vu.setToggleState(mode==Mode::vu,juce::dontSendNotification);
        spectrum.setToggleState(mode==Mode::spectrum,juce::dontSendNotification);
        history.setToggleState(mode==Mode::spectrogram,juce::dontSendNotification);
    }
    void resized() override {
        auto area=getLocalBounds();
        vu.setBounds(area.removeFromLeft(area.getWidth()/5));
        spectrum.setBounds(area.removeFromLeft(area.getWidth()/2));
        history.setBounds(area);
    }
    std::function<void(Mode)> onChange;
private:
    Mode mode=Mode::spectrum;
    juce::TextButton vu{"VU"},spectrum{TRANS("Spectrum")},history{TRANS("Spectrogram")};
};
