#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio::rack {
using Rect = juce::Rectangle<float>;

inline void metal(juce::Graphics& g, Rect r, juce::Colour top, juce::Colour bottom) {
    juce::ColourGradient finish(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false);
    finish.addColour(.16, top.brighter(.06f));
    finish.addColour(.52, top.interpolatedWith(bottom,.72f));
    g.setGradientFill(finish);
    g.fillRect(r);
    g.setColour(juce::Colours::white.withAlpha(.023f));
    for (int y=int(r.getY())+1; y<r.getBottom(); y+=3)
        g.drawHorizontalLine(y,r.getX(),r.getRight());
}

inline void screw(juce::Graphics& g, float x, float y) {
    g.setColour(juce::Colour(0xff111517));
    g.fillEllipse(x-3.8f,y-3.8f,7.6f,7.6f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff868989),x-2,y-2,
                                           juce::Colour(0xff383d3e),x+2,y+2,false));
    g.fillEllipse(x-2.8f,y-2.8f,5.6f,5.6f);
    g.setColour(juce::Colour(0xff191d20));
    g.drawLine(x-1.6f,y+1.1f,x+1.6f,y-1.1f,1.1f);
}

inline void glass(juce::Graphics& g, Rect r, juce::Colour tint) {
    g.setColour(juce::Colour(0xff080c0f));
    g.fillRoundedRectangle(r,5.f);
    auto window=r.reduced(2);
    juce::ColourGradient coating(juce::Colour(0xff18252c).interpolatedWith(tint,.055f),window.getX(),window.getY(),
                                 juce::Colour(0xff091117),window.getRight(),window.getBottom(),false);
    coating.addColour(.42,juce::Colour(0xff101c22));
    g.setGradientFill(coating);
    g.fillRoundedRectangle(window,4.f);
    g.setColour(tint.withAlpha(.26f));
    g.drawRoundedRectangle(r.reduced(.6f),5.f,1.f);
}

inline void phosphor(juce::Graphics& g, const juce::Path& path, juce::Colour ink) {
    g.setColour(ink.withAlpha(.08f));
    g.strokePath(path,juce::PathStrokeType(6.f,juce::PathStrokeType::curved));
    g.setColour(ink.withAlpha(.23f));
    g.strokePath(path,juce::PathStrokeType(3.f,juce::PathStrokeType::curved));
    g.setColour(ink);
    g.strokePath(path,juce::PathStrokeType(1.45f,juce::PathStrokeType::curved));
}
}
