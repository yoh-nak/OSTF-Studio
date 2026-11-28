#include "plugins/tools/SelectionToolProcessor.h"
#include "plugins/tools/PracticeBank.h"
#include "plugins/tools/StudioToolDiscovery.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

using namespace juce;
using namespace ostfstudio::tools;
struct Fixture {
    var events, bars;
    static void request(void* ctx,const char* text,void* output,SectionReply reply) {
        auto& self=*static_cast<Fixture*>(ctx);
        const auto msg=JSON::parse(String::fromUTF8(text));
        var result=toolObject({});
        if (msg["action"]=="practiceContext") result=toolObject({{"stamp","current"},{"bars",self.bars}});
        if (msg["action"]=="practiceApply" && msg["stamp"]=="current") self.events=msg["hits"];
        reply(output,JSON::toString(result,true).toRawUTF8());
    }
};

int main(int argc,char** argv) {
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> p(createPluginFilter());
    void* ptr=nullptr;
    if (p->getVST3ClientExtensions()->queryIAudioProcessor(draft::discovery_iid,&ptr)!=Steinberg::kResultOk) return 10;
    auto* discovery=static_cast<draft::IToolDiscovery*>(ptr);
    std::string description;
    const auto result=draft::readToolDescription(*discovery,description);
    discovery->release();
    if (result!=Steinberg::kResultOk || description.find("org.ostf.studio.generate-practice-drums")==std::string::npos) return 11;
    if (p->getVST3ClientExtensions()->queryIAudioProcessor(sectionToolId,&ptr)!=Steinberg::kResultOk) return 1;
    auto* tool=static_cast<SectionTool*>(ptr);
    if (tool->capabilities()!=practiceNotes) return 2;
    Fixture fixture;
    Array<var> bars;
    for (int i=0;i<4;++i) bars.add(toolObject({{"at",i*1440},{"end",(i+1)*1440},{"number",i+1},{"n",3},{"d",4},{"bpm",120}}));
    fixture.bars=bars;
    SectionHost host{&fixture,&Fixture::request};tool->attach(&host);tool->release();
    static_assert(std::size(practiceBank::presets)==96 && std::size(practiceBank::pattern)==40);
    std::unique_ptr<AudioProcessorEditor> e(p->createEditorIfNeeded());
    auto* apply=dynamic_cast<TextButton*>(e->findChildWithID("practice-apply"));
    if (!apply || !apply->isEnabled()) return 3;
    apply->onClick();
    if (fixture.events.size()<16) return 4;
    auto first=JSON::toString(fixture.events);
    apply->onClick();
    if (first!=JSON::toString(fixture.events)) return 5;
    for (const auto& h:*fixture.events.getArray())
        if (int(h[0])<0 || int(h[1])<=int(h[0]) || int(h[1])>5760 || int(h[3])<1 || int(h[3])>127) return 6;
    if (argc==2) {
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(String::fromUTF8(argv[1])));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(e->createComponentSnapshot(e->getLocalBounds()),out)) return 7;
    }
    p->editorBeingDeleted(e.get());
    e.reset();
    // Click-only, GM wood blocks, two notes per beat, no humanisation.
    var state=toolObject({{"mode",1},{"menus",Array<var>{0,0,0,3,0,0,2}},{"human",0}});
    auto json=JSON::toString(state,true);
    p->setStateInformation(json.toRawUTF8(),int(json.getNumBytesAsUTF8()));
    e.reset(p->createEditorIfNeeded());
    dynamic_cast<TextButton*>(e->findChildWithID("practice-apply"))->onClick();
    if (fixture.events.size()!=24) return 8;
    for (int i=0;i<24;++i) if (int(fixture.events[i][0])!=i*240 || int(fixture.events[i][2])!=(i%6==0?76:77)) return 9;
    p->editorBeingDeleted(e.get());
    std::cout<<"Factory groove, deterministic preview, saved settings and 3/4 external click grid passed\n";
}
