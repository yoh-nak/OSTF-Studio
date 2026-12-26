#include "VisualMicModel.h"
#include "VisualPickupBody.h"
#include <mutex>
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
#ifdef OSTF_VISUAL_PICKUP
constexpr bool pickup = true;
#else
constexpr bool pickup = false;
#endif
constexpr auto productName = pickup ? "Visual Pickup" : "Visual Mic";
constexpr int filterCount = pickup ? int(pickups.size()) : int(profiles.size()) * 6;
constexpr std::array<const char*, 2> lowCutIds{"sourceLowCut", "targetLowCut"};
constexpr std::array<const char*, 2> proximityIds{"sourceProximity", "targetProximity"};

int filterIndex(int model, MicSettings settings) {
    if (pickup) return model;
    if (model == 0) return 0;
    return model * 6 + (model == 3 && settings.lowCut ? 3 : 0) + settings.proximity;
}

Profile responseProfile(int index) {
    if (pickup) return pickups[size_t(index)];
    return microphoneResponse(index / 6, {index % 6 >= 3, index % 3});
}

StringArray profileLabels(int family = 0) {
    StringArray labels;
    if constexpr (pickup) {
        labels.add(pickups[0].name);
        for (int i = 1; i <= 4; ++i) labels.add(pickups[size_t(i + family * 4)].name);
    } else {
        for (const auto& profile : profiles) labels.add(profile.name);
    }
    return labels;
}

Tree::ParameterLayout parameters() {
    Tree::ParameterLayout layout;
    const auto inputLabels = pickup ? StringArray{"Flat DI", "Slot 1", "Slot 2", "Slot 3", "Slot 4"} : profileLabels();
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"source", 1}, pickup ? "Source pickup" : "Source microphone", inputLabels, 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"target", 1}, pickup ? "Target pickup" : "Target microphone", inputLabels, 3));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"monitor", 1}, "Audition", StringArray{"Input", "Flat", "Convert"}, input));
    if constexpr (pickup) {
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"family", 1}, "Instrument",
            StringArray{"Electric guitar", "Electric bass"}, 0));
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{"acoustic", 1}, "Acoustic body IR", false));
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{"shape", 1}, "Acoustic EQ", false));
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{"compress", 1}, "Acoustic compression", false));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"bodyMix", 1}, "Body mix", 0.f, 1.f, 1.f));
    } else {
        for (size_t side = 0; side < 2; ++side) {
            const String label = side == 0 ? "Input " : "Target ";
            layout.add(std::make_unique<AudioParameterBool>(ParameterID{lowCutIds[side], 1}, label + "low cut", false));
            layout.add(std::make_unique<AudioParameterChoice>(ParameterID{proximityIds[side], 1}, label + "proximity",
                StringArray{"Reference", "Near", "Close"}, 0));
        }
    }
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
                  state(*this, nullptr, pickup ? "VisualPickup" : "VisualMic", parameters()),
                  selection{static_cast<AudioParameterChoice*>(state.getParameter("source")),
                            static_cast<AudioParameterChoice*>(state.getParameter("target")),
                            static_cast<AudioParameterChoice*>(state.getParameter("monitor"))} {
        if constexpr (pickup) {
            family = state.getRawParameterValue("family");
            acoustic = state.getRawParameterValue("acoustic");
            shape = state.getRawParameterValue("shape");
            compress = state.getRawParameterValue("compress");
            bodyMix = state.getRawParameterValue("bodyMix");
        } else {
            for (size_t side = 0; side < 2; ++side) {
                lowCut[side] = state.getRawParameterValue(lowCutIds[side]);
                proximity[side] = state.getRawParameterValue(proximityIds[side]);
            }
        }
    }
    const String getName() const override { return productName; }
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
    double getTailLengthSeconds() const override { return pickup ? .65 : .15; }

    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        const auto channels = layout.getMainInputChannelSet();
        return (channels == AudioChannelSet::mono() || channels == AudioChannelSet::stereo())
            && channels == layout.getMainOutputChannelSet();
    }

    void prepareToPlay(double sr, int) override {
        rate = std::max(1., sr);
        displayRate.store(rate, std::memory_order_relaxed);
        for (size_t i = 0; i < voicing.size(); ++i) {
            voicing[i] = design(responseProfile(int(i)), rate);
            correction[i] = inverse(voicing[i]);
        }
        for (auto& spectrum : spectra) spectrum.prepare(rate);
        if constexpr (pickup) {
            const std::scoped_lock lock(bodyControl);
            preparedChannels = std::max(1, getTotalNumInputChannels());
            if (body) body->prepare(rate, preparedChannels);
        }
        reset();
    }

    void reset() override {
        paths = {};
        current = 0;
        paths[0].source = resolvedFilter(0);
        paths[0].target = resolvedFilter(1);
        fadeLength = std::max(1, roundToInt(.024 * rate));
        fadeLeft = 0;
        if constexpr (pickup) {
            const SpinLock::ScopedTryLockType lock(bodyGuard);
            if (lock.isLocked() && body) body->reset();
            bodyBlend.reset(rate, .024);
            bodyBlend.setCurrentAndTargetValue(0.f);
            acousticBlend.reset(rate, .024);
            acousticBlend.setCurrentAndTargetValue(acousticEnabled() ? 1.f : 0.f);
        }
        const auto mode = choice(monitorControl);
        for (int i = 0; i < 3; ++i) {
            mix[size_t(i)].reset(rate, .012);
            mix[size_t(i)].setCurrentAndTargetValue(i == mode ? 1.f : 0.f);
        }
    }

    void releaseResources() override {}

    void processBlock(AudioBuffer<float>& audio, MidiBuffer&) override {
        ScopedNoDenormals noDenormals;
        const int source = resolvedFilter(0), target = resolvedFilter(1), mode = choice(monitorControl);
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
        juce::SpinLock::ScopedTryLockType lock(bodyGuard);
        PickupBody* ir = nullptr;
        if constexpr (pickup) {
            const auto acousticMode = acousticEnabled();
            acousticBlend.setTargetValue(acousticMode ? 1.f : 0.f);
            if (lock.isLocked() && (acousticMode || acousticBlend.isSmoothing())) ir = body.get();
            if (lock.isLocked() && runningBodyRevision != bodyRevision) {
                runningBodyRevision = bodyRevision;
                bodyBlend.setCurrentAndTargetValue(0.f);
            }
            bodyBlend.setTargetValue(ir ? bodyMix->load() : 0.f);
        }
        for (int offset = 0; offset < audio.getNumSamples(); offset += PickupBody::blockSize) {
            const int count = std::min(PickupBody::blockSize, audio.getNumSamples() - offset);
            for (int n = 0; n < count; ++n) {
                const bool fading = fadeLeft > 0;
                const float alpha = fading ? float(fadeLength - fadeLeft + 1) / float(fadeLength) : 0.f;
                const auto next = size_t(1) - current;
                for (int channel = 0; channel < channels; ++channel) {
                    const auto ch = size_t(channel);
                    const float dry = audio.getSample(channel, offset + n);
                    auto change = process(paths[current], ch, dry);
                    if (fading) {
                        const auto incoming = process(paths[next], ch, dry);
                        change[0] = std::lerp(change[0], incoming[0], alpha);
                        change[1] = std::lerp(change[1], incoming[1], alpha);
                    }
                    undressed.setSample(channel, n, change[0]);
                    convertedAudio.setSample(channel, n, change[1]);
                    if (ir) bodyAudio.setSample(channel, n, change[0]);
                }
                if (fading && --fadeLeft == 0) current = next;
            }
            if (ir) ir->apply(bodyAudio, count, channels, instrumentFamily(), shape->load() > .5f, compress->load() > .5f);
            for (int n = 0; n < count; ++n) {
                std::array<std::array<float, 2>, 3> points{};
                const float dryWeight = mix[input].getNextValue(), flatWeight = mix[flat].getNextValue(),
                            convertedWeight = mix[converted].getNextValue();
                const float wet = pickup ? bodyBlend.getNextValue() : 0.f;
                const float acousticMix = pickup ? acousticBlend.getNextValue() : 0.f;
                for (int channel = 0; channel < channels; ++channel) {
                    const auto ch = size_t(channel);
                    const float dry = audio.getSample(channel, offset + n);
                    const auto neutral = undressed.getSample(channel, n);
                    const auto bodySample = ir ? std::lerp(neutral, bodyAudio.getSample(channel, n), wet) : neutral;
                    const auto targetSample = std::lerp(convertedAudio.getSample(channel, n), bodySample, acousticMix);
                    points[input][ch] = dry;
                    points[flat][ch] = neutral;
                    points[converted][ch] = targetSample;
                    audio.setSample(channel, offset + n, dryWeight * dry + flatWeight * neutral + convertedWeight * targetSample);
                }
                if (capture)
                    for (size_t stage = 0; stage < spectra.size(); ++stage)
                        spectra[stage].push(points[stage][0], points[stage][size_t(channels - 1)]);
            }
        }
    }

    void getStateInformation(MemoryBlock& dest) override {
        auto tree = state.copyState();
        if constexpr (pickup) {
            ValueTree ir("BodyIR");
            {
                const std::scoped_lock lock(bodyControl);
                if (body) {
                    ir.setProperty("name", body->filename, nullptr);
                    ir.setProperty("wav", body->bytes.toBase64Encoding(), nullptr);
                }
            }
            if (ir.hasProperty("wav")) tree.appendChild(ir, nullptr);
        }
        if (auto xml = tree.createXml()) copyXmlToBinary(*xml, dest);
    }

    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType())) {
            auto tree = ValueTree::fromXml(*xml);
            if constexpr (pickup) {
                const auto ir = tree.getChildWithName("BodyIR");
                tree.removeChild(ir, nullptr);
                MemoryBlock wav;
                const auto encoded = ir.getProperty("wav").toString();
                if (encoded.isEmpty() || encoded.length() > 2 * PickupBody::maxBytes || !wav.fromBase64Encoding(encoded)
                    || !loadBody(std::move(wav), ir.getProperty("name").toString())) clearBody();
            }
            state.replaceState(tree);
        }
    }

    bool loadBody(MemoryBlock wav, const String& name) {
        auto next = std::make_unique<PickupBody>();
        if (!next->decode(wav)) return false;
        next->bytes = std::move(wav);
        next->filename = name;
        const std::scoped_lock control(bodyControl);
        if (preparedChannels != 0) next->prepare(displayRate.load(), preparedChannels);
        {
            const SpinLock::ScopedLockType lock(bodyGuard);
            next.swap(body);
            ++bodyRevision;
        }
        return true;
    }

    void clearBody() {
        std::unique_ptr<PickupBody> retired;
        const std::scoped_lock control(bodyControl);
        const SpinLock::ScopedLockType lock(bodyGuard);
        retired.swap(body);
        ++bodyRevision;
    }

    String bodyPreview(std::array<float, PickupBody::plotSize>& values) const {
        const std::scoped_lock lock(bodyControl);
        if (!body) return {};
        values = body->response;
        return body->filename;
    }

    int instrumentFamily() const { return pickup ? int(family->load()) : 0; }
    bool acousticEnabled() const { return pickup && acoustic->load() > .5f; }
    int resolvedFilter(size_t side) const {
        const auto model = choice(side == 0 ? sourceControl : targetControl);
        if constexpr (pickup) return model == 0 ? 0 : model + 4 * instrumentFamily();
        return filterIndex(model, {lowCut[side]->load() > .5f, int(proximity[side]->load())});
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
    std::array<Filter, filterCount> voicing{}, correction{};
    std::array<std::atomic<float>*, 2> lowCut{}, proximity{};
    std::atomic<float> *family{}, *acoustic{}, *shape{}, *compress{}, *bodyMix{};
    mutable std::mutex bodyControl;
    SpinLock bodyGuard;
    std::unique_ptr<PickupBody> body;
    int preparedChannels = 0;
    AudioBuffer<float> undressed{2, PickupBody::blockSize}, convertedAudio{2, PickupBody::blockSize},
                       bodyAudio{2, PickupBody::blockSize};
    SmoothedValue<float> bodyBlend, acousticBlend;
    uint64_t bodyRevision = 0, runningBodyRevision = 0;
    std::array<SignalPath, 2> paths{};
    std::array<SmoothedValue<float>, 3> mix;
    double rate = 48000.;
    size_t current = 0;
    int fadeLength = 1, fadeLeft = 0;
};

using Rect = Rectangle<float>;

void micIcon(Graphics& g, Rect area, Icon shape, Colour accent) {
    if constexpr (pickup) {
        area = area.withSizeKeepingCentre(56.f, 32.f);
        g.setColour(accent.darker(2.4f));
        g.fillRoundedRectangle(area, 5.f);
        g.setColour(accent.withAlpha(.75f));
        g.drawRoundedRectangle(area, 5.f, 1.f);
        if (shape == Icon::reference) {
            g.drawText("DI", area, Justification::centred);
            return;
        }
        if (shape == Icon::condenser) {
            g.fillRoundedRectangle(area.reduced(6.f, 14.f), 2.f);
            return;
        }
        const int rows = shape == Icon::vocal ? 2 : 1;
        for (int row = 0; row < rows; ++row)
            for (int pole = 0; pole < 6; ++pole)
                g.fillEllipse(area.getX() + 6.f + pole * 8.f,
                    area.getCentreY() - 2.f + (rows == 2 ? row * 10.f - 5.f : 0.f), 4.f, 4.f);
        return;
    }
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
        source.setTitle(pickup ? "Input pickup" : "Input microphone");
        target.setTitle(pickup ? "Target pickup" : "Target microphone");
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
        if constexpr (pickup) {
            family.addItemList({"Electric guitar", "Electric bass"}, 1);
            family.setTitle("Instrument");
            addAndMakeVisible(family);
            familyAttachment = std::make_unique<Tree::ComboBoxAttachment>(p.state, "family", family);
            acoustic.setButtonText("Acoustic body IR");
            shape.setButtonText("Body EQ");
            compress.setButtonText("Comp");
            addAndMakeVisible(acoustic);
            addAndMakeVisible(shape);
            addAndMakeVisible(compress);
            acousticAttachment = std::make_unique<Tree::ButtonAttachment>(p.state, "acoustic", acoustic);
            shapeAttachment = std::make_unique<Tree::ButtonAttachment>(p.state, "shape", shape);
            compressAttachment = std::make_unique<Tree::ButtonAttachment>(p.state, "compress", compress);
            bodyMix.setSliderStyle(Slider::LinearHorizontal);
            bodyMix.setTextBoxStyle(Slider::TextBoxRight, false, 43, 18);
            bodyMix.textFromValueFunction = [](double value) { return String(roundToInt(100 * value)) + "%"; };
            bodyMix.valueFromTextFunction = [](const String& value) { return value.getDoubleValue() * .01; };
            bodyMix.setTitle("IR blend");
            addAndMakeVisible(bodyMix);
            mixAttachment = std::make_unique<Tree::SliderAttachment>(p.state, "bodyMix", bodyMix);
            load.setButtonText("Load WAV IR");
            clear.setButtonText("Clear");
            load.onClick = [this] {
                chooser = std::make_unique<FileChooser>("Open a guitar or bass body IR", File(), "*.wav");
                chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                    [safe = Component::SafePointer<Editor>(this)](const FileChooser& picker) {
                        if (safe == nullptr || !picker.getResult().existsAsFile()) return;
                        const auto file = picker.getResult();
                        MemoryBlock wav;
                        auto input = file.createInputStream();
                        if (!input || input->readIntoMemoryBlock(wav, PickupBody::maxBytes + 1) > PickupBody::maxBytes
                            || !safe->processor.loadBody(std::move(wav), file.getFileName())) {
                            safe->error = "Use a non-silent mono/stereo WAV up to 0.5 s.";
                        } else {
                            safe->error.clear();
                            safe->acoustic.setToggleState(true, sendNotificationSync);
                        }
                        safe->refresh();
                        safe->repaint();
                    });
            };
            clear.onClick = [this] { processor.clearBody(); error.clear(); refresh(); repaint(); };
            addAndMakeVisible(load);
            addAndMakeVisible(clear);
        } else {
            for (size_t side = 0; side < 2; ++side) {
                lowCut[side].setButtonText("Low cut");
                proximity[side].setTitle(side == 0 ? "Input proximity" : "Target proximity");
                proximity[side].addItemList({"Proximity: reference", "Proximity: near", "Proximity: close"}, 1);
                addAndMakeVisible(lowCut[side]);
                addAndMakeVisible(proximity[side]);
                lowCutAttachment[side] = std::make_unique<Tree::ButtonAttachment>(p.state, lowCutIds[side], lowCut[side]);
                proximityAttachment[side] = std::make_unique<Tree::ComboBoxAttachment>(p.state, proximityIds[side], proximity[side]);
            }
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
            links[link].setBounds(box.getRight() - 134, box.getY() + 98, 121, 18);
            lowCut[link].setBounds(box.getX() + 13, box.getY() + 121, 74, 24);
            proximity[link].setBounds(box.getX() + 91, box.getY() + 121, box.getWidth() - 104, 24);
        }
        if constexpr (pickup) {
            family.setBounds(284, 18, 147, 27);
            acoustic.setBounds(443, 18, 160, 27);
            const auto targetBox = panels[converted].getSmallestIntegerContainer();
            load.setBounds(targetBox.getX() + 13, targetBox.getY() + 47, 108, 27);
            clear.setBounds(targetBox.getX() + 125, targetBox.getY() + 47, 52, 27);
            shape.setBounds(targetBox.getX() + 13, targetBox.getY() + 121, 79, 24);
            compress.setBounds(targetBox.getX() + 92, targetBox.getY() + 121, 66, 24);
            bodyMix.setBounds(targetBox.getX() + 157, targetBox.getY() + 121, targetBox.getWidth() - 170, 24);
        }
    }

    void paint(Graphics& g) override {
        const auto all = getLocalBounds().toFloat();
        rack::metal(g, all, Colour(0xff273743), Colour(0xff141d26));
        for (float x : {10.f, all.getRight() - 10.f})
            for (float y : {10.f, all.getBottom() - 10.f}) rack::screw(g, x, y);
        g.setColour(Colour(0xffeef6f8));
        g.setFont(FontOptions(25.f, Font::bold));
        g.drawText(productName, 24, 14, 280, 29, Justification::centredLeft);
        g.setColour(Colour(0xffafc2cb));
        g.setFont(FontOptions(12.f));
        g.drawText(pickup ? "Pickup matching and acoustic body IR" : "Microphone response matching / Prototype", 25, 42, 320, 16, Justification::centredLeft);
        g.setColour(accents[size_t(monitor)]);
        g.setFont(FontOptions(13.f, Font::bold));
        g.drawText("LISTENING TO  " + String(captions[size_t(monitor)]), getWidth() - 265, 23, 238, 22, Justification::centredRight);
        for (size_t i = 0; i < panels.size(); ++i) drawPanel(g, i);
    }

private:
    void refresh() {
        if constexpr (pickup) {
            const auto nextFamily = processor.instrumentFamily();
            if (nextFamily != shownFamily) {
                shownFamily = nextFamily;
                const auto labels = profileLabels(shownFamily);
                for (auto* combo : {&source, &target}) {
                    for (int i = 0; i < labels.size(); ++i) combo->changeItemText(i + 1, labels[i]);
                    combo->setSelectedId(1 + processor.choice(combo == &source ? sourceControl : targetControl), dontSendNotification);
                }
            }
            const bool bodyMode = processor.acousticEnabled();
            irName = processor.bodyPreview(irResponse);
            target.setVisible(!bodyMode);
            load.setVisible(bodyMode);
            clear.setVisible(bodyMode && irName.isNotEmpty());
            shape.setVisible(bodyMode);
            compress.setVisible(bodyMode);
            bodyMix.setVisible(bodyMode);
        } else {
            for (size_t side = 0; side < selected.size(); ++side) {
                const auto model = processor.choice(side == 0 ? sourceControl : targetControl);
                const auto& profile = profiles[size_t(model)];
                if (selected[side] < 0 || selected[side] / 6 != model) links[side].setURL(URL(profile.chartUrl));
                links[side].setVisible(*profile.chartUrl != '\0');
                lowCut[side].setVisible(model == 3);
                proximity[side].setVisible(model != 0);
            }
        }
        const std::array<int, 2> next{processor.resolvedFilter(0), processor.resolvedFilter(1)};
        const auto sr = processor.displayRate.load(std::memory_order_relaxed);
        if (next != selected || sr != previewRate) {
            selected = next;
            previewRate = sr;
            for (size_t side = 0; side < selected.size(); ++side)
                preview[side] = design(responseProfile(selected[side]), sr);
            flatPreview = inverse(preview[0]);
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
        const auto side = stage == converted ? 1u : 0u;
        const auto profile = responseProfile(selected[side]);
        const bool showBody = pickup && stage == converted && processor.acousticEnabled();
        auto badge = body.removeFromTop(57.f);
        if (showBody) {
            g.setFont(FontOptions(12.f));
            g.drawFittedText(error.isNotEmpty() ? error : irName.isNotEmpty() ? irName : "Choose a body impulse response",
                badge.withTrimmedTop(32.f).getSmallestIntegerContainer(), Justification::centredLeft, 1);
        } else {
            micIcon(g, badge.removeFromLeft(61.f), stage == flat ? Icon::reference : profile.icon, ink);
        }
        if (stage == flat) {
            g.setFont(FontOptions(14.f, Font::bold));
            g.setColour(Colour(0xffe0eee8));
            g.drawText("Remove input colour", badge.removeFromTop(31.f), Justification::centredLeft);
        }
        g.setColour(Colour(0xffc5d6dd));
        g.setFont(FontOptions(10.f));
        g.drawText(stage == flat ? "Correction EQ  /  up to 8 dB" : showBody ? "Body IR  /  wet response" : profile.detail,
                   body.removeFromTop(21.f), Justification::centredLeft);
        body.removeFromTop(27.f);
        auto spec = body.removeFromTop(body.getHeight() * .43f);
        chart(g, spec, ink, true, [&](Path& path, auto x, auto y) {
            if (showBody && irName.isEmpty()) return;
            for (int f = 0; f <= 90; ++f) {
                const double hz = 20. * std::pow(1000., f / 90.);
                const auto db = showBody ? irResponse[size_t(f)] :
                    responseDb(stage == flat ? flatPreview : preview[side], previewRate, std::min(hz, previewRate * .5));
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
    ComboBox family;
    ToggleButton acoustic, shape, compress;
    TextButton load, clear;
    Slider bodyMix;
    std::unique_ptr<FileChooser> chooser;
    std::unique_ptr<Tree::ComboBoxAttachment> familyAttachment;
    std::unique_ptr<Tree::ButtonAttachment> acousticAttachment, shapeAttachment, compressAttachment;
    std::unique_ptr<Tree::SliderAttachment> mixAttachment;
    std::array<ToggleButton, 2> lowCut;
    std::array<ComboBox, 2> proximity;
    std::array<std::unique_ptr<Tree::ButtonAttachment>, 2> lowCutAttachment;
    std::array<std::unique_ptr<Tree::ComboBoxAttachment>, 2> proximityAttachment;
    String irName, error;
    std::array<float, PickupBody::plotSize> irResponse{};
    std::array<Filter, 2> preview{};
    int monitor = input, shownFamily = -1;
    double previewRate = 48000.;
    Filter flatPreview{};
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace
} // namespace ostfstudio::visualmic

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ostfstudio::visualmic::Processor; }
