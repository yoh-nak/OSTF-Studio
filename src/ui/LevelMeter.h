#pragma once

#include "ui/ConsoleMeterFace.h"
#include "ui/AnalyzerViews.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

class LevelMeter final : public juce::Component {
public:
    explicit LevelMeter(bool vertical = false) : vertical_(vertical) { setInterceptsMouseClicks(false, false); }

    void update(ostfstudio::StereoPeak peak, double now) {
        peak_ = peak;
        const auto fall = static_cast<float>(24.0 * std::max(0.0, now - lastUpdate_));
        const auto elapsedFrom = lastUpdate_;
        lastUpdate_ = now;
        bool changed = false;
        for (std::size_t c = 0; c < peak.size(); ++c) {
            const float db = juce::Decibels::gainToDecibels(peak[c], floorDb);
            const float next = std::max(db, levels_[c] - fall);
            const auto previous = held_[c];
            const auto decay = 18.f * float(std::max(0.,now - std::max(elapsedFrom,holdUntil_[c])));
            held_[c] = std::max(floorDb,previous - decay);
            if (db > floorDb && db >= held_[c]) {
                held_[c] = db;
                holdUntil_[c] = now + 1.5;
            }
            changed |= previous != held_[c];
            if (db >= 0.0f) clipUntil_[c] = now + 1.0;
            const bool clipped = now < clipUntil_[c];
            changed |= levels_[c] != next || clipped_[c] != clipped;
            levels_[c] = next;
            clipped_[c] = clipped;
        }
        if (changed) repaint();
    }
    void setReadout(ostfstudio::console::ChannelAnalyzer mode, const juce::String& source) {
        if (mode_ != mode || sourceLabel_ != source) {
            history_.clear(); bands_={}; mode_ = mode; sourceLabel_ = source; repaint();
        }
    }
    void setBands(const std::array<float,31>& bands) {
        if (mode_==ostfstudio::console::ChannelAnalyzer::spectrogram) history_.push(bands);
        if (bands_ != bands || mode_==ostfstudio::console::ChannelAnalyzer::spectrogram) { bands_ = bands; repaint(); }
    }
    void updateRms(ostfstudio::StereoPeak rms) {
        if (rms_ != rms) { rms_ = rms; if (isShowing()) repaint(); }
    }
    void updateVu(ostfstudio::StereoPeak vu) {
        if (!showVu_ || vu_ != vu) { showVu_ = true; vu_ = vu; repaint(); }
    }
    ostfstudio::StereoPeak vu() const { return vu_; }
    ostfstudio::StereoPeak peak() const { return peak_; }
    bool setSharedDestination(const juce::String& owner,int channel) {
        if (owner==audioOwner_ && channel==midiChannel_) return false;
        audioOwner_=owner; midiChannel_=channel; lit_=false; litUntil_=0; repaint();
        return true;
    }
    bool updateNoteActivity(unsigned noteOns,double now) {
        if (audioOwner_.isEmpty() || midiChannel_<1 || midiChannel_>16) return false;
        if (noteOns & (1u<<(midiChannel_-1))) litUntil_=now+.18;
        const bool lit=now<litUntil_;
        if (lit_==lit) return false;
        lit_=lit; repaint(); return true;
    }
    bool drawSharedDestination(juce::Graphics& g,juce::Rectangle<float> box) const {
        if (audioOwner_.isEmpty() || std::max(peak_[0],peak_[1])>.0000631f) return false;
        ostfstudio::console::drawLcd(g,box.toNearestInt());
        auto area=box.reduced(6,3);
        auto head=area.removeFromTop(area.getHeight()*.5f);
        auto light=head.removeFromLeft(13);
        g.setColour(lit_?juce::Colour(0xffffc476):juce::Colour(0xff486168));
        g.fillEllipse(light.withSizeKeepingCentre(6,6));
        g.setColour(juce::Colour(0xffb6cbd1));g.setFont(juce::FontOptions(11.f,juce::Font::bold));
        g.drawText("MIDI   Ch "+juce::String(midiChannel_),head,juce::Justification::centredLeft);
        g.setColour(ostfstudio::console::lcdInk);
        g.drawText(juce::String::charToString(0x2192)+" "+audioOwner_,area,juce::Justification::centredLeft);
        return true;
    }
    void clear() {
        lit_=false; litUntil_=0;
        vu_ = {}; peak_ = {}; rms_ = {}; bands_ = {}; history_.clear();
        levels_.fill(floorDb);
        held_.fill(floorDb);
        holdUntil_.fill(0.);
        clipped_.fill(false);
        clipUntil_.fill(0.0);
        repaint();
    }
    bool hasAnalyzerSpace() const { return !vertical_ && getWidth() >= 170 && getHeight() >= 26; }
    void paint(juce::Graphics& g) override {
        auto bars = getLocalBounds().toFloat();
        if (!vertical_ && sourceLabel_.isNotEmpty() && bars.getHeight()>=24) {
            g.setColour(findColour(juce::ComboBox::backgroundColourId).darker(.44f));
            g.fillRoundedRectangle(bars,3.f);
            bars.reduce(4.f,2.f);
        }
        if ((showVu_ || sourceLabel_.isNotEmpty()) && hasAnalyzerSpace()) {
            const bool frequency = mode_ != ostfstudio::console::ChannelAnalyzer::vu;
            auto needles = bars.removeFromRight(frequency ? bars.getWidth() * .60f
                                                        : std::min(bars.getWidth() * .46f, bars.getHeight() * 4.f));
            if (!drawSharedDestination(g,needles)) {
                if (mode_==ostfstudio::console::ChannelAnalyzer::spectrogram) history_.draw(g,needles);
                else if (mode_==ostfstudio::console::ChannelAnalyzer::spectrum) ostfstudio::console::drawSpectrumPlot(g,needles,bands_);
                else ostfstudio::console::drawChannelVu(g, needles, vu_, 2, "VU");
            }
            bars.removeFromRight(5);
        }
        if (!vertical_ && sourceLabel_.isNotEmpty() && bars.getWidth() >= 106 && bars.getHeight() >= 29) {
            auto readout = bars.removeFromTop(12);
            auto level = [](float x) {
                return x > .001f ? juce::String(juce::Decibels::gainToDecibels(x),1) : juce::String("-") + juce::String::charToString(0x221e);
            };
            g.setColour(juce::Colour(0xffd6e7e8));
            g.setFont(juce::FontOptions(10.5f));
            const auto prefix = readout.getWidth() >= 175 ? sourceLabel_ + "   " : juce::String{};
            g.drawFittedText(prefix + "PK " + level(std::max(peak_[0],peak_[1])) + "   RMS "
                + level(std::max(rms_[0],rms_[1])), readout.toNearestInt(), juce::Justification::centredLeft, 1);
        }
        const bool scale = vertical_ && bars.getWidth() >= 34 && bars.getHeight() >= 65;
        auto legend = scale ? bars.removeFromLeft(20.0f) : juce::Rectangle<float>{};
        if (scale) {
            bars.reduce(0, 5);
            g.setColour(juce::Colour(0xffbccbd1));
            g.setFont(juce::FontOptions(9.0f));
            for (int db : {0, -12, -24, -48}) {
                g.drawText(juce::String(db), legend.withY(bars.getY() - db / 60.0f * bars.getHeight() - 5)
                           .withHeight(10), juce::Justification::centredLeft);
            }
        }
        if (!vertical_ && bars.getWidth() >= 140 && bars.getHeight() >= 22) {
            auto axis = bars.removeFromBottom(12);
            g.setColour(juce::Colour(0xffbccbd1));
            g.setFont(juce::FontOptions(10.0f));
            g.drawText("-60", axis, juce::Justification::centredLeft);
            const auto tick = axis.getX() + 0.6f * axis.getWidth();
            g.drawText("-24", axis.withX(tick - 12).withWidth(24), juce::Justification::centred);
            g.drawText("0 dBFS", axis, juce::Justification::centredRight);
        }
        if (!vertical_ && sourceLabel_.isNotEmpty() && bars.getHeight()>16.f)
            bars=bars.withSizeKeepingCentre(bars.getWidth(),16.f);
        auto left = vertical_ ? bars.removeFromLeft(bars.getWidth() * 0.5f) : bars.removeFromTop(bars.getHeight() * 0.5f);
        for (std::size_t c = 0; c < levels_.size(); ++c) {
            const auto bar = (c == 0 ? left : bars).reduced(vertical_ ? 1.0f : 0.0f, vertical_ ? 0.0f : 0.5f);
            g.setColour(juce::Colour(0xff152026));
            g.fillRect(bar);
            auto band = [&](float low, float high, juce::Colour colour) {
                const auto top = std::min(levels_[c], high);
                if (top <= low) return;
                const auto start = (low - floorDb) / -floorDb, end = (top - floorDb) / -floorDb;
                g.setColour(colour);
                if (vertical_) g.fillRect(bar.getX(), bar.getBottom() - end * bar.getHeight(),
                                          bar.getWidth(), (end - start) * bar.getHeight());
                else g.fillRect(bar.getX() + start * bar.getWidth(), bar.getY(),
                                (end - start) * bar.getWidth(), bar.getHeight());
            };
            band(floorDb, -12, juce::Colour(0xff49ce75));
            band(-12, -3, juce::Colour(0xffffd14b));
            band(-3, 0, juce::Colour(0xfff65055));
            if (held_[c] > floorDb) {
                const auto pos = std::clamp((held_[c]-floorDb)/-floorDb,0.f,1.f);
                g.setColour(juce::Colour(0xfff6ecc5));
                if (vertical_) g.fillRect(bar.getX(),std::clamp(bar.getBottom()-pos*bar.getHeight(),bar.getY(),std::max(bar.getY(),bar.getBottom()-2)),bar.getWidth(),2.f);
                else g.fillRect(std::min(bar.getRight()-2,bar.getX()+pos*bar.getWidth()),bar.getY(),2.f,bar.getHeight());
            }
            if (clipped_[c]) {
                g.setColour(juce::Colour(0xffff5654));
                g.fillRect(vertical_ ? bar.withHeight(2.0f) : bar.withLeft(bar.getRight() - 3.0f));
            }
        }
    }
private:
    static constexpr float floorDb = -60.0f;
    bool showVu_ = false;
    ostfstudio::console::ChannelAnalyzer mode_=ostfstudio::console::ChannelAnalyzer::vu;
    ostfstudio::console::SpectralHistory history_;
    juce::String sourceLabel_, audioOwner_;
    int midiChannel_=0;
    bool lit_=false;
    double litUntil_=0.;
    std::array<float,31> bands_{};
    ostfstudio::StereoPeak rms_{};
    ostfstudio::StereoPeak vu_{}, peak_{};
    const bool vertical_;
    ostfstudio::StereoPeak levels_{floorDb, floorDb};
    ostfstudio::StereoPeak held_{floorDb,floorDb};
    std::array<double,2> holdUntil_{},clipUntil_{};
    std::array<bool, 2> clipped_{};
    double lastUpdate_ = 0;
};
