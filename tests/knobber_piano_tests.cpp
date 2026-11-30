#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> piano(createPluginFilter());
    if (piano->getName()!="Physical Modeling Synth - Piano" || piano->getNumPrograms()!=119
        || piano->getProgramName(0)!="GM 001 Acoustic Grand Piano" || !piano->getProgramName(7).containsIgnoreCase("Clav")) return 1;
    for (int i=0;i<119;++i) {
        piano->setCurrentProgram(i);
        if (piano->getCurrentProgram()!=i || piano->getProgramName(i).isEmpty()) return 2;
    }
    piano->setCurrentProgram(4);
    juce::MemoryBlock saved;piano->getStateInformation(saved);
    piano->setCurrentProgram(0);piano->setStateInformation(saved.getData(),int(saved.getSize()));
    if (piano->getCurrentProgram()!=4) return 3;
    auto render=[&](int program,double rate,bool pedal,int releaseVelocity) {
        piano->setCurrentProgram(program);
        piano->setRateAndBufferSizeDetails(rate,256);piano->prepareToPlay(rate,256);
        juce::AudioBuffer<float> audio(2,128*256);
        for (int block=0;block<128;++block) {
            juce::AudioBuffer<float> buffer(audio.getArrayOfWritePointers(),2,block*256,256);
            buffer.clear();juce::MidiBuffer midi;
            if (block==0) {
                if (pedal) midi.addEvent(juce::MidiMessage::controllerEvent(1,64,127),0);
                for (int note:{48,55,64}) midi.addEvent(juce::MidiMessage::noteOn(1,note,juce::uint8(100)),12);
            }
            if (block==32) for (int note:{48,55,64})
                midi.addEvent(juce::MidiMessage::noteOff(1,note,juce::uint8(releaseVelocity)),32);
            if (block==100 && pedal) midi.addEvent(juce::MidiMessage::controllerEvent(1,64,0),20);
            piano->processBlock(buffer,midi);
        }
        piano->releaseResources();
        return audio;
    };
    for (const auto rate:{44100.,48000.}) {
        const auto dry=render(0,rate,false,30), sustained=render(0,rate,true,30),
                   electric=render(4,rate,false,30), released=render(0,rate,false,100);
        for (const auto* signal:{&dry,&sustained,&electric,&released}) {
            if (signal->getMagnitude(0,signal->getNumSamples())<.001f) return 4;
            for (int ch=0;ch<2;++ch) for(int i=0;i<signal->getNumSamples();++i)
                if (!std::isfinite(signal->getSample(ch,i))) return 5;
        }
        auto difference=[&](const auto& other,int first,int last) {
            double sum=0;
            for(int i=first;i<last;++i) sum+=std::abs(dry.getSample(0,i)-other.getSample(0,i));
            return sum/(last-first);
        };
        if (difference(electric,512,8000)<.0001 || difference(sustained,9000,24000)<.0001 ||
            difference(released,8300,10000)<.000001) return 8;
    }
    piano->setCurrentProgram(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(piano->createEditorIfNeeded());
    if (!editor || editor->getWidth()<600) return 6;
    if (argc==2) {
        juce::FileOutputStream out(juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1])));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),out)) return 7;
    }
    std::cout<<"119 PIANO programs, restored state and stereo chord render passed\n";
}
