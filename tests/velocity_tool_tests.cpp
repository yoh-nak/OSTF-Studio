#include "../src/plugins/tools/TrackTool.h"
#include "../src/plugins/tools/BeatVelocity.h"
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
}
int main(int argc,char** argv) {
    if (!referencePatterns()) return 1;
    juce::ScopedJuceInitialiser_GUI gui;
    Selection selection;
    auto h=selection.host();
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    void* raw=nullptr;
    if (plugin->getVST3ClientExtensions()->queryIAudioProcessor(trackToolId,&raw)!=Steinberg::kResultOk || !raw) return 2;
    auto* tool=static_cast<TrackTool*>(raw);
    if (tool->capabilities()!=selectedVelocity) return 3;
    tool->attach(&h); tool->release();
    // Verify the private section interface for normal test runs as well as screenshots.
    {
        if (plugin->getVST3ClientExtensions()->queryIAudioProcessor(sectionToolId,&raw)!=Steinberg::kResultOk) return 12;
        auto* scoped=static_cast<SectionTool*>(raw);
        SectionHost host{nullptr,[](void*,const char*,void* recipient,SectionReply reply) {
            reply(recipient,R"({"sections":[{"id":"section/chorus","name":"Chorus","current":true,"takes":[{"id":"take/1","name":"Take 1","active":true}]}]})");
        }};
        scoped->attach(&host); scoped->release();
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
    auto* apply=dynamic_cast<juce::TextButton*>(editor->findChildWithID("apply-beats"));
    auto* offset=dynamic_cast<juce::TextButton*>(editor->findChildWithID("apply-offset"));
    auto* delta=dynamic_cast<juce::Slider*>(editor->findChildWithID("offset"));
    if (!apply || !apply->isEnabled() || !offset || !delta) return 4;
    if (editor->getHeight()<550) {std::cerr<<"Missing section target controls, height "<<editor->getHeight();return 13;}
    if (argc==3 && juce::String(argv[1])=="--image") {
        juce::FileOutputStream output(juce::File(juce::String::fromUTF8(argv[2])));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),output)) return 11;
    }
    apply->onClick();
    if (selection.values[0]!=120 || selection.values[1]!=75) return 5;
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
