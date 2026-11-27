#include "Tuner.h"

namespace ostfstudio::tuner {
Tuner::Tuner()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
  juce::StringArray names;
  for (const auto &p : profiles)
    names.add(p.name);
  addParameter(instrument = new juce::AudioParameterChoice(
                   juce::ParameterID{"instrument", 1}, "Instrument", names, 0));
  addParameter(reference = new juce::AudioParameterFloat(
                   juce::ParameterID{"reference", 1}, "Reference A4",
                   juce::NormalisableRange<float>{430.f, 450.f, .1f}, 440.f,
                   juce::AudioParameterFloatAttributes().withLabel("Hz")));
  addParameter(mute = new juce::AudioParameterBool(
                   juce::ParameterID{"muteOutput", 1}, "Mute output", false));
}

bool Tuner::isBusesLayoutSupported(const BusesLayout &b) const {
  const auto in = b.getMainInputChannelSet();
  return in == b.getMainOutputChannelSet() &&
         (in == juce::AudioChannelSet::mono() ||
          in == juce::AudioChannelSet::stereo());
}

void Tuner::prepareToPlay(double rate, int) {
  rolling = {};
  stride = std::max(1, int(std::ceil(rate / 50000.)));
  rolling.rate = rate / stride;
  partial = 0;
  sum = {};
  outputGain.reset(rate, .005);
  outputGain.setCurrentAndTargetValue(mute->get() ? 0.f : 1.f);
  const juce::SpinLock::ScopedLockType guard(lock);
  snapshot = rolling;
  available = true;
  requested.store(true);
}

void Tuner::processBlock(juce::AudioBuffer<float> &audio,
                         juce::MidiBuffer &midi) {
  cc.process(midi);
  midi.clear();
  if (audio.getNumChannels() == 0)
    return;
  const auto *left = audio.getReadPointer(0);
  const auto *right = audio.getReadPointer(audio.getNumChannels() > 1 ? 1 : 0);
  for (int i = 0; i < audio.getNumSamples(); ++i) {
    sum[0] += std::isfinite(left[i]) ? left[i] : 0.f;
    sum[1] += std::isfinite(right[i]) ? right[i] : 0.f;
    if (++partial == stride) {
      for (int c = 0; c < 2; ++c)
        rolling.channels[c][rolling.next] = sum[c] / stride;
      rolling.next = (rolling.next + 1) % window;
      rolling.count = std::min(rolling.count + 1, window);
      partial = 0;
      sum = {};
    }
  }
  outputGain.setTargetValue(mute->get() ? 0.f : 1.f);
  if (outputGain.isSmoothing() || outputGain.getCurrentValue() != 1.f)
    outputGain.applyGain(audio, audio.getNumSamples());
  if (requested.load(std::memory_order_relaxed)) {
    const juce::SpinLock::ScopedTryLockType guard(lock);
    if (guard.isLocked()) {
      snapshot = rolling;
      available = true;
      requested.store(false, std::memory_order_relaxed);
    }
  }
}

bool Tuner::read(Frame &destination) {
  const juce::SpinLock::ScopedLockType guard(lock);
  const bool fresh = available;
  if (fresh)
    destination = snapshot;
  available = false;
  requested.store(true, std::memory_order_relaxed);
  return fresh;
}

void Tuner::getStateInformation(juce::MemoryBlock &data) {
  juce::XmlElement xml("UniversalTuner");
  xml.setAttribute("instrument", instrument->getIndex());
  xml.setAttribute("reference", double(reference->get()));
  xml.setAttribute("mute", mute->get());
  cc.save(xml);
  copyXmlToBinary(xml, data);
}
void Tuner::setStateInformation(const void *data, int size) {
  const auto xml = getXmlFromBinary(data, size);
  if (!xml || !xml->hasTagName("UniversalTuner"))
    return;
  *instrument = juce::jlimit(0, int(std::size(profiles)) - 1,
                             xml->getIntAttribute("instrument", 0));
  const auto hz = xml->getDoubleAttribute("reference", 440.);
  *reference = std::isfinite(hz) ? float(juce::jlimit(430., 450., hz)) : 440.f;
  *mute = xml->getBoolAttribute("mute", false);
  cc.restore(*xml);
}
} // namespace ostfstudio::tuner

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new ostfstudio::tuner::Tuner();
}
