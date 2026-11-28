#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> pad(createPluginFilter());
    if (pad->getName()!="SUPER KNOBBER PAD" || pad->getNumPrograms()!=188
        || pad->getProgramName(0)!="GM 089 Pad 1 new age" || !pad->getProgramName(7).contains("sweep")) return 1;
    for (int i=0;i<188;++i) {
        pad->setCurrentProgram(i);
        if (pad->getCurrentProgram()!=i || pad->getProgramName(i).isEmpty()) return 2;
    }
    pad->setCurrentProgram(4);
    juce::MemoryBlock saved;pad->getStateInformation(saved);
    pad->setCurrentProgram(0);pad->setStateInformation(saved.getData(),int(saved.getSize()));
    if (pad->getCurrentProgram()!=4) return 3;
    for (const auto rate:{44100.,48000.}) {
        pad->setRateAndBufferSizeDetails(rate,256);pad->prepareToPlay(rate,256);
        float peak=0,stereo=0;
        for (int block=0;block<260;++block) {
            juce::AudioBuffer<float> buffer(2,256);buffer.clear();juce::MidiBuffer midi;
            for (int note:{48,55,64}) {
                if (block==0) midi.addEvent(juce::MidiMessage::noteOn(1,note,juce::uint8(100)),0);
                if (block==210) midi.addEvent(juce::MidiMessage::noteOff(1,note),32);
            }
            pad->processBlock(buffer,midi);
            for (int i=0;i<256;++i) {
                const float l=buffer.getSample(0,i),r=buffer.getSample(1,i);
                if (!std::isfinite(l) || !std::isfinite(r)) return 4;
                peak=std::max(peak,std::abs(l));stereo=std::max(stereo,std::abs(l-r));
            }
        }
        if (peak<.001f || stereo<.00001f) return 5;
        pad->releaseResources();
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(pad->createEditorIfNeeded());
    if (!editor || editor->getWidth()<600) return 6;
    if (argc==2) {
        juce::FileOutputStream out(juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1])));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),out)) return 7;
    }
    std::cout<<"188 PAD programs, restored state and stereo chord render passed\n";
}
