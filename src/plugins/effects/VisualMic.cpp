#include "VisualMicModel.h"
#include "../RackSurface.h"
#include "../StudioPluginEditor.h"
#include "../../ui/MasterSpectrum.h"

namespace ostfstudio::visualmic {
namespace {
using namespace juce;
using Bands = std::array<float, 31>;
enum Monitor { input, flat, converted };
enum Selection { sourceControl, targetControl, monitorControl };
constexpr std::array<const char*, 3> captions{"INPUT", "FLAT", "CONVERTED"};
const std::array<Colour, 3> accents{Colour(0xff62c8f1), Colour(0xff78dfba), Colour(0xffffb873)};
using Tree = AudioProcessorValueTreeState;

StringArray profileLabels() {
    StringArray labels;
    for (const auto& profile : profiles) labels.add(profile.name);
    return labels;
}

Tree::ParameterLayout parameters() {
    Tree::ParameterLayout layout;
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"source", 1}, "Source microphone", profileLabels(), 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"target", 1}, "Target microphone", profileLabels(), 3));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"monitor", 1}, "Audition", StringArray{"Input", "Flat", "Convert"}, input));
    return layout;
}

struct SignalPath {
    int source = 0, target = 0;
    std::array<ChannelState, 2> neutralizer{}, voicer{};
};

class Processor final : public AudioProcessor {
public:
    Processor() : AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(), true)
                                                  .withOutput("Output", AudioChannelSet::stereo(), true)),
                  state(*this, nullptr, "VisualMic", parameters()),
                  selection{static_cast<AudioParameterChoice*>(state.getParameter("source")),
                            static_cast<AudioParameterChoice*>(state.getParameter("target")),
                            static_cast<AudioParameterChoice*>(state.getParameter("monitor"))} {}
    const String getName() const override { return "Visual Mic"; }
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
    double getTailLengthSeconds() const override { return .15; }

    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        const auto channels = layout.getMainInputChannelSet();
        return (channels == AudioChannelSet::mono() || channels == AudioChannelSet::stereo())
            && channels == layout.getMainOutputChannelSet();
    }

    void prepareToPlay(double sr, int) override {
        rate = std::max(1., sr);
        displayRate.store(rate, std::memory_order_relaxed);
        for (size_t i = 0; i < profiles.size(); ++i) {
            voicing[i] = design(profiles[i], rate);
            correction[i] = inverse(voicing[i]);
        }
        for (auto& spectrum : spectra) spectrum.prepare(rate);
        reset();
    }

    void reset() override {
        paths = {};
        current = 0;
        paths[0].source = choice(sourceControl);
        paths[0].target = choice(targetControl);
        fadeLength = std::max(1, roundToInt(.024 * rate));
        fadeLeft = 0;
        const auto mode = choice(monitorControl);
        for (int i = 0; i < 3; ++i) {
            mix[size_t(i)].reset(rate, .012);
            mix[size_t(i)].setCurrentAndTargetValue(i == mode ? 1.f : 0.f);
        }
    }

    void releaseResources() override {}

    void processBlock(AudioBuffer<float>& audio, MidiBuffer&) override {
        ScopedNoDenormals noDenormals;
        const int source = choice(sourceControl), target = choice(targetControl), mode = choice(monitorControl);
        const auto staged = size_t(1) - current;
        if (!fadeLeft && (paths[current].source != source || paths[current].target != target)) {
            paths[staged] = {};
            paths[staged].source = source;
            paths[staged].target = target;
            fadeLeft = fadeLength;
        }
        for (int i = 0; i < 3; ++i) mix[size_t(i)].setTargetValue(i == mode ? 1.f : 0.f);
        const int channels = std::min(2, audio.getNumChannels());
        if (channels == 0) return;
        const bool capture = editorVisible.load(std::memory_order_relaxed);
        for (int n = 0; n < audio.getNumSamples(); ++n) {
            std::array<std::array<float, 2>, 3> points{};
            const bool fading = fadeLeft > 0;
            const float alpha = fading ? float(fadeLength - fadeLeft + 1) / float(fadeLength) : 0.f;
            const auto next = size_t(1) - current;
            const float dryWeight = mix[input].getNextValue(), flatWeight = mix[flat].getNextValue(),
                        convertedWeight = mix[converted].getNextValue();
            for (int channel = 0; channel < channels; ++channel) {
                const auto ch = size_t(channel);
                const float dry = audio.getSample(channel, n);
                auto change = process(paths[current], ch, dry);
                if (fading) {
                    const auto incoming = process(paths[next], ch, dry);
                    change[0] = std::lerp(change[0], incoming[0], alpha);
                    change[1] = std::lerp(change[1], incoming[1], alpha);
                }
                points[input][ch] = dry;
                points[flat][ch] = change[0];
                points[converted][ch] = change[1];
                audio.setSample(channel, n, dryWeight * dry + flatWeight * change[0] + convertedWeight * change[1]);
            }
            if (capture)
                for (size_t stage = 0; stage < spectra.size(); ++stage)
                    spectra[stage].push(points[stage][0], points[stage][size_t(channels - 1)]);
            if (fading && --fadeLeft == 0) current = next;
        }
    }

    void getStateInformation(MemoryBlock& dest) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, dest);
    }

    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType()))
            state.replaceState(ValueTree::fromXml(*xml));
    }

    int choice(Selection id) const {
        return selection[size_t(id)]->getIndex();
    }

    void audition(int mode) {
        auto& parameter = *state.getParameter("monitor");
        parameter.beginChangeGesture();
        parameter.setValueNotifyingHost(parameter.convertTo0to1(float(mode)));
        parameter.endChangeGesture();
    }

    Tree state;
    std::array<MasterSpectrum, 3> spectra;
    std::atomic<bool> editorVisible{false};
    std::atomic<double> displayRate{48000.};

private:
    std::array<float, 2> process(SignalPath& path, size_t channel, float dry) {
        const auto neutral = path.neutralizer[channel].process(dry, correction[size_t(path.source)]);
        // Equal models share the original signal exactly while the Flat tap still works.
        const auto change = path.source == path.target ? dry
            : path.voicer[channel].process(neutral, voicing[size_t(path.target)]);
        return {neutral, change};
    }

    const std::array<AudioParameterChoice*, 3> selection;
    std::array<Filter, profiles.size()> voicing{}, correction{};
    std::array<SignalPath, 2> paths{};
    std::array<SmoothedValue<float>, 3> mix;
    double rate = 48000.;
    size_t current = 0;
    int fadeLength = 1, fadeLeft = 0;
};

using Rect = Rectangle<float>;

void micIcon(Graphics& g, Rect area, Icon shape, Colour accent) {
    area = area.withSizeKeepingCentre(32.f, 55.f);
    const float x = area.getCentreX(), top = area.getY(), bottom = area.getBottom();
    g.setColour(accent.withAlpha(.16f));
    g.fillEllipse(area.expanded(9.f, 1.f));
    g.setColour(accent.withAlpha(.7f));
    if (shape == Icon::reference) {
        g.drawEllipse(x - 14, top + 13, 28, 28, 1.f);
        g.drawHorizontalLine(roundToInt(top + 27), x - 11, x + 11);
        return;
    }
    const bool vocal = shape == Icon::vocal;
    const bool condenser = shape == Icon::condenser;
    const float width = condenser ? 27.f : vocal ? 29.f : 18.f;
    Rect grille(x - width / 2, top + 1, width, condenser ? 25.f : 22.f);
    Rect body(x - (condenser ? 10.f : 6.f), top + 18, condenser ? 20.f : 12.f, 33.f);
    g.setGradientFill(ColourGradient(accent.darker(.95f), body.getX(), top,
                                     Colour(0xff202a30), body.getRight(), bottom, false));
    g.fillRoundedRectangle(body, 3.f);
    g.setColour(accent.withAlpha(.72f));
    g.drawRoundedRectangle(body, 3.f, 1.f);
    g.setColour(Colour(0xff12191e));
    if (vocal) g.fillEllipse(grille); else g.fillRoundedRectangle(grille, 5.f);
    g.setColour(accent.withAlpha(.7f));
    if (vocal) g.drawEllipse(grille, 1.f); else g.drawRoundedRectangle(grille, 5.f, 1.f);
    for (int row = 1; row <= 4; ++row) {
        g.setColour(accent.withAlpha(.33f));
        g.drawHorizontalLine(roundToInt(grille.getY() + 4 * row), grille.getX() + 4, grille.getRight() - 4);
    }
    g.setColour(accent.withAlpha(.75f));
    g.drawHorizontalLine(roundToInt(bottom - 10), body.getX() + 2, body.getRight() - 2);
}

template <class Plot>
void chart(Graphics& g, Rect panel, Colour ink, bool profile, Plot plot) {
    rack::glass(g, panel, ink);
    auto graph = panel.reduced(7.f).withTrimmedLeft(32.f).withTrimmedBottom(17.f).withTrimmedTop(4.f);
    const float floor = profile ? -18.f : -72.f;
    const float ceiling = profile ? 9.f : 0.f;
    const auto x = [&](double hz) { return graph.getX() + graph.getWidth() * float(std::log(hz / 20.) / std::log(1000.)); };
    const auto y = [&](float db) { return graph.getBottom() - graph.getHeight() * jlimit(0.f, 1.f, (db - floor) / (ceiling - floor)); };
    g.setFont(FontOptions(10.f));
    for (int i = 0; i < 4; ++i) {
        const float db = profile ? 9.f - float(i) * 9.f : -float(i) * 24.f;
        g.setColour(ink.withAlpha(profile && db == 0 ? .36f : .12f));
        g.drawHorizontalLine(roundToInt(y(db)), graph.getX(), graph.getRight());
        g.setColour(Colour(0xffadc0c8));
        g.drawText(String(int(db)), Rect(panel.getX() + 5, y(db) - 6, 27, 12), Justification::centredRight);
    }
    for (const auto& [hz, label] : std::array<std::pair<double, const char*>, 5>{{
             {20, "20"}, {100, "100"}, {1000, "1k"}, {10000, "10k"}, {20000, "20k"}}}) {
        g.setColour(ink.withAlpha(.12f));
        g.drawVerticalLine(roundToInt(x(hz)), graph.getY(), graph.getBottom());
        g.setColour(Colour(0xffadc0c8));
        const auto tx = std::clamp(x(hz) - 11.f, graph.getX() - 8.f, panel.getRight() - 27.f);
        g.drawText(label, Rect(tx, graph.getBottom() + 4, 23, 11), Justification::centred);
    }
    Path curve;
    plot(curve, x, y);
    if (!curve.isEmpty()) {
        Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(panel.getSmallestIntegerContainer());
        if (!profile) {
            auto fill = curve;
            fill.lineTo(graph.getRight(), graph.getBottom());
            fill.lineTo(graph.getX(), graph.getBottom());
            fill.closeSubPath();
            g.setGradientFill(ColourGradient(ink.withAlpha(.38f), graph.getX(), graph.getY(),
                                              ink.withAlpha(.045f), graph.getX(), graph.getBottom(), false));
            g.fillPath(fill);
        }
        rack::phosphor(g, curve, ink);
    }
}

class Editor final : public StudioPluginEditor, private Timer {
public:
    explicit Editor(Processor& p) : StudioPluginEditor(p), processor(p) {
        setOpaque(true);
        source.setTitle("Input microphone");
        target.setTitle("Target microphone");
        source.addItemList(profileLabels(), 1);
        target.addItemList(profileLabels(), 1);
        addAndMakeVisible(source);
        addAndMakeVisible(target);
        sourceAttachment = std::make_unique<Tree::ComboBoxAttachment>(p.state, "source", source);
        targetAttachment = std::make_unique<Tree::ComboBoxAttachment>(p.state, "target", target);
        for (int i = 0; i < 3; ++i) {
            auto& button = listen[size_t(i)];
            button.setButtonText(StringArray{"Audition input", "Flatten", "Convert"}[i]);
            button.setComponentID(StringArray{"visual-mic-input", "visual-mic-flat", "visual-mic-convert"}[i]);
            button.setClickingTogglesState(false);
            button.setColour(TextButton::buttonOnColourId, accents[size_t(i)].darker(1.1f));
            button.onClick = [this, i] { processor.audition(i); refresh(); };
            addAndMakeVisible(button);
        }
        for (auto& link : links) {
            link.setButtonText("Manufacturer chart");
            addAndMakeVisible(link);
        }
        for (auto& values : live) values.fill(0);
        refresh();
        setResizable(true, true);
        setResizeLimits(840, 510, 1440, 880);
        setSize(1068, 578);
        processor.editorVisible.store(true, std::memory_order_relaxed);
        startTimerHz(24);
    }

    ~Editor() override {
        stopTimer();
        processor.editorVisible.store(false, std::memory_order_relaxed);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(17);
        area.removeFromTop(57);
        auto buttons = area.removeFromBottom(35);
        area.removeFromBottom(10);
        const int width = (area.getWidth() - 20) / 3;
        for (size_t i = 0; i < panels.size(); ++i) {
            panels[i] = area.removeFromLeft(i == 2 ? area.getWidth() : width).toFloat();
            area.removeFromLeft(10);
            auto button = buttons.removeFromLeft(i == 2 ? buttons.getWidth() : width);
            buttons.removeFromLeft(10);
            listen[i].setBounds(button);
        }
        source.setBounds(panels[input].getSmallestIntegerContainer().reduced(12, 0).withTrimmedLeft(65)
                                                .withTrimmedTop(48).withHeight(28));
        target.setBounds(panels[converted].getSmallestIntegerContainer().reduced(12, 0).withTrimmedLeft(65)
                                                     .withTrimmedTop(48).withHeight(28));
        for (size_t link = 0; link < links.size(); ++link) {
            const auto box = panels[link == 0 ? input : converted].getSmallestIntegerContainer();
            links[link].setBounds(box.getRight() - 140, box.getY() + 98, 127, 18);
        }
    }

    void paint(Graphics& g) override {
        const auto all = getLocalBounds().toFloat();
        rack::metal(g, all, Colour(0xff273743), Colour(0xff141d26));
        for (float x : {10.f, all.getRight() - 10.f})
            for (float y : {10.f, all.getBottom() - 10.f}) rack::screw(g, x, y);
        g.setColour(Colour(0xffeef6f8));
        g.setFont(FontOptions(25.f, Font::bold));
        g.drawText("Visual Mic", 24, 14, 280, 29, Justification::centredLeft);
        g.setColour(Colour(0xffafc2cb));
        g.setFont(FontOptions(12.f));
        g.drawText("Microphone response matching / Prototype", 25, 42, 320, 16, Justification::centredLeft);
        g.setColour(accents[size_t(monitor)]);
        g.setFont(FontOptions(13.f, Font::bold));
        g.drawText("LISTENING TO  " + String(captions[size_t(monitor)]), getWidth() - 265, 23, 238, 22, Justification::centredRight);
        for (size_t i = 0; i < panels.size(); ++i) drawPanel(g, i);
    }

private:
    void refresh() {
        const int s = processor.choice(sourceControl), t = processor.choice(targetControl);
        if (s != selected[0] || t != selected[1]) {
            selected = {s, t};
            for (size_t i = 0; i < selected.size(); ++i) {
                const auto& profile = profiles[size_t(selected[i])];
                links[i].setURL(URL(profile.chartUrl));
                links[i].setVisible(*profile.chartUrl != '\0');
            }
        }
        const auto sr = processor.displayRate.load(std::memory_order_relaxed);
        if (s != previewSource || sr != previewRate) {
            previewSource = s;
            previewRate = sr;
            flatPreview = inverse(design(profiles[size_t(s)], sr));
        }
        monitor = processor.choice(monitorControl);
        for (size_t i = 0; i < listen.size(); ++i) listen[i].setToggleState(size_t(monitor) == i, dontSendNotification);
    }

    void timerCallback() override {
        refresh();
        for (size_t i = 0; i < live.size(); ++i) {
            Bands current{};
            if (processor.spectra[i].read(current))
                for (size_t band = 0; band < current.size(); ++band)
                    live[i][band] = std::max(current[band], live[i][band] * .81f);
        }
        repaint();
    }

    void drawPanel(Graphics& g, size_t stage) {
        auto panel = panels[stage];
        const auto ink = accents[stage];
        rack::glass(g, panel, ink);
        g.setColour(ink.withAlpha(.7f));
        g.fillRoundedRectangle(panel.getX() + 14, panel.getY() + 14, 3.f, 15.f, 1.f);
        auto body = panel.reduced(13.f, 6.f);
        auto head = body.removeFromTop(33.f).withTrimmedLeft(11.f);
        g.setColour(ink);
        g.setFont(FontOptions(16.f, Font::bold));
        g.drawText(captions[stage], head, Justification::centredLeft);
        const auto& profile = profiles[size_t(selected[stage == converted ? 1 : 0])];
        auto badge = body.removeFromTop(57.f);
        micIcon(g, badge.removeFromLeft(61.f), stage == flat ? Icon::reference : profile.icon, ink);
        if (stage == flat) {
            g.setFont(FontOptions(14.f, Font::bold));
            g.setColour(Colour(0xffe0eee8));
            g.drawText("Remove input colour", badge.removeFromTop(31.f), Justification::centredLeft);
        }
        g.setColour(Colour(0xffc5d6dd));
        g.setFont(FontOptions(10.f));
        g.drawText(stage == flat ? "Correction EQ  /  up to 8 dB" : profile.detail,
                   body.removeFromTop(21.f), Justification::centredLeft);
        auto spec = body.removeFromTop(body.getHeight() * .43f);
        chart(g, spec, ink, true, [&](Path& path, auto x, auto y) {
            for (int f = 0; f <= 90; ++f) {
                const double hz = 20. * std::pow(1000., f / 90.);
                const auto db = stage == flat ? responseDb(flatPreview, previewRate, std::min(hz, previewRate * .5)) : profileDb(profile, hz);
                if (f == 0) path.startNewSubPath(x(hz), y(float(db)));
                else path.lineTo(x(hz), y(float(db)));
            }
        });
        g.setColour(Colour(0xffbecfd6));
        g.drawText("LIVE SPECTRUM  /  dBFS", body.removeFromTop(25.f), Justification::centredLeft);
        chart(g, body.withTrimmedBottom(6.f), ink, false, [&](Path& path, auto x, auto y) {
            for (size_t i = 0; i < live[stage].size(); ++i) {
                const double hz = std::min(20000., 20. * std::exp2(i / 3.));
                const auto db = Decibels::gainToDecibels(live[stage][i], -72.f);
                if (i == 0) path.startNewSubPath(x(hz), y(db));
                else path.lineTo(x(hz), y(db));
            }
        });
    }

    Processor& processor;
    ComboBox source, target;
    std::unique_ptr<Tree::ComboBoxAttachment> sourceAttachment, targetAttachment;
    std::array<TextButton, 3> listen;
    std::array<HyperlinkButton, 2> links;
    std::array<Rect, 3> panels;
    std::array<Bands, 3> live;
    std::array<int, 2> selected{-1, -1};
    int monitor = input, previewSource = -1;
    double previewRate = 48000.;
    Filter flatPreview{};
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace
} // namespace ostfstudio::visualmic

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ostfstudio::visualmic::Processor; }
