#include "../src/plugins/tools/VelocityProposal.h"
#include "../src/plugins/tools/TrackTool.h"
#include <juce_audio_processors/juce_audio_processors.h>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(int argc,char** argv) {
    using namespace ostfstudio::tools;
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    auto* ext=plugin->getVST3ClientExtensions();
    void* raw=nullptr;
    if (ext->queryIAudioProcessor(velocityDraft::discovery_iid,&raw)!=Steinberg::kResultOk) return 1;
    auto* discovery=static_cast<velocityDraft::IToolDiscovery*>(raw);
    std::string declaration;
    if (velocityDraft::readToolDescription(*discovery,declaration)!=Steinberg::kResultOk ||
        declaration.find("edit-note-velocity")==std::string::npos) return 2;
    const std::string selection=R"([{"noteId":"lo","before":1},{"noteId":"mid","before":80},{"noteId":"hi","before":127},{"noteId":"inherit","before":null}])";
    const std::string state="[55,100]";
    plugin->setStateInformation(state.data(),int(state.size()));
    juce::MemoryBlock saved; plugin->getStateInformation(saved);
    if (int(juce::JSON::parse(saved.toString())[0])!=55) return 3;
    {
        if (ext->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk) return 4;
        auto* binding=static_cast<SectionTool*>(raw);
        SectionHost host{nullptr,[](void*,const char*,void* out,SectionReply receive){
            receive(out,R"({"count":2,"stamp":"test"})");
        }};
        binding->attach(&host);
        binding->release();
        std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
        if (!editor) return 5;
        if (argc==2) {
            juce::MemoryOutputStream image;
            if (!juce::PNGImageFormat{}.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),image) ||
                !juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]).replaceWithData(image.getData(),image.getDataSize())) return 6;
        }
    }
    plugin.reset(); // The host owns a reference to the proposal interface.
    std::string out;
    if (velocityDraft::readVelocityProposal(*discovery,selection,out)!=Steinberg::kResultOk) return 7;
    const auto result=juce::JSON::parse(juce::String(out));
    if (result.size()!=2 || result[0]["noteId"]!="lo" || int(result[0]["after"])!=55 ||
        result[1]["noteId"]!="hi" || int(result[1]["after"])!=100) return 8;
    std::string request, shared;
    if (ostfstudio::sdktool::encodeRequest(declaration, "edit-note-velocity", "note-selection", selection, request).failed()
        || velocityDraft::readToolProposal(*discovery, request, shared) != Steinberg::kResultOk || shared != out) return 9;
    discovery->release();
    return 0;
}
