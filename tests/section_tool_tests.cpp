#include "../src/plugins/tools/SectionToolPanel.h"
#include "../src/plugins/tools/TrackTool.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
using namespace ostfstudio::tools;
namespace {
const std::array<int,3> cMajor{60,64,67};
juce::var note(int at,int pitch,int velocity,const juce::String& clip="guitar") {
    return toolObject({{"id",clip+juce::String(at)+"-"+juce::String(pitch)},{"clip",clip},{"start",at},
        {"pitch",pitch},{"velocity",velocity},{"quarters",at*.5},{"beatsIn",at*.5},{"n",4},{"d",4}});
}
juce::Array<juce::var> chords() {
    juce::Array<juce::var> notes;
    for (int p:cMajor) notes.add(note(0,p,82));
    for (int p:{57,60,64}) notes.add(note(1,p,73));
    notes.add(note(1,50,100,"another-clip"));
    return notes;
}
bool verify() {
    if (guitarVoicing(cMajor,0,7)!=StringPitches{43,48,55,60,64,67} ||
        guitarVoicing(cMajor,5,12)!=StringPitches{48,55,60,64,67,72} ||
        guitarVoicing(cMajor,1,2) || guitarVoicing(cMajor,8,3) ||
        guitarVoicing(std::array{60,72,67},0,7) ||
        guitarVoicing(std::array{59,60,62,64,67,69},0,24)!=StringPitches{47,52,57,62,67,72}) return false;
    auto voicing=voiceChords(chords(),0,7);
    if (voicing.groups!=2 || voicing.skipped!=1 || voicing.changes.size()!=12) return false;
    juce::Array<juce::var> input;
    for (int i:{0,1,2}) input.add(note(i,60,80+i));
    auto shaped=shapeSection(input,4,1,1,{});
    if (shaped.changes.size()!=2 || int(shaped.changes[0]["value"])!=85 || int(shaped.changes[1]["value"])!=90) return false;
    auto immediate=shapeSection(input,4,1,0,{});
    if (immediate.changes.size()!=3 || int(immediate.changes[0]["value"])!=88) return false;
    input[1].getDynamicObject()->setProperty("velocity",85);
    input[2].getDynamicObject()->setProperty("velocity",90);
    if (shapeSection(input,4,1,1,shaped.originals).changes.size()!=0) return false;
    input[2].getDynamicObject()->setProperty("velocity",126);
    return int(shapeSection(input,4,1,1,shaped.originals).changes[0]["value"])==127;
}
template<class T> T* find(juce::Component& parent,const juce::String& id) {
    if (parent.getComponentID()==id) return dynamic_cast<T*>(&parent);
    for (auto* child:parent.getChildren()) if (auto* result=find<T>(*child,id)) return result;
    return nullptr;
}
}
// Configure the chorus before the verse, then recalculate only the adopted entrances.
static bool outOfOrder() {
    struct Fixture {
        juce::Array<juce::var> verse,chorus;
        bool wrongTarget=false;
        int batches=0;
    } f;
    for (int i:{0,1,2}) {
        f.verse.add(note(i,60,80,"verse")); f.chorus.add(note(i,60,80,"chorus"));
    }
    SectionHost host{&f,[](void* ctx,const char* json,void* recipient,SectionReply reply) {
        auto& f=*static_cast<Fixture*>(ctx);
        auto q=juce::JSON::parse(json); const auto section=q["section"].toString();
        auto result=toolObject({{"ok",true}});
        if (q["action"]=="targets") {
            juce::Array<juce::var> list;
            for (juce::String s:{"verse","chorus"}) list.add(toolObject({{"id",s},{"name",s},{"current",s=="chorus"},
                {"takes",juce::Array<juce::var>{toolObject({{"id","take/1"},{"name","Take 1"},{"active",true}})}}}));
            result=toolObject({{"sections",list}});
        }
        if (q["action"]=="read") result=toolObject({{"notes",section=="verse"?f.verse:f.chorus},
            {"previous",section=="verse"?"":"verse"},{"previousTake","take/1"},{"stamp",section}});
        auto update=[&](juce::Array<juce::var>& notes,const juce::var& edits) {
            for (const auto& edit:*edits.getArray()) for (auto n:notes) if (n["id"]==edit["id"])
                n.getDynamicObject()->setProperty("velocity",edit["value"]);
        };
        if (q["action"]=="apply") update(section=="verse"?f.verse:f.chorus,q["changes"]);
        if (q["action"]=="boundaries") {
            ++f.batches;
            for (auto job:*q["plans"].getArray()) {
                if (job["section"]!="chorus" || job["take"]!="take/1") f.wrongTarget=true;
                update(f.chorus,job["changes"]);
            }
        }
        reply(recipient,juce::JSON::toString(result,true).toRawUTF8());
    }};
    SectionSettings settings;
    SectionToolPanel panel(host,settings,false);
    auto* target=find<juce::ComboBox>(panel,"section-target");
    auto* shape=find<juce::ComboBox>(panel,"section-shape");
    auto* preview=find<juce::TextButton>(panel,"preview-plan");
    auto* apply=find<juce::TextButton>(panel,"apply-plan");
    shape->setSelectedId(4,juce::sendNotificationSync); preview->onClick(); apply->onClick();
    if (int(f.chorus[0]["velocity"])!=80 || int(f.chorus[2]["velocity"])!=88) return false;
    target->setSelectedId(2,juce::sendNotificationSync);
    shape->setSelectedId(2,juce::sendNotificationSync); preview->onClick(); apply->onClick();
    target->setSelectedId(4,juce::sendNotificationSync); preview->onClick();
    if (!apply->isEnabled()) return false;
    apply->onClick(); preview->onClick();
    return f.batches==1 && !f.wrongTarget && !apply->isEnabled() &&
        int(f.chorus[0]["velocity"])==75 && int(f.chorus[2]["velocity"])==88;
}

int main(int argc,char** argv) {
    if (!verify()) return 1;
    juce::ScopedJuceInitialiser_GUI gui;
    if (!outOfOrder()) return 7;
    std::unique_ptr<juce::AudioProcessor> guitar(createPluginFilter());
    void* raw=nullptr;
    const auto ext=guitar->getVST3ClientExtensions();
    if (ext->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk) return 2;
    auto* connection=static_cast<SectionTool*>(raw);
    int applied=0;
    SectionHost h{&applied,[](void* ctx,const char* bytes,void* sink,SectionReply reply) {
        auto request=juce::JSON::parse(bytes);
        juce::var result;
        if (request["action"]=="targets") {
            auto take=toolObject({{"id","take/1"},{"name","Take 1"},{"active",true}});
            auto s=toolObject({{"id","section/chorus"},{"name","Chorus"},{"takes",juce::Array<juce::var>{take}},{"current",true}});
            result=toolObject({{"sections",juce::Array<juce::var>{s}}});
        } else if (request["action"]=="read") result=toolObject({{"stamp","fixture"},{"notes",chords()}});
        else if (request["action"]=="apply" && request["section"]=="section/chorus" && request["take"]=="take/1" &&
                 request["stamp"]=="fixture" && request["changes"].size()==12) {
            ++*static_cast<int*>(ctx); result=toolObject({{"ok",true}});
        }
        reply(sink,juce::JSON::toString(result,true).toRawUTF8());
    }};
    connection->attach(&h); connection->release();
    std::unique_ptr<juce::AudioProcessorEditor> editor(guitar->createEditorIfNeeded());
    auto* preview=find<juce::TextButton>(*editor,"preview-plan"), *apply=find<juce::TextButton>(*editor,"apply-plan");
    if (!preview || !apply || !preview->isEnabled() || !apply->isEnabled()) return 3;
    auto* places=find<ToolTabs>(*editor,"target-tabs");
    auto* shapes=find<ToolTabs>(*editor,"shape-tabs");
    if (!places || !places->isVisible() || !shapes || !shapes->isVisible()) return 8;
    shapes->changed(3);
    if (find<juce::ComboBox>(*editor,"section-shape")->getSelectedId()!=5) return 9;
    shapes->changed(2);
    preview->onClick();
    if (!apply->isEnabled()) return 4;
    if (argc==3 && juce::String(argv[1])=="--image") {
        juce::FileOutputStream output(juce::File(juce::String::fromUTF8(argv[2])));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),output)) return 5;
    }
    apply->onClick();
    juce::MemoryBlock saved; guitar->getStateInformation(saved);
    if (applied!=1 || !juce::JSON::parse(saved.toString()).isObject()) return 6;
    std::cout<<"M4L voicings, onset groups, section transitions, repeat application and Guitar Voicer editor passed\n";
}
