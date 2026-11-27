#pragma once
#include "EffectControlPanel.h"
#include "../HardwarePanel.h"
#include <array>

namespace ostfstudio {
enum class RigFace { electric, acoustic, bass };

class RigEditor final : public EffectControlPanel {
public:
    RigEditor(juce::AudioProcessor& processor, const std::vector<juce::AudioParameterFloat*>& params,
              PluginCcMap& map, RigFace model)
        : EffectControlPanel(processor, params, false, map), rig(model) {
        const std::array<const char*,5> captions = acoustic()
            ? std::array{"Low cut", "Notch", "Depth", "Air", "Room"}
            : std::array{"Drive", "Cabinet", model == RigFace::bass ? "Amp blend" : "Amp mix", "Threshold", "Output"};
        for (int i = 0; i < sliders.size(); ++i) {
            sliders[i]->getProperties().set("consoleHardware", true);
            const bool frequency = i == 1 || (acoustic() && i == 0);
            const bool percent = acoustic() ? i == 4 : i == 2;
            sliders[i]->textFromValueFunction = [frequency, percent](double value) {
                return juce::String(value, frequency ? 0 : 1) + (frequency ? " Hz" : percent ? "%" : " dB");
            };
            sliders[i]->updateText();
            labels[i]->setText(captions[size_t(i)], juce::dontSendNotification);
            labels[i]->setColour(juce::Label::textColourId, juce::Colour(0xfff0f0e6));
        }
        setResizable(true, false);
        setResizeLimits(686, 286, 1020, 430);
        setSize(784, 322);
    }

    void resized() override {
        ccButton.setBounds(getWidth()-104, 8, 86, 26);
        const auto pedal = pedalBounds(), amp = ampBounds();
        if (acoustic()) {
            setRow(pedal.reduced(9, 0).withTrimmedTop(61).withTrimmedBottom(46), {0, 1, 2});
            setRow(controlRail(amp).reduced(24, 5), {3, 4});
        } else {
            setRow(pedal.reduced(12, 0).withTrimmedTop(59).withTrimmedBottom(47), {3});
            setRow(controlRail(amp).reduced(12, 5), {0, 1, 2, 4});
        }
    }

    void paint(juce::Graphics& g) override {
        using namespace hardware;
        const Colour ink(0xffe6e7df);
        enamel(g, getLocalBounds().toFloat(), Colour(face.panel).darker(.55f), Colour(face.background), 0);
        wordmark(g, 20, 21, Colour(face.accent));
        const auto amp = ampBounds(), pedal = pedalBounds();
        const float y = pedal.getCentreY() + 21;
        g.setColour(Colour(0xff080b0b));
        g.drawLine(pedal.getRight()-3, y+2, amp.getX()+2, y+2, 7);
        g.setColour(Colour(0xff657170));
        g.drawLine(pedal.getRight(), y, amp.getX(), y, 2);

        // The cabinet cloth sits behind the controls and the nameplate.
        enamel(g, amp.translated(0, 3), Colour(0xff101212), Colour(0xff080b0c), 12);
        enamel(g, amp, acoustic() ? Colour(0xff8e6347) : Colour(0xff515456),
               acoustic() ? Colour(0xff4e3226) : Colour(0xff242829), 12);
        const Rect grille = amp.reduced(10).withBottom(controlRail(amp).getY()-6);
        cloth(g, grille);
        const float labelWidth = acoustic() ? 276.f : rig == RigFace::bass ? 178.f : 248.f;
        const Rect plate(grille.getCentreX()-labelWidth/2, grille.getCentreY()-21, labelWidth, 42);
        enamel(g, plate.translated(0,2), Colour(0xff151613), Colour(0xff151613), 5);
        enamel(g, plate, accent(), accent().darker(.23f), 5);
        g.setColour(Colour(0xff1d211e));
        g.setFont(juce::FontOptions(28, juce::Font::bold | juce::Font::italic));
        g.drawText(getAudioProcessor()->getName().fromLastOccurrenceOf("OSTF ", false, true),
                   plate.reduced(7,0), juce::Justification::centred);
        const auto rail = controlRail(amp);
        enamel(g, rail, Colour(0xff39403e), Colour(0xff222929), 4);
        for (float x : {amp.getX()+7, amp.getRight()-7})
            for (float sy : {amp.getY()+8, amp.getBottom()-8}) screw(g,x,sy);

        const Colour pedalCoat = acoustic() ? Colour(0xff397465) : rig == RigFace::bass
            ? Colour(0xff3e6084) : Colour(0xff9d5440);
        enamel(g, pedal.translated(0,4), Colour(0xff171818), Colour(0xff080b0c), 10);
        enamel(g, pedal, pedalCoat.brighter(.18f), pedalCoat.darker(.52f), 10);
        g.setColour(ink.withAlpha(.35f));
        g.drawRoundedRectangle(pedal.reduced(1.5f), 9, 1);
        legend(g, acoustic() ? "ACOUSTIC EQ" : "COMPRESSOR", pedal.reduced(6,0).withTrimmedTop(18).withHeight(30),
               ink, acoustic() ? 20.f : 16.f, juce::Justification::centred);
        const auto rib = pedal.reduced(13,0).withTop(pedal.getBottom()-34).withTrimmedBottom(10);
        enamel(g, rib, pedalCoat.darker(.4f), pedalCoat.darker(.6f), 4);
        g.setColour(ink.withAlpha(.16f));
        for (float x = rib.getX()+8; x < rib.getRight()-5; x+=5)
            g.drawVerticalLine(juce::roundToInt(x), rib.getY()+4, rib.getBottom()-4);
        screw(g,pedal.getX()+8,pedal.getY()+8);
        screw(g,pedal.getRight()-8,pedal.getY()+8);
    }

private:
    using Rect = hardware::Rect;
    using Colour = juce::Colour;
    RigFace rig;
    bool acoustic() const { return rig == RigFace::acoustic; }
    Colour accent() const {
        if (acoustic()) return Colour(0xffe9cda0);
        return rig == RigFace::bass ? Colour(0xffa5ccd5) : Colour(0xffe3b277);
    }
    Rect pedalBounds() const {
        auto r = getLocalBounds().toFloat().reduced(18,0).withTrimmedTop(60).withTrimmedBottom(27);
        return r.withWidth(acoustic() ? r.getWidth()*.41f : r.getWidth()*.225f);
    }
    Rect ampBounds() const {
        return getLocalBounds().toFloat().reduced(18,0).withLeft(pedalBounds().getRight()+24)
                               .withTrimmedTop(44).withTrimmedBottom(12);
    }
    static Rect controlRail(Rect amp) {
        return amp.reduced(10).withTop(amp.getCentreY()-9);
    }
    void setRow(Rect r, std::initializer_list<int> indices) {
        const auto width = r.getWidth()/static_cast<float>(indices.size());
        for (auto i : indices) {
            auto cell = r.removeFromLeft(width).toNearestInt().reduced(2,0);
            labels[i]->setBounds(cell.removeFromTop(23));
            sliders[i]->setBounds(cell.withSizeKeepingCentre(std::min(cell.getWidth(),110),std::min(cell.getHeight(),108)));
        }
    }
    void cloth(juce::Graphics& g, Rect r) const {
        juce::Graphics::ScopedSaveState save(g);
        juce::Path clip; clip.addRoundedRectangle(r, 5);
        g.reduceClipRegion(clip);
        const bool mesh = rig == RigFace::bass;
        const Colour base = acoustic() ? Colour(0xff9d815f) : mesh ? Colour(0xff465054) : Colour(0xff79756a);
        hardware::enamel(g,r,base,base.darker(.34f),0);
        const auto centre = r.getCentre();
        const float diameter = r.getHeight()*1.42f;
        for (float cx : {centre.x-r.getWidth()*.24f, centre.x+r.getWidth()*.24f}) {
            g.setGradientFill(juce::ColourGradient(Colour(0xff22282a).withAlpha(.78f), cx, centre.y,
                              base.withAlpha(.1f), cx+diameter*.5f, centre.y, true));
            g.fillEllipse(cx-diameter/2,centre.y-diameter/2,diameter,diameter);
        }
        if (mesh) {
            int row = 0;
            for (float y=r.getY();y<r.getBottom();y+=5,++row)
                for (float x=r.getX()+(row%2)*3;x<r.getRight();x+=6) {
                    g.setColour(Colour(0xff929a97).withAlpha(.45f)); g.fillEllipse(x,y+1,3.7f,3.5f);
                    g.setColour(Colour(0xff182024)); g.fillEllipse(x,y,3.7f,3.5f);
                }
        } else {
            g.setColour(Colour(0xff27241d).withAlpha(.57f));
            for (float y=r.getY();y<r.getBottom();y+=4) g.drawHorizontalLine(int(y),r.getX(),r.getRight());
            g.setColour(Colour(0xfff6e2bc).withAlpha(.45f));
            const float slant=acoustic() ? r.getHeight()*.7f : r.getHeight()*.12f;
            for (float x=r.getX()-slant;x<r.getRight();x+=4) g.drawLine(x,r.getBottom(),x+slant,r.getY(),1);
        }
    }
};
}
