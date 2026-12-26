#include "../RackSurface.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ostfstudio::visualnoisegate {
namespace {
using namespace juce;
using Tree = AudioProcessorValueTreeState;

constexpr float minimumDb = -120.f;
constexpr float openingMarginDb = 6.f;
enum class Learning { idle, measuring, ready, noSignal, changing };

struct Control {
    const char* id;
    const char* name;
    const char* unit;
    float minimum, maximum, step, initial;
};
constexpr std::array controls{
    Control{"threshold", "Open threshold", " dB", -95.f, -18.f, .1f, -55.f},
    Control{"range", "Reduction", " dB", 0.f, 80.f, 1.f, 28.f},
    Control{"hold", "Hold", " ms", 0.f, 500.f, 1.f, 90.f},
    Control{"release", "Release", " ms", 20.f, 1500.f, 1.f, 280.f},
};

Tree::ParameterLayout parameters() {
    Tree::ParameterLayout layout;
    for (const auto& control : controls)
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{control.id, 1}, control.name,
            NormalisableRange<float>{control.minimum, control.maximum, control.step}, control.initial,
            AudioParameterFloatAttributes().withLabel(control.unit)));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"enabled", 1}, "Gate enabled", false));
    return layout;
}

struct NoiseCapture {
    static constexpr int windows = 100;
    std::array<int, 121> histogram{};
    int length = 1, frames = 0, completed = 0;
    float peak = 0;

    void reset(double rate) {
        histogram.fill(0);
        length = std::max(1, roundToInt(.02 * rate));
        frames = completed = 0;
        peak = 0;
    }

    bool push(float level) {
        peak = std::max(peak, level);
        if (++frames < length) return false;
        const auto bin = std::clamp(roundToInt(Decibels::gainToDecibels(peak, minimumDb) - minimumDb), 0, 120);
        ++histogram[size_t(bin)];
        peak = 0;
        frames = 0;
        ++completed;
        return true;
    }

    float percentile(int count) const {
        int total = 0;
        for (size_t bin = 0; bin < histogram.size(); ++bin) {
            total += histogram[bin];
            if (total >= count) return minimumDb + float(bin);
        }
        return 0;
    }
};

class Processor final : public AudioProcessor {
public:
    Processor() : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                                  .withOutput("Output", AudioChannelSet::stereo(), true)),
                  state(*this, nullptr, "VisualNoiseGate", parameters()) {
        for (size_t i = 0; i < controls.size(); ++i)
            param[i] = state.getRawParameterValue(controls[i].id);
        enable = state.getRawParameterValue("enabled");
    }

    const String getName() const override { return "Visual Noise Gate"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const String&) override {}
    double getTailLengthSeconds() const override { return 0.; }
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        const auto in = layout.getMainInputChannelSet();
        return in == layout.getMainOutputChannelSet() && (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
    }

    void prepareToPlay(double sampleRate, int) override {
        rate = std::max(1., sampleRate);
        const auto lookahead = std::max(1, roundToInt(rate * .004));
        for (auto& channel : delay) channel.resize(size_t(lookahead));
        averaging = float(std::exp(-1. / (.003 * rate)));
        attackStep = 1.f / std::max(1, roundToInt(rate * .001));
        setLatencySamples(lookahead);
        reset();
    }

    void reset() override {
        for (auto& channel : delay) std::fill(channel.begin(), channel.end(), 0.f);
        cursor = 0;
        energy = 0;
        attenuation = 1;
        waiting = 0;
        open = true;
        requestSeen = request.load(std::memory_order_relaxed);
        capture = false;
        progress.store(0, std::memory_order_relaxed);
        learning.store(Learning::idle, std::memory_order_relaxed);
        inputDb.store(minimumDb, std::memory_order_relaxed);
        outputDb.store(minimumDb, std::memory_order_relaxed);
        reductionDb.store(0.f, std::memory_order_relaxed);
    }

    void processBlock(AudioBuffer<float>& buffer, MidiBuffer&) override { process(buffer, false); }
    void processBlockBypassed(AudioBuffer<float>& buffer, MidiBuffer&) override { process(buffer, true); }

    void getStateInformation(MemoryBlock& dest) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType()))
            state.replaceState(ValueTree::fromXml(*xml));
    }

    void beginLearn() { request.fetch_add(1, std::memory_order_relaxed); }
    float threshold() const { return param[0]->load(std::memory_order_relaxed); }

    void useLearnedThreshold() {
        if (learning.load(std::memory_order_acquire) != Learning::ready) return;
        setParameter("threshold", std::clamp(noiseDb.load(std::memory_order_relaxed) + openingMarginDb,
                                           controls[0].minimum, controls[0].maximum));
        setParameter("enabled", 1.f);
    }

    Tree state;
    std::atomic<Learning> learning{Learning::idle};
    std::atomic<int> progress{0};
    std::atomic<float> noiseDb{minimumDb}, inputDb{minimumDb}, outputDb{minimumDb}, reductionDb{0.f};

private:
    void setParameter(const char* id, float value) {
        auto& parameter = *state.getParameter(id);
        parameter.beginChangeGesture();
        parameter.setValueNotifyingHost(parameter.convertTo0to1(value));
        parameter.endChangeGesture();
    }

    void process(AudioBuffer<float>& buffer, bool bypass) {
        ScopedNoDenormals noDenormals;
        if (delay[0].empty()) return;
        const auto nextRequest = request.load(std::memory_order_relaxed);
        if (nextRequest != requestSeen) {
            requestSeen = nextRequest;
            noise.reset(rate);
            capture = true;
            progress.store(0, std::memory_order_relaxed);
            learning.store(Learning::measuring, std::memory_order_release);
        }

        const auto db = threshold();
        const auto above = Decibels::decibelsToGain(db);
        const auto below = Decibels::decibelsToGain(db - 4.f);
        const auto floor = Decibels::decibelsToGain(-param[1]->load());
        const auto holdFrames = roundToInt(.001 * rate * param[2]->load());
        const auto closeStep = (1.f - floor) / std::max(1, roundToInt(.001 * rate * param[3]->load()));
        const auto delayedFrames = delay[0].size();
        const auto channels = std::min(2, buffer.getNumChannels());
        const bool active = !bypass && enable->load(std::memory_order_relaxed) > .5f;
        float blockInput = 0.f, blockOutput = 0.f;

        for (int n = 0; n < buffer.getNumSamples(); ++n) {
            float peak = 0;
            for (int ch = 0; ch < channels; ++ch)
                peak = std::max(peak, std::abs(buffer.getSample(ch, n)));
            energy = averaging * energy + (1.f - averaging) * peak * peak;
            const auto detector = std::max(std::sqrt(energy), peak * .5f);
            if (capture && noise.push(detector)) publishCapture();

            if (detector >= (open ? below : above)) {
                open = true;
                waiting = holdFrames;
            } else if (waiting > 0) {
                --waiting;
            } else {
                open = false;
            }
            const auto target = active && !open ? floor : 1.f;
            const auto difference = target - attenuation;
            attenuation += std::clamp(difference, -closeStep, attackStep);
            const auto applied = bypass ? 1.f : attenuation;
            for (int ch = 0; ch < channels; ++ch) {
                auto& slot = delay[size_t(ch)][cursor];
                const auto output = slot * applied;
                slot = buffer.getSample(ch, n);
                buffer.setSample(ch, n, output);
                blockOutput = std::max(blockOutput, std::abs(output));
            }
            if (++cursor == delayedFrames) cursor = 0;
            blockInput = std::max(blockInput, detector);
        }
        const auto inputLevel = Decibels::gainToDecibels(blockInput, minimumDb);
        auto previous = inputDb.load(std::memory_order_relaxed);
        while (inputLevel > previous
               && !inputDb.compare_exchange_weak(previous, inputLevel, std::memory_order_relaxed)) {}
        outputDb.store(Decibels::gainToDecibels(blockOutput, minimumDb), std::memory_order_relaxed);
        reductionDb.store(Decibels::gainToDecibels(bypass ? 1.f : attenuation, minimumDb), std::memory_order_relaxed);
    }

    void publishCapture() {
        progress.store(noise.completed, std::memory_order_relaxed);
        if (noise.completed != NoiseCapture::windows) return;
        capture = false;
        const auto typical = noise.percentile(50);
        const auto floor = noise.percentile(90);
        const auto top = noise.percentile(99);
        noiseDb.store(floor, std::memory_order_relaxed);
        const auto result = typical < -100.f ? Learning::noSignal
                          : top - typical > 9.f || floor + openingMarginDb > controls[0].maximum
                                ? Learning::changing : Learning::ready;
        learning.store(result, std::memory_order_release);
    }

    std::array<std::atomic<float>*, controls.size()> param{};
    std::atomic<float>* enable{};
    std::atomic<unsigned int> request{0};
    unsigned int requestSeen = 0;
    NoiseCapture noise;
    std::array<std::vector<float>, 2> delay;
    double rate = 48000.;
    size_t cursor = 0;
    float averaging = 0, attackStep = 1, energy = 0, attenuation = 1;
    int waiting = 0;
    bool capture = false, open = true;
};

class Editor final : public StudioPluginEditor, private Timer {
public:
    explicit Editor(Processor& p) : StudioPluginEditor(p), processor(p) {
        setOpaque(true);
        setResizable(true, true);
        setResizeLimits(680, 415, 1350, 760);
        setSize(820, 456);

        learn.setButtonText("Learn idle noise (2 s)");
        learn.setComponentID("visual-noise-learn");
        learn.onClick = [this] { processor.beginLearn(); };
        apply.setButtonText("Apply learned threshold");
        apply.setComponentID("visual-noise-apply");
        apply.onClick = [this] { processor.useLearnedThreshold(); };
        enabled.setButtonText("Gate enabled");
        enableAttachment = std::make_unique<Tree::ButtonAttachment>(p.state, "enabled", enabled);
        addAndMakeVisible(learn);
        addAndMakeVisible(apply);
        addAndMakeVisible(enabled);
        for (size_t i = 0; i < controls.size(); ++i) {
            const auto& control = controls[i];
            auto& slider = sliders[i];
            slider.setSliderStyle(Slider::LinearHorizontal);
            slider.setTextBoxStyle(Slider::TextBoxRight, false, 74, 22);
            slider.setTextValueSuffix(control.unit);
            slider.setTitle(control.name);
            label[i].setText(control.name, dontSendNotification);
            label[i].setColour(Label::textColourId, Colour(0xffd3e5ea));
            addAndMakeVisible(label[i]);
            addAndMakeVisible(slider);
            attachments[i] = std::make_unique<Tree::SliderAttachment>(p.state, control.id, slider);
        }
        trace.fill(minimumDb);
        processor.inputDb.exchange(minimumDb, std::memory_order_relaxed);
        refresh();
        startTimerHz(25);
    }

    void resized() override {
        auto r = getLocalBounds().reduced(19);
        auto header = r.removeFromTop(40);
        enabled.setBounds(header.removeFromRight(130).withHeight(28));
        r.removeFromTop(12);
        auto buttons = r.removeFromTop(30);
        learn.setBounds(buttons.removeFromLeft(176));
        buttons.removeFromLeft(7);
        apply.setBounds(buttons.removeFromLeft(193));
        statusArea = buttons.withTrimmedLeft(12);
        r.removeFromTop(14);
        auto controlsArea = r.removeFromBottom(76);
        const auto col = controlsArea.getWidth() / 2;
        for (size_t i = 0; i < controls.size(); ++i) {
            auto tile = controlsArea.withTrimmedLeft(int(i % 2) * col)
                .withTrimmedTop(int(i / 2) * 37).withWidth(col).withHeight(34).reduced(2, 1);
            label[i].setBounds(tile.removeFromLeft(115));
            sliders[i].setBounds(tile);
        }
        graphArea = r.withTrimmedBottom(12).toFloat();
    }

    void paint(Graphics& g) override {
        auto area = getLocalBounds().toFloat();
        rack::metal(g, area, Colour(0xff293640), Colour(0xff141e25));
        for (float x : {9.f, area.getRight() - 9.f})
            for (float y : {9.f, area.getBottom() - 9.f}) rack::screw(g, x, y);

        g.setColour(Colour(0xffeef7f7));
        g.setFont(FontOptions(24.f, Font::bold));
        g.drawText("Visual Noise Gate", 23, 12, 360, 30, Justification::centredLeft);
        g.setFont(FontOptions(11.f));
        g.setColour(Colour(0xffafc3c9));
        g.drawText("Line input / 4 ms lookahead", 24, 44, 360, 16, Justification::centredLeft);
        g.setColour(statusColour);
        g.setFont(FontOptions(12.f));
        g.drawFittedText(status, statusArea, Justification::centredLeft, 2);

        rack::glass(g, graphArea, Colour(0xff54d9bd));
        auto frame = graphArea.reduced(13.f, 9.f);
        auto legend = frame.removeFromTop(29);
        const auto mint = Colour(0xff8ef8dd), amber = Colour(0xffffbf7b);
        g.setFont(FontOptions(12.f, Font::bold));
        g.setColour(mint);
        g.drawText("INPUT DETECTOR", legend.removeFromLeft(135), Justification::centredLeft);
        g.setColour(amber);
        g.drawText("THRESHOLD", legend.removeFromLeft(109), Justification::centredLeft);
        g.setColour(Colour(0xffdfebef));
        g.drawText("OUT " + String(processor.outputDb.load(), 1) + " dBFS     GR "
                   + String(-processor.reductionDb.load(), 1) + " dB",
                   legend, Justification::centredRight);
        const auto scale = frame.removeFromLeft(37.f);
        const auto graph = frame.withTrimmedBottom(14.f);
        const auto y = [&](float db) { return graph.getY() + (-std::clamp(db, -100.f, 0.f) / 100.f) * graph.getHeight(); };
        g.setFont(FontOptions(10.f));
        for (float db : {0.f, -20.f, -40.f, -60.f, -80.f, -100.f}) {
            g.setColour(mint.withAlpha(.14f));
            g.drawHorizontalLine(roundToInt(y(db)), graph.getX(), graph.getRight());
            g.setColour(Colour(0xffaec3cb));
            g.drawText(String(int(db)), scale.withY(y(db) - 6).withHeight(12).withTrimmedRight(6), Justification::centredRight);
        }
        g.setColour(amber.withAlpha(.85f));
        g.drawHorizontalLine(roundToInt(y(processor.threshold())), graph.getX(), graph.getRight());
        Path signal;
        for (size_t i = 0; i < trace.size(); ++i) {
            const Point<float> point{graph.getX() + graph.getWidth() * float(i) / float(trace.size() - 1),
                                      y(trace[(write + i) % trace.size()])};
            if (i == 0) signal.startNewSubPath(point);
            else signal.lineTo(point);
        }
        rack::phosphor(g, signal, mint);
    }

private:
    void timerCallback() override {
        trace[write] = processor.inputDb.exchange(minimumDb, std::memory_order_relaxed);
        write = (write + 1) % trace.size();
        refresh();
        repaint();
    }

    void refresh() {
        const auto phase = processor.learning.load(std::memory_order_acquire);
        learn.setEnabled(phase != Learning::measuring);
        apply.setEnabled(phase == Learning::ready);
        statusColour = Colour(0xffb6cbd0);
        switch (phase) {
            case Learning::idle: status = "Leave the input connected and stop playing."; break;
            case Learning::measuring: status = "Measuring idle input  " + String(processor.progress.load()) + "%"; break;
            case Learning::ready:
                status = "Noise " + String(processor.noiseDb.load(), 0) + " dBFS / threshold +6 dB";
                statusColour = Colour(0xff8ef8dd);
                break;
            case Learning::noSignal: status = "Input too low. Check the connection and learn again."; break;
            case Learning::changing: status = "Input changed during capture. Stop playing and try again."; break;
        }
    }

    Processor& processor;
    TextButton learn, apply;
    ToggleButton enabled;
    std::unique_ptr<Tree::ButtonAttachment> enableAttachment;
    std::array<Slider, controls.size()> sliders;
    std::array<Label, controls.size()> label;
    std::array<std::unique_ptr<Tree::SliderAttachment>, controls.size()> attachments;
    std::array<float, 150> trace{};
    size_t write = 0;
    Rectangle<int> statusArea;
    Rectangle<float> graphArea;
    String status;
    Colour statusColour;
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace
} // namespace ostfstudio::visualnoisegate

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ostfstudio::visualnoisegate::Processor; }
