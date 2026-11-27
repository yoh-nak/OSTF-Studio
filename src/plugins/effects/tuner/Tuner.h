#pragma once
#include "../../PluginCcMap.h"
#include "Pitch.h"

namespace ostfstudio::tuner {
struct Profile {
  const char *name;
  std::array<int, 6> strings{};
};
inline constexpr Profile profiles[]{{"Chromatic"},
                                    {"Guitar", {40, 45, 50, 55, 59, 64}},
                                    {"Bass", {28, 33, 38, 43}},
                                    {"Ukulele", {67, 60, 64, 69}},
                                    {"Violin", {55, 62, 69, 76}},
                                    {"Viola", {48, 55, 62, 69}},
                                    {"Cello", {36, 43, 50, 57}},
                                    {"Double Bass", {28, 33, 38, 43}},
                                    {"Vocal"},
                                    {"Brass"},
                                    {"Woodwind"},
                                    {"Synth"}};

class Tuner final : public juce::AudioProcessor {
public:
  Tuner();
  const juce::String getName() const override { return "Universal Tuner"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0; }
  bool hasEditor() const override { return true; }
  juce::AudioProcessorEditor *createEditor() override;
  bool isBusesLayoutSupported(const BusesLayout &) const override;
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String &) override {}
  void getStateInformation(juce::MemoryBlock &) override;
  void setStateInformation(const void *, int) override;
  void prepareToPlay(double, int) override;
  void releaseResources() override {}
  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
  bool read(Frame &destination);

  juce::AudioParameterChoice *instrument;
  juce::AudioParameterFloat *reference;
  juce::AudioParameterBool *mute;
  PluginCcMap cc{*this};

private:
  Frame rolling, snapshot;
  std::array<float, 2> sum{};
  int stride = 1, partial = 0;
  juce::SmoothedValue<float> outputGain{1.f};
  juce::SpinLock lock;
  std::atomic<bool> requested{true};
  bool available = false;
};
} // namespace ostfstudio::tuner
