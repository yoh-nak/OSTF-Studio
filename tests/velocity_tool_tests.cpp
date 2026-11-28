#include "../src/plugins/tools/TrackTool.h"
#include "../src/plugins/tools/BeatVelocity.h"
#include "../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include "../src/plugins/tools/SectionPlan.h"
#include "../src/plugins/tools/PhraseDynamics.h"
#include "../src/plugins/tools/VelocityGraph.h"
#include "../src/plugins/tools/ToolTabs.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
using namespace ostfstudio::tools;
namespace {
struct Selection {
    int count=2, version=1;
    int values[2]{47,108};
    Host host() {
        Host h;
        h.context=this;
        h.selection=[](void* ctx,Steinberg::uint64* token) {
            auto& s=*static_cast<Selection*>(ctx); *token=s.version; return s.count;
        };
        h.apply=[](void* ctx,Steinberg::uint64 token,const void* settings, MapVelocity fn) {
            auto& s=*static_cast<Selection*>(ctx);
            if (token!=static_cast<unsigned>(s.version) || !s.count) return false;
            for (int i=0;i<s.count;++i) s.values[i]=fn(settings,i*1.5,4,4,s.values[i]);
            ++s.version; return true;
        };
        return h;
    }
};
bool referencePatterns() {
    PhraseDynamics phrase{-10,10,4};
    juce::Array<juce::var> notes;
    for(int i=0;i<3;++i) notes.add(toolObject({{"id",juce::String(i)},{"start",480*i},{"velocity",80},{"quarters",double(i)},{"n",4},{"d",4}}));
    auto plan=phrase.shape(notes,{});
    if(plan.changes.size()!=2 || int(plan.changes[0]["value"])!=74 || int(plan.changes[1]["value"])!=92) return false;
    notes[0].getDynamicObject()->setProperty("velocity",74);
    notes[2].getDynamicObject()->setProperty("velocity",92);
    if(!phrase.shape(notes,plan.originals).changes.isEmpty() || phrase.decode(toolObject({{"entry",80},{"exit",0},{"accent",0}}))) return false;
    if(int(phrase.shape(notes,plan.originals,"bar").changes[0]["value"])!=68) return false;
    juce::Array<juce::var> phraseNotes{notes[1].clone()};
    auto& hit=*phraseNotes[0].getDynamicObject();
    auto applyLevel=[&](int delta,const char* scope,const juce::var& baseline) {
        const auto result=PhraseDynamics{0,0,0,delta}.layered(phraseNotes,baseline,scope,0,1920);
        if (!result.changes.isEmpty()) hit.setProperty("velocity",result.changes[0]["value"]);
        return result.originals;
    };
    auto base=applyLevel(-8,"section/verse",{});
    base=applyLevel(5,"bar/2",base);
    if (int(hit.getProperty("velocity"))!=77) return false;
    base=applyLevel(2,"section/verse",base);
    if (int(hit.getProperty("velocity"))!=87 || !PhraseDynamics{0,0,0,2}.layered(phraseNotes,base,"section/verse",0,1920).changes.isEmpty()) return false;
    base=applyLevel(0,"bar/2",base);
    if (int(hit.getProperty("velocity"))!=82) return false;
    hit.setProperty("velocity",125);
    base=applyLevel(10,"chord/c1",base);
    if (int(hit.getProperty("velocity"))!=127) return false;
    base=applyLevel(0,"chord/c1",base);
    if (int(hit.getProperty("velocity"))!=125 || phrase.decode(toolObject({{"level",33},{"entry",0},{"exit",0},{"accent",0}}))) return false;
    // A legacy local edit can be reopened after applying a containing section.
    auto saved=toolObject({{"1",juce::Array<juce::var>{80,75,"old-local-range"}}});
    hit.setProperty("velocity",75);
    saved=applyLevel(2,"section/verse",saved);
    auto migrated=PhraseDynamics{0,0,0,-5}.layered(phraseNotes,saved,"bar/2",0,1920,"old-local-range");
    if (!migrated.changes.isEmpty() || migrated.originals["1"]["layers"].hasProperty("old-local-range")) return false;
    BeatVelocity b;
    auto check=[&](int n,int d,double step,std::initializer_list<int> expected) {
        int i=0; for (const int v:expected) if (b.apply(i++*step,n,d,57)!=v) return false;
        return true;
    };
    if (!check(4,4,.5,{120,75,85,75,105,75,85,75}) || !check(3,4,1,{120,85,85})
        || !check(6,8,.5,{120,85,85,105,85,85}) || !check(5,4,1,{120,85,85,105,85})
        || !check(7,8,.5,{120,85,105,85,105,85,85})) return false;
    const double times[]{-.02,.25,1./3,.5,2./3,.88};
    const int expected[]{120,66,72,75,72,70};
    for (int i=0;i<6;++i) if (b.apply(times[i],4,4,17)!=expected[i]) return false;
    b.beatsOnly=true; b.contrast=0; b.minimum=80; b.maximum=45;
    return b.apply(.5,4,4,24)==24 && b.apply(0,4,4,24)==64 && BeatVelocity::offset(125,8)==127 && BeatVelocity::offset(8,-10)==1;
}

struct ScoreFixture {
    juce::Array<juce::var> notes,applied;
    juce::String section,take;
    ScoreFixture() {
        for (int i=0;i<24;++i)
            notes.add(toolObject({{"id","note-"+juce::String(i)},{"start",i*240},{"pitch",60+i%7},
                {"velocity",65+(i*17)%36},{"quarters",i*.5},{"beatsIn",i*.5},{"n",4},{"d",4}}));
    }
    juce::var answer(const juce::var& r) {
        if (r["action"]=="targets") {
            const auto options=juce::Array<juce::var>{toolObject({{"id","comp/A"},{"name","Take 1"},{"active",true}}),
                toolObject({{"id","comp/B"},{"name","Take 2"},{"editing",true}})};
            juce::Array<juce::var> sections;
            for (const juce::String name:{"Intro","Verse","Chorus","Bridge"}) sections.add(toolObject({
                {"id","section/"+name},{"name",name},{"takes",options},{"current",name=="Chorus"}}));
            return toolObject({{"track","Electric Piano"},{"preferred","chord/c2"},{"sections",sections},
                {"ranges",juce::Array<juce::var>{toolObject({{"id","track"},{"name","Entire MIDI track"},{"takes",options}}),
                    toolObject({{"id","chord/c2"},{"name","2:1  Am9"},{"takes",options}})}}});
        }
        if (r["action"]=="read") {
            juce::Array<juce::var> bars;
            for (int i=0;i<3;++i) bars.add(toolObject({{"bar",i+1},{"at",i*1920},{"end",(i+1)*1920},{"beats",4}}));
            return toolObject({{"stamp","v1"},{"notes",notes},{"bars",bars},{"from",0},{"until",5760},{"pianoTake","Take 2"}});
        }
        if (r["action"]=="apply") {
            section=r["section"].toString();take=r["take"].toString();applied=*r["changes"].getArray();
            for (auto& change:applied) for (auto& n:notes) if (n["id"]==change["id"])
                n.getDynamicObject()->setProperty("velocity",change["value"]);
        }
        return toolObject({{"ok",true}});
    }
};
int scopedEditor(int argc,char** argv) {
    ScoreFixture fixture;
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    void* raw=nullptr;
    if (plugin->getVST3ClientExtensions()->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk) return 12;
    SectionHost host{&fixture,[](void* ctx,const char* json,void* recipient,SectionReply reply) {
        const auto result=static_cast<ScoreFixture*>(ctx)->answer(juce::JSON::parse(json));
        reply(recipient,juce::JSON::toString(result,true).toRawUTF8());
    }};
    auto* scoped=static_cast<SectionTool*>(raw);
    scoped->attach(&host);scoped->release();
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
    juce::Component* panel=nullptr;
    for (auto* child:editor->getChildren()) if (child->findChildWithID("velocity-graph")) panel=child;
    if (!panel) return 13;
    auto* graph=dynamic_cast<VelocityGraph*>(panel->findChildWithID("velocity-graph"));
    auto* shape=dynamic_cast<juce::ComboBox*>(panel->findChildWithID("section-shape"));
    auto* target=dynamic_cast<juce::ComboBox*>(panel->findChildWithID("section-target"));
    auto* take=dynamic_cast<juce::ComboBox*>(panel->findChildWithID("target-take"));
    auto* apply=dynamic_cast<juce::TextButton*>(panel->findChildWithID("apply-plan"));
    auto* preview=dynamic_cast<juce::TextButton*>(panel->findChildWithID("preview-plan"));
    auto* offset=dynamic_cast<juce::Slider*>(editor->findChildWithID("offset"));
    if (!shape || shape->getSelectedId()!=7) return 23;
    shape->setSelectedId(5,juce::sendNotificationSync);
    if (!graph || !shape || !target || !take || !apply || !preview || !offset || !apply->isEnabled()
        || graph->selectedNotes().size()!=24 || target->getText()!="2:1  Am9" || take->getSelectedId()!=2) return 14;
    const juce::Point<float> point{33.f,45.f};
    const auto now=juce::Time::getCurrentTime();
    const juce::MouseEvent pointer{juce::Desktop::getInstance().getMainMouseSource(),point,{},1,0,0,0,0,graph,graph,now,point,now,1,false};
    graph->mouseMove(pointer);
    if (!graph->getTooltip().endsWith("65 → 120")) return 15;
    auto* downbeat=dynamic_cast<juce::Slider*>(editor->findChildWithID("primary"));
    if (!downbeat) return 19;
    downbeat->setValue(103,juce::sendNotificationSync);
    graph->mouseMove(pointer);
    if (!graph->getTooltip().endsWith("65 → 103") || int(fixture.notes[0]["velocity"])!=65) return 20;
    downbeat->setValue(120,juce::sendNotificationSync);
    if (argc==3 && juce::String(argv[1])=="--image") {
        const auto prior=target->getSelectedId();
        auto* scopes=dynamic_cast<ToolTabs*>(panel->findChildWithID("scope-tabs"));
        if (!scopes) return 22;
        scopes->changed(2);
        if (!target->getText().contains("Chorus")) return 23;
        shape->setSelectedId(7,juce::sendNotificationSync);
        for (auto [id,value]:{std::pair{"section-level",6},std::pair{"phrase-entry",-8},std::pair{"phrase-exit",12},std::pair{"phrase-accent",4}}) {
            auto* slider=dynamic_cast<juce::Slider*>(panel->findChildWithID(id));
            if (!slider || !slider->isVisible()) return 24;
            slider->setValue(value,juce::sendNotificationSync);
        }
        juce::FileOutputStream output(juce::File(juce::String::fromUTF8(argv[2])));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),output)) return 11;
        target->setSelectedId(prior,juce::sendNotificationSync);
    }
    shape->setSelectedId(6,juce::sendNotificationSync);
    offset->setValue(-10,juce::sendNotificationSync);
    graph->mouseDown(pointer); graph->mouseUp(pointer); preview->onClick(); graph->mouseMove(pointer);
    if (!graph->limited() || !graph->getTooltip().endsWith("65 → 55") || int(fixture.notes[0]["velocity"])!=65) return 16;
    apply->onClick();
    if (fixture.section!="chord/c2" || fixture.take!="comp/B" || fixture.applied.size()!=1
        || int(fixture.notes[0]["velocity"])!=55 || int(fixture.notes[1]["velocity"])!=82) return 17;
    graph->mouseDoubleClick(pointer);
    auto* scopes=dynamic_cast<ToolTabs*>(panel->findChildWithID("scope-tabs"));
    if (!scopes) return 22;
    scopes->changed(4);
    if (target->getText()!="Entire MIDI track" || graph->selectedNotes().size()!=24) return 18;
    target->setSelectedId(1,juce::sendNotificationSync);
    if (take->isEnabled() || take->getText()!="Take 2") return 21;
    return 0;
}
}
int main(int argc,char** argv) {
    if (!referencePatterns()) return 1;
    juce::ScopedJuceInitialiser_GUI gui;
    if (const int result=scopedEditor(argc,argv)) return result;
    Selection selection;
    auto h=selection.host();
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    void* raw=nullptr;
    if (plugin->getVST3ClientExtensions()->queryIAudioProcessor(trackToolId,&raw)!=Steinberg::kResultOk || !raw) return 2;
    auto* tool=static_cast<TrackTool*>(raw);
    if (tool->capabilities()!=selectedVelocity) return 3;
    tool->attach(&h); tool->release();
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
    auto* apply=dynamic_cast<juce::TextButton*>(editor->findChildWithID("apply-beats"));
    auto* offset=dynamic_cast<juce::TextButton*>(editor->findChildWithID("apply-offset"));
    auto* delta=dynamic_cast<juce::Slider*>(editor->findChildWithID("offset"));
    if (!apply || !apply->isEnabled() || !offset || !delta) return 4;
    apply->onClick();
    if (selection.values[0]!=120 || selection.values[1]!=75) return 5;
    namespace sdk=ostf::tools::vst3_draft;
    delta->setValue(12,juce::sendNotificationSync);
    void* sdkRaw=nullptr;
    if (plugin->getVST3ClientExtensions()->queryIAudioProcessor(sdk::discovery_iid,&sdkRaw)!=Steinberg::kResultOk || !sdkRaw) return 25;
    auto* reader=static_cast<sdk::IToolDiscovery*>(sdkRaw);
    std::string description,proposed;
    const auto json=R"([{"noteId":"m1","before":122},{"noteId":"m2","before":null}])";
    bool sdkOk=sdk::readToolDescription(*reader,description)==Steinberg::kResultOk &&
        description.find("edit-note-velocity")!=std::string::npos && sdk::readVelocityProposal(*reader,json,proposed)==Steinberg::kResultOk;
    const auto parsed=juce::JSON::parse(juce::String(proposed));
    sdkOk=sdkOk && parsed.size()==1 && parsed[0]["noteId"]=="m1" && int(parsed[0]["after"])==127 &&
        sdk::readVelocityProposal(*reader,R"([{"noteId":"m1","before":1},{"noteId":"m1","before":2}])",proposed)!=Steinberg::kResultOk;
    delta->setValue(-8,juce::sendNotificationSync);
    sdkOk=sdkOk && sdk::readVelocityProposal(*reader,json,proposed)==Steinberg::kResultOk &&
        int(juce::JSON::parse(juce::String(proposed))[0]["after"])==114;
    reader->release();
    if (!sdkOk) return 26;
    delta->setValue(-10,juce::sendNotificationSync); offset->onClick();
    if (selection.values[0]!=110 || selection.values[1]!=65 || delta->getValue()!=0) return 6;
    ++selection.version; selection.count=1;
    apply->onClick();
    if (selection.values[0]!=110 || selection.values[1]!=65) return 7;
    apply->onClick();
    if (selection.values[0]!=120 || selection.values[1]!=65) return 8;
    juce::AudioBuffer<float> audio(2,64); audio.clear();
    audio.setSample(0,21,.375f);
    juce::MidiBuffer midi; midi.addEvent(juce::MidiMessage::noteOn(2,61,juce::uint8(44)),31);
    plugin->processBlock(audio,midi);
    if (audio.getSample(0,21)!=.375f || midi.getNumEvents()!=1 || (*midi.begin()).getMessage().getVelocity()!=44) return 9;
    auto* parameter=plugin->getParameters().getFirst();
    parameter->setValueNotifyingHost(.4f);
    juce::MemoryBlock state; plugin->getStateInformation(state);
    const float saved=parameter->getValue();
    parameter->setValueNotifyingHost(.9f); plugin->setStateInformation(state.getData(),int(state.getSize()));
    if (parameter->getValue()!=saved) return 10;
    std::cout<<"Beat classifications, two editor actions, selection revision, MIDI pass-through and parameter recall passed\n";
}
