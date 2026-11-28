#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ostfstudio::tools::pattern {
using Tick = std::int64_t;
enum class Kind { chord, rhythm, quantize, arpeggio, legato, transpose };
struct Settings {
  int choice, amount, extra;
  int rotation = 0;
};
constexpr Settings defaults(Kind kind) {
  if (kind == Kind::transpose) return {4, 0, 0};
  if (kind == Kind::chord)
    return {0, 0, 0};
  if (kind == Kind::rhythm)
    return {16, 5, 60};
  if (kind == Kind::arpeggio) return {0, 4, 85};
  if (kind == Kind::legato) return {0, 4, 0};
  return {2, 100, 0};
}
inline bool valid(Kind kind, Settings s) {
  if (kind == Kind::transpose) return s.choice >= 0 && s.choice <= 4 && s.amount >= -12 && s.amount <= 12 && s.extra == 0;
  if (kind == Kind::chord)
    return s.choice >= 0 && s.choice < 9 && s.amount >= 0 && s.amount <= 2 &&
           s.extra == 0;
  if (kind == Kind::rhythm)
    return s.choice >= 1 && s.choice <= 32 && s.amount >= 1 &&
           s.amount <= s.choice && s.extra >= 0 && s.extra <= 127 && s.rotation >= 0 && s.rotation < s.choice;
  if (kind == Kind::arpeggio)
    return s.choice >= 0 && s.choice <= 2 && s.amount >= 1 && s.amount <= 8 &&
           s.extra >= 5 && s.extra <= 100;
  if (kind == Kind::legato)
    return s.choice >= 0 && s.choice < 3 && s.amount >= 1 && s.amount <= 16 && s.extra == 0;
  return s.choice >= 0 && s.choice < 5 && s.amount >= 0 && s.amount <= 100 &&
         s.extra >= 0 && s.extra <= 50;
}
inline int transposePitch(int pitch, Settings settings) {
  constexpr int intervals[] = {-12, -7, 0, 7, 12};
  return pitch + intervals[settings.choice] + settings.amount;
}
// Preserve the selected root. Inversions lower the upper voices by an octave.
inline std::vector<int> chord(int root, Settings s) {
  constexpr int recipes[][3] = {{4, 7, 0},  {3, 7, 0},  {5, 7, 0},
                                {4, 7, 10}, {4, 7, 11}, {3, 7, 10}, {2, 7, 0}, {3, 6, 0}, {4, 8, 0}};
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
    const int phase = (i + s.choice - s.rotation) % s.choice;
    if ((phase * s.amount) % s.choice >= s.amount)
      continue;
    auto at = tick(i);
    if (at >= end || (!result.empty() && result.back().at == at))
      continue;
    auto length = std::max<Tick>(1, (tick(i + 1) - at) * 3 / 4);
    result.push_back({at, std::min(end, at + length), phase == 0 ? 106 : 88});
  }
  return result;
}
// Gate the distance to the next selected onset. Keep rests beyond the chosen span.
inline Tick legatoEnd(Tick start, Tick end, Tick next, int ppq, Settings s) {
  constexpr int gate[] = {100, 90, 75};
  const Tick gap = next - start;
  if (gap <= 0 || gap > Tick(ppq) * s.amount) return end;
  return start + std::max<Tick>(1, std::llround(double(gap) * gate[s.choice] / 100.));
}

struct ArpStep { int voice; Tick start, end; };
// The first cycle must fit. This preserves every source voice in short chords.
inline bool arpeggiate(Tick start, Tick end, int voices, int ppq, Settings s,
                       size_t budget, std::vector<ArpStep>& steps) {
  steps.clear();
  if (voices < 2 || ppq < 1 || end <= start) return true;
  const double width = std::max(1., double(ppq) / s.amount);
  const auto boundary = [&](Tick i) { return start + Tick(std::llround(i * width)); };
  if (boundary(voices - 1) >= end) return true;
  for (Tick i = 0; boundary(i) < end; ++i) {
    if (steps.size() >= budget) return false;
    const auto at = boundary(i);
    const auto span = std::min(end, boundary(i + 1)) - at;
    int voice = int(i % voices);
    if (s.choice == 1) voice = voices - 1 - voice;
    if (s.choice == 2) {
      const int period = 2 * (voices - 1);
      const int phase = int(i % period);
      voice = std::min(phase, period - phase);
    }
    steps.push_back({voice, at, at + std::max<Tick>(1, std::llround(double(span) * s.extra / 100.))});
  }
  return true;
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
