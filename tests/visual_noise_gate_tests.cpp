#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

using namespace juce;

namespace {
RangedAudioParameter& parameter(AudioProcessor& p, const String& id) {
    for (auto* item : p.getParameters())
        if (auto* registered = dynamic_cast<RangedAudioParameter*>(item); registered && registered->paramID == id)
            return *registered;
    std::abort();
}

float value(AudioProcessor& p, const String& id) {
    auto& control = parameter(p, id);
    return control.convertFrom0to1(control.getValue());
}

using Signal = std::array<std::vector<float>, 2>;
Signal render(AudioProcessor& effect, int start, int frames, const auto& input, bool bypass = false) {
    Signal output{std::vector<float>(size_t(frames)), std::vector<float>(size_t(frames))};
    AudioBuffer<float> audio(2, 137);
    MidiBuffer midi;
    for (int offset = 0; offset < frames; offset += 137) {
        const auto count = std::min(137, frames - offset);
        audio.setSize(2, count, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < count; ++n)
                audio.setSample(ch, n, input(ch, start + offset + n));
        if (bypass) effect.processBlockBypassed(audio, midi);
        else effect.processBlock(audio, midi);
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(audio.getReadPointer(ch), count, output[size_t(ch)].begin() + offset);
    }
    return output;
}

float sine(int n, double hz, double rate) {
    return float(std::sin(2. * std::numbers::pi * n * hz / rate));
}
}

int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    for (double rate : {44100., 48000., 96000.}) {
        std::unique_ptr<AudioProcessor> fx(createPluginFilter());
        fx->prepareToPlay(rate, 137);
        if (fx->getName() != "Visual Noise Gate" || fx->getLatencySamples() != roundToInt(.004 * rate)) return 1;

        const auto hum = [rate](int ch, int n) { return (ch == 0 ? .002f : .001f) * sine(n, 60., rate); };
        std::unique_ptr<AudioProcessorEditor> editor(fx->createEditorIfNeeded());
        auto* learn = dynamic_cast<TextButton*>(editor->findChildWithID("visual-noise-learn"));
        auto* apply = dynamic_cast<TextButton*>(editor->findChildWithID("visual-noise-apply"));
        if (!learn || !apply) return 2;
        learn->onClick();
        const auto sampleCount = int(2.15 * rate);
        const auto history = render(*fx, 0, sampleCount, hum);
        const auto latency = fx->getLatencySamples();
        for (int ch = 0; ch < 2; ++ch)
            for (int n = latency; n < sampleCount; ++n)
                if (history[size_t(ch)][size_t(n)] != hum(ch, n - latency)) return 3;
        apply->onClick();
        if (value(*fx, "enabled") < .5f || value(*fx, "threshold") < -57.f
            || value(*fx, "threshold") > -45.f) return 4;
        MemoryBlock state;
        fx->getStateInformation(state);

        std::unique_ptr<AudioProcessor> reopened(createPluginFilter());
        reopened->setStateInformation(state.getData(), int(state.getSize()));
        reopened->prepareToPlay(rate, 137);
        if (std::abs(value(*reopened, "threshold") - value(*fx, "threshold")) > .001f
            || value(*reopened, "enabled") < .5f) return 5;
        const auto start = int(.5 * rate), stop = int(.68 * rate);
        const auto performance = [=](int ch, int n) {
            if (n < start || n >= stop) return hum(ch, n);
            if (n == start) return ch == 0 ? .6f : .2f;
            // The quieter right channel follows the gate opened by the left.
            return hum(ch, n) + (ch == 0 ? .16f : .006f) * sine(n - start, 500., rate);
        };
        const auto result = render(*reopened, 0, int(1.3 * rate), performance);
        const auto expectedGain = std::pow(10.f, -value(*fx, "range") / 20.f);
        for (int ch = 0; ch < 2; ++ch) {
            for (int n = int(.33 * rate); n < int(.43 * rate); ++n)
                if (std::abs(result[size_t(ch)][size_t(n + latency)] - hum(ch, n) * expectedGain) > .00001f) return 6;
            for (int n = start; n < stop + int(.04 * rate); ++n)
                if (std::abs(result[size_t(ch)][size_t(n + latency)] - performance(ch, n)) > .00001f) return 7;
        }

        auto bypassed = render(*reopened, 0, 4096, hum, true);
        for (int n = latency; n < 4096; ++n)
            if (bypassed[0][size_t(n)] != hum(0, n - latency)) return 8;

        learn->onClick();
        render(*fx, 0, sampleCount, [=](int ch, int n) {
            return n > int(.9 * rate) && n < int(1.17 * rate) ? .3f * sine(n, 220., rate) : hum(ch, n);
        });
        auto& appliedThreshold = parameter(*fx, "threshold");
        appliedThreshold.setValueNotifyingHost(appliedThreshold.convertTo0to1(-40.f));
        apply->onClick();
        if (std::abs(value(*fx, "threshold") - -40.f) > .05f) return 9;

        if (argc == 2 && rate == 48000.) {
            appliedThreshold.setValueNotifyingHost(appliedThreshold.convertTo0to1(-49.f));
            learn->onClick();
            render(*fx, 0, sampleCount, hum);
            apply->onClick();
            auto* manager = MessageManager::getInstance();
            int frame = 0, result = 0;
            std::function<void()> step;
            step = [&] {
                const int offset = frame++ * 1920;
                render(*fx, offset, 1920, [=](int ch, int n) {
                    const auto time = n / rate;
                    const double note = std::fmod(time, 1.08);
                    const float played = note < .45 ? .25f * float(std::exp(-5.9 * note)) * sine(n, 147., rate) : 0.f;
                    return hum(ch, n) + played;
                });
                if (frame < 125) {
                    Timer::callAfterDelay(40, step);
                    return;
                }
                Timer::callAfterDelay(40, [&] {
                    FileOutputStream out{File(String::fromUTF8(argv[1]))};
                    if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                        || !PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
                        result = 10;
                    manager->stopDispatchLoop();
                });
            };
            Timer::callAfterDelay(40, step);
            manager->runDispatchLoop();
            if (result) return result;
        }
    }
    std::cout << "Visual Noise Gate: learn, state, latency, noise reduction and full-level onset passed.\n";
}
