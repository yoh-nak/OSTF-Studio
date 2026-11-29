#include "SelectionToolProcessor.h"
#include "NoteSplitPlan.h"
#include "SectionToolPanel.h"
#include "ToolTabs.h"
#include "../StudioPluginEditor.h"
namespace {
using namespace ostfstudio::tools;
using S=SplitSettings;

juce::String encodeSplitProposal(const SplitPlan& plan) {
    juce::String proposal = "[";
    size_t bytes = 2; // The surrounding array brackets.
    constexpr size_t smallestStroke = sizeof(R"({"startTick":0,"endTick":1,"velocity":1})") - 1;
    for (const auto& group : plan.groups) {
        if (group.strokes.empty()) continue;
        if (group.strokes.size() > (splitProposalByteLimit - bytes) / smallestStroke) return {};
        juce::Array<juce::var> strokes;
        for (const auto& stroke : group.strokes)
            strokes.add(toolObject({{"startTick", stroke.at}, {"endTick", stroke.end}, {"velocity", stroke.velocity}}));
        const auto row = juce::JSON::toString(toolObject({{"noteId", group.id}, {"strokes", strokes}}), true);
        if (bytes > 2) { proposal += ","; ++bytes; }
        bytes += row.getNumBytesAsUTF8();
        if (bytes > splitProposalByteLimit) return {};
        proposal += row;
    }
    return proposal + "]";
}

class Splitter final : public SelectionToolProcessor<splitNotes> {
public:
    Splitter():SelectionToolProcessor("OSTF Note Split") {}
    juce::AudioProcessorEditor* createEditor() override;
};
class SplitEditor final : public ostfstudio::StudioPluginEditor,private juce::Timer {
public:
    explicit SplitEditor(Splitter& p):StudioPluginEditor(p),proc(p) {
        settings.decode(p.settings.read());
        title.setText("OSTF Note Split",juce::dontSendNotification);title.setFont(juce::FontOptions(22.f,juce::Font::bold));
        for(auto* c:std::initializer_list<juce::Component*>{&title,&modes,&lock,&status,&apply}) addAndMakeVisible(c);
        modes.setItems({{0,toolText("Even","均等"),TabGlyph::even},{1,toolText("Bar gradient","小節ごと"),TabGlyph::rise},{2,toolText("Continuous","連続変化"),TabGlyph::blend}});
        modes.changed=[this](int v){settings.v[S::mode]=v;update();};
        lock.setItems({{0,toolText("Free","自由")},{1,toolText("Bar","小節")},{2,toolText("Half bar","半小節")},{3,toolText("Beat","拍")}});
        lock.changed=[this](int v){settings.v[S::lock]=v;update();};
        const char* en[]{"","Start splits","End splits","Density curve","Cycle (bars)","Build timing","In-bar speed","Speed curve","","Gate %","Start velocity","End velocity","Velocity curve","Humanize %","Chance %"};
        const char* ja[]{"","開始分割数","終了分割数","密度カーブ","周期（小節）","変化の位置","小節内の加速","加速カーブ","","音価（%）","開始ベロシティ","終了ベロシティ","強弱カーブ","タイミングの揺れ（%）","発音率（%）"};
        for(int i=1;i<S::count;++i) if(i!=S::lock) {
            auto& s=controls[i];s.setRange(S::low[i],S::high[i],1);s.setValue(settings.v[i]);s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::TextBoxRight,false,45,22);s.setTitle(toolText(en[i],ja[i]));
            labels[i].setText(s.getTitle(),juce::dontSendNotification);addAndMakeVisible(labels[i]);addAndMakeVisible(s);
            s.onValueChange=[this,i]{settings.v[i]=int(controls[i].getValue());update();};
        }
        apply.setButtonText(toolText("Split selection","選択ノートを分割"));apply.setComponentID("split-selection");
        apply.onClick=[this]{
            auto request=toolObject({{"action","split"},{"section","selected"},{"stamp",snapshot["stamp"]},{"settings",settings.encode()}});
            if (int(snapshot["splitProposalBytes"]) == splitProposalByteLimit) {
                const auto wire = encodeSplitProposal(plan);
                if (wire.isNotEmpty()) request.getDynamicObject()->setProperty("proposal",wire);
            }
            auto r=send(request);
            refresh();
            if(r.hasProperty("error")) status.setText(r["error"].toString(),juce::dontSendNotification);
        };
        setResizable(true,true);setResizeLimits(600,490,1200,880);setSize(760,560);refresh();startTimerHz(5);
    }
    void resized() override {
        auto area=getLocalBounds().reduced(16);
        auto header=area.removeFromTop(34);apply.setBounds(header.removeFromRight(146));title.setBounds(header);
        area.removeFromTop(8);modes.setBounds(area.removeFromTop(34));status.setBounds(area.removeFromTop(25));
        graph=area.removeFromTop(std::clamp(area.getHeight()/3,70,142)).reduced(2);
        if (lock.isVisible()) lock.setBounds(area.removeFromTop(32));
        int idx=0;auto row=area;
        int visible=0;
        for(int i=1;i<S::count;++i) if(i!=S::lock && controls[i].isVisible()) ++visible;
        const int height=area.getHeight()/std::max(1,(visible+2)/3);
        for(int i=1;i<S::count;++i) if(i!=S::lock && controls[i].isVisible()) {
            if(idx%3==0) row=area.removeFromTop(height);
            auto cell=row.removeFromLeft((getWidth()-32)/3).reduced(4,1);
            labels[i].setBounds(cell.removeFromTop(16));controls[i].setBounds(cell);++idx;
        }
    }
    void paint(juce::Graphics& g) override {
        StudioPluginEditor::paint(g);g.setColour(juce::Colour(0xff162630));g.fillRoundedRectangle(graph.toFloat(),5);
        if(plan.groups.empty()) return;
        const int shown=std::min(6,int(plan.groups.size())); auto area=graph.reduced(8,6);
        const int h=std::max(2,area.getHeight()/shown);
        for(int i=0;i<shown;++i) {
            const auto& group=plan.groups[size_t(i)];
            const auto x=[&](juce::int64 tick){return area.getX()+float(double(tick-group.at)/(group.end-group.at)*area.getWidth());};
            int y=area.getY()+i*h;g.setColour(juce::Colour(0xff455865));g.drawHorizontalLine(y+h-1,float(area.getX()),float(area.getRight()));
            for(auto& s:group.strokes) {
                const float barH=std::max(2.f,(h-2)*s.velocity/127.f);
                g.setColour(juce::Colour(0xff85ddc4));g.fillRect(x(s.at),y+h-1-barH,std::max(1.f,x(s.end)-x(s.at)-1),barH);
            }
        }
    }
private:
    Splitter& proc;SplitSettings settings;SplitPlan plan;juce::var snapshot;
    juce::Label title,status;ToolTabs modes,lock;juce::TextButton apply;juce::Rectangle<int> graph;
    std::array<juce::Slider,S::count> controls;std::array<juce::Label,S::count> labels;
    Steinberg::uint64 revision=0;
    juce::var send(const juce::var& message) {
        juce::var r;
        if(proc.host.request) proc.host.request(proc.host.context,juce::JSON::toString(message,true).toRawUTF8(),&r,
            [](void* out,const char* s){*static_cast<juce::var*>(out)=juce::JSON::parse(s);});
        return r;
    }
    void timerCallback() override {
        Steinberg::uint64 next=0;
        if(proc.selectionHost.selection) proc.selectionHost.selection(proc.selectionHost.context,&next);
        if(next!=revision){revision=next;refresh();}
    }
    void refresh(){snapshot=send(toolObject({{"action","read"},{"section","selected"}}));update(false);}
    void update(bool persist=true) {
        if(persist) {proc.settings.replace(settings.encode());send(toolObject({{"action","settingsChanged"}}));}
        modes.select(settings.v[S::mode]);lock.select(settings.v[S::lock]);lock.setVisible(settings.v[S::mode]==2);
        for(int i=S::last;i<=S::speedCurve;++i) {
            bool on=settings.v[S::mode]!=0 && (i!=S::cycle || settings.v[S::mode]==1);
            if((i==S::speed || i==S::speedCurve) && settings.v[S::mode]==2 && settings.v[S::lock]) on=false;
            controls[i].setVisible(on);labels[i].setVisible(on);
        }
        resized();
        plan=splitPlan(snapshot,settings);
        status.setText(plan.overflow?toolText("Reduce the selection or density.","選択範囲か密度を減らしてください。"):
            plan.groups.empty()?toolText("Select one or more notes in this track’s piano roll.","このトラックのピアノロールでノートを1音以上選んでください。"):
            juce::String(int(plan.groups.size()))+toolText(" selected  /  "," 音選択  ／  ")+juce::String(int(plan.total))+toolText(" strokes"," 分割音"),juce::dontSendNotification);
        apply.setEnabled(plan.total>0 && !plan.overflow);repaint();
    }
};
juce::AudioProcessorEditor* Splitter::createEditor(){return new SplitEditor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Splitter();}
