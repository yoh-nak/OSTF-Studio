#include "Tuner.h"
#include <iostream>
#include <random>

using namespace ostfstudio::tuner;
namespace {
constexpr double tau = juce::MathConstants<double>::twoPi;
Reading feed(Tuner &tuner, PitchDetector &detector, double rate, double hz,
             int channels, bool rightOnly = false, bool noise = false) {
  tuner.setRateAndBufferSizeDetails(rate, 193);
  tuner.prepareToPlay(rate, 193);
  Frame frame;
  juce::MidiBuffer midi;
  std::mt19937 random(78);
  std::uniform_real_distribution<float> distribution(-.3f, .3f);
  juce::AudioBuffer<float> audio(channels, 193);
  for (int block = 0; block * 193 < rate * .28; ++block) {
    for (int i = 0; i < 193; ++i) {
      const double phase = tau * hz * (block * 193 + i) / rate;
      const float sample =
          noise ? distribution(random)
                : float(.18 * std::sin(phase) + .22 * std::sin(2 * phase) +
                        .09 * std::sin(3 * phase));
      audio.setSample(0, i, rightOnly ? 0.f : sample);
      if (channels == 2)
        audio.setSample(1, i, -sample);
    }
    const juce::AudioBuffer<float> original(audio);
    tuner.read(frame);
    tuner.processBlock(audio, midi);
    for (int c = 0; c < channels; ++c)
      if (tuner.mute->get() ? audio.getMagnitude(c, 0, 193) != 0 :
          std::memcmp(audio.getReadPointer(c), original.getReadPointer(c),
                      sizeof(float) * 193) != 0)
        throw std::runtime_error("Audio was changed");
  }
  if (!tuner.read(frame))
    throw std::runtime_error("Missing analysis frame");
  return detector.measure(frame);
}
} // namespace

int main(int argc, char **argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  Tuner tuner;
  PitchDetector detector;
  for (const auto rate : {44100., 48000., 96000., 192000.}) {
    for (const auto target : {20., 30.87, 41.2034, 65.4064, 110., 440., 443.,
                              1318.51, 4186.01, 4995.}) {
      const auto reading = feed(tuner, detector, rate, target, 2);
      if (reading.hz <= 0 ||
          std::abs(1200 * std::log2(reading.hz / target)) > 2.) {
        std::cerr << "Rate " << rate << " target " << target << " measured "
                  << reading.hz << "\n";
        return 1;
      }
    }
  }
  const auto right = feed(tuner, detector, 48000., 443., 2, true);
  if (right.hz <= 0 || std::abs(right.cents(443.)) > .25 ||
      right.midi(443.) != 69)
    return 2;
  if (feed(tuner, detector, 48000., 0., 1).hz != 0 ||
      feed(tuner, detector, 48000., 0., 1, false, true).hz != 0)
    return 3;
  if (feed(tuner, detector, 48000., 6000., 1).hz != 0)
    return 7;
  *tuner.instrument = 1;
  *tuner.reference = 442.3f;
  *tuner.mute = true;
  juce::AudioBuffer<float> transition(2, 480);
  for (int channel = 0; channel < 2; ++channel)
    juce::FloatVectorOperations::fill(transition.getWritePointer(channel), .5f, 480);
  juce::MidiBuffer noEvents;
  tuner.processBlock(transition, noEvents);
  if (transition.getSample(0, 0) < .49f || transition.getSample(0, 239) > .001f ||
      transition.getSample(0, 479) != 0.f) return 9;
  const auto muted = feed(tuner, detector, 48000., 110., 2);
  if (std::abs(muted.hz - 110.) > .1 || muted.peak < .01f) return 8;
  juce::MemoryBlock state;
  tuner.getStateInformation(state);
  Tuner reused;
  reused.setStateInformation(state.getData(), int(state.getSize()));
  if (!reused.mute->get() || reused.instrument->getIndex() != 1 ||
      std::abs(reused.reference->get() - 442.3f) > .01f)
    return 4;
  if (tuner.getLatencySamples() != 0 ||
      !tuner.isBusesLayoutSupported(
          {{juce::AudioChannelSet::mono()}, {juce::AudioChannelSet::mono()}}))
    return 5;
  *tuner.reference = 440.f;
  *tuner.mute = false;
  std::unique_ptr<juce::AudioProcessorEditor> editor(
      tuner.createEditorIfNeeded());
  const auto click = [&](const juce::String &caption) {
    for (auto *child : editor->getChildren()) {
      auto *button = dynamic_cast<juce::TextButton *>(child);
      if (button && button->getButtonText() == caption) {
        button->onClick();
        return true;
      }
    }
    return false;
  };
  if (!click("+0.1") || std::abs(tuner.reference->get() - 440.1f) > .01f ||
      !click("440") || tuner.reference->get() != 440.f) return 10;
  // Feed a measured open guitar string through the same mailbox the editor
  // polls.
  feed(tuner, detector, 48000., 110.06, 2);
  juce::MidiBuffer midi;
  juce::AudioBuffer<float> last(2, 1);
  last.clear();
  tuner.processBlock(last, midi);
  juce::Thread::sleep(60);
  juce::Timer::callPendingTimersSynchronously();
  if (argc == 2) {
    auto image = editor->createComponentSnapshot(editor->getLocalBounds());
    juce::FileOutputStream output{juce::File(argv[1])};
    if (!output.openedOk() || !output.setPosition(0) ||
        output.truncate().failed() ||
        !juce::PNGImageFormat().writeImageToStream(image, output))
      return 6;
  }
  juce::AudioBuffer<float> silence(2, 2048);
  silence.clear();
  Frame silenceFrame;
  for (int block = 0; block < 3; ++block) {
    tuner.read(silenceFrame);
    tuner.processBlock(silence, midi);
  }
  if (!tuner.read(silenceFrame) || detector.measure(silenceFrame).hz != 0) return 11;
  return 0;
}
