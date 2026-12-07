#include "BeatVelocity.h"
#include "VelocityProposal.h"
#include "SectionToolPanel.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#if defined(OSTF_NATIVE_TOOL)
#include "NativeTool.h"
#else
#include "TrackTool.h"
#endif

namespace {
using namespace ostfstudio::tools;
struct Control { const char* id; const char* label; int low,high,initial; };
constexpr Control controls[]{
    {"primary","Downbeat",1,127,120},{"secondary","Strong beat",1,127,105},{"weak","Weak beat",1,127,85},
    {"offbeat","Offbeat",1,127,75},{"early","First 16th",1,127,66},{"late","Last 16th",1,127,62},
    {"triplet","Triplet",1,127,72},{"other","Off grid",1,127,70},{"base","Centre",1,127,64},
    {"contrast","Contrast %",0,200,100},{"minimum","Minimum",1,127,1},{"maximum","Maximum",1,127,127}
};
const juce::StringArray modes{"Full","Beats only"}, timings{"Strict","Normal","Human","Loose"},
    meters{"Auto","4/4","3/4","6/8","9/8","12/8","5/4","7/8"};
constexpr int signatures[][2]={{0,0},{4,4},{3,4},{6,8},{9,8},{12,8},{5,4},{7,8}};
class Processor final :
#if defined(OSTF_NATIVE_TOOL)
    public NativeTool {
    using ToolBase = NativeTool;
#else
    public juce::AudioProcessor, public juce::VST3ClientExtensions {
    using ToolBase = juce::AudioProcessor;
#endif
public:
    using State=juce::AudioProcessorValueTreeState;
    Processor() : ToolBase(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
        .withOutput("Output",juce::AudioChannelSet::stereo(),true)), state(*this,nullptr,"BeatVelocity",parameters()) {
        state.addParameterListener("selection-offset",sdkOffset.get());
    }
    ~Processor() override {state.removeParameterListener("selection-offset",sdkOffset.get());}
    static State::ParameterLayout parameters() {
        State::ParameterLayout p;
        for (const auto& c:controls) p.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{c.id,1},c.label,c.low,c.high,c.initial));
        auto choice=[&](const char* id,const juce::StringArray& options,int initial) {
            p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id,1},id,options,initial));
        };
        choice("Mode",modes,0); choice("Timing",timings,1); choice("Meter",meters,0);
        p.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"selection-offset",1},"Selection offset",-126,126,0));
        return p;
    }
    State state;
    std::shared_ptr<VelocityOffset> sdkOffset=std::make_shared<VelocityOffset>();
    Host host{};
    SectionHost sectionHost{};
    SectionSettings sectionSettings;
    void attachTool(const SectionHost* h) { sectionHost=h?*h:SectionHost{}; }
    void attachTool(const Host* h) { host=h ? *h : Host{}; }
#if defined(OSTF_NATIVE_TOOL)
    unsigned capabilities() const override { return selectedVelocity; }
    std::string descriptor() const override { return velocityDescriptor; }
    juce::Result propose(const std::string& request, std::string& reply) override {
        return proposeVelocity(request, {sdkOffset->value.load(), 1, 127}, reply);
    }
#else
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return this; }
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!std::memcmp(id,velocityDraft::discovery_iid,16) || !std::memcmp(id,velocityDraft::velocity_proposal_iid,16) || !std::memcmp(id,velocityDraft::tool_proposal_iid,16)) {
            if (!out) return Steinberg::kInvalidArgument;
            auto* proposal=new VelocityProposal(sdkOffset);
            const auto result=proposal->queryInterface(id,out);
            proposal->release();
            return result;
        }
        if (!std::memcmp(id,sectionToolId,16) && out) {
            *out=static_cast<SectionTool*>(new Connection<Processor,selectedVelocity,SectionTool>(*this));
            return Steinberg::kResultOk;
        }
        if (std::memcmp(id,trackToolId,16)) return juce::VST3ClientExtensions::queryIAudioProcessor(id,out);
        if (!out) return Steinberg::kInvalidArgument;
        *out=static_cast<TrackTool*>(new Connection<Processor,selectedVelocity>(*this));
        return Steinberg::kResultOk;
    }
#endif
    struct Request { BeatVelocity curve; int meter=0, delta=0; };
    static int mapped(const void* context,double time,int n,int d,int current) {
        const auto& r=*static_cast<const Request*>(context);
        if (r.delta) return BeatVelocity::offset(current,r.delta);
        if (r.meter) { n=signatures[r.meter][0]; d=signatures[r.meter][1]; }
        return r.curve.apply(time,n,d,current);
    }
    Request currentSettings(int delta=0) const {
        Request r;
        const auto value=[&](const char* id){return juce::roundToInt(state.getRawParameterValue(id)->load());};
        for (size_t i=0;i<8;++i) r.curve.accents[i]=value(controls[i].id);
        r.curve.base=value("base"); r.curve.contrast=value("contrast");
        r.curve.minimum=value("minimum"); r.curve.maximum=value("maximum");
        constexpr int tolerance[]{4,10,18,25};
        r.curve.tolerance=tolerance[value("Timing")]; r.curve.beatsOnly=value("Mode")==1;
        r.meter=value("Meter"); r.delta=delta;
        return r;
    }
    bool apply(std::uint64_t revision,int delta=0) {
        const auto r=currentSettings(delta);
        return host.apply && host.apply(host.context,revision,&r,mapped);
    }
    const juce::String getName() const override { return "OSTF Velocity Shaper"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    void prepareToPlay(double,int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& out) override {
        auto tree=state.copyState();
        auto sections=sectionSettings.read();
        if (sections.isObject()) tree.setProperty("sectionSettings",juce::JSON::toString(sections,true),nullptr);
        if (auto xml=tree.createXml()) copyXmlToBinary(*xml,out);
    }
    void setStateInformation(const void* bytes,int count) override {
        if (auto xml=getXmlFromBinary(bytes,count); xml && xml->hasTagName("BeatVelocity")) {
            auto tree=juce::ValueTree::fromXml(*xml);
            sectionSettings.replace(juce::JSON::parse(tree.getProperty("sectionSettings").toString()));
            tree.removeProperty("sectionSettings",nullptr); state.replaceState(tree);
        }
    }
};
class Editor final : public ostfstudio::StudioPluginEditor, private juce::Timer {
public:
    explicit Editor(Processor& p) : StudioPluginEditor(p), proc(p) {
        title.setText("OSTF Velocity Shaper",juce::dontSendNotification);
        title.setFont(juce::FontOptions(20.f,juce::Font::bold));
        for (auto* label:{&title,&status}) addAndMakeVisible(*label);
        for (size_t i=0;i<std::size(controls);++i) {
            const auto& c=controls[i];
            auto& slider=sliders[i];
            slider.setComponentID(c.id);
            slider.setSliderStyle(i<8?juce::Slider::LinearVertical:juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,54,19);
            const char* ja[]{"頭拍","強拍","弱拍","裏拍","前の16分","後の16分","三連","グリッド外","中心値","強弱幅 %","下限","上限"};
            labels[i].setText(toolText(c.label,ja[i]),juce::dontSendNotification);
            labels[i].setJustificationType(juce::Justification::centred);
            addAndMakeVisible(labels[i]); addAndMakeVisible(slider);
            knobs.push_back(std::make_unique<Processor::State::SliderAttachment>(proc.state,c.id,slider));
            slider.onValueChange=[this]{if (section) section->parametersChanged();};
        }
        int i=0;
        for (const auto* options:{&modes,&timings,&meters}) {
            auto& box=choices[size_t(i)];
            const char* id=i==0?"Mode":i==1?"Timing":"Meter";
            auto& label=choiceLabels[size_t(i)];
            label.setText(toolText(id,i==0?"アクセント":i==1?"判定幅":"拍子"),juce::dontSendNotification); addAndMakeVisible(label);
            box.addItemList(*options,1); box.setTitle(id); addAndMakeVisible(box);
            bindings.push_back(std::make_unique<Processor::State::ComboBoxAttachment>(proc.state,id,box));
            auto& tabs=optionTabs[size_t(i)];
            std::vector<ToolTabs::Item> items;
            for (int j=0;j<options->size();++j) items.push_back({j+1,(*options)[j]});
            tabs.setItems(std::move(items)); addAndMakeVisible(tabs);
            tabs.changed=[this,index=i](int selected){choices[size_t(index)].setSelectedId(selected,juce::sendNotificationSync);};
            box.setVisible(false);
            box.onChange=[this,index=i]{optionTabs[size_t(index)].select(choices[size_t(index)].getSelectedId());if (section) section->parametersChanged();};
            tabs.select(box.getSelectedId());
            ++i;
        }
        delta.setRange(-126,126,1); delta.setValue(0);
        delta.setTextBoxStyle(juce::Slider::TextBoxRight,false,46,22);
        offsetBinding=std::make_unique<Processor::State::SliderAttachment>(proc.state,"selection-offset",delta);
        delta.setTitle("Global velocity offset");
        offsetLabel.setText("Offset",juce::dontSendNotification); addAndMakeVisible(offsetLabel);
        offset.setButtonText("Apply offset"); apply.setButtonText("Apply beat accents");
        delta.setComponentID("offset"); apply.setComponentID("apply-beats"); offset.setComponentID("apply-offset");
        delta.onValueChange=[this]{timerCallback();};
        addAndMakeVisible(delta); addAndMakeVisible(offset); addAndMakeVisible(apply);
        offset.onClick=[this]{ if (proc.apply(revision,int(delta.getValue()))) delta.setValue(0); timerCallback(); };
        apply.onClick=[this]{proc.apply(revision); timerCallback();};
        if (p.sectionHost.request) {
            section=std::make_unique<SectionToolPanel>(p.sectionHost,p.sectionSettings,false,[this](const juce::var& notes,bool useOffset) {
                NotePlan plan;
                const auto settings=proc.currentSettings();
                const int amount=juce::roundToInt(delta.getValue());
                for (const auto& n:*notes.getArray()) {
                    const int before=n["velocity"];
                    const auto after=useOffset ? BeatVelocity::offset(before,amount)
                        : Processor::mapped(&settings,double(n["quarters"]),int(n["n"]),int(n["d"]),before);
                    if (after!=before) plan.change(n,after);
                }
                return plan;
            });
            addAndMakeVisible(*section);
            if (section->ownerName().isNotEmpty())
                title.setText("OSTF Velocity Shaper   /   "+section->ownerName(),juce::dontSendNotification);
            manualTitle.setText(toolText("Beat controls","拍別パラメーター"),juce::dontSendNotification);
            manualTitle.setFont(juce::FontOptions(15.f,juce::Font::bold));
            addAndMakeVisible(manualTitle);
            for (auto* c:std::initializer_list<juce::Component*>{&apply,&offset,&status}) c->setVisible(false);
        }
        setResizable(true,true); setResizeLimits(660,section?635:360,1350,1050); setSize(860,section?740:440);
        startTimerHz(8); timerCallback();
    }
    void resized() override {
        auto area=getLocalBounds().reduced(14);
        title.setBounds(area.removeFromTop(34));
        const int mode=section?section->velocityMode():5;
        if (section) {
            const int extra=mode==5?286:mode==6?44:0;
            section->setBounds(area.removeFromTop(std::max(220,area.getHeight()-extra)));
            if (mode==5) manualTitle.setBounds(area.removeFromTop(23));
            if (mode==6) {offsetLabel.setBounds(area.removeFromLeft(65));delta.setBounds(area.reduced(4));}
            if (mode!=5) return;
        } else {
            auto footer=area.removeFromBottom(57); status.setBounds(footer.removeFromTop(24));
            apply.setBounds(footer.removeFromRight(148).reduced(2));offset.setBounds(footer.removeFromRight(102).reduced(2));
            offsetLabel.setBounds(footer.removeFromLeft(48));delta.setBounds(footer);
        }
        for (size_t i=0;i<choices.size();++i) {
            auto row=area.removeFromTop(28);
            choiceLabels[i].setBounds(row.removeFromLeft(70));optionTabs[i].setBounds(row);
        }
        auto accents=area.removeFromTop(area.getHeight()*2/3);
        const int width=accents.getWidth()/8;
        for(size_t i=0;i<8;++i) {
            auto cell=accents.removeFromLeft(width).reduced(2);
            labels[i].setBounds(cell.removeFromTop(21));sliders[i].setBounds(cell);
        }
        const int modifierWidth=area.getWidth()/4;
        for(size_t i=8;i<12;++i) {
            auto cell=area.removeFromLeft(modifierWidth).reduced(2);
            labels[i].setBounds(cell.removeFromTop(18));sliders[i].setBounds(cell);
        }
    }
private:
    Processor& proc;
    std::unique_ptr<SectionToolPanel> section;
    std::uint64_t revision=0;
    std::array<juce::Label,12> labels;
    std::array<juce::Slider,12> sliders;
    std::array<juce::ComboBox,3> choices;
    std::array<ToolTabs,3> optionTabs;
    int layoutMode=-1;
    std::array<juce::Label,3> choiceLabels;
    std::vector<std::unique_ptr<Processor::State::SliderAttachment>> knobs;
    std::vector<std::unique_ptr<Processor::State::ComboBoxAttachment>> bindings;
    juce::Label title,status,offsetLabel,manualTitle;
    juce::Slider delta;
    std::unique_ptr<Processor::State::SliderAttachment> offsetBinding;
    juce::TextButton offset,apply;
    std::array<float,std::size(controls)+4> lastParameters{};
    void timerCallback() override {
        if (section) {
            section->pollPhrase();
            if (section->pianoSelection() && proc.host.selection) {
                std::uint64_t token=0;
                proc.host.selection(proc.host.context,&token);
                if (token!=revision) {revision=token; section->refreshVelocity();}
            }
            const int mode=section->velocityMode();
            if (layoutMode!=mode) {
                layoutMode=mode;
                for(size_t i=0;i<sliders.size();++i) {sliders[i].setVisible(mode==5);labels[i].setVisible(mode==5);}
                for(size_t i=0;i<choices.size();++i) {optionTabs[i].setVisible(mode==5);choiceLabels[i].setVisible(mode==5);}
                manualTitle.setVisible(mode==5);offsetLabel.setVisible(mode==6);delta.setVisible(mode==6);
                resized();
            }
            for(size_t i=0;i<choices.size();++i) optionTabs[i].select(choices[i].getSelectedId());
            std::array<float,std::size(controls)+4> values{};
            size_t i=0;
            for (const auto* param:proc.getParameters()) values[i++]=param->getValue();
            if (values!=lastParameters) {lastParameters=values;section->parametersChanged();}
            return;
        }
        const int count=proc.host.selection ? proc.host.selection(proc.host.context,&revision) : 0;
        status.setText(!proc.host.selection ? "Open in an OSTF Tools track slot" :
            count==0 ? "Select notes in this track's piano roll" : juce::String(count)+" selected notes",juce::dontSendNotification);
        apply.setEnabled(count>0); offset.setEnabled(count>0 && delta.getValue()!=0);
    }
};
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeVelocityShaper() { return std::make_unique<Processor>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
#endif
