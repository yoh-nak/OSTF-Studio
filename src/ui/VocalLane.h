#pragma once
#include "ui/PianoNoteGrid.h"
#include "core/VocalDelivery.h"

class VocalLane final : public juce::Component {
public:
    class ReadingField final : public juce::TextEditor {
    public:
        std::function<void(int)> advance;
        bool keyPressed(const juce::KeyPress& key) override {
            if (key.isKeyCode(juce::KeyPress::tabKey) && advance) {
                advance(key.getModifiers().isShiftDown() ? -1 : 1);
                return true;
            }
            return juce::TextEditor::keyPressed(key);
        }
    };
    explicit VocalLane(PianoNoteGrid& notes) : grid(notes) {
        addAndMakeVisible(entryMode);
        addChildComponent(reading);
        addChildComponent(previous);
        addChildComponent(next);
        entryMode.setClickingTogglesState(true);
        reading.setTabKeyUsedAsCharacter(true);
        reading.setTextToShowWhenEmpty(TRANS("Pronunciation"),juce::Colours::lightgrey);
        reading.setTitle(TRANS("Pronunciation"));
        reading.setTooltip(TRANS("Enter or Tab saves and advances. Shift+Tab goes back. Escape cancels."));
        previous.setTooltip(TRANS("Save and go to previous note"));
        next.setTooltip(TRANS("Save and go to next note"));
        overlay.setTooltip(TRANS("Show the other melody and chorus tracks as read-only notes."));
        addAndMakeVisible(entrance);
        addAndMakeVisible(voice);
        addAndMakeVisible(overlay);
        overlay.setButtonText(TRANS("Overlay vocal parts"));
        overlay.setClickingTogglesState(true);
        setComponentID("piano-vocal-lanes");
        entrance.setButtonText(TRANS("First lyric"));
        voice.setButtonText(TRANS("Sing this track"));
    }
    juce::TextButton entrance, voice, overlay, entryMode{TRANS("Enter pronunciation")};
    juce::TextButton previous{juce::String::charToString(0x2039)}, next{juce::String::charToString(0x203a)};
    ReadingField reading;
    juce::String editingId;
    juce::String referenceNames;
    std::function<void(const ostfstudio::PitchedNote&)> enterReading;
    int toolbarHeight() const { return std::min(27,getHeight()); }
    void endEntry() {
        if (editingId.isEmpty() && !entryMode.getToggleState() && !reading.isVisible()) return;
        editingId.clear();
        entryMode.setToggleState(false,juce::dontSendNotification);
        resized();
        repaint();
    }
    std::function<const ostfstudio::VocalNote*(const juce::String&)> lookup;
    std::function<void(const ostfstudio::PitchedNote&)> edit;
    std::function<double(juce::int64)> secondsAt;
    std::vector<ostfstudio::OstfpPreview::DisplayPhrase> phrases;
    int gridX = 0;
    void drawContour(juce::Graphics& g, const ostfstudio::VocalNote& data, const ostfstudio::PitchedNote& note,
                     float x, float width, float centre, float pixelsPerSemitone) const {
        const double duration = secondsAt(note.endTick)-secondsAt(note.startTick);
        if (!(duration > 0) || width < 1) return;
        const int segments = std::clamp(juce::roundToInt(width),2,512);
        juce::Path path;
        for (int i=0; i<=segments; ++i) {
            const float t = float(i)/segments;
            const auto cents = data.technique=="scoop" ? ostfstudio::singing::scoopCents(t*duration,data.intensity)
                : data.technique=="fall" ? ostfstudio::singing::fallCents(t*duration,duration,data.intensity)
                : ostfstudio::singing::vibratoCents(t*duration,data.intensity);
            const float y = centre - float(cents*.01)*pixelsPerSemitone;
            if (!i) path.startNewSubPath(x,y);
            else path.lineTo(x+width*t,y);
        }
        g.strokePath(path,juce::PathStrokeType(1.5f));
    }
    void resized() override {
        const bool typing = entryMode.getToggleState();
        auto bar = getLocalBounds().removeFromTop(toolbarHeight()).reduced(2,1);
        entryMode.setBounds(bar.removeFromLeft(std::min(124,bar.getWidth()/3)).reduced(1,0));
        overlay.setBounds(bar.removeFromLeft(std::min(142,bar.getWidth()/2)).reduced(1,0));
        reading.setVisible(typing); previous.setVisible(typing); next.setVisible(typing);
        entrance.setVisible(!typing); voice.setVisible(!typing);
        if (typing) {
            auto edit = bar.removeFromLeft(std::min(344,bar.getWidth()));
            next.setBounds(edit.removeFromRight(29).reduced(1,0));
            previous.setBounds(edit.removeFromRight(29).reduced(1,0));
            reading.setBounds(edit.reduced(2,0));
        } else {
            entrance.setBounds(bar.removeFromLeft(96).reduced(1,0));
            voice.setBounds(bar.removeFromLeft(122).reduced(1,0));
        }
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff192930));
        if (overlay.getToggleState() && !referenceNames.isEmpty()) {
            const int left = entryMode.getToggleState() ? next.getRight()+8 : voice.getRight()+8;
            g.setColour(juce::Colour(0xffb8d3df));
            g.setFont(juce::FontOptions(12.f));
            g.drawText(referenceNames,left,0,std::max(0,getWidth()-left-4),toolbarHeight(),juce::Justification::centredLeft);
        }
        const int row = (getHeight()-toolbarHeight())/3;
        if (row < 1 || !lookup) return;
        g.setOrigin(0,toolbarHeight());
        const char* labels[] = {phrases.empty() ? "Note lyrics" : "Display lyrics", "Pronunciation", "Vocal expression"};
        for (int i = 0; i < 3; ++i) {
            g.setColour(juce::Colour(0xff30474f));
            g.drawHorizontalLine(row*i, 0, float(getWidth()));
            g.setColour(juce::Colour(0xffb5dcd4));
            g.setFont(juce::FontOptions(12.f));
            g.drawFittedText(juce::translate(labels[i]), 3, i*row,
                             std::max(0,gridX-9), row, juce::Justification::centredRight, 1);
        }
        const auto range = grid.tickRange();
        if (range.isEmpty() || getWidth() <= gridX) return;
        g.reduceClipRegion(gridX, 0, getWidth()-gridX, getHeight());
        auto x = [&](double tick) { return gridX + juce::roundToInt((tick-range.getStart())/range.getLength()*(getWidth()-gridX)); };
        for (const auto& note : grid.notes) {
            if (note.startTick >= range.getEnd()) break;
            if (note.endTick <= range.getStart()) continue;
            const auto* data = lookup(note.id);
            if (!data) continue;
            const int left = x(note.startTick), w = std::max(1,x(note.endTick)-left-1);
            g.setColour(juce::Colour(0xff2a4248));
            const int top = phrases.empty() ? 1 : row;
            g.fillRect(left,top,w,getHeight()-top);
            g.setColour(juce::Colours::white);
            if (phrases.empty()) g.drawText(data->text, left+2,0,w-2,row,juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xff9ce4d8));
            g.drawText(data->pronunciation,left+2,row,w-2,row,juce::Justification::centredLeft);
            if (data->technique.isEmpty()) continue;
            g.setColour(juce::Colour(0xffffc871));
            if (data->technique == "vibrato" || data->technique == "scoop" || data->technique == "fall") {
                drawContour(g,*data,note,float(left),float(w),2.45f*row,.36f*row);
            } else g.drawText(data->technique == "accent" ? TRANS("Accent") : data->technique,left+2,row*2,w-2,row,juce::Justification::centredLeft);
        }
        for (const auto& phrase : phrases) {
            if (phrase.start >= range.getEnd()) break;
            if (phrase.end <= range.getStart()) continue;
            const int left = std::max(gridX,x(phrase.start)), w = x(phrase.end)-left-1;
            g.setColour(juce::Colour(0xff285750));
            g.fillRect(left,1,w,row-1);
            g.setColour(juce::Colours::white);
            g.drawText(phrase.text,left+3,0,std::max(0,w-5),row,juce::Justification::centredLeft);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!edit || e.x < gridX || getWidth() <= gridX) return;
        const int row = (getHeight()-toolbarHeight())/3;
        if (e.y < toolbarHeight() || (!phrases.empty() && e.y < toolbarHeight()+row)) return;
        const auto range = grid.tickRange();
        const double tick = range.getStart()+(e.x-gridX)*range.getLength()/(getWidth()-gridX);
        for (const auto& note : grid.notes) {
            if (note.startTick > tick) break;
            if (tick < note.endTick && grid.acceptsOnset(note.startTick)) {
                if (entryMode.getToggleState() && e.y < toolbarHeight()+2*row && enterReading) enterReading(note);
                else edit(note);
                return;
            }
        }
    }
private:
    PianoNoteGrid& grid;
};
