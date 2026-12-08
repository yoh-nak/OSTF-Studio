#include "../StudioToolEditor.h"
#include "SelectionToolProcessor.h"
#if !defined(OSTF_NATIVE_TOOL)
#include "StudioToolDiscovery.h"
#endif
#include "SectionToolPanel.h"
#include "PracticeBank.h"
#include <PracticeResources.h>
#include <juce_javascript/juce_javascript.h>

namespace {
using namespace juce;
using namespace ostfstudio::tools;

class PracticeProcessor final : public SelectionToolProcessor<practiceNotes> {
public:
    PracticeProcessor() : SelectionToolProcessor("OSTF Practice Drummer") {}
#if !defined(OSTF_NATIVE_TOOL)
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        if (!std::memcmp(id,draft::discovery_iid,16)) {
            constexpr auto descriptor=R"({"revisions":[1],"operations":[{"operation":"org.ostf.studio.generate-practice-drums","target":"track","requiredHostFeatures":["org.ostf.studio.section-tool","edit-transaction"]}]})";
            *out=static_cast<draft::IToolDiscovery*>(new StudioToolDiscovery(descriptor));
            return Steinberg::kResultOk;
        }
        return SelectionToolProcessor::queryIAudioProcessor(id,out);
    }
#endif
    AudioProcessorEditor* createEditor() override;
};

class PracticeEditor final : public ostfstudio::StudioToolEditor, private Timer {
public:
    explicit PracticeEditor(PracticeProcessor& p) : StudioToolEditor(p), proc(p) {
        const auto saved=proc.settings.read();
        title.setText("OSTF Practice Drummer",dontSendNotification);
        title.setFont(FontOptions(23.f,Font::bold));
        for (auto* c:std::initializer_list<Component*>{&title,&status,&mode,&read,&listen,&stop,&apply}) addAndMakeVisible(c);
        mode.setItems({{0,toolText("Drums","ドラム")},{1,toolText("Click","クリック")},{2,toolText("Drums + click","ドラム＋クリック")}});
        modeValue=jlimit(0,2,int(saved.getProperty("mode",0)));
        mode.select(modeValue);
        mode.changed=[this](int v){modeValue=v; changed();};
        menu(0,toolText("Practice preset","練習プリセット"),practiceBank::preset);
        menu(1,toolText("Style","スタイル"),practiceBank::style);
        menu(2,toolText("Pattern","パターン"),practiceBank::pattern);
        menu(3,toolText("Subdivision","音価"),practiceBank::tempo_mode);
        menu(4,toolText("Fill every","フィルの間隔"),practiceBank::fill);
        menu(5,toolText("Fill type","フィルの種類"),practiceBank::fill_type);
        const char* spans[]{"1","2","4","8"};
        menu(6,toolText("Bars from cursor","カーソルからの小節数"),spans);
        for (int i=0;i<7;++i) {
            int initial=i==4 || i==6 ? 2 : 0;
            const auto values=saved["menus"];
            if (values.isArray() && values.size()==7) initial=int(values[i]);
            menus[i].setSelectedItemIndex(jlimit(0,menus[i].getNumItems()-1,initial),dontSendNotification);
            menus[i].onChange=[this,i]{
                if (i==0 && menus[0].getSelectedItemIndex()>0) {
                    const auto& row=practiceBank::presets[menus[0].getSelectedItemIndex()-1];
                    for (auto [field,column]:{std::pair{1,1},{2,2},{3,4},{4,6}})
                        menus[field].setSelectedItemIndex(row[column],dontSendNotification);
                    menus[5].setSelectedItemIndex(0,dontSendNotification);
                    for (int k=0;k<3;++k) dynamics[k].setValue(row[7+k],dontSendNotification);
                } else if (i!=0 && i!=6) menus[0].setSelectedItemIndex(0,dontSendNotification);
                changed();
            };
        }
        const char* keys[]{"intensity","swing","human"};
        const String captions[]{toolText("Intensity","強さ"),toolText("Swing","スウィング"),toolText("Humanize","揺らぎ")};
        for (int i=0;i<3;++i) {
            auto& s=dynamics[i]; addAndMakeVisible(s); addAndMakeVisible(dynamicLabels[i]);
            dynamicLabels[i].setText(captions[i],dontSendNotification);
            s.setSliderStyle(Slider::LinearHorizontal); s.setTextBoxStyle(Slider::TextBoxRight,false,42,24);
            s.setTitle(captions[i]); s.setRange(i==1?50:0,i==0?100:i==1?75:30,1);
            s.setValue(saved.getProperty(keys[i],i==0?55:i==1?50:4),dontSendNotification);
            s.onValueChange=[this]{menus[0].setSelectedItemIndex(0,dontSendNotification); changed();};
        }
        const char* names[]{"Kick","Snare","Closed HH","Open HH","Low tom","Mid tom","High tom","Crash","Ride","Click 1","Click 2"};
        const int gm[]{36,38,42,46,41,45,48,49,51,76,77};
        for (int i=0;i<11;++i) {
            addAndMakeVisible(pads[i]); addAndMakeVisible(padLabels[i]);
            padLabels[i].setText(names[i],dontSendNotification); pads[i].setTitle(names[i]);
            pads[i].setSliderStyle(Slider::IncDecButtons); pads[i].setRange(0,127,1);
            pads[i].setIncDecButtonsMode(Slider::incDecButtonsDraggable_Vertical);
            pads[i].setTextBoxStyle(Slider::TextBoxAbove,false,46,20);
            pads[i].setValue(saved["map"].size()==11?int(saved["map"][i]):gm[i],dontSendNotification);
            pads[i].onValueChange=[this]{changed();};
        }
        read.setButtonText(toolText("Read cursor","カーソル位置を取得"));
        listen.setButtonText(toolText("Loop audition","ループ試聴"));
        stop.setButtonText(toolText("Stop","停止"));
        apply.setButtonText(toolText("Write MIDI","MIDIを書き込む"));
        apply.setComponentID("practice-apply");
        read.onClick=[this]{refresh();};
        listen.onClick=[this]{perform("practiceListen");};
        apply.onClick=[this]{perform("practiceApply");};
        stop.onClick=[this]{call("stop");};
        scriptReady=engine.execute(String::fromUTF8(PracticeData::PracticeGrooves_js,PracticeData::PracticeGrooves_jsSize)).wasOk();
        setResizable(true,true); setResizeLimits(740,525,1350,920); setSize(850,560);
        refresh(); startTimerHz(20);
    }

    void resized() override {
        auto a=getLocalBounds().reduced(16);
        auto top=a.removeFromTop(39); read.setBounds(top.removeFromRight(146)); mode.setBounds(top.removeFromRight(300).reduced(3)); title.setBounds(top);
        auto foot=a.removeFromBottom(36);
        apply.setBounds(foot.removeFromRight(150).reduced(2)); stop.setBounds(foot.removeFromRight(70).reduced(2));
        listen.setBounds(foot.removeFromRight(128).reduced(2)); status.setBounds(foot);
        auto map=a.removeFromBottom(69);
        for (int i=0;i<11;++i) {auto cell=map.removeFromLeft(map.getWidth()/(11-i)).reduced(2);
            padLabels[i].setBounds(cell.removeFromTop(20)); pads[i].setBounds(cell);}
        auto controls=a.removeFromBottom(49);
        for (int i=0;i<3;++i) {auto cell=controls.removeFromLeft(controls.getWidth()/(3-i));
            dynamicLabels[i].setBounds(cell.removeFromTop(18)); dynamics[i].setBounds(cell);}
        for (int row=0;row<2;++row) {
            auto strip=a.removeFromTop(50);
            const int count=row==0?4:3;
            for (int col=0;col<count;++col) {
                const int index=row*4+col;
                auto cell=strip.removeFromLeft(strip.getWidth()/(count-col)).reduced(2);
                labels[index].setBounds(cell.removeFromTop(17)); menus[index].setBounds(cell);
            }
        }
        monitor=a.reduced(2,8);
    }
    void paint(Graphics& g) override {
        StudioToolEditor::paint(g);
        g.setColour(ostfstudio::console::ToolPalette(face).surface); g.fillRoundedRectangle(monitor.toFloat(),7);
        const auto bars=context["bars"];
        if (!bars.size()) return;
        auto area=monitor.reduced(13,8);
        auto header=area.removeFromTop(24);
        const auto& bar=bars[jlimit(0,bars.size()-1,currentBar)];
        const int beats=bar["n"];
        g.setColour(Colour(0xffeaeee5));g.setFont(FontOptions(16.f,Font::bold));
        g.drawText(toolText("Bar ","小節 ")+bar["number"].toString()+"     "+String(beats)+"/"+bar["d"].toString()+"     "+String(double(bar["bpm"]),1)+" BPM",header,Justification::centredLeft);
        auto lamps=area.removeFromTop(jmin(35,area.getHeight()/3));
        for (int i=0;i<beats;++i) {
            auto lamp=lamps.removeFromLeft(lamps.getWidth()/(beats-i)).reduced(2,3);
            g.setColour(i==currentBeat?Colour(0xffefbc68):Colour(i==0?0xff436563:0xff30454b));g.fillRoundedRectangle(lamp.toFloat(),4);
            g.setColour(i==currentBeat?Colours::black:Colours::white);g.drawText(String(i+1),lamp,Justification::centred);
        }
        area.removeFromTop(7);
        auto laneNames=area.removeFromLeft(65);
        const float laneHeight=float(area.getHeight())/11;
        for (int voice=0;voice<11;++voice) {
            const int y=area.getY()+roundToInt(voice*laneHeight);
            g.setColour(Colour(0xff2d4148));
            g.drawHorizontalLine(y,float(area.getX()),float(area.getRight()));
            g.setColour(Colour(0xffb8c9cc));g.setFont(FontOptions(jlimit(8.f,12.f,laneHeight)));
            g.drawText(padLabels[voice].getText(),laneNames.getX(),y,laneNames.getWidth()-4,
                       jmax(1,roundToInt(laneHeight)),Justification::centredRight);
        }
        const double first=bars[0]["at"], last=bars[bars.size()-1]["end"];
        const auto x=[&](double t){return float(area.getX()+area.getWidth()*(t-first)/(last-first));};
        for (const auto& b:*bars.getArray()) {
            const double at=b["at"],end=b["end"];
            const int beatsInBar=b["n"];
            for (int beat=0;beat<beatsInBar;++beat) {
                g.setColour(beat==0?Colour(0xff547077):Colour(0xff2c4149));
                g.drawVerticalLine(roundToInt(x(at+(end-at)*beat/beatsInBar)),float(area.getY()),float(area.getBottom()));
            }
        }
        if (const auto* list=hits.getArray()) for (const auto& hit:*list) {
            int voice=0;while(voice<10 && int(pads[voice].getValue())!=int(hit[2])) ++voice;
            const float h=float(area.getHeight())/11;
            g.setColour(voice>=9?Colour(0xffedb860):Colour(0xff79d4bb));g.setOpacity(0.4f+int(hit[3])/215.f);
            g.fillRect(x(hit[0]),area.getY()+voice*h,jmax(2.f,x(hit[1])-x(hit[0])),jmax(2.f,h-1));
        }
        if (cursor>=first && cursor<last) {g.setColour(Colours::white);g.drawVerticalLine(roundToInt(x(double(cursor))),float(area.getY()),float(area.getBottom()));}
    }
private:
    PracticeProcessor& proc;
    JavascriptEngine engine;
    bool scriptReady=false;
    ToolTabs mode;
    int modeValue=0,currentBeat=-1,currentBar=0;
    juce::int64 cursor=-1;
    Label title,status,labels[7],dynamicLabels[3],padLabels[11];
    ComboBox menus[7];
    Slider dynamics[3],pads[11];
    TextButton read,listen,stop,apply;
    var context,hits;
    Rectangle<int> monitor;
    template<size_t N> void menu(int i,String name,const char* const (&items)[N]) {
        addAndMakeVisible(labels[i]);labels[i].setText(name,dontSendNotification);
        addAndMakeVisible(menus[i]);menus[i].setTitle(name);
        for (int k=0;k<int(N);++k) menus[i].addItem(items[k],k+1);
    }
    var settings() const {
        Array<var> indices,map;
        for (const auto& menu:menus) indices.add(menu.getSelectedItemIndex());
        for (const auto& pad:pads) map.add(int(pad.getValue()));
        return toolObject({{"menus",indices},{"mode",modeValue},{"style",indices[1]},{"pattern",indices[2]},
            {"division",indices[3]},{"fill",indices[4]},{"fillType",indices[5]},{"intensity",int(dynamics[0].getValue())},
            {"swing",int(dynamics[1].getValue())},{"human",int(dynamics[2].getValue())},{"map",map}});
    }
    var call(String action) {
        if (!proc.host.request) return toolObject({{"error",toolText("Open on a MIDI track in OSTF Studio.","StudioのMIDIトラックで開いてください。")}});
        var reply;
        auto message=toolObject({{"action",action},{"length",1<<menus[6].getSelectedItemIndex()}});
        if (action=="practiceApply" || action=="practiceListen") {
            message.getDynamicObject()->setProperty("hits",hits);
            message.getDynamicObject()->setProperty("stamp",context["stamp"]);
        }
        proc.host.request(proc.host.context,JSON::toString(message,true).toRawUTF8(),&reply,[](void* o,const char* s){*static_cast<var*>(o)=JSON::parse(String::fromUTF8(s));});
        return reply;
    }
    void changed() {call("stop");proc.settings.replace(settings());call("settingsChanged");refresh();}
    void refresh() {
        context=call("practiceContext");
        hits=var{};
        String message=context["error"].toString();
        if (scriptReady && context["bars"].size()>0) {
            Result result=Result::ok();
            const auto source="JSON.stringify(makePractice("+JSON::toString(settings(),true)+","+JSON::toString(context["bars"],true)+"))";
            hits=JSON::parse(engine.evaluate(source,&result).toString());
            if (result.failed()) message=result.getErrorMessage();
            else message=String(context["bars"].size())+toolText(" bars"," 小節")+" · "+String(hits.size())+toolText(" hits"," 打点");
        }
        if (!scriptReady) message=toolText("Pattern engine unavailable","パターンを読み込めません");
        status.setText(message,dontSendNotification);status.setTooltip(message);
        listen.setEnabled(hits.size()>0);apply.setEnabled(hits.size()>0);repaint();
    }
    void perform(String action) {
        const auto result=call(action);
        if (result.hasProperty("error")) {
            const auto error=result["error"].toString();
            refresh();status.setText(error,dontSendNotification);status.setTooltip(error);
        } else if (action=="practiceApply") {
            refresh();status.setText(String(int(result["count"]))+toolText(" notes added"," 音を追加"),dontSendNotification);
        }
    }
    void timerCallback() override {
        if (!context["bars"].size()) return;
        auto reply=call("practicePosition");const juce::int64 tick=reply.getProperty("tick",-1);
        if (tick==cursor) return;
        cursor=tick;currentBeat=-1;currentBar=0;
        const auto bars=context["bars"];
        for(int i=0;i<bars.size();++i) {
            const juce::int64 start=bars[i]["at"],end=bars[i]["end"];
            if (tick>=start && tick<end) {currentBar=i;currentBeat=int((tick-start)*int(bars[i]["n"])/(end-start));break;}
        }
        repaint(monitor);
    }
};

AudioProcessorEditor* PracticeProcessor::createEditor() {return new PracticeEditor(*this);}
}
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makePracticeDrummer() { return std::make_unique<PracticeProcessor>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new PracticeProcessor;}
#endif
