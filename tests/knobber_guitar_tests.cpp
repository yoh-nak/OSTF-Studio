#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> guitar(createPluginFilter());
    auto parameter = [&](const char* name) -> juce::AudioProcessorParameter* {
        for (auto* p : guitar->getParameters())
            if (p->getName(96) == name) return p;
        return nullptr;
    };
    auto* cabinet = parameter("Cabinet enabled");
    auto* manual = parameter("Manual wah");
    auto* position = parameter("Wah Position");
    if (!cabinet || !manual || !position || guitar->getNumPrograms() != 296) return 1;
    cabinet->setValueNotifyingHost(0);
    for (int i = 0; i < guitar->getNumPrograms(); ++i) {
        guitar->setCurrentProgram(i);
        if (guitar->getCurrentProgram() != i || guitar->getProgramName(i).isEmpty() || cabinet->getValue() != 0) return 2;
    }
    cabinet->setValueNotifyingHost(1);
    guitar->setCurrentProgram(0);
    manual->setValueNotifyingHost(1);
    guitar->setRateAndBufferSizeDetails(44100, 64);
    guitar->prepareToPlay(44100, 64);
    juce::AudioBuffer<float> audio(2,64);
    audio.clear();
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::controllerEvent(1,11,84), 10);
    guitar->processBlock(audio,midi);
    if (std::abs(position->getValue() - 84.f / 127.f) > .001f) return 3;
    guitar->releaseResources();
    juce::MemoryBlock state;
    guitar->getStateInformation(state);
    guitar->setCurrentProgram(7);
    guitar->setStateInformation(state.getData(),int(state.getSize()));
    if (guitar->getCurrentProgram() != 0 || std::abs(position->getValue() - 84.f / 127.f) > .001f) return 4;

    std::unique_ptr<juce::AudioProcessorEditor> editor(guitar->createEditorIfNeeded());
    if (!editor || editor->getWidth() < 600) return 5;
    if (argc == 2) {
        juce::FileOutputStream out(juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1])));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),out)) return 6;
    }
    std::cout << "296 guitar factory programs, global controls, manual wah, state and editor passed\n";
}
