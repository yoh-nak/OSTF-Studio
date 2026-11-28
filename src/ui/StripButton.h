#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class StripButton final : public juce::TextButton {
public:
    enum Kind { tools, effects, mix, instrument };
    StripButton(Kind k, const juce::String& label):TextButton(label),kind(k) {
        setTitle(label);
        setTooltip(label);
    }
private:
    Kind kind;
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        if (kind==instrument && getButtonText()!=TRANS("Instrument") && getButtonText().isNotEmpty()) {
            TextButton::paintButton(g,over,down);
            return;
        }
        getLookAndFeel().drawButtonBackground(g,*this,findColour(buttonColourId),over,down);
        g.setColour(findColour(textColourOffId).withMultipliedAlpha(isEnabled()?1.f:0.5f));
        const int count=(kind==tools || kind==effects)?getButtonText().getTrailingIntValue():0;
        juce::Graphics::ScopedSaveState restore(g);
        const float s=juce::jmin(1.f,float(getHeight()-4)/18.f,float(getWidth()-(count?12:2))/18.f);
        g.addTransform(juce::AffineTransform::scale(s).translated((getWidth()-18*s-(count?10:0))/2.f,(getHeight()-18*s)/2.f));
        if(kind==tools) {
            juce::Path p;
            p.startNewSubPath(10,3);p.lineTo(10,6);p.lineTo(13,8);p.lineTo(16,5);
            p.quadraticTo(18,12,11,12);p.lineTo(5,17);p.quadraticTo(1,18,2,14);
            p.lineTo(8,8);p.quadraticTo(6,4,10,2);p.closeSubPath();g.fillPath(p);
        } else if(kind==effects) {
            g.setFont(juce::FontOptions(15.f,juce::Font::bold));
            g.drawFittedText("FX",0,0,18,18,juce::Justification::centred,1);
        } else if(kind==mix) {
            for(int i=0;i<3;++i){float x=float(3+6*i),y=float(4+(i*7)%10);g.drawLine(x,2,x,16,1.3f);g.fillRoundedRectangle(x-2,y-1,4,3,1);}
        } else {
            g.drawRoundedRectangle(1,4,16,11,1,1.5f);
            for(int i=1;i<4;++i){float x=float(1+4*i);g.drawLine(x,4,x,15,1);if(i!=2) g.fillRect(x-1,4.f,3.f,6.f);}
        }
        if(count){g.setFont(11.f);g.drawText(juce::String(count),18,0,15,18,juce::Justification::centredLeft);}
    }
};
