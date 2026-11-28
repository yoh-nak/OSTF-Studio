#pragma once
#include "ui/AudioTrackInput.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

namespace ostfstudio { struct HostAudio; }
class DeviceSettingsWindow final : public juce::DocumentWindow {
public:
    explicit DeviceSettingsWindow(std::function<void(int)> outputsChanged = {}, ostfstudio::HostAudio* host = nullptr);
    struct InputLevels { std::array<float,64> peaks{}, vu{}, rms{}; };
    InputLevels takeInputLevels();
    void selectInputSpectra(std::uint64_t mask);
    bool readInputSpectrum(int channel, std::array<float,31>& bands);
    void closeButtonPressed() override;
    bool enableTrackInput(const juce::MidiDeviceInfo&);
    juce::AudioDeviceManager& devices();
    juce::AudioDeviceManager& midiDevices();
};
