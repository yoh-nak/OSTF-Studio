#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace ostfstudio::tools {
enum class TabGlyph { none, notes, sections, chords, track, takes, blend, even, rise, fall, pulse, offset };
class ToolTab final : public juce::TextButton {
public:
    ToolTab(const juce::String& name,TabGlyph g):TextButton(name),glyph(g) {setTitle(name);setTooltip(name);setWantsKeyboardFocus(true);}
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        const auto box=getLocalBounds().toFloat().reduced(1);
        const bool active=getToggleState();
        g.setColour(juce::Colour(active?0xff25534f:over||down?0xff344a53:0xff25333c));g.fillRoundedRectangle(box,4);
        g.setColour(juce::Colour(active||hasKeyboardFocus(false)?0xff83e0c7:0xff52616a));g.drawRoundedRectangle(box,4,active?1.6f:1.f);
        auto area=getLocalBounds().reduced(6,2);
        g.setColour(juce::Colour(active?0xffb1f5e3:0xffdde9ea));
        if (glyph!=TabGlyph::none) {
            const auto icon=area.removeFromLeft(20).withSizeKeepingCentre(16,14);
            const int x=icon.getX(), y=icon.getY();
            for (int i=0;i<4;++i) {
                if (glyph==TabGlyph::sections) g.fillRect(x+4*i,y+2,3,10);
                else if (glyph==TabGlyph::track || glyph==TabGlyph::takes) g.fillRect(x+(glyph==TabGlyph::takes?i:0),y+3*i,14-i,2);
                else if (glyph==TabGlyph::notes || glyph==TabGlyph::chords) g.fillRect(x+(glyph==TabGlyph::notes?i*3:1),y+11-i*3,6,2);
                else {
                    const int h=glyph==TabGlyph::rise?3+i*3:glyph==TabGlyph::fall?12-i*3:glyph==TabGlyph::pulse?(i%2?4:12):glyph==TabGlyph::blend?4+i*2:glyph==TabGlyph::offset?7:9;
                    g.fillRect(x+4*i,y+13-h,2,h);
                }
            }
        }
        g.setFont(juce::FontOptions(13.f,active?juce::Font::bold:juce::Font::plain));
        g.drawFittedText(getButtonText(),area,juce::Justification::centred,1);
    }
private: TabGlyph glyph;
};
class ToolTabs final : public juce::Component {
public:
    struct Item {int id; juce::String name; TabGlyph glyph=TabGlyph::none; bool operator==(const Item&) const = default;};
    std::function<void(int)> changed;
    ToolTabs() {view.setViewedComponent(&content,false);view.setScrollBarsShown(false,true);view.setScrollBarThickness(7);addAndMakeVisible(view);}
    ~ToolTabs() override {view.setViewedComponent(nullptr);}
    void setItems(std::vector<Item> newItems) {
        if (items==newItems) return;
        selected.reset();buttons.clear();items=std::move(newItems);
        for (const auto& item:items) {
            auto b=std::make_unique<ToolTab>(item.name,item.glyph);
            b->onClick=[this,id=item.id]{auto callback=changed;if(callback) callback(id);};
            content.addAndMakeVisible(*b);buttons.push_back(std::move(b));
        }
        resized();
    }
    void select(int id) {
        if (selected && *selected==id) return;
        selected=id;
        for(size_t i=0;i<buttons.size();++i) {
            auto& b=*buttons[i]; const bool on=items[i].id==id;
            b.setToggleState(on,juce::dontSendNotification);
            if(on && getWidth()>0) {
                if(b.getX()<view.getViewPositionX()) view.setViewPosition(b.getX(),0);
                else if(b.getRight()>view.getViewPositionX()+getWidth()) view.setViewPosition(b.getRight()-getWidth(),0);
            }
        }
    }
    void resized() override {
        view.setBounds(getLocalBounds());std::vector<int> widths;
        int total=0;const juce::Font font(juce::FontOptions(13.f,juce::Font::bold));
        for (auto& i:items) {const int w=std::max(51,18+(i.glyph==TabGlyph::none?0:20)+juce::roundToInt(juce::GlyphArrangement::getStringWidth(font,i.name)));widths.push_back(w);total+=w;}
        const int h=std::max(0,getHeight()-(total>getWidth()?7:0));
        content.setSize(std::max(total,getWidth()),h);
        int x=0;for(size_t i=0;i<buttons.size();++i){buttons[i]->setBounds(x,0,widths[i],h);x+=widths[i];}
        if(selected){const int id=*selected;selected.reset();select(id);}
    }
private:
    std::optional<int> selected;
    juce::Component content;juce::Viewport view;
    std::vector<Item> items;std::vector<std::unique_ptr<ToolTab>> buttons;
};
}
