#include "SdkPitch.h"
#include <mono_pitch.hpp>

namespace ostfstudio {
juce::Result makeSdkPitchCopy(std::unique_ptr<juce::InputStream> stream, juce::int64 first,
                              juce::int64 count, int cents, SdkPitchCopy& result) {
    result = {};
    if (!stream || first < 0 || count < 1 || count > 96000 || first > UINT32_MAX - count ||
        cents < -600 || cents > 600)
        return juce::Result::fail(TRANS("Select one short note and a shift between -600 and 600 cents."));
    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(stream.release(), true));
    if (!reader || reader->numChannels != 1 || reader->bitsPerSample != 16 || reader->usesFloatingPointData
        || !(reader->sampleRate >= 16000 && reader->sampleRate <= 48000)
        || first + count > reader->lengthInSamples)
        return juce::Result::fail(TRANS("SDK pitch requires a mono 16-bit WAV at 16 to 48 kHz."));
    const unsigned rate = unsigned(reader->sampleRate);
    if (count < 4 * ((rate + 79) / 80) || count > 2 * rate)
        return juce::Result::fail(TRANS("Select a note lasting about 50 ms to 2 seconds."));
    std::vector<int> samples(size_t(count), 0);
    auto* channel = samples.data();
    if (!reader->read(&channel, 1, first, int(count), false))
        return juce::Result::fail(TRANS("Cannot read the selected source audio."));
    std::vector<std::int16_t> pcm, shifted;
    pcm.reserve(samples.size());
    for (auto x : samples) pcm.push_back(std::int16_t(x >> 16));
    portable_dsp::VoicedSpan span{};
    if (!portable_dsp::example::measure_mono_note(pcm, rate, std::uint32_t(first), span))
        return juce::Result::fail(TRANS("No continuous pitch from 80 to 1000 Hz. Select a single sustained note."));
    std::vector<double> hz;
    for (const auto& point : span.contour) hz.push_back(point.hz);
    std::sort(hz.begin(), hz.end());
    portable_dsp::OfflinePitchPlan plan{rate, span.first, {{span.first, cents}, {span.end, cents}}, {span}};
    if (!portable_dsp::render_offline_pitch(plan, pcm, shifted) || shifted.size() != samples.size())
        return juce::Result::fail(TRANS("The SDK rejected this pitch edit."));
    for (size_t i = 0; i < samples.size(); ++i) samples[i] = int(shifted[i]) * 65536;
    juce::MemoryBlock wav;
    std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream>(wav, false);
    auto writer = format.createWriterFor(out, juce::AudioFormatWriterOptions{}
        .withSampleRate(rate).withNumChannels(1).withBitsPerSample(16));
    const int* channels[] = {samples.data(), nullptr};
    if (!writer || !writer->write(channels, int(count)))
        return juce::Result::fail(TRANS("Cannot encode the SDK pitch copy."));
    writer.reset();
    result = {std::move(wav), (hz[(hz.size()-1)/2] + hz[hz.size()/2]) * .5, int(hz.size())};
    return juce::Result::ok();
}

juce::Result saveSdkPitchCopy(const juce::File& dest, const SdkPitchCopy& copy) {
    if (copy.wav.isEmpty() || !dest.hasFileExtension("wav") || dest.exists())
        return juce::Result::fail(TRANS("Choose a new WAV filename. Existing files are protected."));
    juce::TemporaryFile tmp(dest);
    if (!tmp.getFile().replaceWithData(copy.wav.getData(), copy.wav.getSize()) || dest.exists()
        || !tmp.overwriteTargetFileWithTemporary())
        return juce::Result::fail(TRANS("Cannot save the SDK pitch copy."));
    return juce::Result::ok();
}
}
