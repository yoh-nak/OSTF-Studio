#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace ostfstudio::console {
enum class ChannelAnalyzer { vu=1, spectrum, spectrogram };
inline ChannelAnalyzer channelAnalyzer(int id) {
    if (id==int(ChannelAnalyzer::vu)) return ChannelAnalyzer::vu;
    if (id==int(ChannelAnalyzer::spectrogram)) return ChannelAnalyzer::spectrogram;
    return ChannelAnalyzer::spectrum;
}
using SpectrumBands = std::array<float,31>;

// One row per received FFT window, newest at the bottom. No audio-thread state.
class SpectralHistory {
public:
    void push(const SpectrumBands&);
    void clear() { image={}; next=0; count=0; }
    void draw(juce::Graphics&, juce::Rectangle<float>) const;
    int rows() const { return count; }
private:
    static constexpr int depth=96;
    juce::Image image;
    int next=0, count=0;
};
void drawSpectrumPlot(juce::Graphics&,juce::Rectangle<float>,const SpectrumBands&,const SpectrumBands* held=nullptr);
}
