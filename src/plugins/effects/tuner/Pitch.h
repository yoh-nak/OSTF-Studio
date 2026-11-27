#pragma once
#include <array>
#include <cmath>
#include <juce_dsp/juce_dsp.h>

namespace ostfstudio::tuner {
constexpr int window = 4096;

struct Frame {
  std::array<std::array<float, window>, 2> channels{};
  int next = 0, count = 0;
  double rate = 48000.;
};
struct Reading {
  double hz = 0;
  float peak = 0;
  int midi(double reference) const {
    return juce::roundToInt(69 + 12 * std::log2(hz / reference));
  }
  double cents(double reference) const {
    return 1200 * std::log2(hz / reference) - 100 * (midi(reference) - 69);
  }
};

// Runs on the display thread. Linear autocorrelation with overlap-energy
// normalization keeps the period scale independent of the amplitude and phase
// of a plucked note.
class PitchDetector {
public:
  Reading measure(const Frame &frame) {
    Reading result;
    const int count = frame.count;
    if (count == 0)
      return result;
    const int first = (frame.next + window - count) % window;
    const int recent = std::min(count, std::max(1, int(frame.rate * .035)));
    double channelEnergy[2]{};
    for (int i = count - recent; i < count; ++i) {
      for (int c = 0; c < 2; ++c) {
        const auto s = frame.channels[c][(first + i) % window];
        result.peak = std::max(result.peak, std::abs(s));
        channelEnergy[c] += double(s) * s;
      }
    }
    if (result.peak < .00005f || count < 128)
      return result;
    const auto &samples =
        frame.channels[channelEnergy[1] > channelEnergy[0] ? 1 : 0];
    double mean = 0;
    for (int i = 0; i < count; ++i)
      mean += samples[(first + i) % window];
    mean /= count;
    transform.fill(0);
    energy[0] = 0;
    for (int i = 0; i < count; ++i) {
      const auto s = float(samples[(first + i) % window] - mean);
      transform[i] = s;
      energy[i + 1] = energy[i] + double(s) * s;
    }
    if (energy[count] < count * 1.e-10)
      return result;
    fft.performRealOnlyForwardTransform(transform.data(), true);
    for (int i = 0; i <= window; ++i) {
      const float re = transform[2 * i], im = transform[2 * i + 1];
      transform[2 * i] = re * re + im * im;
      transform[2 * i + 1] = 0;
    }
    fft.performRealOnlyInverseTransform(transform.data());
    const int last =
        std::min(count * 2 / 3, int(std::ceil(frame.rate / 20.)) + 2);
    for (int lag = 0; lag <= last; ++lag) {
      const double norm = energy[count - lag] + energy[count] - energy[lag];
      correlation[lag] =
          norm > 1.e-15 ? float(2. * transform[lag] / norm) : 0.f;
    }
    auto peakAt = [&](int i) {
      const double a = correlation[i - 1], b = correlation[i],
                   c = correlation[i + 1];
      const double d = 2 * b - a - c;
      const double shift = d > 0 ? .5 * (c - a) / d : 0.;
      return std::pair{i + shift, b + .25 * (c - a) * shift};
    };
    auto localPeak = [&](int i) {
      return correlation[i] >= correlation[i - 1] &&
             correlation[i] > correlation[i + 1];
    };
    // Search above the display range too. Skipping a true high fundamental
    // would misidentify its second correlation peak as an in-range note.
    constexpr int start = 2;
    double best = 0;
    for (int i = start; i < last; ++i)
      if (localPeak(i))
        best = std::max(best, peakAt(i).second);
    if (best < .78)
      return result;
    for (int i = start; i < last; ++i) {
      if (!localPeak(i))
        continue;
      auto [period, strength] = peakAt(i);
      if (strength < .94 * best)
        continue;
      // Refine across multiple cycles for treble notes with few samples per
      // cycle.
      for (int n = 5; n >= 2; --n) {
        const int centre = juce::roundToInt(n * period);
        if (centre < 3 || centre + 2 >= last)
          continue;
        const auto peak = std::max_element(correlation.begin() + centre - 2,
                                           correlation.begin() + centre + 3);
        const int j = int(peak - correlation.begin());
        if (j > 0 && j < last && localPeak(j) &&
            peakAt(j).second >= strength * .96) {
          period = peakAt(j).first / n;
          break;
        }
      }
      const auto hz = frame.rate / period;
      if (hz >= 19.99 && hz <= 5002.)
        result.hz = hz;
      break;
    }
    return result;
  }

private:
  juce::dsp::FFT fft{13}; // zero-padded to twice the analysis window
  std::array<float, window * 4> transform{};
  std::array<double, window + 1> energy{};
  std::array<float, window * 2 / 3 + 1> correlation{};
};
} // namespace ostfstudio::tuner
