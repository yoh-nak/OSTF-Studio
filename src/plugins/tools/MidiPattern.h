#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ostfstudio::tools::pattern {
using Tick = std::int64_t;
enum class Kind { chord, rhythm, quantize };
struct Settings {
  int choice, amount, extra;
};
constexpr Settings defaults(Kind kind) {
  if (kind == Kind::chord)
    return {0, 0, 0};
  if (kind == Kind::rhythm)
    return {16, 5, 60};
  return {2, 100, 0};
}
inline bool valid(Kind kind, Settings s) {
  if (kind == Kind::chord)
    return s.choice >= 0 && s.choice < 6 && s.amount >= 0 && s.amount <= 2 &&
           s.extra == 0;
  if (kind == Kind::rhythm)
    return s.choice >= 1 && s.choice <= 32 && s.amount >= 1 &&
           s.amount <= s.choice && s.extra >= 0 && s.extra <= 127;
  return s.choice >= 0 && s.choice < 5 && s.amount >= 0 && s.amount <= 100 &&
         s.extra >= 0 && s.extra <= 50;
}
// Preserve the selected root. Inversions lower the upper voices by an octave.
inline std::vector<int> chord(int root, Settings s) {
  constexpr int recipes[][3] = {{4, 7, 0},  {3, 7, 0},  {5, 7, 0},
                                {4, 7, 10}, {4, 7, 11}, {3, 7, 10}};
  const auto &intervals = recipes[s.choice];
  int count = intervals[2] ? 3 : 2;
  std::vector<int> result;
  for (int i = 0; i < count; ++i) {
    int pitch =
        root + intervals[i] - (s.amount > 0 && i >= s.amount - 1 ? 12 : 0);
    if (pitch >= 0 && pitch <= 127)
      result.push_back(pitch);
  }
  return result;
}
struct Pulse {
  Tick at, end;
  int velocity;
};
inline std::vector<Pulse> rhythm(Tick start, Tick end, Settings s) {
  std::vector<Pulse> result;
  const auto tick = [&](int step) {
    return start + std::llround(double(end - start) * step / s.choice);
  };
  for (int i = 0; i < s.choice; ++i) {
    if ((i * s.amount) % s.choice >= s.amount)
      continue;
    auto at = tick(i);
    if (at >= end || (!result.empty() && result.back().at == at))
      continue;
    auto length = std::max<Tick>(1, (tick(i + 1) - at) * 3 / 4);
    result.push_back({at, std::min(end, at + length), i == 0 ? 106 : 88});
  }
  return result;
}
// Rational positions prevent triplet drift with odd PPQ. Swing only delays the
// odd subdivisions. Compare adjacent grid points after applying swing.
inline Tick quantize(Tick at, Tick barStart, Tick barEnd, int ppq, Settings s) {
  constexpr double quarters[]{1., .5, .25, 1. / 3, 1. / 6};
  const double width = std::max(1., ppq * quarters[s.choice]);
  const auto step = static_cast<Tick>(std::floor((at - barStart) / width));
  Tick nearest = barStart;
  for (auto i = std::max<Tick>(0, step - 1); i <= step + 1; ++i) {
    const auto point = std::min<Tick>(
        barEnd,
        barStart + std::llround((i + ((i % 2) * s.extra / 100.)) * width));
    if (std::abs(point - at) < std::abs(nearest - at))
      nearest = point;
  }
  return at + std::llround((nearest - at) * s.amount / 100.);
}
} // namespace ostfstudio::tools::pattern
