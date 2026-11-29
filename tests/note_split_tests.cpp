#include "../src/plugins/tools/NoteSplitPlan.h"
#include "../src/plugins/tools/SectionPlan.h"
#include "../src/plugins/tools/MotifPlan.h"
#include "../src/plugins/tools/TrackTool.h"
#include "ui/SdkToolProposals.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace ostfstudio::tools;

static int checkOfficialSplits(const juce::File& fixture) {
    const auto data=juce::JSON::parse(fixture);
    const auto* intervals=data["selection"].getArray();
    if (!intervals) return 20;
    juce::Array<juce::var> selection;
    for (const auto& n:*intervals)
        selection.add(toolObject({{"id",n["noteId"]},{"start",n["startTick"]},{"end",n["endTick"]}}));
    SplitPlan plan;
    auto check=[&](const juce::String& wire) { return ostfstudio::readSdkNoteSplits(wire,selection,plan); };
    const auto valid=juce::JSON::toString(data["proposal"],true);
    auto result=check(valid);
    if (result.failed()) { std::cerr<<result.getErrorMessage(); return 21; }
    if (plan.groups.size()!=2 || plan.total!=2 || !plan.groups[1].strokes.empty() ||
        plan.groups[0].strokes[1].at!=440 || plan.groups[0].strokes[1].velocity!=88) return 22;
    if (check(valid.replace("440","400")).wasOk() || check(valid.replace("560","561")).wasOk() ||
        check(valid.replace("88","128")).wasOk() || check(valid.replace("n1","unknown")).wasOk() ||
        check(R"([{"noteId":"n1","noteId":"n2","strokes":[]}])").wasOk() ||
        check(juce::String::repeatedString(" ",65535)+"[]").wasOk() || plan.total!=2) return 23;
    if (!check("[]").wasOk() || !plan.groups.empty()) return 24;
    using namespace ostfstudio::sdktool;
    const std::string description=R"({"revisions":[2,1],"operations":[{"operation":"edit-scale","target":"harmony-range","requiredHostFeatures":["edit-transaction"]}]})";
    if (!negotiate(description,"edit-scale","harmony-range",{"edit-transaction"}) ||
        negotiate(description,"edit-scale","harmony-range",{}) ||
        negotiate(description,"edit-scale","note-selection",{"edit-transaction"})) return 25;
    const std::string velocity=R"([{"noteId":"n1","before":null,"after":81}])";
    if (int(readVelocityChanges(velocity)[0]["after"])!=81 ||
        readVelocityChanges(R"([{"noteId":"n1","before":null,"after":128}])").isArray()) return 26;
    const std::string scale=R"([{"id":"s1","start":100,"duration":5,"tonic":{"step":"D","alter":-1},"intervals":[0,2,7]}])";
    if (readScaleAdditions(scale,{100,105}).size()!=1 || readScaleAdditions(scale,{100,104}).isArray()) return 27;
    return 0;
}

int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc==3 && juce::String(argv[1])=="--sdk") return checkOfficialSplits(juce::File(juce::String::fromUTF8(argv[2])));
    juce::Array<juce::var> motif;
    for(int i=0;i<6;++i) motif.add(toolObject({{"at",i*96},{"length",96},{"pitch",60+i},{"velocity",80}}));
    juce::Random random(47);
    for(int style=0;style<=5;++style) for(int similarity:{20,70,95}) {
        auto variation=varyMotif(motif,576,96,style,similarity,random);
        if(!validMotif(variation,6,576) || int(motif[0]["pitch"])!=60) return 40;
    }
    auto invalid=juce::var(motif).clone();
    invalid[0].getDynamicObject()->setProperty("length",std::numeric_limits<juce::int64>::max());
    if(validMotif(invalid,6,576) || validMotif(motif,5,576)) return 41;
    invalid[0].getDynamicObject()->setProperty("length",1.5);
    if(validMotif(invalid,6,576)) return 42;
    auto notes=juce::Array<juce::var>{};
    for(int i=0;i<3;++i) notes.add(toolObject({{"id",juce::String(i)},{"start",i*120},{"end",3840-i*120},{"velocity",75},{"pitch",60+i*4}}));
    auto source=toolObject({{"ppq",480},{"notes",notes},{"stamp","selection"},
        {"meters",juce::Array<juce::var>{toolObject({{"at",0},{"n",4},{"d",4},{"bar",1}})}}});
    SplitSettings s;
    using S=SplitSettings;
    s.v[S::mode]=0;s.v[S::gate]=100;s.v[S::first]=4;
    auto even=splitPlan(source,s);
    if(even.groups.size()!=3 || even.total!=12) return 1;
    for(auto& group:even.groups) {
        auto edge=group.at;
        for(auto& stroke:group.strokes) {if(stroke.at!=edge || stroke.end<=edge) return 2;edge=stroke.end;}
        if(edge!=group.end) return 3;
    }
    s.v[S::mode]=1;s.v[S::cycle]=2;s.v[S::last]=8;
    auto gradient=splitPlan(source,s);
    if(gradient.groups.front().strokes.size()!=12 || gradient.groups.front().strokes[4].at!=1920) return 4;
    s.v[S::mode]=2;s.v[S::lock]=0;s.v[S::human]=12;s.v[S::chance]=84;
    auto a=splitPlan(source,s), b=splitPlan(source,s);
    if(!a.total || a.total!=b.total) return 5;
    for(size_t g=0;g<a.groups.size();++g) for(size_t i=0;i<a.groups[g].strokes.size();++i) {
        const auto x=a.groups[g].strokes[i],y=b.groups[g].strokes[i];
        if(x.at!=y.at || x.end!=y.end || x.end<=x.at || x.end>a.groups[g].end) return 6;
    }
    s.v[S::chance]=0;
    if(splitPlan(source,s).total) return 7;
    auto odd=toolObject({{"ppq",480},{"notes",juce::Array<juce::var>{toolObject({{"id","short"},{"start",0},{"end",720}})}},
        {"meters",juce::Array<juce::var>{toolObject({{"at",0},{"n",3},{"d",8},{"bar",1}})}}});
    s=SplitSettings{};s.v[S::mode]=2;s.v[S::lock]=3;s.v[S::first]=s.v[S::last]=3;
    auto three=splitPlan(odd,s);
    if(three.total!=3 || three.groups[0].strokes[1].at!=240) return 8;
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    void* raw=nullptr;
    if(plugin->getVST3ClientExtensions()->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk) return 9;
    auto* tool=static_cast<SectionTool*>(raw);
    if(tool->capabilities()!=splitNotes) return 10;
    struct Fixture {juce::var snapshot;bool applied=false;bool expectProposal=true;};
    source.getDynamicObject()->setProperty("splitProposalBytes",splitProposalByteLimit);
    Fixture f{source};
    SectionHost host{&f,[](void* c,const char* text,void* to,SectionReply reply) {
        auto q=juce::JSON::parse(text);auto& f=*static_cast<Fixture*>(c);
        auto response=f.snapshot;
        if(q["action"]=="split") {
            SplitPlan received;
            f.applied=q["stamp"]=="selection" && q["section"]=="selected" && q["settings"].size()==SplitSettings::count;
            if (f.expectProposal)
                f.applied=f.applied && q["proposal"].isString() && ostfstudio::readSdkNoteSplits(q["proposal"].toString(),
                    *f.snapshot["notes"].getArray(),received).wasOk() && received.total>0;
            else
                f.applied=f.applied && !q.hasProperty("proposal");
        }
        reply(to,juce::JSON::toString(response,true).toRawUTF8());
    }};
    tool->attach(&host);tool->release();
    const auto closeEditor=[&](juce::AudioProcessorEditor* active) {
        plugin->editorBeingDeleted(active);
        delete active;
    };
    std::unique_ptr<juce::AudioProcessorEditor,decltype(closeEditor)> editor(plugin->createEditorAndMakeActive(),closeEditor);
    auto* apply=dynamic_cast<juce::TextButton*>(editor->findChildWithID("split-selection"));
    if(!apply || !apply->isEnabled()) return 11;
    if(argc==3 && juce::String(argv[1])=="--image") {
        juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[2])));
        if(!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),out)) return 12;
    }
    apply->onClick();
    if (!f.applied) return 13;
    f.expectProposal=false;
    auto reapply=[&] {
        editor.reset();
        editor.reset(plugin->createEditorAndMakeActive());
        auto* button=dynamic_cast<juce::TextButton*>(editor->findChildWithID("split-selection"));
        if (!button || !button->isEnabled()) return false;
        f.applied=false;
        button->onClick();
        return f.applied;
    };
    f.snapshot.getDynamicObject()->removeProperty("splitProposalBytes");
    if (!reapply()) return 14;
    juce::Array<juce::var> large;
    for (int i=0;i<400;++i)
        large.add(toolObject({{"id","large-"+juce::String(i)},{"start",0},{"end",1920},{"velocity",75}}));
    f.snapshot.getDynamicObject()->setProperty("notes",large);
    f.snapshot.getDynamicObject()->setProperty("splitProposalBytes",splitProposalByteLimit);
    return reapply()?0:15;
}
