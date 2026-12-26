// SPDX-License-Identifier: MIT
#pragma once
#include <portable_dsp/offline_pitch.hpp>
#include <utility>

// Offline example for one isolated note. Same yin-cmnd-v1 defaults as
// examples/c-api/portable_dsp_analysis.py. No new exported SDK ABI.
namespace portable_dsp::example {
namespace detail {
inline double measure_window(const std::int16_t* pcm, unsigned rate, unsigned lag_limit) {
    const unsigned size = 4 * lag_limit, pairs = size - lag_limit - 1;
    double sum = 0, energy = 0;
    for (unsigned i = 0; i < size; ++i) sum += pcm[i] / 32768.;
    const double mean = sum / size;
    for (unsigned i = 0; i < size; ++i) {
        const double x = pcm[i] / 32768. - mean;
        energy += x * x;
    }
    if (std::sqrt(energy / size) < .001) return 0;
    double total = 0, left = 1, centre = 1;
    for (unsigned lag = 1; lag <= lag_limit + 1; ++lag) {
        double diff = 0;
        for (unsigned i = 0; i < pairs; ++i) {
            const double delta = (pcm[i] - pcm[i + lag]) / 32768.;
            diff += delta * delta;
        }
        total += diff;
        const double right = total ? lag * diff / total : 1;
        if (lag - 1 >= rate / 1000 && centre < .15 && centre < left && centre <= right) {
            const double offset = (left - right) / (2 * (left - 2 * centre + right));
            const double hz = rate / (lag - 1 + offset);
            return hz >= 80 && hz <= 1000 ? hz : 0;
        }
        left = centre;
        centre = right;
    }
    return 0;
}

} // namespace detail

// PCM belongs to [first, first + size). Require periodicity throughout.
// Preserve the caller's previous contour on every refusal.
inline bool measure_mono_note(const std::vector<std::int16_t>& pcm, unsigned rate,
                              std::uint32_t first, VoicedSpan& output) {
    if (rate < 16000 || rate > 48000 || pcm.size() > 2 * rate ||
        pcm.size() > std::numeric_limits<std::uint32_t>::max() - first) return false;
    const unsigned lag = (rate + 79) / 80, width = 4 * lag;
    if (pcm.size() < width) return false;
    const auto size = static_cast<std::uint32_t>(pcm.size());
    VoicedSpan span{first, first + size, {}};
    for (unsigned offset = 0;; offset = std::min(offset + width / 2, size - width)) {
        const double hz = detail::measure_window(pcm.data() + offset, rate, lag);
        if (!hz) return false;
        span.contour.push_back({first + offset + width / 2, hz});
        if (offset == size - width) break;
    }
    output = std::move(span);
    return true;
}
} // namespace portable_dsp::example
