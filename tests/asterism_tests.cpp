#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main(int argc, char** argv) {
    using namespace juce;
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> synth(createPluginFilter());
    if (synth->getName() != "Asterism") return 1;
    auto find = [&](String name) -> AudioProcessorParameter* {
        for (auto* p : synth->getParameters()) if (p->getName(128)==name) return p;
        return nullptr;
    };
    auto* strings=find("String Mix");
    if (!strings) return 2;
    MemoryBlock data;
    synth->getStateInformation(data);
    auto xml=AudioProcessor::getXmlFromBinary(data.getData(),int(data.getSize()));
    if (!xml || !xml->hasTagName("SuperKnobberLead")) return 3;
    auto tree=ValueTree::fromXml(*xml);
    for (const auto* id : {"str_mix","str_body","bow_noise","ensemble"})
        tree.removeChild(tree.getChildWithProperty("id",id),nullptr);
    AudioProcessor::copyXmlToBinary(*tree.createXml(),data);
    const int pad=synth->getNumPrograms()-188+4;
    synth->setCurrentProgram(pad);
    if (strings->getValue()<=0) return 4;
    synth->setStateInformation(data.getData(),int(data.getSize()));
    if (strings->getValue()!=0 || synth->getCurrentProgram()!=0) return 5;
    synth->setCurrentProgram(pad);
    synth->getStateInformation(data);
    synth->setCurrentProgram(0);
    synth->setStateInformation(data.getData(),int(data.getSize()));
    if (strings->getValue()<=0 || synth->getCurrentProgram()!=pad) return 6;
    std::unique_ptr<AudioProcessorEditor> ui(synth->createEditorIfNeeded());
    if (!ui) return 7;
    Component* scope=nullptr;
    for (auto* child : ui->getChildren())
        if (child->getTitle()=="Oscillator shapes and FM routing") scope=child;
    if (!scope) return 9;
    synth->setRateAndBufferSizeDetails(48000,256);
    synth->prepareToPlay(48000,256);
    AudioBuffer<float> block(2,256);
    MidiBuffer notes;
    notes.addEvent(MidiMessage::noteOn(1,64,juce::uint8(100)),0);
    for (int b=0;b<100;++b) { block.clear(); synth->processBlock(block,notes); }
    const auto region=scope->getLocalBounds().withWidth(scope->getWidth()/5);
    const auto first=scope->createComponentSnapshot(region);
    block.clear(); synth->processBlock(block,notes);
    const auto second=scope->createComponentSnapshot(region);
    int changed=0;
    for (int x=0;x<first.getWidth();++x)
        for (int y=20;y<first.getHeight();++y)
            if (first.getPixelAt(x,y)!=second.getPixelAt(x,y)) ++changed;
    if (changed<20) { std::cerr<<"Playing oscillator trace did not move"; return 10; }
    if (argc==2) {
        FileOutputStream png(File(String::fromUTF8(argv[1])));
        if (!png.openedOk() || !png.setPosition(0) || png.truncate().failed() ||
            !PNGImageFormat().writeImageToStream(ui->createComponentSnapshot(ui->getLocalBounds()),png)) return 8;
    }
    return 0;
}
