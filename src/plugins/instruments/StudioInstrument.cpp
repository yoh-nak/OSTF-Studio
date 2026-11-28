#include "../PluginCcMap.h"
#include "StudioInstrument.h"
#include "../EditorProgramParameter.h"
#include "../StudioPluginEditor.h"
#include "../HardwarePanel.h"
#include <array>
#include <cmath>
#include <complex>

namespace ostfstudio {
namespace {
constexpr double tau = juce::MathConstants<double>::twoPi;
struct Patch {
    const char* name;
    float attack, decay, sustain, release, colour, motion;
};
constexpr Patch banks[][4] {
    {{"Glass Keys", .004f,.85f,.24f,.32f,1.f,2.f}, {"Prism Pluck",.003f,.21f,.13f,.12f,1.8f,3.f},
     {"Bell Cascade",.002f,1.6f,.04f,.9f,2.1f,3.51f}, {"Reed Electric",.026f,.48f,.65f,.22f,.85f,1.f}},
    {{"Round Bass",.005f,.25f,.70f,.08f,.20f,.12f}, {"Offbeat Sub",.003f,.12f,.5f,.055f,.13f,.32f},
     {"Twin Saw",.012f,.5f,.72f,.20f,.56f,.66f}, {"Velvet Brass",.085f,.5f,.65f,.34f,.35f,.82f}},
    {{"Studio Kit",.001f,.32f,0,.09f,.90f,1.f}, {"Night Drive",.001f,.44f,0,.10f,.78f,.84f},
     {"Tight Machine",.001f,.18f,0,.07f,1.1f,1.15f}, {"Broken Circuit",.001f,.57f,0,.12f,1.25f,.70f}},
    {{"Air Pad",.23f,.90f,.71f,.82f,.15f,.19f}, {"Glass Tide",.13f,.70f,.69f,.76f,.44f,.33f},
     {"Horizon Sweep",.065f,.62f,.61f,.60f,.78f,.39f}, {"Digital Stab",.006f,.24f,.19f,.16f,.65f,1.f}}
};
bool isCymbal(int key) {
    switch (key) {
        case 42: case 44: case 46: case 49: case 51: case 52: case 53: case 55: case 57: case 59: return true;
        default: return false;
    }
}
double wrap(double phase) { return phase - std::floor(phase); }
float sine(double phase) { return float(std::sin(tau * phase)); }
// Subtract the discontinuity integrated over the sample interval from a naive saw.
float saw(double phase, double step) {
    double value = 2 * phase - 1;
    if (phase < step) { const auto x = phase / step; value -= 2*x - x*x - 1; }
    else if (phase > 1-step) { const auto x = (phase-1) / step; value -= x*x + 2*x + 1; }
    return float(value);
}

struct WaveTables {
    static constexpr int size = 1024, levels = 7;
    using Table = std::array<float, size + 1>;
    std::array<std::array<Table, 3>, levels> frames {};
    WaveTables() {
        for (int level = 0; level < levels; ++level) {
            for (int frame = 0; frame < 3; ++frame) {
                auto& table = frames[level][frame];
                for (int h = 1; h <= (1 << level); ++h) {
                    const float weight = frame == 0 ? (h % 2 ? 1.f/(h*h) : 0.f)
                        : frame == 1 ? 1.f/h : ((h % 3 == 1 ? 1.f : .18f) / std::sqrt(float(h)));
                    for (int n = 0; n < size; ++n) table[n] += weight * sine(double(h*n)/size);
                }
                float peak = .001f;
                for (auto sample : table) peak = std::max(peak, std::abs(sample));
                for (auto& sample : table) sample /= peak;
                table[size] = table[0];
            }
        }
    }
    float read(int level, double phase, float position) const {
        const float pos = std::clamp(position, 0.f, 1.f) * 2;
        const int frame = std::min(1, int(pos)), index = std::min(size-1, int(phase*size));
        const float fraction = float(phase*size-index);
        const auto at = [&](int f) {
            const auto& table = frames[level][f];
            return std::lerp(table[index], table[index+1], fraction);
        };
        return std::lerp(at(frame), at(frame+1), pos-frame);
    }
};
const WaveTables& tables() { static const WaveTables waves; return waves; }

float analogFilterCoefficient(float tone, float colour, float transient, double rate) {
    return float(std::min(.72, tau*(180.+(800.+5800.*tone)*(colour+.45*transient))/rate));
}

struct Voice {
    int channel = 0, key = 0, program = 0;
    bool keyed = false, releasing = false;
    std::uint64_t age = 0;
    double phase = 0, second = 0, sweep = 0, hz = 0;
    float amplitude = 0, envelope = 0, transient = 1, transientDecay = 1;
    float attackStep = 1, decayFactor = 0, releaseFactor = 0;
    float low = 0, pole = 0, lastNoise = 0;
    std::uint32_t seed = 1;
};

struct DrumVoice { const char* name; int note; };
constexpr std::array<DrumVoice,12> drumPads{{
    {"Kick",36}, {"Snare",38}, {"Clap",39}, {"Rim",37}, {"Closed hat",42}, {"Open hat",46},
    {"Low tom",41}, {"Mid tom",45}, {"High tom",50}, {"Cowbell",56}, {"Crash",49}, {"Ride",51}
}};

class Instrument final : public juce::AudioProcessor {
public:
    ostfstudio::PluginCcMap ccMap{*this};
    Instrument(Engine e, juce::String title)
        : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          engine(e), name(std::move(title)) {
        if (engine == Engine::Wavetable) (void)tables();
        addParameter(tone = new juce::AudioParameterFloat({"colour",1}, "Tone", 0.f, 1.f, .5f));
        addParameter(level = new juce::AudioParameterFloat({"gain",1}, "Output (dB)", -36.f, 6.f, -3.f));
        addParameter(editorProgram = new ostfstudio::EditorProgramParameter("midiProgram", "MIDI Program", program, 4));
    }
    const juce::String getName() const override { return name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.; }
    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || layout.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
    }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 4; }
    void chooseProgram(int preset) { editorProgram->choose(preset); }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int p) override { if (p >= 0 && p < 4) program.store(p); }
    const juce::String getProgramName(int p) override { return p >= 0 && p < 4 ? patch(p).name : ""; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& out) override {
        juce::XmlElement state("StudioInstrument");
        state.setAttribute("engine", int(engine));
        state.setAttribute("program", program.load());
        state.setAttribute("tone", double(tone->get()));
        state.setAttribute("output", double(level->get()));
        ccMap.save(state);
        copyXmlToBinary(state, out);
    }
    void setStateInformation(const void* data, int length) override {
        if (auto state = getXmlFromBinary(data,length); state && state->hasTagName("StudioInstrument")
                && state->getIntAttribute("engine",-1) == int(engine)) {
            ccMap.restore(*state);
            setCurrentProgram(state->getIntAttribute("program"));
            *tone = float(state->getDoubleAttribute("tone",.5));
            *level = float(state->getDoubleAttribute("output",-3));
        }
    }
    void prepareToPlay(double rate, int) override { sampleRate = std::max(1., rate); reset(); }
    void releaseResources() override { reset(); }
    void reset() override {
        voices.fill({}); channels.fill({});
        pendingPads.store(0); litPads.store(0);
    }
    void triggerPad(size_t index) { pendingPads.fetch_or(1u << index); }
    unsigned takePadActivity() { return litPads.exchange(0); }
    void processBlock(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals noDenormals;
        ccMap.process(midi);
        out.clear();
        if (engine == Engine::Drums && out.getNumSamples() > 0) {
            const auto hits = pendingPads.exchange(0);
            if (hits) for (size_t i=0; i<drumPads.size(); ++i)
                if (hits & (1u << i)) start(10, drumPads[i].note, .86f);
        }
        int from = 0;
        for (auto packet : midi) {
            const int next = std::clamp(packet.samplePosition, from, out.getNumSamples());
            render(out, from, next);
            handle(packet.getMessage());
            from = next;
        }
        render(out, from, out.getNumSamples());
        midi.clear();
    }
private:
    const Patch& patch(int p) const { return banks[int(engine)][p]; }
    struct Channel { double bend = 1; float volume = 1, expression = 1, pan = .5f; bool pedal = false; };
    Engine engine;
    juce::String name;
    std::atomic<int> program {0};
    ostfstudio::EditorProgramParameter* editorProgram{};
    juce::AudioParameterFloat *tone, *level;
    std::array<Voice, 32> voices {};
    std::array<Channel,16> channels {};
    std::atomic<unsigned> pendingPads{0}, litPads{0};
    double sampleRate = 44100;
    void start(int ch, int key, float velocity) {
        if (engine == Engine::Drums) {
            for (size_t i=0; i<drumPads.size(); ++i)
                if (drumPads[i].note == key) { litPads.fetch_or(1u << i); break; }
        }
        auto slot = std::find_if(voices.begin(), voices.end(), [](const auto& v){return !v.channel;});
        if (slot == voices.end()) slot = std::min_element(voices.begin(), voices.end(), [](const auto& a, const auto& b){
            return a.amplitude*a.envelope < b.amplitude*b.envelope;
        });
        if (engine == Engine::Drums && (key == 42 || key == 44))
            for (auto& v : voices) if (v.channel == ch && v.key == 46) v.releasing = true;
        auto& v = *slot;
        v = {};
        v.channel = ch; v.key = key; v.keyed = true; v.program = program.load();
        const auto& p = patch(v.program);
        v.hz = juce::MidiMessage::getMidiNoteInHertz(key);
        v.amplitude = velocity * std::sqrt(velocity);
        v.seed = 234523u + unsigned(key)*12347u;
        const bool drum = engine == Engine::Drums;
        const bool hat = key == 42 || key == 44 || key == 46;
        const float decay = drum && hat ? (key == 46 ? .48f : .075f) * p.motion : p.decay;
        v.attackStep = float(1/(p.attack*sampleRate));
        v.decayFactor = float(std::exp(-1./(decay*sampleRate)*(drum ? 5. : 1.)));
        v.releaseFactor = float(std::exp(-5./(p.release*sampleRate)));
        v.transientDecay = float(std::exp(-1./(sampleRate*(drum ? .026 : decay*.48))));
        if (drum) v.hz = p.colour * (key == 35 || key == 36 ? 52. : key == 38 || key == 40 ? 177.
                : isCymbal(key) ? (hat ? 3600. : 2200.) : 85.*std::exp2((key-41)/15.));
    }
    void handle(const juce::MidiMessage& m) {
        const int ch = m.getChannel();
        if (ch < 1 || ch > 16) return;
        auto& c = channels[size_t(ch-1)];
        if (m.isProgramChange()) setCurrentProgram(m.getProgramChangeNumber());
        else if (m.isNoteOn()) start(ch, m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff() && engine != Engine::Drums) {
            for (auto& v : voices) if (v.channel == ch && v.key == m.getNoteNumber()) {
                v.keyed = false; v.releasing = !c.pedal;
            }
        } else if (m.isPitchWheel()) c.bend = std::exp2((m.getPitchWheelValue()-8192)/(8192.*6));
        else if (m.isController()) {
            const int cc = m.getControllerNumber(), value = m.getControllerValue();
            if (cc == 7) c.volume = value/127.f;
            if (cc == 11) c.expression = value/127.f;
            if (cc == 10) c.pan = value/127.f;
            if (cc == 64) c.pedal = value >= 64;
            if (cc == 121) c = {};
            for (auto& v : voices) if (v.channel == ch) {
                if (cc == 120) v.channel = 0;
                if (cc == 123 || ((cc == 64 || cc == 121) && !c.pedal && !v.keyed)) v.releasing = true;
            }
        }
    }
    float percussion(Voice& v) const {
        v.seed = v.seed*1664525u+1013904223u;
        const float noise = (v.seed >> 8)*(2.f/16777216.f)-1.f;
        const float high = (noise-v.lastNoise)*.5f;
        v.lastNoise = noise;
        const float body = sine(v.phase);
        if (v.key == 35 || v.key == 36) return .92f*body + .14f*high*v.transient;
        if (isCymbal(v.key))
            return .73f*high + .17f*sine(v.phase)*sine(v.second);
        if (v.key == 39) {
            const double time = v.age / sampleRate;
            const float burst = time < .035 ? .25f + .75f*float(std::exp(-4.*std::fmod(time,.012)/.012)) : .55f;
            return noise*burst;
        }
        if (v.key == 38 || v.key == 40) return .68f*noise + .32f*body*v.transient;
        return .8f*body + .25f*noise*v.transient;
    }
    void render(juce::AudioBuffer<float>& out, int from, int end) {
        if (from >= end || !out.getNumChannels()) return;
        const float toneValue = tone->get(), gain = juce::Decibels::decibelsToGain(level->get())*.29f;
        for (auto& v : voices) {
            if (!v.channel) continue;
            const auto& c = channels[size_t(v.channel-1)];
            const auto& p = patch(v.program);
            const double step = std::min(.43, v.hz*c.bend/sampleRate);
            const int mip = std::clamp(int(std::floor(std::log2(.48/step))),0,WaveTables::levels-1);
            const float stereo = out.getNumChannels() == 1 ? 1.f : std::cos(c.pan*float(tau/4));
            const float right = std::sin(c.pan*float(tau/4));
            const float amplitude = gain*c.volume*c.expression*v.amplitude;
            for (int i = from; i < end; ++i) {
                if (v.releasing) v.envelope *= v.releaseFactor;
                else if (v.age*v.attackStep < 1.f) v.envelope = std::min(1.f,v.envelope+v.attackStep);
                else v.envelope = p.sustain+(v.envelope-p.sustain)*v.decayFactor;
                if ((v.releasing || v.age*v.attackStep >= 1.f) && v.envelope < .00002f) { v.channel=0; break; }
                float value = 0;
                double increment = step, secondStep = step;
                switch (engine) {
                    case Engine::FM: {
                        secondStep = std::min(.47, step*p.motion);
                        const float index = (p.colour*(.18f+v.transient*2.f)*(.25f+toneValue))
                            * float(std::min(1., .18/std::max(step,secondStep)));
                        value = sine(v.phase + sine(v.second)*index/tau);
                        break;
                    }
                    case Engine::Analog: {
                        secondStep = step*(1. + p.motion*.009);
                        const float source = .55f*saw(v.phase,step) + .29f*saw(v.second,secondStep) + .22f*sine(v.phase);
                        const float cutoff = analogFilterCoefficient(toneValue, p.colour, v.transient, sampleRate);
                        v.low += cutoff*(source-v.low-.28f*v.pole);
                        v.pole += cutoff*(v.low-v.pole);
                        value = v.pole;
                        break;
                    }
                    case Engine::Wavetable: {
                        secondStep = step*1.003;
                        const float morph = p.colour + (toneValue-.5f)*.7f + .19f*sine(v.sweep);
                        value = .65f*tables().read(mip,v.phase,morph) + .35f*tables().read(mip,v.second,morph);
                        v.sweep = wrap(v.sweep+p.motion/sampleRate);
                        break;
                    }
                    case Engine::Drums:
                        value = percussion(v);
                        v.low += (.16f+.82f*toneValue)*(value-v.low);
                        value = v.low;
                        increment = std::min(.48,step*(1.+3.5*v.transient)); secondStep = increment*1.41;
                        break;
                }
                value *= amplitude*v.envelope;
                out.addSample(0,i,value*stereo);
                if (out.getNumChannels() > 1) out.addSample(1,i,value*right);
                v.phase=wrap(v.phase+increment); v.second=wrap(v.second+secondStep);
                v.transient *= v.transientDecay;
                ++v.age;
            }
        }
        // Leave ordinary playing linear and round peaks from dense chords.
        for (int ch = 0; ch < out.getNumChannels(); ++ch) {
            auto* samples = out.getWritePointer(ch);
            for (int i = from; i < end; ++i) {
                const float peak = std::abs(samples[i]);
                if (peak > .85f) samples[i] = std::copysign(.85f + .15f*std::tanh((peak-.85f)/.15f), samples[i]);
            }
        }
    }
};

class SynthDisplay final : public juce::Component {
public:
    explicit SynthDisplay(Engine model) : engine(model) {
        setComponentID("synthesis-display");
        setInterceptsMouseClicks(false,false);
        setAccessible(false);
    }
    void update(int program, float value) {
        if (program == selected && value == tone) return;
        selected = program;
        tone = value;
        repaint();
    }
    void paint(juce::Graphics& g) override {
        using namespace hardware;
        const auto frame = getLocalBounds().toFloat();
        const auto accent = phosphor(engine);
        enamel(g,frame,Colour(0xff060909),Colour(0xff556263),6);
        auto glass = frame.reduced(3);
        enamel(g,glass,accent.interpolatedWith(juce::Colours::black,.90f),
              accent.interpolatedWith(juce::Colours::black,.83f),4);
        auto content = glass.reduced(13,8);
        const auto header = content.removeFromTop(21);
        const auto footer = content.removeFromBottom(17);
        const auto& patch = banks[int(engine)][selected];
        const auto title = engine == Engine::FM ? "PHASE MODULATION"
                         : engine == Engine::Analog ? "LOW-PASS FILTER" : "WAVETABLE";
        legend(g,title,header,accent,12);
        legend(g,engine == Engine::FM ? juce::String(patch.motion,2) + " : 1"
               : engine == Engine::Analog ? juce::String("44.1 kHz") : juce::String("3 FRAMES"),
               header,accent,11,juce::Justification::centredRight);
        const auto plot=content.reduced(2,3);
        g.setColour(accent.withAlpha(.12f));
        for (int i=0;i<=8;++i) g.drawVerticalLine(int(plot.getX()+plot.getWidth()*i/8),plot.getY(),plot.getBottom());
        for (int i=0;i<=4;++i) g.drawHorizontalLine(int(plot.getY()+plot.getHeight()*i/4),plot.getX(),plot.getRight());
        auto trace = [&](auto sample, Colour colour, float weight) {
            juce::Path path;
            constexpr int points=240;
            for (int i=0;i<=points;++i) {
                const auto pt=sample(float(i)/points);
                if (i==0) path.startNewSubPath(pt); else path.lineTo(pt);
            }
            g.setColour(colour);
            g.strokePath(path,juce::PathStrokeType(weight,juce::PathStrokeType::curved));
        };
        if (engine == Engine::Wavetable) {
            const auto position=std::clamp(patch.colour+(tone-.5f)*.7f,0.f,1.f);
            auto wave=[&](float z, Colour colour, float width) {
                trace([&](float t) { return juce::Point<float>(
                    plot.getX()+t*plot.getWidth()*.78f+z*plot.getWidth()*.20f,
                    plot.getY()+plot.getHeight()*(.70f-.45f*z-.22f*tables().read(5,wrap(t),z)));
                },colour,width);
            };
            for (int i=10;i>=0;--i) wave(i*.1f,accent.withAlpha(.25f+.25f*(1.f-i*.1f)),1);
            wave(position,accent.brighter(.35f),2.6f);
            legend(g,"FRAME POSITION",footer,accent,10);
            legend(g,juce::String(juce::roundToInt(position*100))+"%",footer,accent,10,juce::Justification::centredRight);
        } else if (engine == Engine::Analog) {
            const double c=analogFilterCoefficient(tone,patch.colour,1.f,44100.);
            trace([&](float t) {
                const auto z=std::polar(1.,-tau*40.*std::pow(400.,t)/44100.);
                const auto pole=1.-(1.-c)*z;
                const auto magnitude=1.28*c*c/std::abs(pole*pole+.28*c*c*z);
                const float db=juce::Decibels::gainToDecibels(float(magnitude),-48.f);
                return juce::Point<float>(plot.getX()+t*plot.getWidth(),
                    plot.getY()+plot.getHeight()*(.08f+.83f*std::clamp(-db/48.f,0.f,1.f)));
            },accent,2.6f);
            legend(g,"40 Hz",footer,accent,10);
            legend(g,"16 kHz",footer,accent,10,juce::Justification::centredRight);
        } else {
            const float index=patch.colour*2.18f*(.25f+tone);
            trace([&](float t) { return juce::Point<float>(plot.getX()+t*plot.getWidth(),
                plot.getCentreY() - plot.getHeight()*.36f*sine(2*t*patch.motion)); },accent.withAlpha(.33f),1.2f);
            trace([&](float t) { return juce::Point<float>(plot.getX()+t*plot.getWidth(),
                plot.getCentreY() - plot.getHeight()*.40f*sine(2*t+sine(2*t*patch.motion)*index/tau)); },accent,2.6f);
            legend(g,"MODULATOR / CARRIER",footer,accent,10);
            legend(g,"NOTE ON",footer,accent,10,juce::Justification::centredRight);
        }
    }
    static juce::Colour phosphor(Engine model) {
        if (model==Engine::FM) return juce::Colour(0xff84e8de);
        return model==Engine::Analog ? juce::Colour(0xffedbf76) : juce::Colour(0xffbaafff);
    }
private:
    Engine engine;
    int selected = 0;
    float tone = .5f;
};

class VoicePad final : public juce::TextButton {
public:
    size_t index = 0;
    bool playing = false;
    void paintButton(juce::Graphics& g, bool hovered, bool down) override {
        using namespace hardware;
        constexpr juce::uint32 colours[]{0xffdc7761,0xffe7a95e,0xffdec97f,0xffded9bb};
        const auto colour=Colour(colours[index/3]);
        auto r=getLocalBounds().toFloat().reduced(2);
        enamel(g,r,Colour(0xff17191a),Colour(0xff080a0b),4);
        auto cap=r.reduced(2).withTrimmedBottom(down?1.f:4.f);
        enamel(g,cap,colour.brighter(hovered?.22f:.06f),colour.darker(.15f),3);
        auto face=cap.reduced(4,2);
        auto id=face.removeFromTop(16);
        legend(g,juce::String(drumPads[index].note),id,Colour(0xff493c36),11);
        g.setColour(playing || down ? Colour(0xfffff1ce) : Colour(0xff6a5546));
        g.fillEllipse(id.getRight()-8,id.getY()+4,6,6);
        legend(g,getButtonText(),face,Colour(0xff282522),12,juce::Justification::centred);
        if (hasKeyboardFocus(false)) {
            g.setColour(juce::Colours::white); g.drawRoundedRectangle(r.reduced(1),4,2);
        }
    }
};

class InstrumentEditor final : public ostfstudio::StudioPluginEditor, private juce::Timer {
public:
    InstrumentEditor(Instrument& instrument, Engine model)
        : StudioPluginEditor(instrument), processor(instrument), engine(model), display(model), ccButton(instrument.ccMap) {
        addAndMakeVisible(ccButton);
        for (int i=0; i<processor.getNumPrograms(); ++i)
            presets.addItem("PC " + juce::String(i) + "   " + processor.getProgramName(i), i+1);
        presets.setTitle("Factory preset");
        presets.onChange = [this] {
            processor.chooseProgram(presets.getSelectedId()-1);
            if (engine != Engine::Drums) updateDisplay();
        };
        addAndMakeVisible(presets);
        for (size_t i=0; i<controls.size(); ++i) {
            auto& param = *static_cast<juce::RangedAudioParameter*>(processor.getParameters()[int(i)]);
            auto& control = controls[i];
            labels[i].setText(param.getName(32),juce::dontSendNotification);
            labels[i].setJustificationType(juce::Justification::centred);
            addAndMakeVisible(labels[i]);
            control.setTitle(param.getName(32));
            control.setSliderStyle(i == 0 ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearVertical);
            control.setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,19);
            control.setNumDecimalPlacesToDisplay(2);
            addAndMakeVisible(control);
            attachments[i] = std::make_unique<juce::SliderParameterAttachment>(param,control);
        }
        if (engine == Engine::Drums) {
            for (size_t i=0;i<pads.size();++i) {
                auto& pad=pads[i];
                pad.index=i; pad.setButtonText(drumPads[i].name);
                pad.setTooltip("Play " + juce::String(drumPads[i].name) + " / MIDI " + juce::String(drumPads[i].note));
                pad.setTitle(pad.getTooltip());
                pad.setComponentID("drum-voice-" + juce::String(drumPads[i].note));
                pad.setTriggeredOnMouseDown(true);
                pad.onClick=[this,i] { processor.triggerPad(i); };
                addAndMakeVisible(pad);
            }
            controls[0].getProperties().set("consoleHardware",true);
            setResizable(true,false);
            setResizeLimits(660,265,1080,500);
            setSize(760,305);
        } else {
            addAndMakeVisible(display);
            controls[0].getProperties().set("consoleHardware",true);
            controls[0].onValueChange = [this] { updateDisplay(); };
            setResizable(true,false);
            setResizeLimits(560,235,940,430);
            setSize(698,280);
        }
        timerCallback(); startTimerHz(8);
    }
    void paint(juce::Graphics& g) override {
        if (engine==Engine::Drums) {
            using namespace hardware;
            const auto r=getLocalBounds().toFloat();
            enamel(g,r,Colour(0xff494947),Colour(0xff282b2b),6);
            wordmark(g,22,17,Colour(0xffe3c9a5));
            legend(g,"Drum Machine",{20,26,r.getWidth()-330,38},Colour(0xfffcdfb8),29);
            auto kit=presets.getBounds().toFloat();
            legend(g,"KIT",kit.translated(0,-19).withHeight(17),Colour(0xffe4c298),11);
            g.setColour(Colour(0xffed9562)); g.fillRect(17,68,getWidth()-34,3);
            auto keys=pads.front().getBounds().toFloat();
            legend(g,"VOICE TRIGGERS",{keys.getX()+2,75,200,22},Colour(0xffead0aa),12);
            for (float x : {8.f,r.getRight()-8}) for (float y : {9.f,r.getBottom()-9}) screw(g,x,y);
            return;
        }
        using namespace hardware;
        const auto chassis=getLocalBounds().toFloat();
        const auto accent=SynthDisplay::phosphor(engine);
        const auto metal=engine==Engine::Analog ? Colour(0xff4d4942) :
                         engine==Engine::FM ? Colour(0xff38444c) : Colour(0xff43445a);
        enamel(g,chassis,metal,Colour(face.background),7);
        for (float x : {0.f,chassis.getRight()-12}) {
            Rect cheek(x,0,12,chassis.getHeight());
            const bool wood=engine==Engine::Analog;
            enamel(g,cheek,wood ? Colour(0xffa5754c) : Colour(0xff52585c),
                   wood ? Colour(0xff654331) : Colour(0xff2a3035),3);
            if (wood) {
                g.setColour(Colour(0xff452e21).withAlpha(.50f));
                for (int k=2;k<12;k+=3) g.drawLine(x+k,3,x+k-1,cheek.getBottom()-3,1);
            }
            screw(g,x+6,10); screw(g,x+6,chassis.getBottom()-10);
        }
        wordmark(g,28,21,Colour(face.accent));
        g.setColour(Colour(0xfff0f2eb));
        g.setFont(juce::FontOptions(30.f,juce::Font::bold));
        g.drawText(processor.getName().fromLastOccurrenceOf("OSTF ",false,true),
                   27,30,getWidth()-325,39,juce::Justification::centredLeft);
        const auto preset=presets.getBounds().toFloat();
        legend(g,"PATCH",preset.withY(preset.getY()-19).withHeight(17),accent,11);
        const auto body=surface();
        enamel(g,body,metal.darker(.28f),metal.darker(.55f),5);
        g.setColour(accent.withAlpha(.80f));
        g.fillRect(body.withHeight(2));
        const auto knobs=controlBank();
        g.setColour(Colour(0xff0e1519).withAlpha(.52f));
        g.fillRoundedRectangle(knobs,3);
    }
    void resized() override {
        if (engine!=Engine::Drums) {
            auto right=getLocalBounds().reduced(25,0).withHeight(70);
            ccButton.setBounds(right.removeFromRight(76).withY(31).withHeight(28));
            right.removeFromRight(8);
            presets.setBounds(right.removeFromRight(178).withY(31).withHeight(28));
            const auto bank=controlBank();
            display.setBounds(surface().reduced(10).withRight(bank.getX()-8).toNearestInt());
            auto group=bank.toNearestInt().reduced(5,8);
            const int half=group.getWidth()/2;
            for (size_t i=0;i<controls.size();++i) {
                auto cell=group.removeFromLeft(half);
                labels[i].setBounds(cell.removeFromTop(23));
                controls[i].setBounds(cell.reduced(4,2));
            }
            return;
        }
        auto top=getLocalBounds().reduced(18,0).withHeight(68);
        ccButton.setBounds(top.removeFromRight(76).withY(29).withHeight(28));
        top.removeFromRight(6);
        presets.setBounds(top.removeFromRight(164).withY(29).withHeight(28));
        auto area=getLocalBounds().reduced(17,10).withTrimmedTop(88);
        auto bank=area.removeFromLeft(151);
        for (size_t i=0;i<controls.size();++i) {
            auto cell=bank.removeFromLeft(75).reduced(2);
            labels[i].setBounds(cell.removeFromTop(24));
            controls[i].setBounds(cell);
        }
        area.removeFromLeft(8);
        for (int i=0;i<int(pads.size());++i) {
            const auto x=area.getX()+area.getWidth()*(i%6)/6;
            const auto right=area.getX()+area.getWidth()*(i%6+1)/6;
            pads[size_t(i)].setBounds(x,area.getY()+area.getHeight()*(i/6)/2,right-x,area.getHeight()/2);
        }
    }
private:
    hardware::Rect surface() const { return getLocalBounds().toFloat().reduced(19,0).withTrimmedTop(79).withTrimmedBottom(13); }
    hardware::Rect controlBank() const {
        auto body=surface().reduced(10);
        return body.removeFromRight(std::clamp(body.getWidth()*.30f,170.f,245.f));
    }
    void updateDisplay() { display.update(processor.getCurrentProgram(),float(controls[0].getValue())); }
    void timerCallback() override {
        presets.setSelectedId(processor.getCurrentProgram()+1,juce::dontSendNotification);
        if (engine!=Engine::Drums) { updateDisplay(); return; }
        const auto hits=processor.takePadActivity();
        for (size_t i=0;i<pads.size();++i) {
            const bool lit=(hits & (1u<<i)) != 0;
            if (pads[i].playing!=lit) { pads[i].playing=lit; pads[i].repaint(); }
        }
    }
    std::array<VoicePad,drumPads.size()> pads;
    Instrument& processor;
    Engine engine;
    SynthDisplay display;
    ostfstudio::PluginCcButton ccButton;
    juce::ComboBox presets;
    std::array<juce::Slider,2> controls;
    std::array<juce::Label,2> labels;
    std::array<std::unique_ptr<juce::SliderParameterAttachment>,2> attachments;
};
juce::AudioProcessorEditor* Instrument::createEditor() { return new InstrumentEditor(*this,engine); }
}
juce::AudioProcessor* makeStudioInstrument(Engine engine, const juce::String& name) {
    return new Instrument(engine, name);
}
}
