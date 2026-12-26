#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <iostream>
#include <numbers>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

using namespace juce;
namespace {
void change(AudioProcessor& effect, const String& id, float value) {
    for (auto* p : effect.getParameters())
        if (auto* item = dynamic_cast<RangedAudioParameter*>(p); item && item->paramID == id) {
            item->setValueNotifyingHost(item->convertTo0to1(value));
            return;
        }
    std::abort();
}

std::array<double, 2> render(AudioProcessor& fx, int start, int frames, const auto& sample,
                             bool bypass = false) {
    AudioBuffer<float> block(2, 179);
    MidiBuffer midi;
    double before = 0., after = 0.;
    for (int offset = 0; offset < frames; offset += 179) {
        const auto count = std::min(frames - offset, 179);
        block.setSize(2, count, false, false, true);
        for (int n = 0; n < count; ++n) {
            const auto v = sample(start + offset + n);
            block.setSample(0, n, v);
            block.setSample(1, n, .28f * v);
            if (offset + n >= frames / 2) before += double(v) * v;
        }
        if (bypass) fx.processBlockBypassed(block, midi);
        else fx.processBlock(block, midi);
        for (int n = 0; n < count; ++n) {
            const auto out = block.getSample(0, n);
            if (!std::isfinite(out) || std::abs(block.getSample(1, n) - .28f * out) > .00001f)
                return {1000., 1000.};
            if (offset + n >= frames / 2) after += double(out) * out;
        }
    }
    const auto divisor = frames - frames / 2;
    return {10 * std::log10(before / divisor), 10 * std::log10(after / divisor)};
}
}

int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    for (const double rate : {44100., 48000., 96000.}) {
        std::unique_ptr<AudioProcessor> fx(createPluginFilter());
        if (fx->getName() != "Visual Rider" || fx->getLatencySamples() != 0) return 1;
        fx->prepareToPlay(rate, 179);
        const auto tone = [=](int n, float amplitude) {
            return amplitude * float(std::sin(2 * std::numbers::pi * 110 * n / rate));
        };
        const auto evenUp = render(*fx, 0, int(5 * rate), [&](int n) { return tone(n, .065f); });
        const auto evenDown = render(*fx, 0, int(5 * rate), [&](int n) { return tone(n, .32f); });
        if (evenUp[1]-evenUp[0] < 4. || evenDown[1]-evenDown[0] > -4.) return 2;
        if (std::abs(evenUp[1] + 20.) > 1.5 || std::abs(evenDown[1] + 20.) > 1.5) return 3;
        const auto silence = render(*fx, 0, int(4 * rate), [&](int n) { return tone(n, .0001f); });
        if (std::abs(silence[1] - silence[0]) > .02) return 4;
        const auto direct = render(*fx, 0, int(rate), [&](int n) { return tone(n, .32f); }, true);
        if (std::abs(direct[1] - direct[0]) > .0001) return 5;

        change(*fx, "target", -16);
        change(*fx, "boost", 2);
        MemoryBlock saved;
        fx->getStateInformation(saved);
        std::unique_ptr<AudioProcessor> reopened(createPluginFilter());
        reopened->setStateInformation(saved.getData(), int(saved.getSize()));
        reopened->prepareToPlay(rate, 179);
        const auto capped = render(*reopened, 0, int(5 * rate), [&](int n) { return tone(n, .055f); });
        if (std::abs(capped[1] - capped[0] - 2.) > .04) return 6;
        change(*reopened, "enabled", 0);
        const auto off = render(*reopened, 0, int(2 * rate), [&](int n) { return tone(n, .055f); });
        if (std::abs(off[1] - off[0]) > .0001) return 7;
        std::cout << rate << " Hz: quiet " << evenUp[0] << " -> " << evenUp[1]
                  << " dBFS; loud " << evenDown[0] << " -> " << evenDown[1] << " dBFS\n";
        if (argc == 2 && rate == 48000.) {
            fx->reset();
            change(*fx, "target", -20);
            change(*fx, "boost", 8);
            std::unique_ptr<AudioProcessorEditor> editor(fx->createEditorIfNeeded());
            if (!editor) return 8;
            auto* manager = MessageManager::getInstance();
            int frame = 0, result = 0;
            std::function<void()> step;
            step = [&] {
                const int start = frame++ * 1920;
                render(*fx, start, 1920, [&](int n) {
                    const double t = double(n) / rate;
                    float amp = t < 1.4 ? .061f : t < 2.73 ? .27f : t < 3.9 ? .085f : .28f;
                    amp *= .92f + .08f * float(std::sin(t * 12.));
                    return tone(n, amp) + .019f * float(std::sin(2. * std::numbers::pi * 220. * t));
                });
                if (frame < 134) {
                    Timer::callAfterDelay(40, step);
                    return;
                }
                Timer::callAfterDelay(40, [&] {
                    FileOutputStream out{File(String::fromUTF8(argv[1]))};
                    if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
                        || !PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
                        result = 9;
                    manager->stopDispatchLoop();
                });
            };
            Timer::callAfterDelay(40, step);
            manager->runDispatchLoop();
            if (result) return result;
        }
    }
}
