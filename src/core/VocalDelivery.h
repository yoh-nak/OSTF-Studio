#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ostfstudio::singing {
inline double scoopCents(double seconds, double intensity) {
    const auto remaining = std::max(0.0, 1.0 - seconds/.12);
    return -140.0 * intensity * remaining * remaining;
}
inline double fallCents(double seconds, double duration, double intensity) {
    if (duration <= 0) return 0;
    const auto tail = std::min(.16, duration * .45);
    const auto progress = std::clamp((seconds - (duration - tail)) / tail, 0., 1.);
    return -180. * intensity * progress * progress;
}
inline double vibratoCents(double seconds, double intensity) {
    if (seconds <= .09) return 0;
    return 65.0 * intensity * std::min(1.0,(seconds-.09)/.14)
        * std::sin(2.0 * std::numbers::pi * 5.4 * seconds);
}
}
