#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class MidiVelocityMeter final : public juce::Component, private juce::Timer {
public:
    MidiVelocityMeter() {
        setInterceptsMouseClicks(false, false);
        setTitle(TRANS("Velocity"));
    }

    int velocity() const noexcept { return value_; }

    void strike(int velocity) {
        if (velocity <= 0) return;
        value_ = juce::jmin(127, velocity);
        attack_ = juce::Time::getMillisecondCounterHiRes();
        opacity_ = 1.f;
        startTimerHz(24);
        repaint();
    }

    void clear() {
        stopTimer();
        value_ = 0;
        opacity_ = 0.f;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto area = getLocalBounds().reduced(2, 1);
        if (area.isEmpty()) return;
        g.setColour(juce::Colour(0xff121b1f));
        g.fillRoundedRectangle(area.toFloat(), 3.f);
        g.setFont(juce::FontOptions(11.f, juce::Font::bold));
        g.setColour(juce::Colour(0xffb4d7db));
        if (area.getWidth() >= 91)
            g.drawText("VEL", area.removeFromLeft(30), juce::Justification::centred);
        if (area.getWidth() >= 55)
            g.drawText(juce::String(value_), area.removeFromRight(29), juce::Justification::centred);
        auto bar = area.reduced(3, 1).toFloat();
        if (bar.isEmpty()) return;
        bar = bar.withSizeKeepingCentre(bar.getWidth(), juce::jmin(12.f,bar.getHeight()));
        g.setColour(juce::Colour(0xff2c4148));
        g.fillRect(bar);
        if (value_ > 0) {
            juce::ColourGradient ramp(juce::Colour(0xff49d6c2),bar.getX(),0,
                                      juce::Colour(0xffffb951),bar.getRight(),0,false);
            ramp.addColour(.76,juce::Colour(0xff90ecd0));
            ramp.multiplyOpacity(opacity_);
            g.setGradientFill(ramp);
            g.fillRect(bar.withWidth(bar.getWidth() * float(value_) / 127.f));
        }
        g.setColour(juce::Colour(0xff121b1f));
        for (int i=1; i<8; ++i)
            g.fillRect(bar.getX()+bar.getWidth()*float(i)/8.f,bar.getY(),1.f,bar.getHeight());
    }

private:
    void timerCallback() override {
        const auto elapsed = juce::Time::getMillisecondCounterHiRes() - attack_;
        if (elapsed >= 600.) { clear(); return; }
        if (elapsed < 200.) return;
        opacity_ = float((600.-elapsed)/400.);
        repaint();
    }
    double attack_ = 0.;
    int value_ = 0;
    float opacity_ = 0.f;
};
