#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio::hardware {
using Rect = juce::Rectangle<float>;
using Colour = juce::Colour;

inline void enamel(juce::Graphics& g, Rect r, Colour top, Colour bottom, float radius) {
    g.setGradientFill(juce::ColourGradient(top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, radius);
}

inline void screw(juce::Graphics& g, float x, float y) {
    const Rect r(x - 3.f, y - 3.f, 6.f, 6.f);
    enamel(g, r.expanded(1), Colour(0xff15181b), Colour(0xff687277), 4);
    enamel(g, r, Colour(0xffa4acaa), Colour(0xff414c50), 3);
    g.setColour(Colour(0xff262d2f));
    g.drawLine(x - 1.5f, y + 1, x + 1.5f, y - 1, 1.2f);
}

inline void rackFace(juce::Graphics& g, Rect r, Colour face) {
    enamel(g, r, face.brighter(.13f), face.darker(.34f), 4);
    const float ear = 13.f;
    for (float x : {r.getX(), r.getRight() - ear}) {
        enamel(g, {x, r.getY(), ear, r.getHeight()}, Colour(0xff596064), Colour(0xff303638), 2);
        screw(g, x + ear * .5f, r.getY() + 8);
        screw(g, x + ear * .5f, r.getBottom() - 8);
    }
    g.setColour(juce::Colours::white.withAlpha(.16f));
    g.drawHorizontalLine(juce::roundToInt(r.getY()+1), r.getX()+ear, r.getRight()-ear);
}

inline void legend(juce::Graphics& g, juce::String text, Rect r, Colour ink, float size,
                   juce::Justification align = juce::Justification::centredLeft) {
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)).withExtraKerningFactor(.06f));
    g.drawText(text, r, align);
}

inline void wordmark(juce::Graphics& g, float x, float y, Colour ink) {
    g.setColour(ink);
    for (int i = 0; i < 5; ++i) {
        constexpr float heights[]{7, 13, 18, 11, 6};
        g.fillRoundedRectangle(x + 3.6f*i, y - heights[i]*.5f, 2.2f, heights[i], 1.f);
    }
    legend(g, "OSTF STUDIO", {x + 24, y - 10, 110, 20}, ink, 12);
}
}
