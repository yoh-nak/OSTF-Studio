#include <iostream>
#include <juce_audio_processors/juce_audio_processors.h>
#include <stdexcept>

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();
int main(int argc, char **argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  std::unique_ptr<juce::AudioProcessor> organ(createPluginFilter());
  if (organ->getName() != "Physical Modeling Synth - Organ" ||
      organ->getNumPrograms() != 242 ||
      organ->getProgramName(0) != "GM 017 Drawbar Organ" ||
      !organ->getProgramName(3).containsIgnoreCase("Church"))
    return 1;
  for (int i = 0; i < 242; ++i) {
    organ->setCurrentProgram(i);
    if (organ->getCurrentProgram() != i || organ->getProgramName(i).isEmpty())
      return 2;
  }
  organ->setCurrentProgram(4);
  juce::MemoryBlock saved;
  organ->getStateInformation(saved);
  organ->setCurrentProgram(0);
  organ->setStateInformation(saved.getData(), int(saved.getSize()));
  if (organ->getCurrentProgram() != 4)
    return 3;
  auto render = [&](int program, double rate, bool pedal, int releaseVelocity,
                    const char *muteControl = nullptr) {
    organ->setCurrentProgram(program);
    if (muteControl) {
      auto &parameters = organ->getParameters();
      auto it = std::find_if(
          parameters.begin(), parameters.end(),
          [&](const auto *p) { return p->getName(80) == muteControl; });
      if (it == parameters.end())
        throw std::runtime_error("Missing organ control");
      (*it)->setValueNotifyingHost(0);
    }
    organ->setRateAndBufferSizeDetails(rate, 256);
    organ->prepareToPlay(rate, 256);
    juce::AudioBuffer<float> audio(2, 128 * 256);
    for (int block = 0; block < 128; ++block) {
      juce::AudioBuffer<float> buffer(audio.getArrayOfWritePointers(), 2,
                                      block * 256, 256);
      buffer.clear();
      juce::MidiBuffer midi;
      if (block == 0) {
        if (pedal)
          midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
        for (int note : {48, 55, 64})
          midi.addEvent(juce::MidiMessage::noteOn(1, note, juce::uint8(100)),
                        12);
      }
      if (block == 32)
        for (int note : {48, 55, 64})
          midi.addEvent(
              juce::MidiMessage::noteOff(1, note, juce::uint8(releaseVelocity)),
              32);
      if (block == 100 && pedal)
        midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 20);
      organ->processBlock(buffer, midi);
    }
    organ->releaseResources();
    return audio;
  };
  for (const auto rate : {44100., 48000.}) {
    const auto dry = render(0, rate, false, 30),
               sustained = render(0, rate, true, 30),
               reed = render(4, rate, false, 30),
               noDrawbar = render(0, rate, false, 30, "Drawbar 8'"),
               noRotary = render(0, rate, false, 30, "Rotary Mix");
    for (const auto *signal :
         {&dry, &sustained, &reed, &noDrawbar, &noRotary}) {
      if (signal->getMagnitude(0, signal->getNumSamples()) < .001f)
        return 4;
      for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < signal->getNumSamples(); ++i)
          if (!std::isfinite(signal->getSample(ch, i)))
            return 5;
    }
    auto difference = [&](const auto &other, int first, int last) {
      double sum = 0;
      for (int i = first; i < last; ++i)
        sum += std::abs(dry.getSample(0, i) - other.getSample(0, i));
      return sum / (last - first);
    };
    if (difference(reed, 512, 8000) < .0001 ||
        difference(sustained, 9000, 24000) < .0001 ||
        difference(noDrawbar, 512, 8000) < .0001 ||
        difference(noRotary, 512, 8000) < .00001)
      return 8;
  }
  organ->setCurrentProgram(0);
  std::unique_ptr<juce::AudioProcessorEditor> editor(
      organ->createEditorIfNeeded());
  if (!editor || editor->getWidth() < 600)
    return 6;
  if (argc == 2) {
    juce::FileOutputStream out(
        juce::File::getCurrentWorkingDirectory().getChildFile(
            juce::String::fromUTF8(argv[1])));
    if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
        !juce::PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds()), out))
      return 7;
  }
  std::cout
      << "242 ORGAN programs, restored state and stereo chord render passed\n";
}
