#include "SelectionToolProcessor.h"
#include "NoteSplitPlan.h"
#include "SectionToolPanel.h"
#include "ToolTabs.h"
#include "../StudioToolEditor.h"
#include "ui/SdkToolProposals.h"
#if !defined(OSTF_NATIVE_TOOL)
#include "SharedToolProposal.h"
#endif
namespace {
using namespace ostfstudio::tools;
using S=SplitSettings;

juce::String encodeSplitProposal(const SplitPlan& plan) {
    juce::String proposal = "[";
    size_t bytes = 2; // The surrounding array brackets.
    const auto compact = juce::JSON::FormatOptions{}.withSpacing(juce::JSON::Spacing::none);
    constexpr size_t smallestStroke = sizeof(R"({"startTick":0,"endTick":1,"velocity":1})") - 1;
    for (const auto& group : plan.groups) {
        if (group.strokes.empty()) continue;
        if (group.strokes.size() > (splitProposalByteLimit - bytes) / smallestStroke) return {};
        juce::Array<juce::var> strokes;
        for (const auto& stroke : group.strokes)
            strokes.add(toolObject({{"startTick", stroke.at}, {"endTick", stroke.end}, {"velocity", stroke.velocity}}));
        const auto row = juce::JSON::toString(toolObject({{"noteId", group.id}, {"strokes", strokes}}), compact);
        if (bytes > 2) { proposal += ","; ++bytes; }
        bytes += row.getNumBytesAsUTF8();
        if (bytes > splitProposalByteLimit) return {};
        proposal += row;
    }
    return proposal + "]";
}

constexpr auto splitDescriptor = R"({"revisions":[1],"operations":[{"operation":"split-notes","target":"note-selection","requiredHostFeatures":["edit-transaction"]}]})";

std::string splitReply(const juce::var& selection, const SectionSettings& saved) {
    juce::Array<juce::var> notes;
    for (const auto& interval : *selection.getArray())
        notes.add(toolObject({{"id",interval["noteId"]},{"start",interval["startTick"]},{"end",interval["endTick"]}}));
    SplitSettings settings;
    settings.decode(saved.read());
    // The public request supplies intervals only. Even division is independent of meter and PPQ.
    settings.v[S::mode] = 0;
    const auto plan = splitPlan(toolObject({{"notes",notes}}), settings);
    return plan.overflow ? std::string{} : encodeSplitProposal(plan).toStdString();
}

#if !defined(OSTF_NATIVE_TOOL)
namespace draft = ostf::tools::vst3_draft;

class PublicNoteSplit final : public draft::IToolDiscovery, public draft::INoteSplitProposal, public draft::IToolProposal {
public:
    explicit PublicNoteSplit(std::shared_ptr<const SectionSettings> settings) : saved(std::move(settings)) {}

    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** out) override {
        using namespace Steinberg;
        if (!out) return kInvalidArgument;
        *out = nullptr;
        if (!std::memcmp(iid, draft::discovery_iid, 16) || !std::memcmp(iid, FUnknown_iid, 16))
            *out = static_cast<draft::IToolDiscovery*>(this);
        else if (!std::memcmp(iid, draft::tool_proposal_iid, 16))
            *out = static_cast<draft::IToolProposal*>(this);
        else if (!std::memcmp(iid, draft::note_split_proposal_iid, 16))
            *out = static_cast<draft::INoteSplitProposal*>(this);
        else return kNoInterface;
        addRef();
        return kResultOk;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return ++refs; }
    Steinberg::uint32 PLUGIN_API release() override {
        const auto count = --refs;
        if (!count) delete this;
        return count;
    }
    Steinberg::tresult PLUGIN_API getToolDescription(char* out, Steinberg::uint32 capacity, Steinberg::uint32* size) override {
        return draft::writeToolDescription(splitDescriptor, out, capacity, size);
    }
    Steinberg::tresult PLUGIN_API getProposal(const char* request, Steinberg::uint32 length,
            char* output, Steinberg::uint32 capacity, Steinberg::uint32* size) override {
        return ostfstudio::tools::dispatchProposal(*this, &PublicNoteSplit::getNoteSplitProposal, "split-notes", "note-selection",
                                                   request, length, output, capacity, size);
    }
    Steinberg::tresult PLUGIN_API getNoteSplitProposal(const char* input, Steinberg::uint32 length,
            char* out, Steinberg::uint32 capacity, Steinberg::uint32* size) override {
        if (!input || !length || length > draft::max_description_bytes || !size || (!out && capacity))
            return Steinberg::kInvalidArgument;
        const std::string bytes(input, length);
        if (!out || bytes != sizedInput) {
            const auto selection = ostfstudio::sdktool::readSplitSelection(bytes);
            if (!selection.isArray()) return Steinberg::kInvalidArgument;
            auto wire = splitReply(selection, *saved);
            if (wire.empty()) return Steinberg::kResultFalse;
            sizedInput = bytes;
            sizedReply = std::move(wire);
        }
        const auto result = draft::writeToolDescription(sizedReply, out, capacity, size);
        if (out && result == Steinberg::kResultOk) sizedInput.clear();
        return result;
    }
private:
    std::shared_ptr<const SectionSettings> saved;
    std::string sizedInput, sizedReply;
    std::atomic<Steinberg::uint32> refs{1};
};
#endif

class Splitter final : public SelectionToolProcessor<splitNotes> {
public:
    Splitter():SelectionToolProcessor("OSTF Note Split") {}
#if defined(OSTF_NATIVE_TOOL)
    std::string descriptor() const override { return splitDescriptor; }
    juce::Result propose(const std::string& request, std::string& reply) override {
        const auto fields = ostfstudio::sdktool::decodeRequest(request);
        if (!fields.isArray() || fields[0] != juce::var(1) || fields[1] != "split-notes" || fields[2] != "note-selection")
            return juce::Result::fail(TRANS("Unsupported OSTF tool contract."));
        const auto selection = ostfstudio::sdktool::readSplitSelection(fields[3].toString().toStdString());
        if (!selection.isArray()) return juce::Result::fail(TRANS("Invalid note edit."));
        reply = splitReply(selection, settings);
        return reply.empty() ? juce::Result::fail(TRANS("Could not read the note split proposal.")) : juce::Result::ok();
    }
#else
    int32_t queryIAudioProcessor(const Steinberg::TUID iid, void** out) override {
        if (std::memcmp(iid,draft::discovery_iid,16) && std::memcmp(iid,draft::note_split_proposal_iid,16) && std::memcmp(iid,draft::tool_proposal_iid,16))
            return SelectionToolProcessor::queryIAudioProcessor(iid,out);
        auto api = Steinberg::owned(new PublicNoteSplit(settingsStore));
        return api->queryInterface(iid,out);
    }
#endif
    juce::AudioProcessorEditor* createEditor() override;
};
class SplitEditor final : public ostfstudio::StudioToolEditor,private juce::Timer {
public:
    explicit SplitEditor(Splitter& p):StudioToolEditor(p),proc(p) {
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
                if (wire.isNotEmpty()) {
                    request.getDynamicObject()->setProperty("proposal",wire);
                    if (snapshot.hasProperty("editRevision"))
                        request.getDynamicObject()->setProperty("editRevision",snapshot["editRevision"]);
                }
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
        StudioToolEditor::paint(g);g.setColour(ostfstudio::console::ToolPalette(face).surface);g.fillRoundedRectangle(graph.toFloat(),5);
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
    std::uint64_t revision=0;
    juce::var send(const juce::var& message) {
        juce::var r;
        if(proc.host.request) proc.host.request(proc.host.context,juce::JSON::toString(message,true).toRawUTF8(),&r,
            [](void* out,const char* s){*static_cast<juce::var*>(out)=juce::JSON::parse(s);});
        return r;
    }
    void timerCallback() override {
        std::uint64_t next=0;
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
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeNoteSplit() { return std::make_unique<Splitter>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Splitter();}
#endif
