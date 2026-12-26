#include "../RackSurface.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <numbers>

namespace ostfstudio::visualnoisecancel {
namespace {
using namespace juce;
using Tree = AudioProcessorValueTreeState;
constexpr size_t baseOrder = 11, maxWindow = 1u << (baseOrder + 2);
constexpr size_t maxBins = maxWindow / 2 + 1, points = 111;
using Power = std::array<float, maxBins>;
enum class Learn { idle, listening, ready, unstable, silent };
constexpr std::array<const char*, 2> profileKeys{"noisePower", "micNoisePower"};

struct Profile {
    double rate = 0;
    Power power{};
};

Tree::ParameterLayout parameters() {
    Tree::ParameterLayout layout;
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"depth", 1}, "Maximum reduction",
        NormalisableRange<float>{0.f, 24.f, .1f}, 12.f, AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"monitor", 1}, "Monitor",
        StringArray{"Input", "Cleaned", "Removed"}, 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode", 1}, "Input mode",
        StringArray{"Line", "Mic"}, 0));
    return layout;
}

struct Stream {
    std::array<float, maxWindow> input{}, difference{};
    std::array<float, maxWindow * 2> fft{};
};

class Processor final : public AudioProcessor {
public:
    Processor() : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                                  .withOutput("Output", AudioChannelSet::stereo(), true)),
                  state(*this, nullptr, "VisualNoiseCancel", parameters()),
                  depth(state.getRawParameterValue("depth")), monitor(state.getRawParameterValue("monitor")), inputMode(state.getRawParameterValue("mode")) {}

    const String getName() const override { return "Visual Noise Cancel"; }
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
    double getTailLengthSeconds() const override { return getLatencySamples() / displayRate.load(); }
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        const auto in = layout.getMainInputChannelSet();
        return in == layout.getMainOutputChannelSet() && (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
    }

    void prepareToPlay(double sampleRate, int) override {
        rate = std::max(1., sampleRate);
        displayRate.store(rate, std::memory_order_relaxed);
        resolution = rate >= 176400. ? 2u : rate >= 88200. ? 1u : 0u;
        windowSize = size_t(1) << (baseOrder + resolution);
        hop = windowSize / 4;
        bins = windowSize / 2 + 1;
        for (size_t i = 0; i < windowSize; ++i)
            window[i] = float(std::sqrt(.5 - .5 * std::cos(2. * std::numbers::pi * i / windowSize)));
        setLatencySamples(int(windowSize));
        reset();
    }

    void reset() override {
        channels = {};
        position = samples = 0;
        requestSeen = request.load(std::memory_order_relaxed);
        profileSeen = 0;
        lastMode = -1;
        active = {};
        gains.fill(1.f);
        monitorMode = 0;
        mix.reset(rate, .018);
        mix.setCurrentAndTargetValue(0.f);
        learn.store(Learn::idle);
        progress.store(0);
        for (auto& curve : plot)
            for (auto& point : curve) point.store(-100.f);
    }

    void processBlock(AudioBuffer<float>& buffer, MidiBuffer&) override { process(buffer, false); }
    void processBlockBypassed(AudioBuffer<float>& buffer, MidiBuffer&) override { process(buffer, true); }

    int mode() const { return int(inputMode->load(std::memory_order_relaxed)); }

    void beginLearn() { request.fetch_add(1, std::memory_order_relaxed); }

    void apply() {
        const SpinLock::ScopedLockType guard(exchange);
        const auto selected = mode();
        if (learn.load(std::memory_order_acquire) != Learn::ready || learnedMode != selected) return;
        saved[size_t(selected)] = learned;
        revision.fetch_add(1, std::memory_order_release);
    }

    void clear() {
        const SpinLock::ScopedLockType guard(exchange);
        saved[size_t(mode())] = {};
        revision.fetch_add(1, std::memory_order_release);
    }

    double profileRate() const {
        const SpinLock::ScopedLockType guard(exchange);
        return saved[size_t(mode())].rate;
    }

    void getStateInformation(MemoryBlock& dest) override {
        auto tree = state.copyState();
        std::array<Profile, profileKeys.size()> profiles;
        {
            const SpinLock::ScopedLockType guard(exchange);
            profiles = saved;
        }
        for (size_t i = 0; i < profiles.size(); ++i) {
            const auto& profile = profiles[i];
            if (profile.rate <= 0.) continue;
            MemoryOutputStream data;
            data.writeDouble(profile.rate);
            for (const auto power : profile.power) data.writeFloat(power);
            tree.setProperty(profileKeys[i], data.getMemoryBlock().toBase64Encoding(), nullptr);
        }
        if (auto xml = tree.createXml()) copyXmlToBinary(*xml, dest);
    }

    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType())) {
            auto tree = ValueTree::fromXml(*xml);
            std::array<Profile, profileKeys.size()> profiles;
            for (size_t i = 0; i < profiles.size(); ++i) {
                auto& profile = profiles[i];
                MemoryBlock bytes;
                const auto encoded = tree.getProperty(profileKeys[i]).toString();
                if (encoded.length() <= 32768 && bytes.fromBase64Encoding(encoded)
                    && bytes.getSize() == sizeof(double) + maxBins * sizeof(float)) {
                    MemoryInputStream stream(bytes, false);
                    profile.rate = stream.readDouble();
                    bool valid = profile.rate >= 8000 && profile.rate <= 384000;
                    for (auto& band : profile.power) {
                        band = stream.readFloat();
                        valid = valid && std::isfinite(band) && band >= 0.f && band < 1.e12f;
                    }
                    if (!valid) profile = {};
                }
                tree.removeProperty(profileKeys[i], nullptr);
            }
            {
                const SpinLock::ScopedLockType guard(exchange);
                saved = profiles;
                revision.fetch_add(1, std::memory_order_release);
            }
            // A state written before the Mic mode existed carries the original Line profile.
            if (!tree.getChildWithProperty("id", "mode").isValid()) {
                ValueTree defaultMode("PARAM");
                defaultMode.setProperty("id", "mode", nullptr);
                defaultMode.setProperty("value", 0.f, nullptr);
                tree.appendChild(defaultMode, nullptr);
            }
            state.replaceState(tree);
        }
    }

    Tree state;
    std::atomic<Learn> learn{Learn::idle};
    std::atomic<int> progress{0};
    std::atomic<double> displayRate{48000.};
    std::atomic<bool> visible{false};
    std::array<std::array<std::atomic<float>, points>, 3> plot{};

private:
    void process(AudioBuffer<float>& buffer, bool bypass) {
        ScopedNoDenormals noDenormals;
        const int count = std::min(2, buffer.getNumChannels());
        if (count == 0) return;
        const int selection = int(monitor->load(std::memory_order_relaxed));
        mix.setTargetValue(bypass || selection == 0 || monitorMode != selection ? 0.f : 1.f);
        for (int n = 0; n < buffer.getNumSamples(); ++n) {
            if (!mix.isSmoothing() && mix.getCurrentValue() == 0.f && monitorMode != selection) {
                monitorMode = selection;
                if (!bypass && selection != 0) mix.setTargetValue(1.f);
            }
            const auto amount = mix.getNextValue();
            for (int ch = 0; ch < count; ++ch) {
                auto& stream = channels[size_t(ch)];
                const auto incoming = buffer.getSample(ch, n);
                const auto dry = stream.input[position];
                const auto residual = stream.difference[position];
                stream.input[position] = std::isfinite(incoming) ? incoming : 0.f;
                stream.difference[position] = 0.f;
                const auto selected = monitorMode == 2 ? -residual : dry + residual;
                buffer.setSample(ch, n, bypass || monitorMode == 0 ? dry : std::lerp(dry, selected, amount));
            }
            position = (position + 1) % windowSize;
            if (++samples == hop) {
                samples = 0;
                frame(count);
            }
        }
    }

    void frame(int count) {
        const auto nextRevision = revision.load(std::memory_order_acquire);
        const auto selected = mode();
        if (selected != lastMode) {
            learn.store(Learn::idle, std::memory_order_release);
            progress.store(0, std::memory_order_relaxed);
            active.rate = 0.;
        }
        if (nextRevision != profileSeen || selected != lastMode) {
            const SpinLock::ScopedTryLockType guard(exchange);
            if (guard.isLocked()) {
                const auto& profile = saved[size_t(selected)];
                active = std::abs(profile.rate - rate) < .1 ? profile : Profile{};
                lastMode = selected;
                profileSeen = revision.load(std::memory_order_relaxed);
            }
        }
        const auto nextRequest = request.load(std::memory_order_relaxed);
        if (nextRequest != requestSeen) {
            requestSeen = nextRequest;
            capturePower.fill(0.f);
            captureFrames = 0;
            maxFrame = totalFrames = 0.f;
            captureMode = selected;
            desiredFrames = std::max(1, roundToInt((selected == 0 ? 2. : 3.) * rate / hop));
            skipFrames = int(windowSize / hop);
            progress.store(0);
            learn.store(Learn::listening, std::memory_order_release);
        }

        const bool haveProfile = active.rate > 0.;
        const bool draw = visible.load(std::memory_order_relaxed);
        const bool learning = learn.load(std::memory_order_relaxed) == Learn::listening;
        if (!haveProfile) gains.fill(1.f);
        if (!haveProfile && !draw && !learning) return;

        Power power{};
        for (int ch = 0; ch < count; ++ch) {
            auto& stream = channels[size_t(ch)];
            for (size_t i = 0; i < windowSize; ++i)
                stream.fft[i] = stream.input[(position + i) % windowSize] * window[i];
            fft[resolution].performRealOnlyForwardTransform(stream.fft.data(), true);
            for (size_t b = 0; b < bins; ++b) {
                const auto re = stream.fft[2 * b], im = stream.fft[2 * b + 1];
                power[b] = std::max(power[b], re * re + im * im);
            }
        }
        if (learning) measure(power);
        if (!haveProfile) {
            if (draw) publishPlot(power, gains);
            return;
        }

        const auto floor = Decibels::decibelsToGain(-depth->load(std::memory_order_relaxed));
        for (size_t b = 0; b < bins; ++b) {
            const auto noise = active.power[b];
            auto ratio = 1.22f * noise / std::max(power[b], 1.e-12f);
            // Mic mode leaves bins dominated by voice closer to their original amplitude.
            if (selected == 1) ratio *= std::clamp((ratio - .13f) / .62f, 0.f, 1.f);
            const auto target = std::sqrt(std::max(floor * floor, 1.f - ratio));
            const float follow = selected == 0 ? (target > gains[b] ? .83f : .33f) : (target > gains[b] ? .9f : .22f);
            gains[b] += follow * (target - gains[b]);
        }

        Power filtered{};
        for (size_t b = 0; b < bins; ++b) {
            // Light smoothing reduces isolated spectral holes while retaining narrow hum bands.
            filtered[b] = .76f * gains[b] + .12f * (gains[b == 0 ? b : b - 1] + gains[std::min(b + 1, bins - 1)]);
        }
        for (int ch = 0; ch < count; ++ch) {
            auto& stream = channels[size_t(ch)];
            for (size_t b = 0; b < bins; ++b) {
                const auto delta = filtered[b] - 1.f;
                stream.fft[2 * b] *= delta;
                stream.fft[2 * b + 1] *= delta;
            }
            fft[resolution].performRealOnlyInverseTransform(stream.fft.data());
            // Four square-root Hann frames sum to two after analysis and synthesis.
            for (size_t i = 0; i < windowSize; ++i)
                stream.difference[(position + i) % windowSize] += .5f * window[i] * stream.fft[i];
        }
        if (draw) publishPlot(power, filtered);
    }

    void measure(const Power& power) {
        if (skipFrames > 0) {
            --skipFrames;
            return;
        }
        if (captureFrames < desiredFrames) {
            float energy = 0.f;
            for (size_t b = 0; b < bins; ++b) {
                energy += power[b];
                capturePower[b] += power[b];
            }
            maxFrame = std::max(maxFrame, energy);
            totalFrames += energy;
            progress.store(++captureFrames * 100 / desiredFrames, std::memory_order_relaxed);
            if (captureFrames < desiredFrames) return;
        }
        const auto mean = totalFrames / float(desiredFrames);
        if (mean < .00002f || maxFrame > (captureMode == 0 ? 9.f : 5.f) * mean) {
            learn.store(mean < .00002f ? Learn::silent : Learn::unstable, std::memory_order_release);
            return;
        }
        const SpinLock::ScopedTryLockType guard(exchange);
        if (guard.isLocked()) {
            learned = {};
            learned.rate = rate;
            learnedMode = captureMode;
            for (size_t b = 0; b < bins; ++b) learned.power[b] = capturePower[b] / float(desiredFrames);
            learn.store(Learn::ready, std::memory_order_release);
        }
    }

    void publishPlot(const Power& input, const Power& filtered) {
        const auto captured = learn.load(std::memory_order_relaxed) == Learn::ready && learnedMode == mode();
        for (size_t i = 0; i < points; ++i) {
            const double hz = 20. * std::pow(1000., double(i) / (points - 1));
            const size_t bin = std::min(bins - 1, size_t(std::round(hz * windowSize / rate)));
            const auto toDb = [this](float power) {
                return Decibels::gainToDecibels(std::sqrt(power) * (3.14f / windowSize), -100.f);
            };
            plot[0][i].store(toDb(input[bin]), std::memory_order_relaxed);
            const auto reference = captured && std::abs(rate - learned.rate) < .1 ? learned.power[bin] : active.power[bin];
            plot[1][i].store(toDb(reference), std::memory_order_relaxed);
            plot[2][i].store(toDb(input[bin] * filtered[bin] * filtered[bin]), std::memory_order_relaxed);
        }
    }

    std::atomic<float>* depth;
    std::atomic<float>* monitor;
    std::atomic<float>* inputMode;
    std::atomic<unsigned int> request{0}, revision{1};
    unsigned int requestSeen = 0, profileSeen = 0;
    mutable SpinLock exchange;
    Profile learned, active;
    std::array<Profile, profileKeys.size()> saved{};
    int lastMode = -1, learnedMode = 0, captureMode = 0;
    std::array<Stream, 2> channels;
    std::array<float, maxWindow> window{};
    Power gains{}, capturePower{};
    std::array<dsp::FFT, 3> fft{dsp::FFT{int(baseOrder)}, dsp::FFT{int(baseOrder + 1)}, dsp::FFT{int(baseOrder + 2)}};
    size_t resolution = 0, windowSize = 1u << baseOrder, hop = windowSize / 4, bins = windowSize / 2 + 1;
    size_t position = 0, samples = 0;
    double rate = 48000.;
    int desiredFrames = 1, captureFrames = 0, skipFrames = 0, monitorMode = 0;
    float maxFrame = 0, totalFrames = 0;
    SmoothedValue<float> mix;
};

class Editor final : public StudioPluginEditor, private Timer {
public:
    explicit Editor(Processor& p) : StudioPluginEditor(p), processor(p) {
        setOpaque(true);
        learn.setButtonText("Learn idle noise (2 s)");
        learn.setComponentID("visual-cancel-learn");
        learn.onClick = [this] { processor.beginLearn(); };
        apply.setButtonText("Apply profile");
        apply.setComponentID("visual-cancel-apply");
        apply.onClick = [this] { processor.apply(); refresh(); };
        clear.setButtonText("Clear");
        clear.onClick = [this] { processor.clear(); refresh(); };
        inputMode.addItemList({"Line", "Mic"}, 1);
        inputMode.setTitle("Input mode");
        listen.addItemList({"Input", "Cleaned", "Removed"}, 1);
        listen.setTitle("Audition");
        depth.setSliderStyle(Slider::LinearHorizontal);
        depth.setTextBoxStyle(Slider::TextBoxRight, false, 75, 24);
        depth.setTextValueSuffix(" dB");
        depth.setTitle("Maximum reduction");
        for (auto* component : std::array<Component*, 6>{&learn, &apply, &clear, &inputMode, &listen, &depth})
            addAndMakeVisible(*component);
        depthAttachment = std::make_unique<Tree::SliderAttachment>(p.state, "depth", depth);
        modeAttachment = std::make_unique<Tree::ComboBoxAttachment>(p.state, "mode", inputMode);
        listenAttachment = std::make_unique<Tree::ComboBoxAttachment>(p.state, "monitor", listen);
        processor.visible.store(true, std::memory_order_relaxed);
        setResizable(true, true);
        setResizeLimits(700, 398, 1440, 800);
        setSize(852, 448);
        refresh();
        startTimerHz(22);
    }

    ~Editor() override {
        stopTimer();
        processor.visible.store(false, std::memory_order_relaxed);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(19);
        auto head = area.removeFromTop(49);
        listen.setBounds(head.removeFromRight(138).withTrimmedTop(5).withHeight(28));
        head.removeFromRight(8);
        inputMode.setBounds(head.removeFromRight(100).withTrimmedTop(5).withHeight(28));
        auto actions = area.removeFromTop(30);
        learn.setBounds(actions.removeFromLeft(168));
        actions.removeFromLeft(6);
        apply.setBounds(actions.removeFromLeft(123));
        actions.removeFromLeft(6);
        clear.setBounds(actions.removeFromLeft(58));
        statusArea = actions.withTrimmedLeft(13);
        area.removeFromTop(13);
        auto controls = area.removeFromBottom(32);
        depthLabel = controls.removeFromLeft(145);
        depth.setBounds(controls.removeFromLeft(300));
        graph = area.withTrimmedBottom(10).toFloat();
    }

    void paint(Graphics& g) override {
        const auto all = getLocalBounds().toFloat();
        rack::metal(g, all, Colour(0xff243742), Colour(0xff142127));
        for (float x : {9.f, all.getRight() - 9.f})
            for (float y : {9.f, all.getBottom() - 9.f}) rack::screw(g, x, y);

        g.setColour(Colour(0xffeff8f7));
        g.setFont(FontOptions(23.f, Font::bold));
        g.drawText("Visual Noise Cancel", 22, 12, 350, 29, Justification::centredLeft);
        g.setFont(FontOptions(11.f));
        g.drawText("Spectral profile / " + String(processor.getLatencySamples() * 1000. / processor.displayRate.load(), 1) + " ms latency",
                   24, 43, 340, 16, Justification::centredLeft);
        g.drawText("Maximum reduction", depthLabel, Justification::centredLeft);
        g.drawFittedText(status, statusArea, Justification::centredLeft, 2);

        rack::glass(g, graph, Colour(0xff79ded6));
        auto frame = graph.reduced(12.f);
        auto legend = frame.removeFromTop(22.f);
        constexpr std::array<const char*, 3> keys{"INPUT", "NOISE PROFILE", "CLEANED"};
        const std::array<Colour, 3> colours{Colour(0xff89aef4), Colour(0xffffba76), Colour(0xff65e4bf)};
        g.setFont(FontOptions(11.f, Font::bold));
        for (size_t k = 0; k < keys.size(); ++k) {
            g.setColour(colours[k]);
            g.drawText(keys[k], legend.removeFromLeft(122.f), Justification::centredLeft);
        }
        const auto scale = frame.removeFromLeft(34.f);
        const auto chart = frame.withTrimmedBottom(18.f);
        const auto y = [&](float db) { return chart.getY() + (-std::clamp(db, -100.f, 0.f) / 100.f) * chart.getHeight(); };
        g.setFont(FontOptions(10.f));
        for (float level : {0.f, -20.f, -40.f, -60.f, -80.f, -100.f}) {
            g.setColour(Colour(0xffaec7d0));
            g.drawText(String(int(level)), scale.withY(y(level) - 6).withHeight(12).withTrimmedRight(4), Justification::centredRight);
            g.setColour(colours[0].withAlpha(.15f));
            g.drawHorizontalLine(roundToInt(y(level)), chart.getX(), chart.getRight());
        }
        for (const auto& axis : std::array<std::pair<double, const char*>, 5>{{{20,"20 Hz"}, {100,"100"}, {1000,"1k"}, {10000,"10k"}, {20000,"20k"}}}) {
            const auto x = chart.getX() + float(std::log(axis.first / 20.) / std::log(1000.)) * chart.getWidth();
            g.setColour(colours[0].withAlpha(.15f));
            g.drawVerticalLine(roundToInt(x), chart.getY(), chart.getBottom());
            g.setColour(Colour(0xffaec7d0));
            g.drawText(axis.second, Rectangle<float>(x - 13.f, chart.getBottom() + 3.f, 32.f, 14.f), Justification::centred);
        }
        for (size_t k : {size_t(0), size_t(2), size_t(1)}) {
            Path line;
            for (size_t i = 0; i < points; ++i) {
                const auto x = chart.getX() + float(i) / float(points - 1) * chart.getWidth();
                const auto level = y(processor.plot[k][i].load(std::memory_order_relaxed));
                if (i == 0) line.startNewSubPath(x, level);
                else line.lineTo(x, level);
            }
            rack::phosphor(g, line, colours[k]);
        }
    }

private:
    void timerCallback() override { refresh(); repaint(); }

    void refresh() {
        const auto phase = processor.learn.load(std::memory_order_acquire);
        const bool mic = processor.mode() == 1;
        learn.setButtonText(mic ? "Learn room noise (3 s)" : "Learn idle noise (2 s)");
        const auto appliedRate = processor.profileRate();
        learn.setEnabled(phase != Learn::listening);
        apply.setEnabled(phase == Learn::ready);
        clear.setEnabled(appliedRate > 0.);
        switch (phase) {
            case Learn::listening:
                status = "Measuring idle input " + String(processor.progress.load()) + "%"; break;
            case Learn::unstable:
                status = mic ? "Input changed during measurement. Keep the room quiet." : "Input changed during measurement. Leave the instrument idle."; break;
            case Learn::silent:
                status = "No usable noise measured. Check input routing."; break;
            default:
                if (appliedRate > 0. && std::abs(appliedRate - processor.displayRate.load()) >= .1)
                    status = "Sample rate changed. Learn a new profile.";
                else if (appliedRate > 0.)
                    status = "Profile active. Use Removed to check what is taken out.";
                else if (phase == Learn::ready)
                    status = "Profile measured. Apply it to hear the result.";
                else
                    status = mic ? "Keep mic gain fixed and measure before singing." : "Leave the instrument idle at its playing volume.";
                break;
        }
    }

    Processor& processor;
    TextButton learn, apply, clear;
    ComboBox listen, inputMode;
    Slider depth;
    std::unique_ptr<Tree::ComboBoxAttachment> listenAttachment, modeAttachment;
    std::unique_ptr<Tree::SliderAttachment> depthAttachment;
    Rectangle<int> statusArea, depthLabel;
    Rectangle<float> graph;
    String status;
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace
} // namespace ostfstudio::visualnoisecancel

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ostfstudio::visualnoisecancel::Processor; }
