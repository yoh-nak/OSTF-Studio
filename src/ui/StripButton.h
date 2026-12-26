#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class StripButton final : public juce::TextButton {
public:
    enum Kind { tools, effects, mix, instrument, overlay };
    StripButton(Kind k, const juce::String& label):TextButton(label),kind(k) {
        setTitle(label);
        setTooltip(label);
    }
private:
    Kind kind;
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        if (getProperties().contains("inspectorLabel")) {
            const auto label = getProperties()["inspectorLabel"].toString();
            const auto count = getButtonText().getTrailingIntValue();
            getLookAndFeel().drawButtonBackground(g,*this,findColour(getToggleState()?buttonOnColourId:buttonColourId),over,down);
            g.setColour(findColour(getToggleState()?textColourOnId:textColourOffId).withMultipliedAlpha(isEnabled()?1.f:0.5f));
            g.setFont(13.f);
            g.drawFittedText(label + (count ? "  " + juce::String(count) : juce::String{}),
                             getLocalBounds().reduced(3,0),juce::Justification::centred,1);
            return;
        }
        if (kind==instrument && getButtonText()!=TRANS("Instrument") && getButtonText().isNotEmpty()) {
            TextButton::paintButton(g,over,down);
            return;
        }
        const int count=(kind==tools || kind==effects)?getButtonText().getTrailingIntValue():0;
        const auto light = juce::Colour(kind == tools ? 0xff8adacc : 0xffa7c0f0);
        getLookAndFeel().drawButtonBackground(g,*this,findColour(buttonColourId),over,down);
        if (count > 0) {
            const float x = float(getWidth() - 5);
            const float y = 4.f;
            g.setColour(light.withAlpha(isEnabled() ? .16f : .07f));
            g.fillEllipse(x - 3.f, y - 3.f, 6.f, 6.f);
            g.setColour(light.withAlpha(isEnabled() ? .96f : .46f));
            g.fillEllipse(x - 1.4f, y - 1.4f, 2.8f, 2.8f);
        }
        const auto ink = findColour(textColourOffId);
        g.setColour((count > 0 ? ink.interpolatedWith(light, .65f) : ink)
                        .withMultipliedAlpha(isEnabled() ? 1.f : .5f));
        juce::Graphics::ScopedSaveState restore(g);
        const float s=juce::jmin(1.f,float(getHeight()-4)/18.f,float(getWidth()-(count?12:2))/18.f);
        g.addTransform(juce::AffineTransform::scale(s).translated((getWidth()-18*s-(count?10:0))/2.f,(getHeight()-18*s)/2.f));
        if(kind==tools) {
            juce::Path p;
            p.startNewSubPath(10,3);p.lineTo(10,6);p.lineTo(13,8);p.lineTo(16,5);
            p.quadraticTo(18,12,11,12);p.lineTo(5,17);p.quadraticTo(1,18,2,14);
            p.lineTo(8,8);p.quadraticTo(6,4,10,2);p.closeSubPath();g.fillPath(p);
        } else if(kind==effects) {
            for (int row : {3,10}) {
                g.drawRoundedRectangle(1.f,float(row),16.f,5.f,1.f,1.4f);
                g.fillEllipse(3.f,float(row+1),2.5f,2.5f);
                g.drawHorizontalLine(row+2,9.f,15.f);
            }
        } else if(kind==overlay) {
            g.drawRoundedRectangle(1,2,16,14,2,1.3f);
            g.fillRect(3,10,4,2); g.fillRect(9,7,5,2);
            juce::Path line;
            line.startNewSubPath(2,7); line.lineTo(6,5); line.lineTo(11,11); line.lineTo(16,6);
            g.strokePath(line,juce::PathStrokeType(1.4f));
        } else if(kind==mix) {
            for(int i=0;i<3;++i){float x=float(3+6*i),y=float(4+(i*7)%10);g.drawLine(x,2,x,16,1.3f);g.fillRoundedRectangle(x-2,y-1,4,3,1);}
        } else {
            g.drawRoundedRectangle(1,4,16,11,1,1.5f);
            for(int i=1;i<4;++i){float x=float(1+4*i);g.drawLine(x,4,x,15,1);if(i!=2) g.fillRect(x-1,4.f,3.f,6.f);}
        }
        if(count){g.setFont(11.f);g.drawText(juce::String(count),18,0,15,18,juce::Justification::centredLeft);}
    }
};
