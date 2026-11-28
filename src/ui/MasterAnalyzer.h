#pragma once
#include "ui/AnalyzerViews.h"
#include "ui/AudioMeters.h"

class MasterAnalyzer final : public juce::Component {
public:
    enum View { overview=1, frequency, loudness, stereo };
    MasterAnalyzer();
    void configure(int view,int reference);
    int view() const { return pages.getSelectedId(); }
    int reference() const { return -target.getSelectedId(); }
    bool needsBands() const { return !hold.getToggleState() && (view()==overview || view()==frequency); }
    void update(const ostfstudio::MasterReadout&);
    void setBands(const ostfstudio::console::SpectrumBands&);
    void clear();
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void(int,int)> onSettings;
private:
    juce::ComboBox pages,target;
    juce::TextButton hold{TRANS("Freeze")}, resetPeaks{TRANS("Clear peaks")};
    ostfstudio::MasterReadout frame;
    ostfstudio::console::SpectrumBands bands{},maxima{};
    ostfstudio::console::SpectralHistory history;
    juce::Rectangle<int> display;
};
