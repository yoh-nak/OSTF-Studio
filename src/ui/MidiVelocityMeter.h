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
        auto bounds = getLocalBounds().reduced(1, 1);
        g.setColour(juce::Colour(0xff142128));
        g.fillRoundedRectangle(bounds.toFloat(), 3);
        bounds.reduce(3, 1);
        auto bar = bounds.removeFromBottom(juce::jlimit(4, 9, bounds.getHeight()*2/5));
        g.setColour(juce::Colour(0xff344950));
        g.fillRect(bar);
        if (value_) {
            const auto end = juce::jmax(1, juce::roundToInt(bar.getWidth()*value_/127.f));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff59d5bc),float(bar.getX()),0,
                juce::Colour(0xffffcb7c),float(bar.getRight()),0,false));
            g.fillRect(bar.withWidth(end));
        }
        g.setColour(juce::Colour(0xff16262d));
        for (int i = 1; i < 8 && bar.getWidth() >= 44; ++i)
            g.fillRect(bar.getX()+i*bar.getWidth()/8, bar.getY(), 1, bar.getHeight());
        g.setColour(juce::Colour(0xffc6e7df));
        g.setFont(juce::FontOptions(10.f,juce::Font::bold));
        if (bounds.getWidth() >= 37 || !value_)
            g.drawText("VEL",bounds,juce::Justification::centredLeft);
        if (value_)
            g.drawText(juce::String(value_),bounds,juce::Justification::centredRight);
    }

private:
    void timerCallback() override {
        stopTimer();
        value_ = 0;
        repaint();
    }
    int value_ = 0;
};
