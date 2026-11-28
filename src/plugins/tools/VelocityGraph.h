#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace ostfstudio::tools {
// The time axis is shared by the bar ruler, velocity marks and hit testing.
class VelocityGraph final : public juce::Component, public juce::SettableTooltipClient {
public:
    std::function<void()> selectionChanged;
    juce::String beforeLabel,afterLabel,emptyLabel,orderLabel;
    void setTimeline(const juce::var& snapshot) {
        bars=snapshot["bars"]; from=snapshot["from"]; until=snapshot["until"];
    }
    bool setNotes(const juce::var& input,bool retain=false) {
        auto old=retain && limited()?selectedNotes():juce::Array<juce::var>{};
        if (old.isEmpty()) selectedBar=juce::var{};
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
    juce::var barSelection() const {return limited()?selectedBar:juce::var{};}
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
        if (until>from) {
            const auto x=[&](double tick){return float(area.getX()+(tick-from)*area.getWidth()/double(until-from));};
            float lastLabel=-100;
            if (auto* grid=bars.getArray()) for (const auto& bar:*grid) {
                const double at=bar["at"],end=bar["end"];
                const int beats=std::clamp(int(bar["beats"]),1,64);
                for (int beat=0;beat<beats;++beat) {
                    const auto pos=x(at+(end-at)*beat/beats);
                    if (pos<area.getX() || pos>=area.getRight() || (beat && (x(end)-x(at))/beats<10)) continue;
                    g.setColour(beat?juce::Colour(0xff283f4a):juce::Colour(0xff597280));
                    g.drawVerticalLine(int(pos),float(area.getY()),float(area.getBottom()));
                }
                const float label=std::max(float(area.getX()),x(at));
                if (label>=lastLabel+36) {
                    g.setColour(grey);g.drawText(bar["bar"].toString(),int(label)+2,area.getBottom(),42,16,juce::Justification::centredLeft);
                    lastLabel=label;
                }
            }
            const auto marks=columns();
            for (int i=0;i<notes.size();++i) {
                const auto [start,width]=marks[size_t(i)];
                const float alpha=limited() && !selection.contains(i)?.28f:1.f;
                const float v=y(values[size_t(i)]);
                g.setColour(green.withAlpha(.82f*alpha));g.fillRect(start,v,width,float(area.getBottom())-v);
                g.setColour(grey.withAlpha(alpha));g.fillRect(start,y(int(notes[i]["velocity"])),width,2.f);
            }
            return;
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
        if (!notes.isEmpty() && until>from && e.y>=plot().getBottom() && e.x>=plot().getX() && e.x<plot().getRight()) {
            const auto tick=from+(until-from)*(e.x-plot().getX())/std::max(1,plot().getWidth());
            if (auto* grid=bars.getArray()) for (const auto& bar:*grid) {
                const juce::int64 a=bar["at"],b=bar["end"];
                if (tick<a || tick>=b) continue;
                const auto byStart=[](const juce::var& n,juce::int64 t){return juce::int64(n["start"])<t;};
                auto first=std::lower_bound(notes.begin(),notes.end(),a,byStart),last=std::lower_bound(first,notes.end(),b,byStart);
                if (first!=last) {selectedBar=bar;selection={int(first-notes.begin()),int(last-notes.begin())};if (selectionChanged) selectionChanged();}
                break;
            }
            return;
        }
        if (notes.isEmpty() || !plot().contains(e.getPosition())) return;
        selectedBar=juce::var{};anchor=indexAt(e.x); selectThrough(anchor);
    }
    void mouseDrag(const juce::MouseEvent& e) override {if (anchor>=0) selectThrough(indexAt(e.x));}
    void mouseUp(const juce::MouseEvent&) override {anchor=-1;}
    void mouseDoubleClick(const juce::MouseEvent&) override {
        selectedBar=juce::var{};selection={}; anchor=-1; if (selectionChanged) selectionChanged();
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
    juce::var bars;
    juce::var selectedBar;
    juce::int64 from=0,until=0;
    std::vector<std::pair<float,float>> columns() const {
        std::vector<std::pair<float,float>> result;
        const auto r=plot();const double scale=r.getWidth()/double(until-from);
        for (int i=0;i<notes.size();) {
            const juce::int64 at=notes[i]["start"];
            int end=i+1;
            while (end<notes.size() && juce::int64(notes[end]["start"])==at) ++end;
            const juce::int64 next=end<notes.size()?juce::int64(notes[end]["start"]):until;
            const float w=float(std::min(24.*(end-i),std::max(1.,(next-at)*scale)))/(end-i);
            for (int j=i;j<end;++j) result.emplace_back(float(r.getX()+(at-from)*scale)+(j-i)*w,std::max(1.f,w-1.f));
            i=end;
        }
        return result;
    }
    juce::Rectangle<int> plot() const {return getLocalBounds().withTrimmedLeft(30).withTrimmedRight(8).withTrimmedTop(23).withTrimmedBottom(18);}
    int indexAt(int x) const {
        if (until>from) {
            auto marks=columns();
            auto it=std::upper_bound(marks.begin(),marks.end(),float(x),[](float pos,const auto& mark){return pos<mark.first;});
            return std::max(0,int(it-marks.begin())-1);
        }
        const auto r=plot();
        return juce::jlimit(0,notes.size()-1,int(int64_t(x-r.getX())*notes.size()/std::max(1,r.getWidth())));
    }
    void selectThrough(int i) {
        const juce::Range<int> span{std::min(anchor,i),std::max(anchor,i)+1};
        if (span!=selection) {selection=span; if (selectionChanged) selectionChanged();}
    }
};
}
