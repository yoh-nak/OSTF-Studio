#include "../src/plugins/effects/VisualMicModel.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

using namespace juce;
using namespace ostfstudio::visualmic;

namespace {
AudioProcessorParameter* parameter(AudioProcessor& processor, const String& id) {
    for (auto* p : processor.getParameters())
        if (auto* named = dynamic_cast<AudioProcessorParameterWithID*>(p); named && named->paramID == id)
            return p;
    return nullptr;
}

void choose(AudioProcessor& processor, const String& id, int index) {
    auto& p = *dynamic_cast<RangedAudioParameter*>(parameter(processor, id));
    p.setValueNotifyingHost(p.convertTo0to1(float(index)));
}

double measuredGain(AudioProcessor& processor, double hz, double rate) {
    constexpr int size = 256;
    AudioBuffer<float> buffer(2, size);
    MidiBuffer midi;
    processor.prepareToPlay(rate, size);
    double before = 0, after = 0;
    for (int block = 0; block < 60; ++block) {
        for (int n = 0; n < size; ++n) {
            const auto signal = float(.2 * std::sin(2. * std::numbers::pi * hz * (block * size + n) / rate));
            buffer.setSample(0, n, signal);
            buffer.setSample(1, n, 0);
            if (block >= 20) before += signal * signal;
        }
        processor.processBlock(buffer, midi);
        for (int n = 0; n < size; ++n) {
            if (std::abs(buffer.getSample(1, n)) > 1.e-7f) return 200.;
            const auto v = buffer.getSample(0, n);
            if (!std::isfinite(v)) return 200.;
            if (block >= 20) after += v * v;
        }
    }
    return 10 * std::log10(after / before);
}
}

int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> dsp(createPluginFilter());
    if (dsp->getName() != "Visual Mic") return 1;
    for (double rate : {44100., 48000., 96000.}) {
        const auto source = design(profiles[1], rate), target = design(profiles[3], rate);
        for (double hz = 20; hz < rate * .5; hz *= 1.025) {
            if (std::abs(responseDb(source, rate, hz)) > maxStageDb + .2
                || std::abs(responseDb(target, rate, hz)) > maxStageDb + .2) return 2;
        }
        for (double hz : {125., 1000., 5000.}) {
            const auto correction = -responseDb(source, rate, hz);
            choose(*dsp, "source", 1);
            choose(*dsp, "target", 3);
            choose(*dsp, "monitor", 0);
            if (std::abs(measuredGain(*dsp, hz, rate)) > .001) return 3;
            choose(*dsp, "monitor", 1);
            if (std::abs(measuredGain(*dsp, hz, rate) - correction) > .2) return 4;
            choose(*dsp, "monitor", 2);
            if (std::abs(measuredGain(*dsp, hz, rate) - correction - responseDb(target, rate, hz)) > .2) return 5;
            choose(*dsp, "target", 1);
            if (std::abs(measuredGain(*dsp, hz, rate)) > .001) return 6;
        }
        if (responseDb(source, rate, 5000.) < 3. || responseDb(source, rate, 85.) > -2.) return 7;
    }
    choose(*dsp, "source", 3);
    choose(*dsp, "target", 3);
    choose(*dsp, "monitor", 2);
    choose(*dsp, "targetLowCut", 1);
    const auto cut = measuredGain(*dsp, 63., 48000.);
    if (cut > -1.) return 13;
    choose(*dsp, "sourceLowCut", 1);
    if (std::abs(measuredGain(*dsp, 63., 48000.)) > .001) return 14;
    choose(*dsp, "targetProximity", 2);
    if (measuredGain(*dsp, 100., 48000.) < 2.) return 15;
    choose(*dsp, "sourceLowCut", 0);
    choose(*dsp, "source", 1);
    choose(*dsp, "target", 3);
    choose(*dsp, "monitor", 2);
    MemoryBlock saved;
    dsp->getStateInformation(saved);
    std::unique_ptr<AudioProcessor> reopened(createPluginFilter());
    reopened->setStateInformation(saved.getData(), int(saved.getSize()));
    if (std::abs(measuredGain(*dsp, 100., 48000.) - measuredGain(*reopened, 100., 48000.)) > .01)
        return 8;

    std::unique_ptr<AudioProcessorEditor> editor(dsp->createEditorIfNeeded());
    if (!editor || editor->getWidth() < 840) return 9;
    auto* flatten = dynamic_cast<Button*>(editor->findChildWithID("visual-mic-flat"));
    if (!flatten) return 10;
    flatten->onClick();
    if (std::abs(parameter(*dsp, "monitor")->getValue() - .5f) > .01f) return 11;
    choose(*dsp, "monitor", 2);
    constexpr double sr = 48000.;
    dsp->prepareToPlay(sr, 256);
    AudioBuffer<float> buffer(2, 256);
    MidiBuffer midi;
    for (int b = 0; b < 24; ++b) {
        for (int n = 0; n < buffer.getNumSamples(); ++n) {
            double sum = 0.;
            for (int band = 0; band < 27; ++band) {
                const double hz = 55 * std::exp2(band / 3.);
                const double amplitude = .026 * std::pow(180. / hz, .25)
                    * std::pow(10., profileDb(profiles[1], hz) / 20.);
                sum += amplitude * std::sin(2 * std::numbers::pi * hz * (b * 256 + n) / sr + band * band);
            }
            buffer.setSample(0, n, float(sum));
            buffer.setSample(1, n, float(sum));
        }
        dsp->processBlock(buffer, midi);
    }
    if (argc == 2) {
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
    std::cout << "Visual Mic three-stage routing, gain limits, state and editor passed.\n";
}
