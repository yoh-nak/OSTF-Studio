#pragma once

#include "core/MixerState.h"
#include "plugins/effects/AnalyzerMeters.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace ostfstudio {
using StereoPeak = std::array<float, 2>;

// One audio producer, one UI consumer. Keep transients between display refreshes.
class PeakMailbox {
public:
    void publish(int side, float amplitude) noexcept {
        auto& peak = peaks_[static_cast<std::size_t>(side)];
        auto old = peak.load(std::memory_order_relaxed);
        while (amplitude > old && std::isfinite(amplitude)
               && !peak.compare_exchange_weak(old, amplitude, std::memory_order_relaxed)) {}
    }
    StereoPeak take() noexcept {
        return {peaks_[0].exchange(0, std::memory_order_relaxed), peaks_[1].exchange(0, std::memory_order_relaxed)};
    }
private:
    static_assert(std::atomic<float>::is_always_lock_free);
    std::array<std::atomic<float>, 2> peaks_{};
};

// Average-responding VU envelope. A steady sine at -18 dBFS reads 0 VU.
class VolumeUnit {
public:
    void prepare(double rate) { coefficient = float(-std::expm1(-std::log(100.0) / (.300 * rate))); state = power = 0; }
    float process(const float* samples, int count, float gain) noexcept {
        for (int i = 0; i < count; ++i) {
            const float value = samples[i] * gain;
            state += coefficient * (std::abs(value) - state);
            power += coefficient * (value * value - power);
        }
        return state * 12.47728f; // pi/2 times 10^(18/20)
    }
    float rms() const noexcept { return std::sqrt(std::max(0.f, power)); }
private:
    float coefficient = 1, state = 0, power = 0;
};

struct MasterReadout {
    StereoPeak vu{};
    analyzer::Readings levels;
    std::array<float,120> shortHistory{}; // 60 seconds of short-term LUFS, sampled twice a second
    unsigned historyWrite = 0, historyCount = 0;
    std::size_t nextPoint = 0;
    std::array<StereoPeak, 96> scope{};
};
struct MixerVuLevels {
    std::array<StereoPeak, 16> vu{}, rms{};
    std::array<StereoPeak,mixerOutputCapacity> outputVu{}, outputRms{};
    StereoPeak cueVu{};
};
struct MeterFrame : MixerVuLevels {
    MasterReadout master;
    // Peak MIDI attack per destination and channel since the last UI read.
    std::array<std::array<unsigned,16>,16> velocity{};
    std::array<unsigned,16> noteOnChannels{}; // Bits 0..15 on each instrument input since the last UI read.
    std::array<StereoPeak, 16> tracks{};
    std::array<StereoPeak, mixerOutputCapacity> outputs{};
    StereoPeak cue{};
};
}
