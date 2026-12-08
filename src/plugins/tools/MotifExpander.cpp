#include "SelectionToolProcessor.h"
#include "SectionToolPanel.h"
#if !defined(OSTF_NATIVE_TOOL)
#include "MotifDiscovery.h"
#endif
#include "../StudioToolEditor.h"

namespace {
using namespace ostfstudio::tools;
class Motif final : public SelectionToolProcessor<motifNotes> {
public:
    Motif():SelectionToolProcessor("OSTF Motif Expander") {}
#if !defined(OSTF_NATIVE_TOOL)
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        if (std::memcmp(id,draft::discovery_iid,16)==0) {
            *out=static_cast<draft::IToolDiscovery*>(new StudioToolDiscovery(motifDescriptor));return Steinberg::kResultOk;
        }
        return SelectionToolProcessor::queryIAudioProcessor(id,out);
    }
#endif
    juce::AudioProcessorEditor* createEditor() override;
};
class Editor final : public ostfstudio::StudioToolEditor,private juce::Timer {
public:
    explicit Editor(Motif& processor):StudioToolEditor(processor),proc(processor) {
        auto button=[&](juce::TextButton& b,const char* en,const char* ja,const char* action) {
            b.setButtonText(toolText(en,ja));b.setTitle(b.getButtonText());b.onClick=[this,action]{run(action);};addAndMakeVisible(b);
        };
        button(capture,"Capture selection","選択ノートを取得","capture");
        button(local,"Generate","変奏する","generate");button(ai,"AI variation","AIで変奏","ai");
        addChildComponent(aiBusy);
        button(original,"Hear source","元を試聴","original");button(listen,"Hear variation","案を試聴","listen");
        button(stop,"Stop","停止","stop");button(fork,"New take here","同位置に別テイク","fork");
        button(place,"Place at cursor","カーソルの空きへ","place");
        ai.setTooltip(toolText("Send the captured notes and variation settings to the connected AI.","取得した音符と変奏設定を接続中のAIへ送ります。"));
        place.setTooltip(toolText("Select a MIDI track and place the cursor in a gap.","配置先のMIDIトラックを選び、空き区間にカーソルを置きます。"));
        fork.setColour(juce::TextButton::buttonColourId,findColour(juce::TextButton::buttonOnColourId));
        for (auto* c:std::initializer_list<juce::Component*>{&title,&target,&destination,&style,&similarity,&amount,&message}) addAndMakeVisible(c);
        title.setText("OSTF Motif Expander",juce::dontSendNotification);title.setFont(juce::FontOptions(23,juce::Font::bold));
        style.setItems({{0,toolText("Auto","自動"),TabGlyph::blend},{1,toolText("Ending","語尾"),TabGlyph::fall},
            {2,toolText("Rhythm","リズム"),TabGlyph::pulse},{3,toolText("Duration","音価"),TabGlyph::even},
            {4,toolText("Contour","旋律線"),TabGlyph::rise},{5,toolText("Sequence","反復進行"),TabGlyph::notes}});
        const auto saved=proc.settings.read();
        mode=std::clamp(int(saved.getProperty("mode",0)),0,5);style.select(mode);
        style.changed=[this](int m){mode=m;persist();};
        amount.setText(toolText("Similarity","類似度"),juce::dontSendNotification);
        similarity.setRange(20,95,1);similarity.setTextBoxStyle(juce::Slider::TextBoxRight,false,58,23);similarity.setTextValueSuffix("%");
        similarity.setTitle(amount.getText());similarity.setValue(double(saved.getProperty("similarity",70)));
        similarity.onValueChange=[this]{persist();};
        setResizable(true,true);setResizeLimits(660,390,1500,960);setSize(860,495);
        run("status");startTimerHz(2);
    }
    void resized() override {
        aiBusy.setBounds(getLocalBounds());
        auto a=getLocalBounds().reduced(14);
        auto row=a.removeFromTop(36);capture.setBounds(row.removeFromRight(146).reduced(2));title.setBounds(row);
        target.setBounds(a.removeFromTop(27));style.setBounds(a.removeFromTop(34));row=a.removeFromTop(36);
        ai.setBounds(row.removeFromRight(102).reduced(2));local.setBounds(row.removeFromRight(104).reduced(2));
        amount.setBounds(row.removeFromLeft(80));similarity.setBounds(row.reduced(2));
        row=a.removeFromBottom(29);destination.setBounds(row.removeFromRight(row.getWidth()/2));message.setBounds(row);
        row=a.removeFromBottom(38);
        place.setBounds(row.removeFromRight(142).reduced(2));fork.setBounds(row.removeFromRight(142).reduced(2));
        original.setBounds(row.removeFromLeft(98).reduced(2));listen.setBounds(row.removeFromLeft(108).reduced(2));stop.setBounds(row.removeFromLeft(56).reduced(2));
        chart=a.reduced(2,6);
    }
    void paint(juce::Graphics& g) override {
        StudioToolEditor::paint(g);
        if (chart.getWidth()<40 || chart.getHeight()<60) return;
        auto a=chart;auto upper=a.removeFromTop(a.getHeight()/2);
        int low=127,high=0;
        for (auto key:{"source","idea"}) if (auto* notes=state[key].getArray()) for (auto& n:*notes){low=std::min(low,int(n["pitch"]));high=std::max(high,int(n["pitch"]));}
        auto lane=[&](juce::Rectangle<int> area,const char* key,const juce::String& label,juce::Colour colour) {
            g.setColour(ostfstudio::console::ToolPalette(face).surface);g.fillRoundedRectangle(area.reduced(0,1).toFloat(),5);
            area.reduce(12,7);g.setColour(colour);g.setFont(14.f);g.drawText(label,area.removeFromTop(19),juce::Justification::centredLeft);
            const float h=float(area.getHeight())/float(std::max(5,high-low+3));
            const double px=double(area.getWidth())/std::max<juce::int64>(1,juce::int64(state["span"]));
            const auto* notes=state[key].getArray();
            if (!notes || notes->isEmpty()) {
                g.setColour(juce::Colour(0xffa1b1b8));g.drawText(std::strcmp(key,"source")==0?toolText("Capture piano-roll notes","ピアノロールでノートを選んで取得"):toolText("Generate a variation to compare","変奏すると、ここで元のフレーズと比較できます"),area,juce::Justification::centred);return;
            }
            const auto ppq=std::max(1,int(state.getProperty("ppq",480)));
            juce::int64 step=ppq;
            while (px*step<50 && step<juce::int64(state["span"])/2) step*=2;
            g.setColour(juce::Colour(0xff344852));
            for (juce::int64 t=0;t<juce::int64(state["span"]);t+=step)
                g.drawVerticalLine(area.getX()+int(t*px),float(area.getY()),float(area.getBottom()));
            g.setColour(colour);
            for (const auto& n:*notes) {
                float x=float(area.getX()+px*double(n["at"])),y=float(area.getY())+h*(high-int(n["pitch"])+1);
                g.fillRoundedRectangle(x,y,std::max(1.f,float(px*double(n["length"]))-1.f),std::clamp(h-1.f,2.f,10.f),1.f);
            }
        };
        lane(upper,"source",toolText("Source","元のモチーフ"),juce::Colour(0xff8edacd));
        lane(a,"idea",toolText("Variation","変奏案"),juce::Colour(0xffffc575));
    }
private:
    Motif& proc;int mode=0;juce::var state;ToolTabs style;juce::Label title,target,destination,amount,message;
    juce::Slider similarity;juce::TextButton capture,local,original,listen,stop,fork,place;juce::Rectangle<int> chart;
    ostfstudio::AiGenerationButton ai;
    ostfstudio::AiGenerationOverlay aiBusy;
    juce::var send(const juce::var& req) {
        juce::var r;if (proc.host.request) proc.host.request(proc.host.context,juce::JSON::toString(req,true).toRawUTF8(),&r,
            [](void* ptr,const char* json){*static_cast<juce::var*>(ptr)=juce::JSON::parse(juce::String::fromUTF8(json));});
        return r;
    }
    void persist() {proc.settings.replace(toolObject({{"mode",mode},{"similarity",int(similarity.getValue())}}));send(toolObject({{"action","settingsChanged"}}));}
    void showDestination(const juce::String& value) {
        destination.setText(value.isEmpty()?juce::String{}:toolText("Cursor: ","カーソル　")+value,juce::dontSendNotification);
        destination.setJustificationType(juce::Justification::centredRight);
    }
    void timerCallback() override {
        if (bool(state["pending"])) {run("status");return;}
        if (!state["source"].size()) return;
        const auto current=send(toolObject({{"action","cursor"}}));
        if (!bool(current["captured"])) run("status");
        else showDestination(current["destination"].toString());
    }
    void run(const juce::String& action) {
        auto r=send(toolObject({{"action",action},{"mode",mode},{"similarity",int(similarity.getValue())}}));
        if (r.hasProperty("error")) {
            if (action == "status" && aiBusy.isVisible()) {
                aiBusy.setVisible(false);
                if (auto* data = state.getDynamicObject()) data->setProperty("pending",false);
                ai.setEnabled(state["source"].size() > 0);
            }
            message.setText(r["error"].toString(),juce::dontSendNotification);
            return;
        }
        if (action=="stop") return;
        state=r;
        const bool src=state["source"].size()>0,idea=state["idea"].size()>0,waiting=bool(state["pending"]);
        capture.setEnabled(proc.host.request!=nullptr);local.setEnabled(src);ai.setEnabled(src && !waiting);
        original.setEnabled(src && !waiting);listen.setEnabled(idea && !waiting);fork.setEnabled(idea && !waiting && bool(state["canFork"]));place.setEnabled(idea && !waiting);
        target.setText(state["label"].toString(),juce::dontSendNotification);
        showDestination(state["destination"].toString());
        const auto operation = toolText("Generating a motif variation...","AIがモチーフの変奏案を作成中です…");
        if (waiting && !aiBusy.isVisible()) aiBusy.show(operation,toolText("Studio AI","Studio AI"));
        else if (!waiting) aiBusy.setVisible(false);
        message.setText(waiting?operation:state["message"].toString(),juce::dontSendNotification);
        repaint();
    }
};
juce::AudioProcessorEditor* Motif::createEditor(){return new Editor(*this);}
}
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeMotifExpander() { return std::make_unique<Motif>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Motif();}
#endif
