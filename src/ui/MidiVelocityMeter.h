#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class MidiVelocityMeter final : public juce::Component, private juce::Timer {
public:
    MidiVelocityMeter() {
        setInterceptsMouseClicks(false, false);
        setTitle(TRANS("MIDI note-on velocity"));
    }

    void strike(int velocity) {
        if (velocity <= 0) return;
        value_ = juce::jmin(127, velocity);
        startTimer(550);
        repaint();
    }

    int velocity() const { return value_; }

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().reduced(2, 1);
        const auto bar = bounds.removeFromBottom(juce::jmin(4, bounds.getHeight()));
        g.setColour(juce::Colour(0xff152329));
        g.fillRect(bar);
        g.setColour(juce::Colour(0xff71d6c6));
        if (value_) g.fillRect(bar.withWidth(juce::jmax(1, bar.getWidth() * value_ / 127)));
        g.setFont(juce::FontOptions(10.f));
        g.drawFittedText(value_ ? juce::String(value_) : juce::String("VEL"), bounds,
                         juce::Justification::centred, 1);
    }

private:
    void timerCallback() override {
        stopTimer();
        value_ = 0;
        repaint();
    }
    int value_ = 0;
};
