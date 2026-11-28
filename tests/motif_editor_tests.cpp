#include "../src/plugins/tools/MotifDiscovery.h"
#include "../src/plugins/tools/MotifPlan.h"
#include "../src/plugins/tools/TrackTool.h"
#include <juce_audio_processors/juce_audio_processors.h>

int main(int argc,char** argv) {
    using namespace ostfstudio::tools;
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
    auto* ext=processor->getVST3ClientExtensions();
    void* raw=nullptr;
    if(ext->queryIAudioProcessor(draft::discovery_iid,&raw)!=Steinberg::kResultOk || !raw) return 1;
    auto* discovery=static_cast<draft::IToolDiscovery*>(raw);
    std::string bytes;
    const auto result=draft::readToolDescription(*discovery,bytes);
    discovery->release();
    if(result!=Steinberg::kResultOk || juce::JSON::parse(juce::String(bytes))["operations"][0]["operation"].toString()!=motifOperation) return 2;
    if(ext->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk || !raw) return 3;
    auto* tool=static_cast<SectionTool*>(raw);
    juce::Array<juce::var> notes;
    int i=0;
    for(int pitch:{64,67,69,67,62,65,64,60}) {
        notes.add(toolObject({{"pitch",pitch},{"at",i*240},{"length",i%2?150:220},{"velocity",i%3?78:100}}));++i;
    }
    juce::Random rng(53);
    auto status=toolObject({{"source",notes},{"idea",varyMotif(notes,1920,480,1,55,rng)},{"label","Electric Piano   /   Take 1   /   Bar 9"},
        {"span",1920},{"ppq",480},{"destination","Electric Piano / Take 1 / Bar 17"},{"canFork",true}});
    SectionHost host{&status,[](void* ctx,const char*,void* out,SectionReply reply){reply(out,juce::JSON::toString(*static_cast<juce::var*>(ctx),true).toRawUTF8());}};
    tool->attach(&host);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorAndMakeActive());
    if(!editor || !editor->isResizable()) return 4;
    if(argc==3 && juce::String(argv[1])=="--image") {
        juce::FileOutputStream out{juce::File(juce::String::fromUTF8(argv[2]))};
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),out)) return 5;
    }
    editor.reset();tool->attach(nullptr);tool->release();return 0;
}
