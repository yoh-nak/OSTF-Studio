#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace {
using namespace juce;

void setParameter(AudioProcessor& processor, const String& id, float value) {
    for (auto* p : processor.getParameters())
        if (auto* named = dynamic_cast<RangedAudioParameter*>(p); named && named->paramID == id) {
            named->setValueNotifyingHost(named->convertTo0to1(value));
            return;
        }
    std::abort();
}

MemoryBlock testWav() {
    MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(40);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(1);
    wav.writeShort(2);
    wav.writeInt(48000);
    wav.writeInt(192000);
    wav.writeShort(4);
    wav.writeShort(16);
    wav.write("data", 4);
    wav.writeInt(4);
    wav.writeShort(16384);
    wav.writeShort(8192);
    return wav.getMemoryBlock();
}

void restoreIR(AudioProcessor& processor, const MemoryBlock& wav) {
    MemoryBlock state;
    processor.getStateInformation(state);
    auto xml = AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    auto* body = xml->createNewChildElement("BodyIR");
    body->setAttribute("name", "fixture.wav");
    body->setAttribute("wav", wav.toBase64Encoding());
    AudioProcessor::copyXmlToBinary(*xml, state);
    processor.setStateInformation(state.getData(), int(state.getSize()));
}

std::array<float, 2> render(AudioProcessor& processor, float amplitude, double hz = 3000., double rate = 48000.) {
    processor.prepareToPlay(rate, 333);
    AudioBuffer<float> signal(2, 333);
    MidiBuffer midi;
    std::array<double, 2> sum{};
    for (int block = 0; block < 180; ++block) {
        for (int n = 0; n < signal.getNumSamples(); ++n) {
            const float value = amplitude * float(std::sin(6.283185307179586 * hz * (block * 333 + n) / rate));
            signal.setSample(0, n, value);
            signal.setSample(1, n, value);
        }
        processor.processBlock(signal, midi);
        if (block > 100)
            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < signal.getNumSamples(); ++n) {
                    const auto value = signal.getSample(ch, n);
                    sum[size_t(ch)] += value * value;
                }
    }
    return {float(std::sqrt(sum[0] / (79 * 333.))), float(std::sqrt(sum[1] / (79 * 333.)))};
}

bool near(float value, float target) { return std::abs(value - target) < .0005f; }
}

int main(int argc, char** argv) {
    using namespace juce;
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> fx(createPluginFilter());
    if (fx->getName() != "Visual Pickup") return 1;
    setParameter(*fx, "source", 0);
    setParameter(*fx, "monitor", 2);
    setParameter(*fx, "target", 1);
    const auto guitar = render(*fx, .1f)[0];
    setParameter(*fx, "family", 1);
    const auto bass = render(*fx, .1f)[0];
    if (std::abs(guitar - bass) < .001f) return 2;

    setParameter(*fx, "acoustic", 1);
    const auto noIR = render(*fx, .1f);
    if (!near(noIR[0], .07071f) || !near(noIR[1], .07071f)) return 3;
    restoreIR(*fx, testWav());
    const auto wet = render(*fx, .1f);
    if (!near(wet[0], .03536f) || !near(wet[1], .01768f)) return 4;
    const auto wet441 = render(*fx, .1f, 3000., 44100.);
    if (!std::isfinite(wet441[0]) || wet441[0] <= 0.f || !near(wet441[0], 2 * wet441[1])) return 5;

    MemoryBlock state;
    fx->getStateInformation(state);
    std::unique_ptr<AudioProcessor> reopened(createPluginFilter());
    reopened->setStateInformation(state.getData(), int(state.getSize()));
    if (!near(render(*reopened, .1f)[1], wet[1])) return 6;
    setParameter(*reopened, "bodyMix", .5f);
    if (!near(render(*reopened, .1f)[0], .05303f)) return 7;
    setParameter(*reopened, "bodyMix", 1.f);
    const auto loud = render(*reopened, .8f)[0];
    setParameter(*reopened, "compress", 1);
    if (render(*reopened, .8f)[0] >= loud * .95f) return 8;
    setParameter(*reopened, "compress", 0);
    const auto neutralEQ = render(*reopened, .1f, 235.)[0];
    setParameter(*reopened, "shape", 1);
    if (render(*reopened, .1f, 235.)[0] >= neutralEQ * .95f) return 9;
    std::unique_ptr<AudioProcessorEditor> editor(reopened->createEditorIfNeeded());
    if (!editor || !near(render(*reopened, .1f, 235.)[0], render(*reopened, .1f, 235.)[0])) return 10;
    setParameter(*reopened, "monitor", 0);
    if (!near(render(*reopened, .1f)[1], .07071f)) return 11;
    if (argc == 2) {
        setParameter(*reopened, "acoustic", 0);
        setParameter(*reopened, "family", 0);
        setParameter(*reopened, "source", 1);
        setParameter(*reopened, "target", 3);
        setParameter(*reopened, "monitor", 2);
        constexpr double rate = 48000.;
        reopened->prepareToPlay(rate, 256);
        AudioBuffer<float> signal(2, 256);
        MidiBuffer midi;
        for (int block = 0; block < 27; ++block) {
            for (int n = 0; n < signal.getNumSamples(); ++n) {
                float value = 0;
                for (int band = 0; band < 24; ++band) {
                    const auto hz = 65. * std::exp2(band / 3.);
                    value += float(.026 * std::pow(156. / hz, .3)
                        * std::sin(6.283185307179586 * hz * (block * 256 + n) / rate + band * band));
                }
                signal.setSample(0, n, value);
                signal.setSample(1, n, value);
            }
            reopened->processBlock(signal, midi);
        }
        int result = 0;
        auto* messages = MessageManager::getInstance();
        Timer::callAfterDelay(160, [&] {
            FileOutputStream out{File(String::fromUTF8(argv[1]))};
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                || !PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
                result = 12;
            messages->stopDispatchLoop();
        });
        messages->runDispatchLoop();
        if (result) return result;
    }
    std::cout << "Visual Pickup families, stereo body IR, blend, acoustic shaping, and embedded state passed.\n";
}
