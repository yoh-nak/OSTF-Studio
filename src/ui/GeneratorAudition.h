#pragma once

#include "core/TempoMap.h"
#include <juce_audio_devices/juce_audio_devices.h>

namespace ostfstudio::projectgenerator {
struct AuditionEvent {
    enum Kind { release, program, attack };
    double seconds;
    int part, value, velocity;
    Kind kind;
};

struct AuditionPlan {
    std::vector<AuditionEvent> events;
    std::vector<bool> drums;
    int durationMs = 0;
    TempoMap clock{};
    int firstTick = 0, lastTick = 0;
    double speed = 1.;
    double tickAt(double elapsedSeconds) const;
};

AuditionPlan chordAudition(const juce::MemoryBlock& score, int section, double bpm);
AuditionPlan songAudition(const juce::MemoryBlock& score, double bpm);

class GeneratorAudition final : private juce::AudioIODeviceCallback {
public:
    GeneratorAudition();
    ~GeneratorAudition() override;
    juce::Result play(juce::AudioDeviceManager&, AuditionPlan);
    void stop();
    bool isPlaying() const;
    double currentTick() const;
private:
    void audioDeviceAboutToStart(juce::AudioIODevice*) override;
    void audioDeviceStopped() override;
    void audioDeviceIOCallbackWithContext(const float* const*, int, float* const*, int, int,
                                         const juce::AudioIODeviceCallbackContext&) override;
    struct Playback;
    std::unique_ptr<Playback> playback;
    juce::AudioDeviceManager* manager = nullptr;
    AuditionPlan plan;
    std::atomic<bool> playing{false};
    std::atomic<double> elapsed{0.};
};
}
