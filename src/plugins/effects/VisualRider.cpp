#include "../RackSurface.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>

namespace ostfstudio::visualrider {
namespace {
using namespace juce;
using Tree = AudioProcessorValueTreeState;

struct Control {
    const char* id;
    const char* text;
    const char* unit;
    float low, high, interval, initial;
};

constexpr std::array controls{
    Control{"target", "Target level", " dBFS", -36.f, -10.f, .1f, -20.f},
    Control{"boost", "Max boost", " dB", 0.f, 18.f, .1f, 8.f},
    Control{"cut", "Max cut", " dB", 0.f, 18.f, .1f, 8.f},
    Control{"speed", "Response", " ms", 120.f, 1800.f, 1.f, 360.f},
    Control{"floor", "Ignore below", " dBFS", -85.f, -32.f, .1f, -55.f},
};
constexpr float meterFloor = -80.f;

Tree::ParameterLayout parameters() {
    Tree::ParameterLayout layout;
    for (const auto& control : controls)
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{control.id, 1}, control.text,
            NormalisableRange<float>{control.low, control.high, control.interval}, control.initial,
            AudioParameterFloatAttributes().withLabel(control.unit)));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"enabled", 1}, "Ride enabled", true));
    return layout;
}

class Processor final : public AudioProcessor {
public:
    Processor() : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                                  .withOutput("Output", AudioChannelSet::stereo(), true)),
                  state(*this, nullptr, "VisualRider", parameters()) {
        for (size_t i = 0; i < controls.size(); ++i)
            values[i] = state.getRawParameterValue(controls[i].id);
        enabled = state.getRawParameterValue("enabled");
    }

    const String getName() const override { return "Visual Rider"; }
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

    void prepareToPlay(double sr, int) override {
        rate = std::max(1., sr);
        window = std::max(1, roundToInt(rate * .010));
        period = double(window) / rate;
        reset();
    }

    void reset() override {
        frames = 0;
        inputSum = outputSum = averageIn = averageOut = 0.;
        faderDb = 0.f;
        active = false;
        gain.reset(rate, period);
        gain.setCurrentAndTargetValue(1.f);
        inputDb.store(meterFloor, std::memory_order_relaxed);
        outputDb.store(meterFloor, std::memory_order_relaxed);
        appliedDb.store(0.f, std::memory_order_relaxed);
        riding.store(false, std::memory_order_relaxed);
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

    float value(size_t index) const { return values[index]->load(std::memory_order_relaxed); }

    Tree state;
    std::atomic<float> inputDb{meterFloor}, outputDb{meterFloor}, appliedDb{0.f};
    std::atomic<bool> riding{false};

private:
    static float level(double energy) {
        return Decibels::gainToDecibels(float(std::sqrt(energy)), meterFloor);
    }

    void process(AudioBuffer<float>& buffer, bool bypass) {
        ScopedNoDenormals denormals;
        const int numChannels = std::min(2, buffer.getNumChannels());
        if (numChannels == 0) return;
        const bool on = !bypass && enabled->load(std::memory_order_relaxed) > .5f;
        const float target = value(0), boost = value(1), cut = value(2), floor = value(4);
        const float move = float(1. - std::exp(-period / (value(3) * .001)));
        const double track = 1. - std::exp(-period / .10);
        const float returnToUnity = float(1. - std::exp(-period / .16));
        if (!on && gain.getTargetValue() != 1.f) {
            faderDb = 0.f;
            gain.setTargetValue(1.f);
        }

        for (int n = 0; n < buffer.getNumSamples(); ++n) {
            const float smoothed = gain.getNextValue();
            const float current = bypass ? 1.f : smoothed;
            float peak = 0;
            for (int ch = 0; ch < numChannels; ++ch) {
                const auto sample = buffer.getSample(ch, n);
                peak = std::max(peak, std::abs(sample));
                buffer.setSample(ch, n, sample * current);
            }
            const double energy = double(peak) * peak;
            inputSum += energy;
            outputSum += energy * current * current;
            if (++frames != window) continue;

            averageIn += track * (inputSum / window - averageIn);
            averageOut += track * (outputSum / window - averageOut);
            const auto detected = level(averageIn);
            const auto shortLevel = level(inputSum / window);
            // Let the short window end the ride when a phrase stops, even if the RMS tracker is still decaying.
            active = detected >= floor + (active ? -3.f : 0.f) && shortLevel >= floor - 3.f;
            const float error = target - detected;
            constexpr float deadBand = 1.25f;
            const float requested = std::clamp(error - std::clamp(error, -deadBand, deadBand), -cut, boost);
            if (on) {
                faderDb = active ? faderDb + move * (requested - faderDb) : faderDb * (1.f - returnToUnity);
                if (std::abs(faderDb) < .001f) faderDb = 0.f;
                gain.setTargetValue(Decibels::decibelsToGain(faderDb));
            }
            inputDb.store(detected, std::memory_order_relaxed);
            outputDb.store(level(averageOut), std::memory_order_relaxed);
            appliedDb.store(Decibels::gainToDecibels(current), std::memory_order_relaxed);
            riding.store(on && active, std::memory_order_relaxed);
            frames = 0;
            inputSum = outputSum = 0.;
        }
    }

    std::array<std::atomic<float>*, controls.size()> values{};
    std::atomic<float>* enabled{};
    double rate = 48000., period = .01, inputSum = 0., outputSum = 0., averageIn = 0., averageOut = 0.;
    float faderDb = 0.f;
    int frames = 0, window = 480;
    bool active = false;
    SmoothedValue<float> gain;
};

class Editor final : public StudioPluginEditor, private Timer {
public:
    explicit Editor(Processor& p) : StudioPluginEditor(p), processor(p) {
        setOpaque(true);
        toggle.setButtonText("Ride enabled");
        toggleAttachment = std::make_unique<Tree::ButtonAttachment>(p.state, "enabled", toggle);
        addAndMakeVisible(toggle);
        for (size_t i = 0; i < controls.size(); ++i) {
            const auto& control = controls[i];
            auto& slider = sliders[i];
            slider.setSliderStyle(Slider::LinearHorizontal);
            slider.setTextBoxStyle(Slider::TextBoxRight, false, 76, 22);
            slider.setTextValueSuffix(control.unit);
            slider.setTitle(control.text);
            labels[i].setText(control.text, dontSendNotification);
            labels[i].setColour(Label::textColourId, Colour(0xffd4e9ea));
            addAndMakeVisible(slider);
            addAndMakeVisible(labels[i]);
            attachments[i] = std::make_unique<Tree::SliderAttachment>(p.state, control.id, slider);
        }
        for (auto& series : history) series.fill(meterFloor);
        setResizable(true, true);
        setResizeLimits(720, 455, 1320, 780);
        setSize(858, 478);
        startTimerHz(25);
    }
    ~Editor() override { stopTimer(); }

    void resized() override {
        auto body = getLocalBounds().reduced(19);
        auto head = body.removeFromTop(47);
        toggle.setBounds(head.removeFromRight(134).withHeight(28));
        body.removeFromTop(9);
        auto settings = body.removeFromBottom(104);
        const int width = settings.getWidth() / 2;
        for (size_t i = 0; i < controls.size(); ++i) {
            auto row = settings.withTrimmedLeft(int(i % 2) * width).withTrimmedTop(int(i / 2) * 34)
                .withWidth(width).withHeight(30);
            labels[i].setBounds(row.removeFromLeft(115));
            sliders[i].setBounds(row.reduced(5, 1));
        }
        body.removeFromBottom(10);
        fader = body.removeFromRight(156).toFloat();
        body.removeFromRight(10);
        graph = body.toFloat();
    }

    void paint(Graphics& g) override {
        const auto all = getLocalBounds().toFloat();
        rack::metal(g, all, Colour(0xff2c373f), Colour(0xff142126));
        for (float x : {9.f, all.getRight() - 9.f})
            for (float y : {9.f, all.getBottom() - 9.f}) rack::screw(g, x, y);
        g.setColour(Colour(0xffedf7f5));
        g.setFont(FontOptions(25.f, Font::bold));
        g.drawText("Visual Rider", 22, 11, 360, 33, Justification::centredLeft);
        g.setFont(FontOptions(11.f));
        g.drawText("Automatic fader / Vocal, bass and instruments", 24, 44, 440, 15, Justification::centredLeft);
        drawGraph(g);
        drawFader(g);
    }

private:
    void timerCallback() override {
        history[0][position] = processor.inputDb.load(std::memory_order_relaxed);
        history[1][position] = processor.outputDb.load(std::memory_order_relaxed);
        gainHistory[position] = processor.appliedDb.load(std::memory_order_relaxed);
        position = (position + 1) % history[0].size();
        repaint();
    }

    void drawGraph(Graphics& g) const {
        const auto cyan = Colour(0xff8ec5fd), mint = Colour(0xff71e9c5), amber = Colour(0xffffc187);
        rack::glass(g, graph, mint);
        auto chart = graph.reduced(13.f);
        auto legend = chart.removeFromTop(25.f);
        g.setFont(FontOptions(12.f, Font::bold));
        for (const auto& [name, ink] : std::array<std::pair<const char*, Colour>, 3>{{
                 {"INPUT LEVEL", cyan}, {"OUTPUT LEVEL", mint}, {"TARGET", amber}}}) {
            g.setColour(ink);
            g.drawText(name, legend.removeFromLeft(122.f), Justification::centredLeft);
        }
        auto moves = chart.removeFromBottom(48.f);
        chart.removeFromBottom(9.f);
        const auto scale = chart.removeFromLeft(33.f);
        moves.removeFromLeft(33.f);
        const auto y = [&](float db) { return chart.getY() + (-std::clamp(db, meterFloor, 0.f) / -meterFloor) * chart.getHeight(); };
        g.setFont(FontOptions(10.f));
        for (float db : {0.f, -20.f, -40.f, -60.f, -80.f}) {
            g.setColour(Colour(0xffb8c9cf));
            g.drawText(String(int(db)), scale.withY(y(db) - 6.f).withHeight(12.f).withTrimmedRight(5), Justification::centredRight);
            g.setColour(cyan.withAlpha(.15f));
            g.drawHorizontalLine(roundToInt(y(db)), chart.getX(), chart.getRight());
        }
        g.setColour(amber.withAlpha(.8f));
        g.drawHorizontalLine(roundToInt(y(processor.value(0))), chart.getX(), chart.getRight());
        for (size_t k = 0; k < history.size(); ++k) {
            Path line;
            for (size_t i = 0; i < history[k].size(); ++i) {
                const auto x = chart.getX() + chart.getWidth() * float(i) / float(history[k].size() - 1);
                const auto level = y(history[k][(position + i) % history[k].size()]);
                if (i == 0) line.startNewSubPath(x, level);
                else line.lineTo(x, level);
            }
            rack::phosphor(g, line, k == 0 ? cyan : mint);
        }

        g.setColour(Colour(0xffb8c9cf));
        g.drawText("GAIN HISTORY  /  dB", moves.removeFromTop(13.f), Justification::centredLeft);
        const float middle = moves.getCentreY(), step = moves.getWidth() / float(gainHistory.size());
        g.setColour(Colour(0xff9fafb4).withAlpha(.35f));
        g.drawHorizontalLine(roundToInt(middle), moves.getX(), moves.getRight());
        for (size_t i = 0; i < gainHistory.size(); ++i) {
            const auto db = gainHistory[(position + i) % gainHistory.size()];
            const auto yEnd = middle - std::clamp(db, -18.f, 18.f) * moves.getHeight() / 36.f;
            g.setColour((db >= 0.f ? mint : amber).withAlpha(.76f));
            g.fillRect(moves.getX() + step * float(i), std::min(middle, yEnd),
                       std::max(1.f, step - .35f), std::abs(yEnd - middle));
        }
    }

    void drawFader(Graphics& g) const {
        const float value = processor.appliedDb.load(std::memory_order_relaxed);
        const auto ink = value < 0.f ? Colour(0xfff1a66e) : Colour(0xff71e9c5);
        rack::glass(g, fader, ink);
        auto area = fader.reduced(12.f, 8.f);
        g.setFont(FontOptions(12.f, Font::bold));
        g.setColour(ink);
        g.drawText("RIDER GAIN", area.removeFromTop(19.f), Justification::centred);
        g.setFont(FontOptions(13.f, Font::bold));
        g.drawText((value > .05f ? "+" : "") + String(value, 1) + " dB", area.removeFromTop(22.f), Justification::centred);
        const auto state = area.removeFromBottom(19.f);
        g.setColour(Colour(0xffb6cbcf));
        g.setFont(FontOptions(10.f));
        g.drawText(processor.riding.load(std::memory_order_relaxed) ? "RIDING" : "IDLE / BYPASS", state, Justification::centred);

        auto rail = area.withTrimmedTop(8.f).withTrimmedBottom(5.f);
        const float x = rail.getCentreX();
        const auto y = [&](float db) {
            return rail.getY() + (18.f - std::clamp(db, -18.f, 18.f)) * rail.getHeight() / 36.f;
        };
        g.setColour(Colour(0xff10191d));
        g.fillRoundedRectangle(Rectangle<float>(x - 3.f, rail.getY(), 6.f, rail.getHeight()), 3.f);
        for (int mark : {-18, -12, -6, 0, 6, 12, 18}) {
            const int pos = roundToInt(y(float(mark)));
            g.setColour(ink.withAlpha(mark == 0 ? .7f : .3f));
            g.drawHorizontalLine(pos, x + 9.f, x + 19.f);
            g.setColour(Colour(0xffcadcde));
            g.drawText(String(mark), Rectangle<float>(x + 23.f, float(pos - 6), 28.f, 12.f), Justification::centredLeft);
        }
        const Rectangle<float> thumb(x - 17.f, y(value) - 7.f, 34.f, 14.f);
        g.setGradientFill(ColourGradient(ink.brighter(.22f), thumb.getX(), thumb.getY(),
                                          ink.darker(.7f), thumb.getX(), thumb.getBottom(), false));
        g.fillRoundedRectangle(thumb, 3.f);
        g.setColour(Colour(0xff0b292b));
        g.drawHorizontalLine(roundToInt(thumb.getCentreY()), thumb.getX() + 4.f, thumb.getRight() - 4.f);
    }

    Processor& processor;
    ToggleButton toggle;
    std::array<Slider, controls.size()> sliders;
    std::array<Label, controls.size()> labels;
    std::unique_ptr<Tree::ButtonAttachment> toggleAttachment;
    std::array<std::unique_ptr<Tree::SliderAttachment>, controls.size()> attachments;
    std::array<std::array<float, 175>, 2> history;
    std::array<float, 175> gainHistory{};
    size_t position = 0;
    Rectangle<float> fader, graph;
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace
} // namespace ostfstudio::visualrider

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ostfstudio::visualrider::Processor; }
