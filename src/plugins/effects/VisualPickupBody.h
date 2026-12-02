#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

namespace ostfstudio::visualmic {

class PickupBody {
public:
    static constexpr int maxBytes = 1024 * 1024;
    static constexpr int blockSize = 128;
    static constexpr int plotSize = 91;

    bool decode(const juce::MemoryBlock& wav) {
        if (wav.isEmpty() || wav.getSize() > maxBytes) return false;
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(
            new juce::MemoryInputStream(wav, false), true));
        if (!reader || reader->numChannels < 1 || reader->numChannels > 2
            || reader->sampleRate < 8000 || reader->sampleRate > 192000
            || reader->lengthInSamples < 1 || reader->lengthInSamples > reader->sampleRate / 2) return false;
        rate = reader->sampleRate;
        impulse.setSize(int(reader->numChannels), int(reader->lengthInSamples));
        if (!reader->read(&impulse, 0, impulse.getNumSamples(), 0, true, reader->numChannels == 2)) return false;
        float peak = 0;
        for (int ch = 0; ch < impulse.getNumChannels(); ++ch)
            for (int n = 0; n < impulse.getNumSamples(); ++n) {
                const auto value = impulse.getSample(ch, n);
                if (!std::isfinite(value)) return false;
                peak = std::max(peak, std::abs(value));
            }
        if (peak < 1.e-8f) return false;
        // Keep the convolution bounded while preserving the supplied response.
        const float gain = 1.f / std::max(1.f, peak);
        impulse.applyGain(gain);
        measureResponse();
        return true;
    }

    void prepare(double sampleRate, int channels) {
        juce::AudioBuffer<float> copy(impulse);
        convolution.loadImpulseResponse(std::move(copy), rate, juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
        const juce::dsp::ProcessSpec spec{sampleRate, blockSize, juce::uint32(channels)};
        convolution.prepare(spec);
        compressor.prepare(spec);
        compressor.setThreshold(-18.f);
        compressor.setRatio(2.f);
        compressor.setAttack(15.f);
        compressor.setRelease(105.f);
        for (size_t family = 0; family < 2; ++family) {
            eq[family][0] = bell(family == 0 ? 180. : 105., 1.8, sampleRate);
            eq[family][1] = bell(family == 0 ? 330. : 235., -2.5, sampleRate);
        }
        reset();
    }

    void reset() {
        convolution.reset();
        compressor.reset();
        eqState = {};
    }

    void apply(juce::AudioBuffer<float>& buffer, int size, int channels, int family, bool shape, bool compress) {
        auto block = juce::dsp::AudioBlock<float>(buffer).getSubsetChannelBlock(0, size_t(channels))
            .getSubBlock(0, size_t(size));
        juce::dsp::ProcessContextReplacing<float> context(block);
        convolution.process(context);
        for (int ch = 0; ch < channels; ++ch)
            for (int n = 0; n < size; ++n) {
                float& value = buffer.getWritePointer(ch)[n];
                const auto equalized = eqState[size_t(ch)].process(value, eq[size_t(family)]);
                const auto shaped = shape ? equalized : value;
                const auto compressed = compressor.processSample(ch, shaped);
                value = compress ? compressed : shaped;
            }
    }

    std::array<float, plotSize> response{};
    juce::String filename;
    juce::MemoryBlock bytes;

private:
    void measureResponse() {
        const int order = std::max(12, int(std::ceil(std::log2(impulse.getNumSamples()))));
        juce::dsp::FFT fft(order);
        const auto size = size_t(fft.getSize());
        std::vector<float> values(2 * size);
        for (int ch = 0; ch < impulse.getNumChannels(); ++ch) {
            std::fill(values.begin(), values.end(), 0.f);
            std::copy_n(impulse.getReadPointer(ch), impulse.getNumSamples(), values.begin());
            fft.performFrequencyOnlyForwardTransform(values.data(), true);
            for (size_t point = 0; point < response.size(); ++point) {
                const auto hz = 20. * std::pow(1000., double(point) / (plotSize - 1));
                const auto bin = std::min(size / 2 - 1, size_t(std::round(hz * size / rate)));
                response[point] += values[bin] * values[bin] / float(impulse.getNumChannels());
            }
        }
        for (auto& v : response) v = juce::Decibels::gainToDecibels(std::sqrt(v), -36.f);
    }

    double rate = 48000.;
    juce::AudioBuffer<float> impulse;
    juce::dsp::Convolution convolution;
    juce::dsp::Compressor<float> compressor;
    std::array<Filter, 2> eq{};
    std::array<ChannelState, 2> eqState{};
};

} // namespace ostfstudio::visualmic
