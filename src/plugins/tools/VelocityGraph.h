#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace ostfstudio::tools {
// Each column represents notes in onset order. Notes at the same onset are ordered by pitch.
class VelocityGraph final : public juce::Component, public juce::SettableTooltipClient {
public:
    std::function<void()> selectionChanged;
    juce::String beforeLabel,afterLabel,emptyLabel,orderLabel;
    bool setNotes(const juce::var& input,bool retain=false) {
        auto old=retain && limited()?selectedNotes():juce::Array<juce::var>{};
        notes.clear(); values.clear(); selection={};
        if (auto* list=input.getArray()) for (auto& n:*list) notes.add(n);
        std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b) {
            const juce::int64 at=a["start"],bt=b["start"];
            return at!=bt ? at<bt : int(a["pitch"])<int(b["pitch"]);
        });
        for (auto& n:notes) values.push_back(int(n["velocity"]));
        if (!old.isEmpty()) {
            for (int i=0;i+old.size()<=notes.size();++i) if (notes[i]["id"]==old[0]["id"]) {
                bool match=true;
                for (int j=1;j<old.size();++j) match=match && notes[i+j]["id"]==old[j]["id"];
                if (match) selection={i,i+old.size()};
                break;
            }
        }
        repaint();
        return old.isEmpty() || limited();
    }
    bool limited() const {return !selection.isEmpty();}
    juce::Array<juce::var> selectedNotes() const {
        if (!limited()) return notes;
        juce::Array<juce::var> result;
        result.addArray(notes,selection.getStart(),selection.getLength());
        return result;
    }
    void setChanges(const juce::Array<juce::var>& changes) {
        std::map<juce::String,int> changed;
        for (auto& c:changes) changed.emplace(c["id"].toString(),int(c["value"]));
        for (int i=0;i<notes.size();++i) {
            const auto it=changed.find(notes[i]["id"].toString());
            values[size_t(i)]=it==changed.end()?int(notes[i]["velocity"]):it->second;
        }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        const auto area=plot();
        const juce::Colour grey(0xffc4cdd4),green(0xff85dfc6);
        g.setColour(juce::Colour(0xff182936)); g.fillRoundedRectangle(getLocalBounds().toFloat(),4.f);
        g.setFont(12.f);
        g.setColour(grey); g.fillRect(8,10,10,2); g.drawText(beforeLabel,22,1,60,18,juce::Justification::centredLeft);
        g.setColour(green); g.fillRect(85,5,7,11); g.drawText(afterLabel,97,1,62,18,juce::Justification::centredLeft);
        g.setColour(grey); g.drawText(orderLabel,162,1,getWidth()-170,18,juce::Justification::centredRight);
        if (notes.isEmpty()) {g.drawText(emptyLabel,area,juce::Justification::centred);return;}
        const auto y=[&](int v){return float(area.getBottom()-1)-float(v-1)/126.f*(area.getHeight()-2);};
        for (int level:{1,64,127}) {
            g.setColour(grey);g.drawText(juce::String(level),0,juce::roundToInt(y(level))-7,25,14,juce::Justification::centredRight);
            g.setColour(juce::Colour(0xff36505e));g.drawHorizontalLine(juce::roundToInt(y(level)),float(area.getX()),float(area.getRight()));
        }
        const int bins=std::min(notes.size(),std::max(1,area.getWidth()/3));
        const float width=float(area.getWidth())/bins;
        for (int col=0;col<bins;++col) {
            const int from=int(int64_t(col)*notes.size()/bins),to=int(int64_t(col+1)*notes.size()/bins);
            int before=0,after=0;
            for (int i=from;i<to;++i) {before=std::max(before,int(notes[i]["velocity"]));after=std::max(after,values[size_t(i)]);}
            const float x=area.getX()+col*width, w=std::max(1.f,width-1.f);
            const float alpha=limited() && !selection.intersects({from,to})?.25f:1.f;
            g.setColour(green.withAlpha(.8f*alpha)); g.fillRect(x,y(after),w,float(area.getBottom())-y(after));
            g.setColour(grey.withAlpha(alpha));g.fillRect(x,y(before)-.5f,w,1.5f);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (notes.isEmpty() || !plot().contains(e.getPosition())) return;
        anchor=indexAt(e.x); selectThrough(anchor);
    }
    void mouseDrag(const juce::MouseEvent& e) override {if (anchor>=0) selectThrough(indexAt(e.x));}
    void mouseUp(const juce::MouseEvent&) override {anchor=-1;}
    void mouseDoubleClick(const juce::MouseEvent&) override {
        selection={}; anchor=-1; if (selectionChanged) selectionChanged();
    }
    void mouseMove(const juce::MouseEvent& e) override {
        if (notes.isEmpty()) {setTooltip({});return;}
        const auto i=indexAt(e.x);
        setTooltip("MIDI "+notes[i]["pitch"].toString()+"   "+notes[i]["velocity"].toString()+" → "+juce::String(values[size_t(i)]));
    }
private:
    juce::Array<juce::var> notes;
    std::vector<int> values;
    juce::Range<int> selection;
    int anchor=-1;
    juce::Rectangle<int> plot() const {return getLocalBounds().withTrimmedLeft(30).withTrimmedRight(8).withTrimmedTop(23).withTrimmedBottom(7);}
    int indexAt(int x) const {
        const auto r=plot();
        return juce::jlimit(0,notes.size()-1,int(int64_t(x-r.getX())*notes.size()/std::max(1,r.getWidth())));
    }
    void selectThrough(int i) {
        const juce::Range<int> span{std::min(anchor,i),std::max(anchor,i)+1};
        if (span!=selection) {selection=span; if (selectionChanged) selectionChanged();}
    }
};
}
