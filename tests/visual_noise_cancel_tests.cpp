#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

using namespace juce;
namespace {
RangedAudioParameter& param(AudioProcessor& effect, const String& id) {
    for (auto* p : effect.getParameters())
        if (auto* item = dynamic_cast<RangedAudioParameter*>(p); item && item->paramID == id) return *item;
    std::abort();
}
void choose(AudioProcessor& effect, const String& id, float value) {
    auto& p = param(effect, id);
    p.setValueNotifyingHost(p.convertTo0to1(value));
}
float noise(int sample, int channel) {
    auto x = std::uint32_t(sample) + (channel == 0 ? 0u : 193123u);
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return float(x >> 8) / 8388608.f - 1.f;
}
float oscillate(int n, double hz, double rate) {
    return float(std::sin(2. * std::numbers::pi * hz * n / rate));
}

using Output = std::array<std::vector<float>, 2>;
Output render(AudioProcessor& effect, int start, int samples, const auto& input, bool bypass = false) {
    Output output{std::vector<float>(size_t(samples)), std::vector<float>(size_t(samples))};
    AudioBuffer<float> buffer(2, 173);
    MidiBuffer midi;
    for (int offset = 0; offset < samples; offset += 173) {
        const auto count = std::min(173, samples - offset);
        buffer.setSize(2, count, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < count; ++n) buffer.setSample(ch, n, input(ch, n + offset + start));
        if (bypass) effect.processBlockBypassed(buffer, midi);
        else effect.processBlock(buffer, midi);
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(buffer.getReadPointer(ch), count, output[size_t(ch)].begin() + offset);
    }
    return output;
}

double amplitude(const std::vector<float>& samples, double rate, double hz) {
    double x = 0., y = 0.;
    const auto length = int(rate);
    const auto first = int(samples.size()) - length;
    for (int n = 0; n < length; ++n) {
        const auto phase = 2. * std::numbers::pi * hz * n / rate;
        x += samples[size_t(first + n)] * std::cos(phase);
        y += samples[size_t(first + n)] * std::sin(phase);
    }
    return 2. * std::hypot(x, y) / length;
}
}

int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    for (double rate : {44100., 48000., 96000.}) {
        std::unique_ptr<AudioProcessor> fx(createPluginFilter());
        fx->prepareToPlay(rate, 173);
        const int latency = rate >= 88200. ? 4096 : 2048;
        if (fx->getName() != "Visual Noise Cancel" || fx->getLatencySamples() != latency) return 1;
        const auto hum = [=](int ch, int n) {
            return (ch ? .7f : 1.f) * (.02f * oscillate(n, 60., rate) + .009f * oscillate(n, 120., rate))
                + .0018f * noise(n, ch);
        };
        const auto playing = [=](int ch, int n) {
            return hum(ch, n) + (ch ? .018f : .14f) * oscillate(n, 440., rate)
                + .024f * oscillate(n, 1975., rate) + .035f * oscillate(n, 82., rate);
        };
        const auto count = int(2.2 * rate);
        std::unique_ptr<AudioProcessorEditor> editor(fx->createEditorIfNeeded());
        auto* learn = dynamic_cast<TextButton*>(editor->findChildWithID("visual-cancel-learn"));
        auto* apply = dynamic_cast<TextButton*>(editor->findChildWithID("visual-cancel-apply"));
        if (!learn || !apply) return 2;
        learn->onClick();
        const auto unprocessed = render(*fx, 0, count, hum);
        for (int n = latency; n < count; ++n)
            if (unprocessed[0][size_t(n)] != hum(0, n - latency)) return 3;
        apply->onClick();
        const auto idle = render(*fx, count, count, hum);
        fx->reset();
        const auto input = render(*fx, 2 * count, count, playing, true);
        fx->reset();
        const auto cleaned = render(*fx, 2 * count, count, playing);
        if (amplitude(idle[0], rate, 60.) > .008 || amplitude(cleaned[0], rate, 120.) > .0065) {
            std::cerr << "Hum at " << rate << " Hz: idle=" << amplitude(idle[0], rate, 60.)
                      << " playing=" << amplitude(cleaned[0], rate, 120.) << '\n';
            return 4;
        }
        for (double hz : {440., 1975.})
            for (size_t ch = 0; ch < 2; ++ch)
                if (std::abs(20 * std::log10(amplitude(cleaned[ch], rate, hz) / amplitude(input[ch], rate, hz))) > .2)
                    return 5;

        choose(*fx, "monitor", 2);
        fx->reset();
        const auto removed = render(*fx, 2 * count, count, playing);
        for (size_t n = size_t(count / 2); n < size_t(count); ++n)
            if (std::abs(removed[0][n] + cleaned[0][n] - input[0][n]) > .0002f) return 6;
        choose(*fx, "monitor", 1);
        MemoryBlock saved;
        fx->getStateInformation(saved);
        auto legacy = ValueTree::fromXml(*AudioProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize())));
        legacy.removeChild(legacy.getChildWithProperty("id", "mode"), nullptr);
        MemoryBlock oldState;
        AudioProcessor::copyXmlToBinary(*legacy.createXml(), oldState);
        std::unique_ptr<AudioProcessor> reopened(createPluginFilter());
        choose(*reopened, "mode", 1);
        reopened->setStateInformation(oldState.getData(), int(oldState.getSize()));
        reopened->prepareToPlay(rate, 173);
        const auto restored = render(*reopened, 2 * count, count, playing);
        if (std::abs(amplitude(restored[0], rate, 120.) - amplitude(cleaned[0], rate, 120.)) > .00003) return 7;
        std::cout << rate << " Hz: idle 60 Hz "
                  << 20 * std::log10(amplitude(idle[0], rate, 60.) / .02)
                  << " dB, playing 120 Hz "
                  << 20 * std::log10(amplitude(cleaned[0], rate, 120.) / amplitude(input[0], rate, 120.))
                  << " dB\n";

        choose(*reopened, "depth", 0.f);
        const auto zero = render(*reopened, 2 * count, count, playing);
        for (size_t n = size_t(count / 2); n < size_t(count); ++n)
            if (std::abs(zero[0][n] - input[0][n]) > 1.e-6f) return 8;

        choose(*fx, "mode", 1);
        const auto fan = [=](int ch, int n) {
            return (.012f * oscillate(n, 155., rate) + .007f * oscillate(n, 290., rate)) * (ch == 0 ? 1.f : .8f)
                + .002f * noise(n, ch);
        };
        const auto singing = [=](int ch, int n) {
            return fan(ch, n) + .06f * oscillate(n, 510., rate) + .034f * oscillate(n, 1020., rate);
        };
        const auto unchangedMic = render(*fx, 0, count, singing);
        if (std::abs(amplitude(unchangedMic[0], rate, 155.) - .012) > .0003) return 10;
        learn->onClick();
        render(*fx, 0, int(3.2 * rate), fan);
        apply->onClick();
        fx->reset();
        const auto mic = render(*fx, 0, count, singing);
        const auto fanReduction = 20 * std::log10(amplitude(mic[0], rate, 155.) / .012);
        if (fanReduction > -6. || std::abs(20 * std::log10(amplitude(mic[0], rate, 510.) / .06)) > .2) return 11;

        MemoryBlock both;
        fx->getStateInformation(both);
        auto pair = std::unique_ptr<AudioProcessor>(createPluginFilter());
        pair->setStateInformation(both.getData(), int(both.getSize()));
        pair->prepareToPlay(rate, 173);
        const auto micRestored = render(*pair, 0, count, singing);
        if (std::abs(amplitude(mic[0], rate, 155.) - amplitude(micRestored[0], rate, 155.)) > .00004) return 12;
        choose(*pair, "mode", 0);
        pair->reset();
        const auto lineRestored = render(*pair, 2 * count, count, playing);
        if (std::abs(amplitude(lineRestored[0], rate, 120.) - amplitude(cleaned[0], rate, 120.)) > .00004) return 13;
        std::cout << rate << " Hz Mic mode synthetic fan at 155 Hz: " << fanReduction << " dB\n";

        if (argc == 2 && rate == 48000.) {
            auto* manager = MessageManager::getInstance();
            int result = 0;
            Timer::callAfterDelay(50, [&] {
                render(*fx, 0, 8192, singing);
                Timer::callAfterDelay(130, [&] {
                    FileOutputStream out{File(String::fromUTF8(argv[1]))};
                    if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                        || !PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
                        result = 9;
                    manager->stopDispatchLoop();
                });
            });
            manager->runDispatchLoop();
            if (result) return result;
        }
    }
    std::cout << "Visual Noise Cancel: learned hum attenuation, preservation of musical tones, residue, delay and state passed.\n";
}
