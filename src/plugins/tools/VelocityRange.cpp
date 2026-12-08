#include "../StudioToolEditor.h"
#include "SelectionToolProcessor.h"
#include "SectionToolPanel.h"
#include "VelocityProposal.h"

namespace {
using namespace juce;
using namespace ostfstudio::tools;

struct Range {
    // Keep both endpoints coherent when a host queries or restores plug-in state.
    std::atomic<int> bounds{(48 << 8) | 112};
    VelocityCurve get() const {
        const int value=bounds.load();
        return {0,value >> 8,value & 127};
    }
};
class Processor final : public SelectionToolProcessor<selectedVelocity> {
public:
    Processor() : SelectionToolProcessor("OSTF Velocity Range") {}
    std::shared_ptr<Range> range=std::make_shared<Range>();
    AudioProcessorEditor* createEditor() override;
#if defined(OSTF_NATIVE_TOOL)
    std::string descriptor() const override { return velocityDescriptor; }
    juce::Result propose(const std::string& request, std::string& reply) override {
        return proposeVelocity(request, range->get(), reply);
    }
#else
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (std::memcmp(id,velocityDraft::discovery_iid,16) && std::memcmp(id,velocityDraft::velocity_proposal_iid,16) && std::memcmp(id,velocityDraft::tool_proposal_iid,16))
            return SelectionToolProcessor::queryIAudioProcessor(id,out);
        auto* api=new VelocityProposal([state=range] {return state->get();});
        const auto result=api->queryInterface(id,out);
        api->release();
        return result;
    }
#endif
    void getStateInformation(MemoryBlock& data) override {
        auto curve=range->get();
        const auto json=JSON::toString(Array<var>{curve.floor,curve.ceiling},true);
        data.replaceAll(json.toRawUTF8(),json.getNumBytesAsUTF8());
    }
    void setStateInformation(const void* bytes,int length) override {
        if (!bytes || length<=0 || length>64) return;
        auto data=JSON::parse(String::fromUTF8(static_cast<const char*>(bytes),length));
        if (data.isArray() && data.size()==2 && data[0].isInt() && data[1].isInt()) {
            const int lo=data[0],hi=data[1];
            if (lo>=1 && lo<=hi && hi<=127) range->bounds.store((lo<<8)|hi);
        }
    }
};

class Editor final : public ostfstudio::StudioToolEditor, private Timer {
public:
    explicit Editor(Processor& p) : StudioToolEditor(p),proc(p) {
        for (int i=0;i<2;++i) {
            auto& slider=sliders[i];
            labels[i].setText(i ? toolText("Ceiling","上限") : toolText("Floor","下限"),dontSendNotification);
            slider.setTitle(labels[i].getText());
            slider.setRange(1,127,1); slider.setSliderStyle(Slider::LinearHorizontal);
            slider.setTextBoxStyle(Slider::TextBoxRight,false,48,22);
            slider.onValueChange=[this,i] {
                const int value=int(sliders[i].getValue());
                auto curve=proc.range->get();
                if (i) {curve.ceiling=value; curve.floor=std::min(curve.floor,value);}
                else {curve.floor=value; curve.ceiling=std::max(curve.ceiling,value);}
                proc.range->bounds.store((curve.floor<<8)|curve.ceiling);
                request("settingsChanged");
                sync();
            };
            addAndMakeVisible(labels[i]); addAndMakeVisible(slider);
        }
        refresh.setButtonText(toolText("Read selection","選択を取得"));
        refresh.onClick=[this]{preview();};
        apply.setButtonText(toolText("Apply","適用"));
        apply.onClick=[this]{
            const auto result=request("applyVelocityProposal");
            preview();
            if (result.hasProperty("error")) status.setText(result["error"].toString(),dontSendNotification);
        };
        for (auto* c : std::initializer_list<Component*>{&refresh,&apply,&status}) addAndMakeVisible(c);
        setSize(530,300);
        sync();
        startTimerHz(4);
    }
    void resized() override {
        auto r=getLocalBounds().reduced(16);
        refresh.setBounds(r.removeFromTop(32).removeFromRight(135));
        auto foot=r.removeFromBottom(34);
        apply.setBounds(foot.removeFromRight(95)); status.setBounds(foot);
        for (int i=1;i>=0;--i) {
            auto line=r.removeFromBottom(31);
            labels[i].setBounds(line.removeFromLeft(75));
            sliders[i].setBounds(line);
        }
        graph=r.reduced(2,8);
    }
    void paint(Graphics& g) override {
        StudioToolEditor::paint(g);
        g.setColour(Colour(0xffe6ece9)); g.setFont(FontOptions(21.f,Font::bold));
        g.drawText(proc.name,16,12,getWidth()-180,39,Justification::centredLeft);
        g.setColour(ostfstudio::console::ToolPalette(face).surface); g.fillRoundedRectangle(graph.toFloat(),4);
        auto r=graph.toFloat().reduced(14,9);
        auto box=r.withTrimmedTop(16);
        g.setColour(Colour(0xffa9bdc8)); g.setFont(12.f);
        g.drawText(toolText("Input velocity → output velocity","入力ベロシティー → 出力ベロシティー"),r.removeFromTop(15),Justification::centredLeft);
        const auto y=[&](int v){return box.getBottom()-box.getHeight()*(v-1)/126.f;};
        const auto x=[&](int v){return box.getX()+box.getWidth()*(v-1)/126.f;};
        g.setColour(Colour(0xff55636c)); g.drawLine(x(1),y(1),x(127),y(127),1);
        auto curve=proc.range->get();
        Path line; line.startNewSubPath(x(1),y(curve.floor));
        line.lineTo(x(curve.floor),y(curve.floor)); line.lineTo(x(curve.ceiling),y(curve.ceiling)); line.lineTo(x(127),y(curve.ceiling));
        g.setColour(Colour(0xff8adcc1)); g.strokePath(line,PathStrokeType(2.5f));
    }
private:
    var request(const char* action) {
        if (!proc.host.request) return toolObject({{"error",toolText("Apply in a compatible OSTF host.","対応OSTFホストから適用してください。")}});
        auto msg=toolObject({{"action",action},{"stamp",stamp}});
        var reply;
        proc.host.request(proc.host.context,JSON::toString(msg,true).toRawUTF8(),&reply,
            [](void* dst,const char* bytes){*static_cast<var*>(dst)=JSON::parse(String::fromUTF8(bytes));});
        return reply;
    }
    void preview() {
        auto reply=request("previewVelocityProposal");
        stamp=reply["stamp"].toString();
        const int count=reply["count"];
        apply.setEnabled(stamp.isNotEmpty() && count>0);
        status.setText(reply.hasProperty("error") ? reply["error"].toString() :
            String(count)+toolText(" notes to change"," 音符を変更"),dontSendNotification);
    }
    void sync() {
        const auto curve=proc.range->get();
        sliders[0].setValue(curve.floor,dontSendNotification);
        sliders[1].setValue(curve.ceiling,dontSendNotification);
        repaint(); preview();
    }
    void timerCallback() override {
        auto curve=proc.range->get();
        if (int(sliders[0].getValue())!=curve.floor || int(sliders[1].getValue())!=curve.ceiling) sync();
    }
    Processor& proc;
    String stamp;
    Slider sliders[2];
    Label labels[2],status;
    TextButton refresh,apply;
    Rectangle<int> graph;
};
AudioProcessorEditor* Processor::createEditor() {return new Editor(*this);}
}
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeVelocityRange() { return std::make_unique<Processor>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new Processor();}
#endif
