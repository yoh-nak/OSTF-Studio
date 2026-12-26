// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace portable_dsp {

// All frames are absolute, zero-based source positions. Only voiced spans
// are listed. The caller has already verified the source and analysis.
struct PitchHzPoint { std::uint32_t frame; double hz; };
struct PitchCentPoint { std::uint32_t frame; int cents; };
struct VoicedSpan {
    std::uint32_t first, end;
    std::vector<PitchHzPoint> contour;
};
struct OfflinePitchPlan {
    unsigned rate_hz;
    std::uint32_t first;
    std::vector<PitchCentPoint> curve;
    std::vector<VoicedSpan> voiced;
};

namespace pitch_detail {
template<class Points, class Value>
inline double interpolate(const Points& points, std::size_t& cursor, std::uint32_t frame, Value value) {
    while (cursor < points.size() && points[cursor].frame <= frame) ++cursor;
    if (!cursor) return value(points.front());
    if (cursor == points.size()) return value(points.back());
    const auto& a = points[cursor - 1];
    const auto& b = points[cursor];
    const double start = value(a);
    return start + (value(b) - start) * (frame - a.frame) / (b.frame - a.frame);
}

inline std::int16_t quantize(double value) {
    const int lower = static_cast<int>(std::floor(value));
    const double fraction = value - lower;
    const bool up = fraction > 0.5 || (fraction == 0.5 && lower % 2 != 0);
    return static_cast<std::int16_t>(std::clamp(lower + int(up), -32768, 32767));
}
} // namespace pitch_detail

// Mono PCM16 selection only. No resampling of the time axis or extra frames.
// Invalid plans return false and leave output untouched. Allocation can throw.
// Compile without fast math or FP contraction for reference comparisons.
[[nodiscard]] inline bool render_offline_pitch(const OfflinePitchPlan& plan,
        const std::vector<std::int16_t>& input, std::vector<std::int16_t>& output) {
    if (plan.rate_hz < 16000 || plan.rate_hz > 48000 || input.empty() ||
        input.size() > 2 * plan.rate_hz ||
        input.size() > std::numeric_limits<std::uint32_t>::max() - plan.first ||
        plan.curve.size() < 2 || plan.curve.size() > 256 || plan.voiced.empty() ||
        plan.curve.front().frame != plan.first || plan.curve.back().frame != plan.first + input.size())
        return false;
    for (std::size_t k = 0; k < plan.curve.size(); ++k) {
        const auto& p = plan.curve[k];
        if (p.cents < -600 || p.cents > 600 || (k && plan.curve[k-1].frame >= p.frame)) return false;
    }
    auto next = plan.first;
    const unsigned width = 4 * ((plan.rate_hz + 79) / 80);
    for (const auto& span : plan.voiced) {
        if (span.first < next || span.end <= span.first || span.end > plan.curve.back().frame ||
            span.end - span.first < width || span.contour.empty() ||
            span.contour.size() > span.end - span.first) return false;
        next = span.first;
        for (const auto& p : span.contour) {
            if (p.frame < next || p.frame >= span.end || !(p.hz >= 80 && p.hz <= 1000)) return false;
            next = p.frame + 1;
        }
        next = span.end;
    }

    auto result = input;
    std::size_t cent_index = 0;
    for (const auto& span : plan.voiced) {
        const auto sample = [&](double t) -> double {
            t = std::clamp(t, double(span.first), double(span.end - 1));
            const auto frame = static_cast<std::uint32_t>(t);
            const auto index = frame - plan.first;
            if (frame == span.end - 1) return input[index];
            return input[index] + (input[index+1] - input[index]) * (t - frame);
        };
        double phase = 0;
        std::size_t hz_index = 0;
        for (auto i = span.first; i < span.end; ++i) {
            const double period = plan.rate_hz / pitch_detail::interpolate(span.contour, hz_index, i,
                [](PitchHzPoint p) { return p.hz; });
            const auto distance = std::min(i - span.first, span.end - 1 - i);
            const double mix = std::min(1.0, (distance / period - 1) / 2);
            if (mix > 0) {
                const double right = sample(i + phase * period);
                const double left = sample(i - (1 - phase) * period);
                const double wet = right + (left - right) * phase;
                const double dry = input[i - plan.first];
                result[i - plan.first] = pitch_detail::quantize(dry + mix * (wet - dry));
            }
            const double cents = pitch_detail::interpolate(plan.curve, cent_index, i,
                [](PitchCentPoint p) { return p.cents; });
            phase += (std::pow(2.0, cents / 1200) - 1) / period;
            phase -= std::floor(phase);
        }
    }
    output.swap(result);
    return true;
}
} // namespace portable_dsp
