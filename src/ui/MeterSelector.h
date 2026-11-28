#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class MeterSelector final : public juce::Component {
public:
    MeterSelector() {
        vu.setConnectedEdges(juce::Button::ConnectedOnRight);
        spectrum.setConnectedEdges(juce::Button::ConnectedOnLeft);
        for (auto* button : {&vu, &spectrum}) {
            addAndMakeVisible(button);
            button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff23675e));
            button->onClick = [this, button] {
                setSpectrum(button == &spectrum);
                if (onChange) onChange(isSpectrum());
            };
        }
        setSpectrum(false);
    }
    bool isSpectrum() const { return spectrum.getToggleState(); }
    void setSpectrum(bool enabled) {
        vu.setToggleState(!enabled, juce::dontSendNotification);
        spectrum.setToggleState(enabled, juce::dontSendNotification);
    }
    void resized() override {
        auto area = getLocalBounds();
        vu.setBounds(area.removeFromLeft(area.getWidth()/3));
        spectrum.setBounds(area);
    }
    std::function<void(bool)> onChange;
private:
    juce::TextButton vu{"VU"}, spectrum{TRANS("Spectrum")};
};
