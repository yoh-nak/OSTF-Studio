#include "../PluginCcMap.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../StudioPluginEditor.h"
#include "CompressorListen.h"
#include "../HardwarePanel.h"
#include <array>
#include <cmath>
#include <complex>

juce::AudioProcessor* makeMixingEffect(const char* type, const char* name);

namespace {
enum class Kind { Reverb, Chorus, EQ, Compressor, Limiter, Phaser, Flanger, Distortion, Amp };
struct Control { const char* name; float low, high, initial; };
struct Design { Kind kind; const char* type; std::array<Control, 3> controls; };
constexpr Design designs[] {
    {Kind::Reverb, "Reverb", {{{"Room size %", 0, 100, 65}, {"Damping %", 0, 100, 50}, {"Wet %", 0, 100, 100}}}},
    {Kind::Chorus, "Chorus", {{{"Rate Hz", 0.05f, 5, 0.75f}, {"Depth %", 0, 100, 36}, {"Wet %", 0, 100, 30}}}},
    {Kind::EQ, "EQ", {{{"Low shelf dB", -12, 12, -1.5f}, {"Mid 1 kHz dB", -12, 12, 0}, {"High shelf dB", -12, 12, 1.5f}}}},
    {Kind::Compressor, "Compressor", {{{"Threshold dB", -48, 0, -18}, {"Ratio", 1, 16, 3}, {"Release ms", 20, 600, 140}}}},
    {Kind::Limiter, "Limiter", {{{"Ceiling dB", -18, 0, -1.2f}, {"Input gain dB", 0, 18, 0}, {"Release ms", 20, 500, 90}}}},
    {Kind::Phaser, "Phaser", {{{"Rate Hz", 0.05f, 4, 0.35f}, {"Depth %", 0, 100, 64}, {"Wet %", 0, 100, 30}}}},
    {Kind::Flanger, "Flanger", {{{"Rate Hz", 0.05f, 4, 0.22f}, {"Depth %", 0, 100, 48}, {"Wet %", 0, 100, 28}}}},
    {Kind::Distortion, "Distortion", {{{"Drive dB", 0, 36, 12}, {"Tone Hz", 500, 12000, 4500}, {"Wet %", 0, 100, 32}}}},
    {Kind::Amp, "Amp", {{{"Preamp dB", 0, 36, 16}, {"Cabinet tone Hz", 1200, 7000, 3500}, {"Wet %", 0, 100, 65}}}},
};

auto eqCoefficients(double rate,float low,float mid,float treble) {
    using Coeff=juce::dsp::IIR::ArrayCoefficients<float>;
    const auto gain=[](float db){return juce::Decibels::decibelsToGain(db);};
    const auto high=float(std::min(6000.,rate*.4));
    return std::array{Coeff::makeLowShelf(rate,std::min(180.f,high),.707f,gain(low)),
                      Coeff::makePeakFilter(rate,std::min(1000.f,high),.8f,gain(mid)),
                      Coeff::makeHighShelf(rate,high,.707f,gain(treble))};
}

// Audio publishes the loudest sample since the previous display refresh.
struct PeakMeter {
    std::atomic<float> peaks[2]{};
    std::atomic<bool> observing{false};
    void measure(const juce::AudioBuffer<float>& audio) {
        if (!observing.load(std::memory_order_relaxed)) return;
        for (int ch = 0; ch < audio.getNumChannels(); ++ch) {
            const float block = audio.getMagnitude(ch, 0, audio.getNumSamples());
            auto previous = peaks[ch].load(std::memory_order_relaxed);
            while (block > previous && !peaks[ch].compare_exchange_weak(previous, block, std::memory_order_relaxed)) {}
        }
    }
};

class RackEditor final : public ostfstudio::StudioPluginEditor, private juce::Timer {
public:
    RackEditor(juce::AudioProcessor& processor, const std::array<juce::AudioParameterFloat*, 3>& params,
               Kind kind, PeakMeter& peaks, ostfstudio::CompressorListen* measurement,ostfstudio::PluginCcMap& map)
        : StudioPluginEditor(processor), title(processor.getName()), equalizer(kind==Kind::EQ), meter(peaks), listen(measurement), threshold(params[0]), ratio(params[1]),ccButton(map) {
        addAndMakeVisible(ccButton);
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            auto& slider = sliders[i];
            const auto name = params[i]->getName(64);
            const bool fader = name == "Wet %" || name.endsWith(" dB");
            slider.getProperties().set("consoleHardware",true);
            slider.setName(name);
            slider.setTitle(name);
            if (equalizer) slider.onValueChange=[this]{repaint(response);};
            slider.setSliderStyle(fader ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 21);
            labels[i].setText(name, juce::dontSendNotification);
            labels[i].setJustificationType(juce::Justification::centred);
            labels[i].setInterceptsMouseClicks(false, false);
            addAndMakeVisible(labels[i]);
            addAndMakeVisible(slider);
            bindings[i] = std::make_unique<juce::SliderParameterAttachment>(*params[i], slider);
        }
        if (listen) {
            addAndMakeVisible(learn);
            addAndMakeVisible(apply);
            addAndMakeVisible(advice);
            learn.onClick = [this] { listen->state.store(ostfstudio::CompressorListen::requested); timerCallback(); };
            apply.onClick = [this] {
                if (listen->state.load() != ostfstudio::CompressorListen::ready || ratio->get() <= 1.0f) return;
                threshold->beginChangeGesture();
                threshold->setValueNotifyingHost(threshold->convertTo0to1(listen->threshold(ratio->get())));
                threshold->endChangeGesture();
                listen->state.store(ostfstudio::CompressorListen::idle);
                timerCallback();
            };
            timerCallback();
        }
        for (auto& peak : meter.peaks) peak.store(0.f);
        meter.observing.store(true);
        startTimerHz(24);
        setSize(584, equalizer ? 302 : listen ? 264 : 228);
    }

    ~RackEditor() override { meter.observing.store(false); }

    void resized() override {
        ccButton.setBounds(getWidth()-96,12,78,27);
        auto panel = getLocalBounds().reduced(18, 12).withTrimmedTop(43);
        if (listen) {
            auto row = panel.removeFromBottom(40).reduced(3, 5);
            learn.setBounds(row.removeFromLeft(110));
            apply.setBounds(row.removeFromRight(70));
            advice.setBounds(row);
        }
        meterBounds = panel.removeFromLeft(115).reduced(4, 8);
        if (equalizer) response=panel.removeFromTop(74).reduced(5,1);
        const int width = panel.getWidth() / static_cast<int>(sliders.size());
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            auto bay = panel.removeFromLeft(width).reduced(8, 5);
            labels[i].setBounds(bay.removeFromTop(23));
            sliders[i].setBounds(bay.reduced(3, 3));
        }
    }
    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat();
        ostfstudio::hardware::rackFace(g, bounds, juce::Colour(face.panel));
        auto meterArea = meterBounds.toFloat();
        ostfstudio::hardware::enamel(g, meterArea, juce::Colour(0xff10181a), juce::Colour(0xff1c2629), 4);
        auto inside = meterArea.reduced(7, 5);
        ostfstudio::hardware::legend(g, "OUTPUT PEAK", inside.removeFromTop(18), juce::Colour(0xffc0d3c9), 11);
        inside.removeFromTop(4);
        auto caption = inside.removeFromBottom(16);
        const bool stereo = getAudioProcessor()->getMainBusNumOutputChannels() > 1;
        const int channels = stereo ? 2 : 1;
        for (int ch = 0; ch < channels; ++ch) {
            const float x = inside.getX()+6.f+float(ch)*19;
            ostfstudio::hardware::legend(g, stereo ? (ch ? "R" : "L") : "M", {x,caption.getY(),14,16}, juce::Colour(0xffc0d3c9), 10);
            const auto db=std::max(displayDb[ch], juce::Decibels::gainToDecibels(meter.peaks[ch].load(std::memory_order_relaxed),-60.f));
            for (int step=0; step<20; ++step) {
                const auto led = step>=19 ? juce::Colour(0xfff57862) : step>=16 ? juce::Colour(0xfff2c36f) : juce::Colour(0xff73d6aa);
                g.setColour(db > -60.f+3.f*step ? led : led.withAlpha(.12f));
                g.fillRect(x, inside.getBottom()-(step+1)*inside.getHeight()/20, 12.f, inside.getHeight()/20-1.f);
            }
        }
        for (int db : {0,-12,-24,-36,-48,-60}) {
            const float y = inside.getY() - float(db)/60*inside.getHeight();
            ostfstudio::hardware::legend(g, juce::String(db), {inside.getX()+48,y-6,37,12}, juce::Colour(0xffbcc8c6), 10);
        }
        g.setColour(juce::Colour(face.accent));
        g.fillRect(20, 14, 3, 20);
        g.setFont(juce::FontOptions(22.f, juce::Font::bold));
        g.setColour(juce::Colour(0xfff3f1e9));
        g.drawText(title, 32, 4, getWidth()-144, 40, juce::Justification::centredLeft);
        if (equalizer) drawResponse(g);
        for (std::size_t i = 1; i < sliders.size(); ++i) {
            g.setColour(juce::Colours::white.withAlpha(.13f));
            const int x = (sliders[i-1].getRight() + sliders[i].getX()) / 2;
            g.drawVerticalLine(x, float(labels[0].getY()), bounds.getBottom()-24.f);
        }
    }
private:
    void drawResponse(juce::Graphics& g) const {
        using namespace ostfstudio::hardware;
        auto r=response.toFloat();
        enamel(g,r,Colour(0xff10181a),Colour(0xff1c2629),4);
        r=r.reduced(7,4);
        auto titleRow=r.removeFromTop(14);
        legend(g,"EQ RESPONSE",titleRow,Colour(0xffbfd1c6),10);
        legend(g,"+/-18 dB",titleRow,Colour(0xffbfd1c6),10,juce::Justification::centredRight);
        auto axis=r.removeFromBottom(13);
        const double hostRate=getAudioProcessor()->getSampleRate();
        const double rate=hostRate>=1000 ? hostRate : 44100.;
        const double maxHz=std::min(20000.,rate*.48);
        const auto coeffs=eqCoefficients(rate,float(sliders[0].getValue()),float(sliders[1].getValue()),float(sliders[2].getValue()));
        g.setColour(Colour(0xff495854));
        g.drawHorizontalLine(juce::roundToInt(r.getCentreY()),r.getX(),r.getRight());
        for (const auto hz : {100,1000,10000}) if (hz<maxHz) {
            const float x=r.getX()+r.getWidth()*float(std::log(hz/20.)/std::log(maxHz/20.));
            g.setColour(Colour(0xff394744)); g.drawVerticalLine(juce::roundToInt(x),r.getY(),r.getBottom());
            legend(g,hz<1000?"100":hz==1000?"1k":"10k",{x-14,axis.getY(),28,13},Colour(0xffbccac5),10,juce::Justification::centred);
        }
        juce::Path curve;
        for (int i=0;i<=180;++i) {
            const double fraction=i/180.;
            const auto hz=20.*std::pow(maxHz/20.,fraction);
            const auto z=std::polar(1.,-juce::MathConstants<double>::twoPi*hz/rate);
            double mag=1.;
            for (const auto& c:coeffs)
                mag*=std::abs((double(c[0])+double(c[1])*z+double(c[2])*z*z)/(double(c[3])+double(c[4])*z+double(c[5])*z*z));
            const float x=r.getX()+r.getWidth()*float(fraction);
            const float y=r.getCentreY()-r.getHeight()*float(std::clamp(20.*std::log10(mag),-18.,18.)/36.);
            if (i==0) curve.startNewSubPath(x,y); else curve.lineTo(x,y);
        }
        g.setColour(Colour(0xff94dfc5)); g.strokePath(curve,juce::PathStrokeType(1.8f));
    }
    void timerCallback() override {
        bool changed = false;
        for (int ch=0; ch<2; ++ch) {
            const auto db = juce::Decibels::gainToDecibels(meter.peaks[ch].exchange(0.f), -60.f);
            const auto next = std::max(db, std::max(-60.f, displayDb[ch]-1.f));
            changed |= next != displayDb[ch];
            displayDb[ch] = next;
        }
        if (changed) repaint(meterBounds);
        if (!listen) return;
        using Meter = ostfstudio::CompressorListen;
        const auto state = listen->state.load();
        const bool busy = state == Meter::requested || state == Meter::listening;
        learn.setEnabled(!busy);
        const bool usable = state == Meter::ready && ratio->get() > 1.0f;
        apply.setEnabled(usable);
        const juce::String text = busy ? "Listening to input..." : state == Meter::noSignal ? "No input detected"
            : usable ? juce::String(listen->threshold(ratio->get()), 1) + " dB threshold"
            : state == Meter::ready ? "Choose a ratio above 1:1" : "";
        advice.setText(text, juce::dontSendNotification);
    }
    const juce::String title;
    const bool equalizer;
    juce::Rectangle<int> response;
    PeakMeter& meter;
    std::array<float,2> displayDb{-60.f,-60.f};
    juce::Rectangle<int> meterBounds;
    ostfstudio::CompressorListen* listen;
    juce::AudioParameterFloat *threshold, *ratio;
    juce::TextButton learn{"Listen (3 s)"}, apply{"Apply"};
    juce::Label advice;
    ostfstudio::PluginCcButton ccButton;
    std::array<juce::Slider, 3> sliders;
    std::array<juce::Label, 3> labels;
    std::array<std::unique_ptr<juce::SliderParameterAttachment>, 3> bindings;
};

class StudioEffect final : public juce::AudioProcessor {
public:
    ostfstudio::PluginCcMap ccMap{*this};
    StudioEffect(const Design& design, const char* name)
        : AudioProcessor([&] {
              auto io = BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true);
              if (design.kind == Kind::Compressor) io = io.withInput("Sidechain", juce::AudioChannelSet::stereo(), false);
              return io.withOutput("Output", juce::AudioChannelSet::stereo(), true);
          }()),
          design_(design), name_(name) {
        for (int i = 0; i < 3; ++i) {
            const auto& c = design.controls[i];
            params_[i] = new juce::AudioParameterFloat(juce::ParameterID{"control" + juce::String(i + 1), 1},
                                                       c.name, c.low, c.high, c.initial);
            addParameter(params_[i]);
        }
    }
    const juce::String getName() const override { return name_; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return new RackEditor(*this, params_, design_.kind, meter_, design_.kind == Kind::Compressor ? &listen_ : nullptr,ccMap); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    double getTailLengthSeconds() const override { return design_.kind == Kind::Reverb ? 5.0 : 0.2; }
    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        if (layout.inputBuses.size() > 1 && !layout.inputBuses[1].isDisabled()
            && layout.inputBuses[1] != juce::AudioChannelSet::mono() && layout.inputBuses[1] != juce::AudioChannelSet::stereo()) return false;
        const auto input = layout.getMainInputChannelSet();
        return input == layout.getMainOutputChannelSet()
            && (input == juce::AudioChannelSet::stereo() || input == juce::AudioChannelSet::mono());
    }
    void getStateInformation(juce::MemoryBlock& destination) override {
        juce::XmlElement xml(design_.type);
        for (auto* p : params_) xml.setAttribute(p->paramID, p->convertTo0to1(p->get()));
        ccMap.save(xml);
        copyXmlToBinary(xml, destination);
    }
    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(design_.type)) {
            ccMap.restore(*xml);
            for (auto* p : params_) {
                const auto value = xml->getDoubleAttribute(p->paramID, p->convertTo0to1(p->get()));
                if (std::isfinite(value)) p->setValueNotifyingHost(static_cast<float>(std::clamp(value, 0.0, 1.0)));
            }
        }
    }
    void prepareToPlay(double rate, int block) override {
        rate_ = rate;
        const juce::dsp::ProcessSpec spec{rate, static_cast<juce::uint32>(std::max(1, block)),
                                         static_cast<juce::uint32>(getTotalNumOutputChannels())};
        if (design_.kind == Kind::Reverb) reverb_.setSampleRate(rate);
        if (design_.kind == Kind::Chorus || design_.kind == Kind::Flanger) {
            chorus_.prepare(spec);
            chorus_.setCentreDelay(design_.kind == Kind::Flanger ? 2.2f : 14.0f);
            chorus_.setFeedback(design_.kind == Kind::Flanger ? 0.52f : 0.08f);
        }
        if (design_.kind == Kind::Phaser) phaser_.prepare(spec);
        if (design_.kind == Kind::EQ)
            for (auto& channel : filters_) for (auto& filter : channel) {
                *filter.coefficients = std::array<float, 6>{1, 0, 0, 1, 0, 0};
                filter.prepare(spec);
            }
        reset();
    }
    void releaseResources() override {}
    void reset() override {
        reverb_.reset();
        if (design_.kind == Kind::Chorus || design_.kind == Kind::Flanger) chorus_.reset();
        if (design_.kind == Kind::Phaser) phaser_.reset();
        for (auto& channel : filters_) for (auto& filter : channel) filter.reset();
        cabinet_ = {};
        dc_ = {};
        reduction_ = 1.0f;
    }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override {
        ccMap.process(midi); midi.clear();
        auto audio = getBusBuffer(buffer, false, 0);
        juce::ScopedNoDenormals noDenormals;
        if (audio.getNumChannels() < 1 || audio.getNumSamples() == 0) return;
        const float a = *params_[0], b = *params_[1], c = *params_[2];
        juce::dsp::AudioBlock<float> block(audio);
        juce::dsp::ProcessContextReplacing<float> context(block);
        switch (design_.kind) {
            case Kind::Reverb: {
                juce::Reverb::Parameters p;
                p.roomSize = a * 0.01f; p.damping = b * 0.01f;
                // JUCE internally scales wet by three and dry by two.
                p.wetLevel = c / 300.0f; p.dryLevel = (1.0f - c * 0.01f) * 0.5f;
                reverb_.setParameters(p);
                if (audio.getNumChannels() == 1) reverb_.processMono(audio.getWritePointer(0), audio.getNumSamples());
                else reverb_.processStereo(audio.getWritePointer(0), audio.getWritePointer(1), audio.getNumSamples());
                break;
            }
            case Kind::Chorus: case Kind::Flanger:
                chorus_.setRate(a); chorus_.setDepth(b * 0.01f); chorus_.setMix(c * 0.01f); chorus_.process(context); break;
            case Kind::Phaser:
                phaser_.setRate(a); phaser_.setDepth(b * 0.01f); phaser_.setFeedback(0.33f);
                phaser_.setMix(c * 0.01f); phaser_.process(context); break;
            case Kind::EQ: {
                const auto coefficients=eqCoefficients(rate_,a,b,c);
                for (int ch = 0; ch < audio.getNumChannels(); ++ch)
                    for (int band = 0; band < 3; ++band) {
                        auto& filter = filters_[ch][band];
                        *filter.coefficients = coefficients[band];
                        auto* data = audio.getWritePointer(ch);
                        for (int i = 0; i < audio.getNumSamples(); ++i) data[i] = filter.processSample(data[i]);
                    }
                break;
            }
            case Kind::Compressor: case Kind::Limiter: {
                const bool limit = design_.kind == Kind::Limiter;
                if (!limit) listen_.beginBlock(rate_);
                bool measuring = !limit && listen_.state.load() == ostfstudio::CompressorListen::listening;
                const float threshold = juce::Decibels::decibelsToGain(a);
                const float input = limit ? juce::Decibels::decibelsToGain(b) : 1.0f;
                const float attack = limit ? 0.0f : static_cast<float>(std::exp(-1.0 / (rate_ * 0.008)));
                const float release = static_cast<float>(std::exp(-1000.0 / (rate_ * c)));
                const bool external = !limit && getChannelCountOfBus(true, 1) > 0;
                const auto detector = getBusBuffer(buffer, true, external ? 1 : 0);
                for (int i = 0; i < audio.getNumSamples(); ++i) {
                    float peak = 0;
                    for (int ch = 0; ch < detector.getNumChannels(); ++ch) peak = std::max(peak, input * std::abs(detector.getSample(ch, i)));
                    if (measuring) {
                        listen_.measure(peak);
                        measuring = listen_.state.load(std::memory_order_relaxed) == ostfstudio::CompressorListen::listening;
                    }
                    const float target = peak <= threshold ? 1.0f : limit ? threshold / peak : std::pow(threshold / peak, 1.0f - 1.0f / b);
                    const float smooth = target < reduction_ ? attack : release;
                    reduction_ = target + smooth * (reduction_ - target);
                    for (int ch = 0; ch < audio.getNumChannels(); ++ch) audio.setSample(ch, i, audio.getSample(ch, i) * input * reduction_);
                }
                break;
            }
            case Kind::Distortion: case Kind::Amp: {
                const bool amp = design_.kind == Kind::Amp;
                const float drive = juce::Decibels::decibelsToGain(a), wet = c * 0.01f;
                const auto pole = [this](float hz) { return static_cast<float>(1.0 - std::exp(-juce::MathConstants<double>::twoPi * hz / rate_)); };
                const float tone = pole(b), bass = pole(95.0f);
                for (int ch = 0; ch < audio.getNumChannels(); ++ch) {
                    auto* data = audio.getWritePointer(ch);
                    for (int i = 0; i < audio.getNumSamples(); ++i) {
                        const float dry = data[i];
                        dc_[ch] += bass * (dry - dc_[ch]);
                        const float preamp = amp ? dry - dc_[ch] : dry;
                        const float shaped = std::tanh(preamp * drive) * 0.55f;
                        cabinet_[ch][0] += tone * (shaped - cabinet_[ch][0]);
                        cabinet_[ch][1] += tone * (cabinet_[ch][0] - cabinet_[ch][1]);
                        data[i] = dry + wet * ((amp ? cabinet_[ch][1] : cabinet_[ch][0]) - dry);
                    }
                }
                break;
            }
        }
        meter_.measure(audio);
    }
private:
    PeakMeter meter_;
    const Design& design_;
    juce::String name_;
    std::array<juce::AudioParameterFloat*, 3> params_;
    double rate_ = 44100.0;
    juce::Reverb reverb_;
    juce::dsp::Chorus<float> chorus_;
    juce::dsp::Phaser<float> phaser_;
    std::array<std::array<juce::dsp::IIR::Filter<float>, 3>, 2> filters_;
    std::array<std::array<float, 2>, 2> cabinet_{};
    std::array<float, 2> dc_{};
    float reduction_ = 1;
    ostfstudio::CompressorListen listen_;
};
}

juce::AudioProcessor* makeStudioEffect(const char* type, const char* name) {
    for (const auto& design : designs) if (std::string_view(type) == design.type) return new StudioEffect(design, name);
    return makeMixingEffect(type, name);
}
