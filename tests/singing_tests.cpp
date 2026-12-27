#include "../src/plugins/instruments/SdkSinger.h"
#include "../src/plugins/instruments/SingingScore.h"
#include "../src/plugins/instruments/VoiceBank.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <complex>
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

struct Head final : juce::AudioPlayHead {
    PositionInfo position;
    juce::Optional<PositionInfo> getPosition() const override { return position; }
};

static std::unique_ptr<juce::AudioFormatWriter> wavWriter(const juce::File& file, int rate) {
    std::unique_ptr<juce::OutputStream> out = file.createOutputStream();
    if (!out) return {};
    return juce::WavAudioFormat{}.createWriterFor(out, juce::AudioFormatWriterOptions{}
        .withSampleRate(rate).withNumChannels(1).withBitsPerSample(16));
}

// The source vowel has a 200 Hz fundamental and a strong vocal-tract resonance at
// 1.6 kHz. Moving the sung note must move the harmonic spacing while leaving the
// resonance in the same band. A pure-tone pitch test cannot detect this failure.
static bool testVowelResonance(const juce::File& folder) {
    using namespace ostfstudio::singing;
    juce::AudioBuffer<float> raw(1, 12000);
    raw.clear();
    for (int h = 1; h <= 24; ++h) {
        const double amplitude = h == 1 ? .12 : .16 * std::exp(-.5 * std::pow((h * 200. - 1600.) / 260., 2));
        for (int n = 0; n < raw.getNumSamples(); ++n)
            raw.addSample(0, n, float(amplitude * std::sin(juce::MathConstants<double>::twoPi * h * n / 120.)));
    }
    auto writer = wavWriter(folder.getChildFile("a.wav"), 24000);
    if (!writer || !writer->writeFromAudioSampleBuffer(raw, 0, raw.getNumSamples())) return false;
    writer.reset();
    juce::XmlElement state("OSTFSinger");
    state.setAttribute("voiceFolder", folder.getFullPathName());
    juce::MemoryBlock bytes; juce::AudioProcessor::copyXmlToBinary(state, bytes);
    std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
    singer->setStateInformation(bytes.getData(), int(bytes.getSize()));
    bool passed = true;
    for (int key : {45, 69}) {
        singer->prepareToPlay(48000, 256);
        juce::AudioBuffer<float> block(2, 256);
        juce::MidiBuffer notes;
        notes.addEvent(phoneMessage(1, key, {0, vowelOnly}), 0);
        notes.addEvent(juce::MidiMessage::noteOn(1, key, juce::uint8(100)), 0);
        std::array<std::complex<double>, 36> bins{};
        const auto pitch = juce::MidiMessage::getMidiNoteInHertz(key);
        for (int b = 0; b < 100; ++b) {
            singer->processBlock(block, notes); notes.clear();
            if (b < 25) continue;
            for (int n = 0; n < 256; ++n) {
                const auto fundamental = std::polar(1., -juce::MathConstants<double>::twoPi * pitch * (b * 256 + n) / 48000.);
                auto harmonic = fundamental;
                for (auto& bin : bins) { bin += double(block.getSample(0,n)) * harmonic; harmonic *= fundamental; }
            }
        }
        const auto peak = std::max_element(bins.begin() + 1, bins.end(), [](auto a, auto b){ return std::norm(a) < std::norm(b); });
        const auto resonance = (1 + std::distance(bins.begin(), peak)) * pitch;
        std::cout << "Input resonance 1600 Hz, sung F0 " << pitch << " Hz, output peak " << resonance << " Hz\n";
        passed &= std::abs(*peak) > 1. && std::abs(resonance - 1600.) <= pitch * .5 + 65.;
    }
    return passed;
}

static bool testRecordedVoice() {
    using namespace ostfstudio::singing;
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::Uuid().toString());
    if (dir.createDirectory().failed()) return false;
    const auto wav = dir.getChildFile("a.wav"), oto = dir.getChildFile("oto.ini");
    struct Cleanup {
        juce::File wav, oto, folder;
        ~Cleanup() { wav.deleteFile(); oto.deleteFile(); folder.getChildFile("character.txt").deleteFile();
            folder.getChildFile("portrait.bmp").deleteFile(); folder.deleteFile(); }
    } cleanup{wav, oto, dir};
    juce::AudioBuffer<float> raw(1, 12000);
    for (int n = 0; n < raw.getNumSamples(); ++n)
        raw.setSample(0,n, float(.55 * std::sin(juce::MathConstants<double>::twoPi * 200 * n / 24000)));
    auto writer = wavWriter(wav, 24000);
    if (!writer || !writer->writeFromAudioSampleBuffer(raw, 0, raw.getNumSamples())) return false;
    writer.reset();
    juce::String error;
    auto bank = VoiceBank::load(dir, error);
    if (!bank || !bank->find({0,vowelOnly}) || std::abs(bank->find({0,vowelOnly})->period - 120) > 2) return false;
    // A Japanese bank containing only a vowel still uses a single voiced source for /ma/.
    {
        juce::XmlElement xml("OSTFSinger");
        xml.setAttribute("voiceFolder",dir.getFullPathName());
        juce::MemoryBlock state; juce::AudioProcessor::copyXmlToBinary(xml,state);
        std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
        singer->setStateInformation(state.getData(),int(state.getSize()));
        singer->setRateAndBufferSizeDetails(48000,1024); singer->prepareToPlay(48000,1024);
        juce::MidiBuffer notes;
        notes.addEvent(phoneMessage(1,69,{0,m}),0);
        notes.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)110),0);
        juce::AudioBuffer<float> audio(2,1024); singer->processBlock(audio,notes);
        juce::AudioBuffer<float> reference(2,1024);
        singer->reset(); notes.clear();
        notes.addEvent(phoneMessage(1,69,{0,vowelOnly}),0);
        notes.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)110),0);
        singer->processBlock(reference,notes);
        for(int i=520;i<1024;++i) {
            const auto expected=reference.getSample(0,i)*i/1200.f;
            if(std::abs(audio.getSample(0,i)-expected)>.002f) return false;
        }
    }
    // Shift-JIS 'ka' (82 A9). The alias, offset, consonant and negative cutoff all matter.
    const char line[] = "a.wav=\x82\xa9,20,60,-240,0,0\n";
    if (!oto.replaceWithData(line, sizeof(line) - 1)) return false;
    const unsigned char bmp[58] = {
        'B','M',58,0,0,0, 0,0,0,0, 54,0,0,0, 40,0,0,0, 1,0,0,0, 1,0,0,0, 1,0,24,0,
        0,0,0,0, 4,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 32,96,208,0
    };
    if (!dir.getChildFile("character.txt").replaceWithText("name=Test Voice\nimage=portrait.bmp")
        || !dir.getChildFile("portrait.bmp").replaceWithData(bmp, sizeof bmp)) return false;
    bank = VoiceBank::load(dir, error);
    if (!bank || bank->name != "Test Voice" || bank->portrait != dir.getChildFile("portrait.bmp")) return false;
    if (!bank || bank->find({0,vowelOnly}) || !bank->find({0,velar}) || bank->find({0,velar})->frames.size() > 5760) return false;
    juce::XmlElement xml("OSTFSinger");
    xml.setAttribute("voiceFolder", dir.getFullPathName());
    juce::MemoryBlock state;
    juce::AudioProcessor::copyXmlToBinary(xml, state);
    std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
    singer->setStateInformation(state.getData(), int(state.getSize()));
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(singer->createEditorAndMakeActive());
        if (!editor) return false;
        bool hasPortrait = false;
        for (auto* child : editor->getChildren())
            if (auto* portrait = dynamic_cast<juce::ImageComponent*>(child); portrait && portrait->isVisible())
                hasPortrait = portrait->getImage().getPixelAt(0, 0) == juce::Colour(208,96,32);
        if (!hasPortrait) return false;
    }
    singer->prepareToPlay(48000, 256);
    singer->getStateInformation(state);
    auto saved = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    if (!saved || saved->getStringAttribute("voiceFolder") != dir.getFullPathName()) return false;
    juce::MidiBuffer events;
    events.addEvent(phoneMessage(1, 69, {0,velar}), 0);
    events.addEvent(juce::MidiMessage::noteOn(1, 69, juce::uint8(110)), 0);
    juce::AudioBuffer<float> block(2, 256);
    int crossings = 0;
    float prev = 0;
    double energy=0., inPhase=0., quadrature=0.;
    const auto* reference = bank->find({0,velar});
    for (int b = 0; b < 200; ++b) {
        singer->processBlock(block, events);
        events.clear();
        for (int i = 0; i < 256; ++i) {
            const float out = block.getSample(0, i);
            if (!std::isfinite(out)) return false;
            // Only the unvoiced portion keeps its original waveform; OTO may mark voiced material as consonant.
            double position=(b*256+i)*reference->rate/48000.;
            if (position < reference->voicedStart) {
                const float expected = reference->read(position, reference->rate / 48000);
                if (b >= 3 && std::abs(out - expected * (110.f / 127)) > .002f) return false;
            }
            if (b >= 50 && prev <= 0 && out > 0) ++crossings;
            if (b >= 50) {
                const auto phase = juce::MathConstants<double>::twoPi * 440. * (b*256+i) / 48000.;
                inPhase += out*std::cos(phase); quadrature += out*std::sin(phase); energy += out*out;
            }
            prev = out;
        }
    }
    if (std::abs(crossings - 352)>3) return false;
    // A transposed pure vowel must remain a single tone; a crossing count alone misses added harmonics.
    const auto fundamentalFraction = 2.*(inPhase*inPhase + quadrature*quadrature)/(38400.*energy);
    if (!(fundamentalFraction > .994)) return false;
    events.clear();
    events.addEvent(juce::MidiMessage::allSoundOff(1),0);
    events.addEvent(phoneMessage(1,45,{0,velar}),0);
    events.addEvent(juce::MidiMessage::noteOn(1,45,juce::uint8(110)),0);
    prev=0; crossings=0;
    for(int b=0;b<200;++b) {
        singer->processBlock(block,events); events.clear();
        for(int i=0;i<256;++i) {
            const float value=block.getSample(0,i);
            if(b>=50 && prev<=0 && value>0) ++crossings;
            prev=value;
        }
    }
    if (std::abs(crossings-88)>3 || !oto.deleteFile() || !wav.deleteFile()) return false;
    return testVowelResonance(dir);

}

static int sdkVoiceTest(const juce::File& score, const juce::File& reference, const juce::File& lower) {
    using namespace ostfstudio::singing;
    juce::MemoryBlock raw, expected;
    if (!score.loadFileAsData(raw) || !reference.loadFileAsData(expected)) return 101;
    const auto source=raw.toString();
    juce::MemoryBlock pasted(source.toRawUTF8(),source.getNumBytesAsUTF8());
    const auto ids=sdkScoreVoices(pasted);
    if (ids.size()!=2 || !ids.contains("voice.lead") || !ids.contains("voice.lower")) return 111;
    const auto duplicate=source.replace("voice.lower","voice.lead");
    if (!sdkScoreVoices({duplicate.toRawUTF8(),duplicate.getNumBytesAsUTF8()}).isEmpty()
        || !sdkScoreVoices(juce::MemoryBlock(1048577,true)).isEmpty()
        || !sdkScoreVoices(juce::MemoryBlock("{}",2)).isEmpty()) return 112;
    SdkJob job;
    if (!job.start(pasted,"voice.lead","extended",1)) {
        std::cerr << job.error << "\n";
        return 102;
    }
    if (!job.child.waitForProcessToFinish(120000)) return 103;
    if (job.child.getExitCode()!=0) {
        std::cerr << job.child.readAllProcessOutput() << "\n";
        return 104;
    }
    auto rendered=SdkTake::read(job.output.getFile(),job.label);
    if (!rendered || rendered->state!=expected) return 105;
    if (lower != juce::File{}) {
        juce::MemoryBlock other;
        SdkJob harmony;
        if (!lower.loadFileAsData(other) || other==expected
            || !harmony.start(pasted,"voice.lower","compact-wide",1)
            || !harmony.child.waitForProcessToFinish(120000)
            || harmony.child.getExitCode()!=0) return 115;
        auto checked=SdkTake::read(harmony.output.getFile(),harmony.label);
        if (!checked || checked->state!=other) return 116;
        std::cout << "Both SDK voice/profile pairs matched byte for byte\n";
    }
    auto edited=juce::JSON::parse(source);
    auto note=edited["tracks"][0]["clips"][0]["notes"].getArray()->getLast();
    note.getDynamicObject()->setProperty("pitch",71);
    auto unit=edited["lyrics"]["units"].getArray()->getLast();
    unit.getDynamicObject()->setProperty("text","Est");
    const auto updated=juce::JSON::toString(edited,true);
    juce::MemoryBlock changed(updated.toRawUTF8(),updated.getNumBytesAsUTF8());
    SdkJob rerender;
    if (!rerender.start(changed,"voice.lead","extended",2)
        || !rerender.child.waitForProcessToFinish(120000)
        || rerender.child.getExitCode()!=0) {
        std::cerr << rerender.child.readAllProcessOutput() << "\n";
        return 113;
    }
    auto second=SdkTake::read(rerender.output.getFile(),rerender.label);
    if (!second || second->first!=rendered->first || second->frames!=rendered->frames
        || rendered->frames<48000 || second->state==expected
        || std::memcmp(second->state.getData(),expected.getData(),24+48000*2)) return 114;
    std::cout << "Edited score changed PCM with stable origin, length and first second\n";
    Head head;
    std::unique_ptr<juce::AudioProcessor> plugin(createPluginFilter());
    plugin->setPlayHead(&head);
    plugin->setStateInformation(expected.getData(),int(expected.getSize()));
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
        if (!editor) return 117;
        auto* engine = dynamic_cast<juce::Label*>(editor->findChildWithID("singer-engine"));
        auto* back = editor->findChildWithID("sdk-return");
        if (!engine || !engine->getText().contains("Voice ready") || !back || !back->isEnabled()) return 118;
    }
    juce::MemoryBlock state;
    plugin->getStateInformation(state);
    auto broken=expected;
    static_cast<juce::uint8*>(broken.getData())[8]^=1;
    plugin->setStateInformation(broken.getData(),int(broken.getSize()));
    juce::MemoryBlock after;
    plugin->getStateInformation(after);
    if (state!=after) return 106;
    plugin.reset(createPluginFilter());
    plugin->setStateInformation(state.getData(),int(state.getSize()));
    plugin->setPlayHead(&head);
    const auto* pcm=static_cast<const juce::uint8*>(expected.getData())+24;
    auto sample=[&](size_t i) {
        if (i>=rendered->frames) return 0;
        int x=pcm[2*i]+256*pcm[2*i+1];
        return x>=32768 ? x-65536 : x;
    };
    for (int hz:{48000,44100,96000}) {
        plugin->prepareToPlay(hz,511);
        int nonzero=0;
        auto block=[&](int frame, int length, bool playing) {
            head.position.setTimeInSamples(frame);
            head.position.setIsPlaying(playing);
            juce::AudioBuffer<float> out(2,length);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1,69,juce::uint8(127)),0);
            plugin->processBlock(out,midi);
            if (!midi.isEmpty()) return false;
            for (int i=0;i<length;++i) {
                const auto numerator=juce::int64(frame+i)*48000;
                const auto at=numerator/hz-juce::int64(rendered->first);
                const auto rem=numerator%hz;
                float wanted=0;
                if (playing && at>=0 && at<juce::int64(rendered->frames))
                    wanted=float((sample(size_t(at))*double(hz-rem)+sample(size_t(at+1))*double(rem))/(hz*32768.));
                for (int ch=0;ch<2;++ch)
                    if (!(std::abs(out.getSample(ch,i)-wanted)<=(hz==48000 ? 0.f : 1.e-7f))) return false;
                if (wanted!=0) ++nonzero;
            }
            return true;
        };
        for (int i=0;i<6*hz;i+=511)
            if (!block(i,std::min(511,6*hz-i),true)) return 107;
        if (!nonzero || !block(hz,127,false) || !block(hz/2,257,true)) return 108;
        std::cout << "SDK " << hz << " Hz stereo matched, nonzero " << nonzero << "\n";
        plugin->releaseResources();
    }
    juce::XmlElement original("OSTFSinger");
    juce::AudioProcessor::copyXmlToBinary(original,state);
    plugin->setStateInformation(state.getData(),int(state.getSize()));
    plugin->prepareToPlay(48000,256);
    head.position.setTimeInSamples(24000);
    juce::AudioBuffer<float> silence(2,256);
    juce::MidiBuffer midi;
    plugin->processBlock(silence,midi);
    if (silence.getMagnitude(0,256)!=0) return 109;
    midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
    for (int n=0;n<20;++n) {
        plugin->processBlock(silence,midi);
        if (silence.getMagnitude(0,256)>0) return 0;
    }
    return 110;
}

static bool testSingerMonitor(const juce::File& screenshot = {}) {
    using namespace ostfstudio::singing;
    const auto word = juce::String::fromUTF8("\xe5\xa4\x9c\xe6\x98\x8e\xe3\x81\x91");
    auto packet = singerLyricMessage(1, 60, word);
    const auto size = packet.getSysExDataSize();
    if (!isSingerLyric(packet.getSysExData(), size)
        || juce::String::fromUTF8(readSingerLyric(packet.getSysExData(), size).data()) != word
        || isSingerLyric(packet.getSysExData(), size - 1))
        return false;
    std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
    singer->prepareToPlay(48000., 256);
    std::unique_ptr<juce::AudioProcessorEditor> editor(singer->createEditorIfNeeded());
    const auto* lyric = dynamic_cast<juce::Label*>(editor->findChildWithID("singer-monitor-lyric"));
    const auto* phone = dynamic_cast<juce::Label*>(editor->findChildWithID("singer-monitor-phone"));
    const auto* caption = dynamic_cast<juce::Label*>(editor->findChildWithID("singer-monitor-status"));
    if (!lyric || !phone || !caption) return false;
    for (auto id : {"sdk-render", "sdk-paste", "sdk-return", "singer-engine"}) {
        const auto* control = editor->findChildWithID(id);
        if (!control || !control->isVisible() || control->getBounds().isEmpty()
            || !editor->getLocalBounds().contains(control->getBounds())) return false;
    }

    juce::MidiBuffer messages;
    juce::AudioBuffer<float> audio(2, 256);
    const auto send = [&](int note, const juce::String& label, Phone reading) {
        messages.addEvent(singerLyricMessage(1, note, label), 0);
        addSingerPhone(messages, phoneMessage(1, note, reading, .48), 0);
        messages.addEvent(juce::MidiMessage::noteOn(1, note, juce::uint8(92)), 0);
        singer->processBlock(audio, messages);
    };
    const Phone last{0, vowelOnly, 0, vibrato, 90};
    send(58, juce::String::fromUTF8("\xe5\xa4\x9c"), {4, y});
    messages.addEvent(juce::MidiMessage::noteOff(1, 58), 0);
    send(59, juce::String::fromUTF8("\xe9\xa2\xa8"), {0, velar});
    messages.addEvent(juce::MidiMessage::noteOff(1, 59), 0);
    messages.addEvent(juce::MidiMessage::controllerEvent(1, 11, 103), 0);
    send(60, word, last);
    // Pump the editor's real timer on the message thread without starting a native app loop.
    const auto waitFor = [&](auto ready) {
        const auto end = juce::Time::getMillisecondCounterHiRes() + 2000.0;
        do {
            juce::Thread::sleep(10);
            juce::Timer::callPendingTimersSynchronously();
            if (ready()) return true;
        } while (juce::Time::getMillisecondCounterHiRes() < end);
        std::cerr << "Singer monitor: " << lyric->getText() << " / " << phone->getText()
                  << " / " << caption->getText() << '\n';
        return false;
    };
    if (!waitFor([&] { return lyric->getText() == word && phone->getText().endsWith("a")
        && caption->getText().contains("C4") && caption->getText().contains("480 ms"); })) return false;
    if (screenshot != juce::File{}) {
        juce::FileOutputStream out(screenshot);
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
            return false;
    }
    messages.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    for (int block = 0; block < 20; ++block) singer->processBlock(audio, messages);
    return waitFor([&] { return lyric->getText() == "Waiting for input"; });
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    using namespace ostfstudio::singing;
    if ((argc==4 || argc==5) && juce::String(argv[1])=="--sdk-voice")
        return sdkVoiceTest(juce::File(argv[2]),juce::File(argv[3]),argc==5 ? juce::File(argv[4]) : juce::File{});
    if (argc == 3 && juce::String(argv[1]) == "--capture-monitor")
        return testSingerMonitor(juce::File(juce::String::fromUTF8(argv[2]))) ? 0 : 201;
    if (argc == 4 && juce::String(argv[1]) == "--capture-sdk-monitor") {
        const juce::File file(juce::String::fromUTF8(argv[2]));
        const auto take = SdkTake::read(file, file.getFileNameWithoutExtension());
        if (!take) return 202;
        juce::XmlElement xml("OSTFSinger");
        xml.setAttribute("sdkLabel", take->label);
        xml.setAttribute("sdkPcm1", take->state.toBase64Encoding());
        juce::MemoryBlock state;
        juce::AudioProcessor::copyXmlToBinary(xml, state);
        std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
        singer->setStateInformation(state.getData(), int(state.getSize()));
        std::unique_ptr<juce::AudioProcessorEditor> editor(singer->createEditorIfNeeded());
        if (!editor) return 203;
        auto* back = dynamic_cast<juce::TextButton*>(editor->findChildWithID("sdk-return"));
        if (!back || !back->isEnabled() || !back->onClick) return 204;
        juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[3])));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed()
            || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), out))
            return 205;
        back->onClick();
        return back->isEnabled() ? 206 : 0;
    }
    // Dry first-part render from saved plug-in state, driving the host with the score tempo.
    if ((argc == 4 || argc == 5) && juce::String(argv[1]) == "--render-score") {
        const auto source = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[2])).loadFileAsString();
        const auto song = juce::JSON::parse(source);
        const auto parts = readParts(song);
        const auto& tempos = items(song["timeline"]["tempoChanges"]);
        if (parts.empty() || tempos.isEmpty()) return 1;
        constexpr int rate = 48000, block = 256;
        const auto ppq = parts.front().ppq;
        ostfstudio::TempoMap clock(ppq);
        struct Segment { juce::int64 sample; double beat, bpm; };
        std::vector<Segment> segments;
        for (const auto& event : tempos) {
            const juce::int64 tick = event["at"];
            const double bpm = double(event["bpm"]);
            if (!clock.append(tick, bpm)) return 1;
            const double sample = clock.secondsAt(tick)*rate;
            if (sample >= double(std::numeric_limits<juce::int64>::max())) return 1;
            segments.push_back({std::llround(sample),double(tick)/ppq,bpm});
        }
        double end = 0;
        for (const auto& syllable : parts.front().syllables) end = std::max(end, syllable.end);
        for (const auto& breath : parts.front().breaths) end = std::max(end, double(breath.end) / parts.front().ppq);
        Head head;
        head.position.setBpm(segments.front().bpm);
        head.position.setIsPlaying(true);
        juce::XmlElement state("OSTFSinger");
        state.setAttribute("builtinVoice", "mei");
        state.setAttribute("pitchExpressionDepth", 100);
        state.setAttribute("part", 0);
        state.addTextElement(source);
        juce::MemoryBlock data;
        juce::AudioProcessor::copyXmlToBinary(state, data);
        std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
        singer->setRateAndBufferSizeDetails(rate, block);
        singer->prepareToPlay(rate, block);
        singer->setPlayHead(&head);
        singer->setStateInformation(data.getData(), int(data.getSize()));
        // Reopen the saved part and its voice/expression settings on a fresh instance.
        data.reset();
        singer->getStateInformation(data);
        singer.reset(createPluginFilter());
        singer->setRateAndBufferSizeDetails(rate, block);
        singer->prepareToPlay(rate, block);
        singer->setPlayHead(&head);
        singer->setStateInformation(data.getData(), int(data.getSize()));
        const auto output = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[3]));
        if (output.exists()) return 11;
        juce::TemporaryFile temp(output);
        auto writer = wavWriter(temp.getFile(), rate);
        if (!writer) return 11;
        const double seconds = segments.size()==1 ? end*60/segments.front().bpm
                                : clock.secondsAt(std::llround(end*ppq));
        if (!std::isfinite(seconds) || (seconds+.25)*rate >= double(std::numeric_limits<juce::int64>::max())) return 1;
        const auto samples = juce::int64(std::ceil((seconds+.25)*rate));
        juce::int64 startSample = 0;
        if (argc == 5) {
            const juce::String value(argv[4]);
            if (value.isEmpty() || !value.containsOnly("0123456789")) return 1;
            const auto from = value.getLargeIntValue();
            if (from < 0 || from >= end*ppq) return 1;
            startSample = std::llround(clock.secondsAt(from)*rate);
        }
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> audio(2, block);
        size_t segment = 0;
        for (juce::int64 offset = startSample; offset < samples;) {
            while (segment+1 < segments.size() && segments[segment+1].sample <= offset) ++segment;
            const auto next = segment+1 < segments.size() ? std::min(samples,segments[segment+1].sample) : samples;
            const auto count = int(std::min<juce::int64>(block,next-offset));
            const auto& point = segments[segment];
            head.position.setBpm(point.bpm);
            head.position.setPpqPosition(point.beat + double(offset-point.sample)*point.bpm/(60*rate));
            juce::AudioBuffer<float> slice(audio.getArrayOfWritePointers(),2,count);
            slice.clear();
            midi.clear();
            singer->processBlock(slice, midi);
            if (!writer->writeFromAudioSampleBuffer(slice,0,count)) return 13;
            offset += count;
        }
        writer.reset();
        return temp.overwriteTargetFileWithTemporary() ? 0 : 13;
    }
    if (argc < 2 || argc > 4) return 1;
    {
        std::unique_ptr<juce::AudioProcessor> instance(createPluginFilter());
        instance->setRateAndBufferSizeDetails(48000, 1024);
        instance->prepareToPlay(48000, 1024);
        juce::MidiBuffer events;
        juce::AudioBuffer<float> sound(2, 1024);
        sound.clear();
        events.addEvent(breathMessage(2, {0, 1, .65, true}, .012), 85);
        instance->processBlock(sound, events);
        if (sound.getMagnitude(0,0,85) != 0 || sound.getRMSLevel(0,160,380) < .001
            || sound.getMagnitude(0,662,362) != 0) return 125;
        events.clear();
        events.addEvent(breathMessage(2, {0,1,1.,false}, .15), 0);
        events.addEvent(juce::MidiMessage::allSoundOff(2), 600);
        instance->processBlock(sound, events);
        if (sound.getMagnitude(0,200,400) <= 0 || sound.getMagnitude(0,600,424) != 0) return 125;
    }
    {
        constexpr int rate = 48000, block = 256;
        std::unique_ptr<juce::AudioProcessor> instance(createPluginFilter());
        instance->setRateAndBufferSizeDetails(rate, block);
        instance->prepareToPlay(rate, block);
        juce::AudioBuffer<float> sound(2, block);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 62, .8f), 0);
        for (int i = 0; i < 100; ++i) {
            sound.clear();
            instance->processBlock(sound, midi);
            midi.clear();
        }
        midi.addEvent(juce::MidiMessage::noteOff(1, 62), 0);
        int lastAudible = -1;
        for (int offset = 0; offset < rate / 10; offset += block) {
            sound.clear();
            instance->processBlock(sound, midi);
            midi.clear();
            for (int i = 0; i < block; ++i)
                if (std::abs(sound.getSample(0, i)) > 1.f / 32768) lastAudible = offset + i;
        }
        if (lastAudible < rate * .03 || lastAudible >= std::ceil(rate * instance->getTailLengthSeconds())) return 124;
    }
    {
        const auto score = juce::JSON::parse(juce::String::fromUTF8(R"({"tracks":[{"clips":[{"start":0,"notes":[{"id":"a","start":0,"duration":10},{"id":"b","start":10,"duration":10}]}]}],
            "lyrics":{"units":[{"id":"u","text":"っ"},{"id":"v","text":"し"}],"alignments":[{"unitIds":["u"],"noteIds":["a"]},{"unitIds":["v"],"noteIds":["b"]}]}})"));
        auto second = score["tracks"][0]["clips"][0]["notes"][1];
        auto following = score["lyrics"]["units"][1];
        auto closurePhone = [&] { return lyricsFor(score).at("a").front(); };
        const auto held = closurePhone();
        if (held.english != 32 || held.onset != closure
            || articulationPositions({{}, held, {}}, .45) != articulationPositions({{}, {0,closure}, {}}, .45)) return 121;
        second.getDynamicObject()->setProperty("start", 11);
        if (closurePhone().english) return 122;
        second.getDynamicObject()->setProperty("start", 9);
        if (closurePhone().english) return 122;
        second.getDynamicObject()->setProperty("start", 10);
        following.getDynamicObject()->setProperty("text", juce::String::fromUTF8("か"));
        if (closurePhone().english) return 122;
    }
    for (auto pair : {std::pair{U"か\u3099", U"が"}, {U"ハ\u309a", U"パ"}, {U"シ\u3099ャ", U"ジャ"}, {U"ウ\u3099", U"ヴ"}}) {
        auto makeText = [](const char32_t* raw) { juce::String s; while (*raw) s += juce::String::charToString(*raw++); return s; };
        const auto input = makeText(pair.first), expected = makeText(pair.second);
        const auto canonical = sungReading(expected, {}), combined = sungReading(input, {});
        if (composeKanaMarks(input) != expected || canonical.size() != 1 || combined.size() != 1
            || canonical.front().sampleKey() != combined.front().sampleKey()) return 120;
    }
    {
        RecordedMora::Wave a{}, b{};
        for (int i=0; i<RecordedMora::waveSize; ++i) {
            const auto angle = juce::MathConstants<double>::twoPi * i / RecordedMora::waveSize;
            a[i] = float(.8*std::sin(angle) + .2*std::sin(3*angle));
            b[(i+123)%RecordedMora::waveSize] = a[i];
        }
        if (RecordedMora::matchingPhaseOffset(a,b) != 123 || RecordedMora::matchingPhaseOffset(a,a) != 0) return 56;
    }
    // A bright upper partial above output Nyquist must not fold back into a second tone.
    RecordedMora bright;
    bright.period=64; bright.loopStart=256; bright.loopEnd=1024;
    for (int i=0;i<2048;++i) bright.frames.push_back(float(std::cos(juce::MathConstants<double>::twoPi*.375*i)));
    bright.preparePitchMarks();
    double foldedEnergy=0;
    for (int i=200;i<600;++i) {const auto x=bright.cycleSample(i,4.); foldedEnergy+=x*x;}
    if (foldedEnergy>0.1) return 40;
    RecordedMora nasal;
    nasal.period=80; nasal.loopStart=2000; nasal.loopEnd=3200; nasal.consonantFrames=1600;
    for(int i=0;i<4000;++i) nasal.frames.push_back(i<400 ? 0.f : float(.3*std::sin(juce::MathConstants<double>::twoPi*i/80)));
    nasal.preparePitchMarks();
    if(nasal.voicedStart<320 || nasal.voicedStart>560) return 41;
    if(nasal.vowelFirst>1750 || nasal.vowelLast<3600) return 42;
    RecordedMora recordedCV;
    recordedCV.rate=48000; recordedCV.voicedStart=480; recordedCV.vowelFirst=2400; recordedCV.vowelLast=17000;
    // A 40 ms recorded mouth opening finishes at 40 ms for both long notes
    // and live input. On a 20 ms note it reaches the vowel by 10 ms.
    for (double length : {0., .25, 1.})
        if (std::abs(recordedCV.sungPosition(.020,length,true)-1440.)>.001
            || std::abs(recordedCV.sungPosition(.040,length,true)-2400.)>.001) return 53;
    if (std::abs(recordedCV.sungPosition(.010,.020,true)-2400.)>.001
        || recordedCV.sungPosition(0.,1.,false)!=2400. || recordedCV.sungPosition(1.,1.,true)!=17000.) return 53;
    // The last 10 ms of this short syllable traverse 10 ms of recorded vowel.
    // A held note still traverses the full sustain and reaches its final frame.
    if (std::abs(recordedCV.sungPosition(.020,.020,true)-2880.)>.001
        || std::abs(recordedCV.sungPosition(.500,1.,false)-9700.)>.001) return 76;
    RecordedMora fricative;
    fricative.rate=24000; fricative.period=120; fricative.consonantFrames=1080;
    fricative.loopStart=4500; fricative.loopEnd=5940;
    unsigned noise=1;
    for (int i=0;i<9000;++i) {
        noise=noise*1664525u+1013904223u;
        fricative.frames.push_back(i<2400 ? float((double(noise)/2147483648.-1.)*.15)
            : float(.4*std::sin(juce::MathConstants<double>::twoPi*i/120)));
    }
    fricative.preparePitchMarks();
    std::cout << "100 ms frication, detected voicing at " << 1000.*fricative.voicedStart/fricative.rate << " ms\n";
    if (std::abs(fricative.voicedStart-2400)>240) return 50;
    const auto source = juce::File(juce::String::fromUTF8(argv[1])).loadFileAsString();
    const auto demoScore = juce::JSON::parse(source);
    const auto& scoreUnits = items(demoScore["lyrics"]["units"]);
    int englishUnits = 0;
    for (const auto& unit : scoreUnits) {
        const auto printed = unit["text"].toString();
        if (!printed.containsAnyOf("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")) continue;
        const auto reading = unit["pronunciation"].toString();
        if (reading.isEmpty()) return 40;
        for (auto c : reading) if (c < 0x30a1 || c > 0x30ff) return 40;
        ++englishUnits;
    }
    if (englishUnits < 100) return 40;
    const auto& phrases = items(demoScore["lyrics"]["phrases"]);
    if (std::none_of(phrases.begin(), phrases.end(), [](const auto& phrase) {
        return phrase["text"].toString() == "If the street lights all go out";
    })) return 41;
    const auto parts = readParts(demoScore);
    if (parts.empty() || parts.front().syllables.empty()) return 2;
    auto readingFor = [&](const juce::String& word) {
        for (const auto& unit : scoreUnits)
            if (unit["text"].toString().equalsIgnoreCase(word)) return unit["pronunciation"].toString();
        return juce::String{};
    };
    const auto streetReading = readingFor("street");
    const auto street = sungReading("Street",streetReading);
    if (street.size()!=4 || street[0].english!=31 || street[1].english!=33 || street[2].english
        || street[2].onset!=r || street[2].vowel!=1 || street[2].morae!=2 || street[3].english!=33) return 77;
    const auto streetEdges = articulationPositions(street,.337);
    // The second beat starts at 240 BPM and slows to 120 BPM halfway through.
    const auto acrossTempo = readParts(juce::JSON::parse(R"({"format":"OSTF","ppq":480,
      "timeline":{"tempoChanges":[{"at":0,"bpm":60},{"at":480,"bpm":240},{"at":720,"bpm":120}]},
      "lyrics":{"units":[{"id":"u","text":"street","pronunciation":"\u30b9\u30c8\u30ea\u30fc\u30c8"}],
                "alignments":[{"unitIds":["u"],"noteIds":["n"]}]},
      "tracks":[{"clips":[{"start":240,"notes":[{"start":240,"duration":480,"pitch":60,"id":"n"}]}]}]})"));
    if (acrossTempo.size()!=1 || acrossTempo.front().syllables.size()!=street.size()) return 84;
    const auto expectedEdges = articulationPositions(street,.375);
    double previousBeat=1.;
    for (size_t i=0; i<street.size(); ++i) {
        const auto& syllable=acrossTempo.front().syllables[i];
        const auto beat=syllable.end;
        const auto elapsed=beat<=1.5 ? (beat-1.)*.25 : .125+(beat-1.5)*.5;
        if (syllable.start!=previousBeat || beat<=previousBeat || std::abs(elapsed-expectedEdges[i+1]*.375)>1.e-8) return 84;
        previousBeat=beat;
    }
    if (previousBeat!=2.) return 84;
    const auto literalEdges = articulationPositions(lyricPhones(streetReading),.337);
    const auto nucleusMs = (streetEdges[3]-streetEdges[2])*337.;
    std::cout << "Street at 337 ms, written vowel before / after (ms): "
              << (literalEdges[3]-literalEdges[2])*337. << " / " << nucleusMs << '\n';
    if (nucleusMs<200. || streetEdges.front()!=0. || streetEdges.back()!=1.) return 77;
    for (const auto& [word, stop] : {std::pair{"Look", 24}, std::pair{"Let", 33}}) {
        const auto reading=readingFor(word);
        const auto sung=sungReading(word,reading);
        const auto literal=lyricPhones(reading);
        if (sung.size()!=2 || literal.size()!=3 || literal[1].onset!=closure
            || sung[0].sampleKey()!=literal[0].sampleKey() || (sung[1].english & 63)!=stop) return 85;
        const auto edges=articulationPositions(sung,.12);
        if (std::abs(edges[1]*.12-.088)>.0001 || edges.back()!=1.) return 85;
        if (sungReading(reading,reading).size()!=literal.size() || sungReading("stay",reading).size()!=literal.size()) return 85;
    }
    const auto notReading = readingFor("not");
    const auto notPhones = sungReading("not", notReading);
    const auto literalNot = lyricPhones(notReading);
    if (literalNot.size()!=3 || notPhones.size()!=2 || notPhones[0].sampleKey()!=literalNot[0].sampleKey()
        || notPhones[0].vowel!=4 || (notPhones[1].english & 63)!=33) return 86;
    const auto clockPhones = sungReading("clock", juce::String::fromUTF8("クロック"));
    if (clockPhones.size()!=3 || (clockPhones.front().english & 63)!=24 || clockPhones[1].onset!=r
        || clockPhones[1].vowel!=4 || (clockPhones.back().english & 63)!=24) return 86;
    const auto customNot = sungReading("not",juce::String::fromUTF8("ネット"));
    if (customNot.size()!=3 || customNot[0].vowel!=3 || customNot[1].onset!=closure
        || sungReading(notReading,notReading).size()!=literalNot.size()) return 86;
    const auto notEdges = articulationPositions(notPhones,.120);
    if (std::abs(notEdges[1]*.120-.088)>.0001) return 86;
    const auto lights = sungReading("lights",readingFor("lights"));
    const auto handsReading = readingFor("hands");
    const auto hands = sungReading("hands",handsReading);
    const auto punctuated = sungReading("\"Hands!\"", handsReading);
    const auto japanesePunctuation = sungReading(juce::String::fromUTF8("「Hands！」"), handsReading);
    if (japanesePunctuation.empty() || japanesePunctuation.size() != hands.size() || japanesePunctuation.back().english != 38) return 88;
    if (punctuated.size() != hands.size() || punctuated.back().english != 38
        || sungReading("hand,s",handsReading).back().english != 0) return 88;
    const auto literalHands = lyricPhones(handsReading);
    const auto explicitStop = sungReading("hands",juce::String::fromUTF8("ハンドズ"));
    if (hands.size()!=3 || literalHands.size()!=3 || hands.front().sampleKey()!=literalHands.front().sampleKey()
        || (hands[1].english & 63)!=27 || (hands[2].english & 63)!=38
        || explicitStop.size()!=4 || (explicitStop[2].english & 63)!=18
        || sungReading(handsReading,handsReading).back().english!=0) return 87;
    if (lights.size()!=4 || lights[0].onset!=r || lights[1].vowelTiming!=VowelTiming::offglide
        || lights[2].english!=33 || lights[3].english!=31) return 78;
    const auto flame = sungReading("flame",readingFor("flame"));
    if (flame.size()!=4 || flame[0].english!=20 || flame[1].onset!=r || flame[1].vowel!=3
        || flame[2].vowelTiming!=VowelTiming::offglide || flame[3].english!=26) return 78;
    // The demo spells "paper" and "little" across two notes; those fragments
    // also have unrelated pronunciations if looked up in isolation.
    const auto paperReading=readingFor("pa")+readingFor("per");
    const auto paper=sungReading("paper",paperReading);
    if (paper.size()!=3 || paper[0].vowelTiming!=VowelTiming::stressed || paper[1].vowelTiming!=VowelTiming::offglide
        || paper[2].onset!=pStop || paper[2].morae!=2) return 81;
    const auto paperEdges=articulationPositions(paper,.240);
    if (paperEdges.front()!=0. || paperEdges.back()!=1. || paperEdges[1]*240. < 82.) return 81;
    const auto customPaper=sungReading("paper",readingFor("pa")+readingFor("flame"));
    if (std::any_of(customPaper.begin(),customPaper.end(),[](auto& p){return p.vowelTiming!=VowelTiming::regular || p.english;})) return 81;
    const auto lyrics=lyricsFor(demoScore);
    const auto paired = juce::JSON::parse(R"({"lyrics":{"units":[{"id":"u2","text":"mi","start":96},{"id":"u1","text":"do","start":0}],"alignments":[{"unitIds":["u2","u1"],"noteIds":["n1","n2"]}]},"tracks":[{"clips":[{"start":0,"notes":[{"id":"n2","start":96},{"id":"n1","start":0}]}]}]})");
    const auto pairedPhones = lyricsFor(paired);
    const auto singleDo = sungReading("do",{});
    const auto singleMi = sungReading("mi",{});
    if (pairedPhones.at("n1").size() != singleDo.size() || pairedPhones.at("n2").size() != singleMi.size()
        || pairedPhones.at("n1").front().english != singleDo.front().english
        || pairedPhones.at("n2").front().english != singleMi.front().english) return 94;
    auto sungUnit=[&](const juce::String& fragment) -> const std::vector<Phone>& {
        for (const auto& unit : scoreUnits) if (unit["text"].toString()==fragment)
            for (const auto& a : items(demoScore["lyrics"]["alignments"]))
                if (a["unitIds"][0]==unit["id"]) return lyrics.at(a["noteIds"][0].toString());
        throw std::runtime_error("Demo lyric unit missing");
    };
    const auto& firstPaper=sungUnit("pa");
    const auto& endLittle=sungUnit("tle");
    if (firstPaper.size()!=2 || firstPaper.back().vowelTiming!=VowelTiming::offglide
        || endLittle.size()!=2 || endLittle.front().onset!=t || endLittle.front().vowel!=4 || endLittle.back().english!=25) return 82;
    std::cout<<"paper at 240 ms, written first vowel before / after (ms): "
             <<articulationPositions(lyricPhones(paperReading),.240)[1]*240.<<" / "<<paperEdges[1]*240.
             <<"; little coda at 337 ms: "<<(1.-articulationPositions(endLittle,.337)[1])*337.<<'\n';
    for (const auto& onlyKana : {sungReading(streetReading,{}), sungReading({},streetReading)}) {
        if (onlyKana.size()!=4 || onlyKana[0].vowelTiming!=VowelTiming::support
            || onlyKana[3].vowelTiming!=VowelTiming::support || onlyKana[3].english) return 80;
        const auto fast = articulationPositions(onlyKana,.337);
        if ((fast[3]-fast[2])*.337 < .175 || fast[1] <= 0. || fast[3] >= 1.) return 80;
        if (articulationPositions(onlyKana,.8)!=articulationPositions(lyricPhones(streetReading),.8)) return 80;
    }
    // Spelling alone cannot replace a different authored reading or rephrase Japanese lyrics.
    for (const auto& written : {streetReading,juce::String("flame"),juce::String("inventedword")}) {
        const auto literal=sungReading(written,streetReading);
        if (literal.size()!=4 || literal.front().english || literal.back().english || literal[2].morae!=2) return 79;
    }
    const auto kana = pronounce(juce::String::charToString(0x30ab) + juce::String::charToString(0x30bc));
    if (kana.size() != 2 || kana[0].vowel != 0 || kana[1].vowel != 3 || kana[1].onset != z) return 3;
    juce::String phrase;
    for (auto c : std::u32string_view(U"きゃっしーん")) phrase += juce::String::charToString(c);
    const auto morae = pronounce(phrase);
    if (morae.size() != 5 || morae[0].glide != 1 || morae[0].onset != velar || morae[1].onset != closure
        || morae[2].onset != sh || morae[3].vowel != 1 || morae[4].onset != moraN) return 8;
    const auto extended = lyricPhones(juce::String::fromUTF8("\xe3\x83\xaf\xe3\x83\xbc\xe3\x83\x89"));
    if (extended.size() != 2 || extended[0].morae != 2 || extended[1].onset != d) return 36;
    const auto kanaEdges = articulationPositions(extended, .45);
    if (std::abs(kanaEdges[1] - 2./3) > 1.e-8) return 37;
    const auto holds=lyricsFor(juce::JSON::parse(R"({"lyrics":{
      "units":[{"id":"a","text":"\u3048"},{"id":"n","text":"\u3093"},{"id":"h","text":"\u30fc"}],
      "alignments":[{"unitIds":["a"],"noteIds":["1","5"]},{"unitIds":["n"],"noteIds":["2"]},
                    {"unitIds":["h"],"noteIds":["3","4","6"]}]},
      "tracks":[{"clips":[{"start":0,"notes":[{"id":"1","start":0},{"id":"2","start":1},{"id":"3","start":2},
                   {"id":"4","start":3},{"id":"5","start":4},{"id":"6","start":5}]}]}]})"));
    if (holds.at("3").front().onset!=moraN || holds.at("4").front().onset!=moraN
        || holds.at("6").front().onset!=vowelOnly || holds.at("6").front().vowel!=3) return 52;
    // Even if the alignment lists notes out of order, the sung onset occurs
    // once and the glide and final /m/ are released on the last pitch.
    const auto melisma=lyricsFor(juce::JSON::parse(R"({"lyrics":{
      "units":[{"id":"word","text":"flame","pronunciation":"\u30d5\u30ec\u30a4\u30e0"}],
      "alignments":[{"unitIds":["word"],"noteIds":["end","begin","middle"]}]},
      "tracks":[{"clips":[{"start":240,"notes":[{"id":"middle","start":0},{"id":"end","start":120}]},
                          {"start":0,"notes":[{"id":"begin","start":0}]}]}]})"));
    const auto& attack=melisma.at("begin");
    const auto& hold=melisma.at("middle");
    const auto& lastPhones=melisma.at("end");
    if (attack.size()!=2 || attack.front().english!=20 || attack.back().onset!=r
        || hold.size()!=1 || hold.front().onset!=vowelOnly || hold.front().vowel!=3
        || lastPhones.size()!=3 || lastPhones.front().onset!=vowelOnly || lastPhones[1].vowelTiming!=VowelTiming::offglide
        || lastPhones.back().english!=26) return 83;
    const auto sing = lyricPhones("sing");
    if (sing.size() < 3 || sing.front().vowel != 1) return 38;
    if (!testRecordedVoice()) return 9;
    const auto& factory = VoiceBank::factory();
    for (auto alias : {"ウィ", "ウェ", "ウォ"}) {
        const auto phones = pronounce(juce::String::fromUTF8(alias), true);
        if (phones.size() != 1 || phones.front().onset != w) return 123;
        const auto phone = phones.front();
        const auto* recorded = factory.find(phone);
        if (!recorded || recorded == factory.find({phone.vowel, vowelOnly})
            || (phone.vowel == 4 && recorded == factory.find({4,w}))) return 123;
    }
    if (factory.sounds.size() < 90 || !factory.find({0,vowelOnly}) || !factory.find({1,sh})
        || !factory.find({3,m}) || !factory.find({4,n}) || !factory.find({4,velar,1})) return 16;
    bool hasScoop = false, hasVibrato = false, hasClosure = false;
    for (const auto& syllable : parts.front().syllables) {
        hasScoop |= syllable.phone.delivery == scoop && syllable.phone.intensity > 0;
        hasVibrato |= syllable.phone.delivery == vibrato && syllable.phone.intensity > 0;
        hasClosure |= syllable.phone.onset == closure;
    }
    if (!hasScoop || !hasVibrato || !hasClosure) return 10;
    std::unique_ptr<juce::AudioProcessor> singer(createPluginFilter());
    singer->setRateAndBufferSizeDetails(48000, 2048);
    singer->prepareToPlay(48000, 2048);
    juce::AudioBuffer<float> audio(2, 2048);
    juce::MidiBuffer midi;
    auto render = [&](Phone phone) {
        singer->reset(); midi.clear();
        midi.addEvent(phoneMessage(1,60,phone, phone.durationMs / 1000.),0);
        midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(105)),0);
        singer->processBlock(audio,midi);
        return juce::AudioBuffer<float>(audio);
    };
    // An isolated English /s/ or /t/ is borrowed from a Japanese CV. The
    // following recorded vowel must not become an extra pitched syllable.
    auto renderPhone = [&](Phone phone, int key, double duration=.16) {
        singer->reset();
        midi.clear();
        midi.addEvent(phoneMessage(1,key,phone,duration),0);
        midi.addEvent(juce::MidiMessage::noteOn(1,key,juce::uint8(105)),0);
        juce::AudioBuffer<float> rendered(2,7680);
        for (int pos=0; pos<rendered.getNumSamples(); pos+=256) {
            juce::AudioBuffer<float> slice(rendered.getArrayOfWritePointers(),2,pos,256);
            singer->processBlock(slice,midi);
            midi.clear();
        }
        return rendered;
    };
    for (int consonant : {31,33}) {
        Phone phone;
        phone.english=consonant;
        const auto low=renderPhone(phone,45), high=renderPhone(phone,69);
        double difference=0;
        for (int i=0; i<low.getNumSamples(); ++i)
            difference+=std::pow(low.getSample(0,i)-high.getSample(0,i),2);
        difference=std::sqrt(difference/low.getNumSamples());
        std::cout << "Mei English " << (consonant==31 ? "/s/" : "/t/") << " pitch-dependent RMS " << difference << '\n';
        if (low.getRMSLevel(0,0,7680)<.001f || difference>.0001) return 48;
    }
    const auto japaneseCV=renderPhone({0,sibilant},69);
    if (japaneseCV.getRMSLevel(0,5760,1920)<.01f) return 49;
    // English /pa ta ka/ with Mei. Give each stop 35 ms before its vowel.
    juce::AudioBuffer<float> stopPhrase(2, 3*5280+2400);
    juce::MidiBuffer stopEvents;
    const int stopKeys[]{60,62,64}, consonants[]{29,33,24};
    for (int i=0;i<3;++i) {
        const int at=i*5280,key=stopKeys[i];
        Phone consonant{0}; consonant.english=consonants[i];
        Phone vowel{0}; vowel.english=1;
        stopEvents.addEvent(phoneMessage(1,key,consonant,.035),at);
        stopEvents.addEvent(juce::MidiMessage::noteOn(1,key,juce::uint8(100)),at);
        stopEvents.addEvent(phoneMessage(1,key,vowel,.065),at+1680);
        stopEvents.addEvent(juce::MidiMessage::noteOff(1,key),at+4800);
    }
    singer->reset();
    for (int pos=0;pos<stopPhrase.getNumSamples();pos+=256) {
        const int count=std::min(256,stopPhrase.getNumSamples()-pos);
        juce::AudioBuffer<float> slice(stopPhrase.getArrayOfWritePointers(),2,pos,count);
        juce::MidiBuffer events;
        events.addEvents(stopEvents,pos,count,-pos);
        singer->processBlock(slice,events);
    }
    for (int i=0;i<3;++i) {
        const auto* cv=factory.find({0,i==0?pStop:i==1?t:velar});
        std::cout<<"Stop "<<consonants[i]<<" source attack ms "<<(cv?(cv->voicedStart-cv->attackFirst)*1000./cv->rate:0)
            <<" RMS at start / before vowel: "<<stopPhrase.getRMSLevel(0,i*5280,480)<<" / "<<stopPhrase.getRMSLevel(0,i*5280+1200,480)<<'\n';
        if (stopPhrase.getRMSLevel(0,i*5280+1200,480)<.003f) return 64;
    }
    if (stopPhrase.getMagnitude(0,5280+336,384)!=0.f
        || stopPhrase.getMagnitude(0,stopPhrase.getNumSamples()-960,960)!=0.f) return 65;
    if (argc==4 && juce::String(argv[3])=="stops-mei") {
        juce::File output(juce::String::fromUTF8(argv[2]));
        if (output.exists()) return 11;
        auto writer=wavWriter(output,48000);
        return writer && writer->writeFromAudioSampleBuffer(stopPhrase,0,stopPhrase.getNumSamples()) ? 0 : 13;
    }
    // A connected open vowel carries pitch across a note boundary; a fresh attack
    // starts at the written pitch. Measure the actual Mei waveform in both cases.
    auto vowelChange = [&](bool connected,int gapFrames=0,Phone incoming={0,vowelOnly},bool lateOff=false,int velocity=100,bool expression=false) {
        singer->reset(); midi.clear();
        if (connected) {
            midi.addEvent(phoneMessage(1,60,{0,vowelOnly},.16),0);
            midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
            singer->processBlock(audio,midi);
            midi.clear();
            if (!lateOff) midi.addEvent(juce::MidiMessage::noteOff(1,60),0);
            if (gapFrames) {
                juce::AudioBuffer<float> gap(2,gapFrames);
                singer->processBlock(gap,midi);
                midi.clear();
            }
        }
        midi.addEvent(phoneMessage(1,64,incoming,.16),0);
        midi.addEvent(juce::MidiMessage::noteOn(1,64,juce::uint8(velocity)),0);
        if (expression) {
            midi.addEvent(juce::MidiMessage::controllerEvent(1,11,98),0);
            midi.addEvent(juce::MidiMessage::pitchWheel(1,8240),0);
        }
        if (connected && lateOff)
            midi.addEvent(juce::MidiMessage::noteOff(1,60),0);
        singer->processBlock(audio,midi);
        return juce::AudioBuffer<float>(audio);
    };
    auto measuredHz = [](const juce::AudioBuffer<float>& sound, int start) {
        double best = -2.;
        int period = 0;
        for (int lag=130; lag<=200; ++lag) {
            double xy=0.,xx=0.,yy=0.;
            for (int i=start; i<start+250; ++i) {
                const auto x=sound.getSample(0,i),y=sound.getSample(0,i+lag);
                xy+=x*y; xx+=x*x; yy+=y*y;
            }
            const double corr=xy/std::sqrt(xx*yy+1e-20);
            if (corr>best) {best=corr; period=lag;}
        }
        return 48000./period;
    };
    const auto joined=vowelChange(true), detached=vowelChange(false);
    // Some hosts send the new note before the ending note at exactly the same frame.
    const auto reversed = vowelChange(true,0,{0,vowelOnly},true);
    float boundaryDifference=0;
    for (int i=0;i<joined.getNumSamples();++i)
        boundaryDifference=std::max(boundaryDifference,std::abs(joined.getSample(0,i)-reversed.getSample(0,i)));
    std::cout << "Same-frame MIDI ordering, peak waveform difference: " << boundaryDifference << '\n';
    if (boundaryDifference>1.e-6f) return 69;
    const auto expressive=vowelChange(true,0,{0,vowelOnly},false,100,true);
    const auto expressiveReversed=vowelChange(true,0,{0,vowelOnly},true,100,true);
    for (int i=0;i<expressive.getNumSamples();++i)
        if (std::abs(expressive.getSample(0,i)-expressiveReversed.getSample(0,i))>1.e-6f) return 74;
    auto expressionStep = [&](int channel, bool initiallySilent) {
        singer->reset();
        midi.clear();
        if (initiallySilent) midi.addEvent(juce::MidiMessage::controllerEvent(1,11,0),0);
        midi.addEvent(phoneMessage(1,60,{0,vowelOnly},.16),0);
        midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
        juce::AudioBuffer<float> held(2,1024);
        singer->processBlock(held,midi);
        midi.clear();
        midi.addEvent(juce::MidiMessage::controllerEvent(channel,11,0),128);
        singer->processBlock(held,midi);
        return held;
    };
    const auto reference = expressionStep(2,false);
    const auto faded = expressionStep(1,false);
    const auto earlyRatio = faded.getRMSLevel(0,128,48) / reference.getRMSLevel(0,128,48);
    std::cout << "CC11 to zero, level over first ms: " << earlyRatio << '\n';
    if (!(earlyRatio>.72f && earlyRatio<1.f) || reference.getRMSLevel(0,320,240)<.001f
        || faded.getMagnitude(0,320,240)>1.e-6f || expressionStep(2,true).getMagnitude(0,1024)>1.e-6f) return 75;
    const auto quieter=vowelChange(true,0,{0,vowelOnly},false,36);
    const double earlyGain=quieter.getRMSLevel(0,30,66)/joined.getRMSLevel(0,30,66);
    const double settledGain=quieter.getRMSLevel(0,700,250)/joined.getRMSLevel(0,700,250);
    std::cout << "Connected velocity 100 to 36, early / settled relative level: " << earlyGain << " / " << settledGain << '\n';
    if (earlyGain<.65 || earlyGain>1.1 || std::abs(settledGain-.36)>.02) return 70;
    auto tail = [&](int heldMs) {
        singer->reset();
        midi.clear();
        midi.addEvent(phoneMessage(1,60,{0,vowelOnly},heldMs*.001),0);
        midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
        for (int left=heldMs*48;left>0;) {
            const int frames=std::min(left,256);
            juce::AudioBuffer<float> body(2,frames);
            singer->processBlock(body,midi);
            left-=frames;
        }
        midi.addEvent(juce::MidiMessage::noteOff(1,60),0);
        juce::AudioBuffer<float> release(2,2400);
        singer->processBlock(release,midi);
        return release;
    };
    const auto clippedTail=tail(72), sungTail=tail(400);
    const auto tailLevel=sungTail.getRMSLevel(0,1440,240);
    std::cout << "Mei held vowel release, 30-35 ms RMS: " << tailLevel << '\n';
    if (clippedTail.getMagnitude(0,1440,960)!=0.f || tailLevel<.0005f
        || sungTail.getMagnitude(0,2160,240)!=0.f) return 71;
    // Zero-length retriggers keep host order; genuinely held notes can sound together.
    auto chordAttack=[&](bool low,bool high,bool zeroLength) {
        singer->reset();
        midi.clear();
        if (low) midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(32)),0);
        if (high) midi.addEvent(juce::MidiMessage::noteOn(1,64,juce::uint8(32)),0);
        if (zeroLength) midi.addEvent(juce::MidiMessage::noteOff(1,64),0);
        juce::AudioBuffer<float> result(2,2048);
        singer->processBlock(result,midi);
        return result;
    };
    const auto low=chordAttack(true,false,false), high=chordAttack(false,true,false);
    const auto chord=chordAttack(true,true,false), empty=chordAttack(false,true,true);
    if (empty.getMagnitude(0,0,2048)!=0 || low.getRMSLevel(0,0,2048)<.001 || high.getRMSLevel(0,0,2048)<.001) return 72;
    for (int i=0;i<2048;++i)
        if (std::abs(chord.getSample(0,i)-low.getSample(0,i)-high.getSample(0,i))>1.e-6f) return 73;
    const auto nasalJoin = vowelChange(true,0,{2,moraN});
    const auto nasalEarly = measuredHz(nasalJoin,50), nasalSettled = measuredHz(nasalJoin,1450);
    std::cout << "Mei connected nasal, onset / settled Hz: " << nasalEarly << " / " << nasalSettled << '\n';
    if (argc==4 && juce::String(argv[3])=="nasal-join") {
        juce::File output(juce::String::fromUTF8(argv[2]));
        if (output.exists()) return 11;
        auto writer=wavWriter(output,48000);
        return writer && writer->writeFromAudioSampleBuffer(nasalJoin,0,nasalJoin.getNumSamples()) ? 0 : 13;
    }
    if (nasalEarly<255. || nasalEarly>310. || std::abs(nasalSettled-329.63)>5.) return 68;
    // Four 72 ms sung notes with 8 ms of gate separation, followed by a real rest.
    // Keep the exact same MIDI and gain for before/after listening renders.
    singer->reset();
    juce::AudioBuffer<float> shortPhrase(2, 4*3840+2400);
    juce::MidiBuffer phraseEvents;
    const int phraseKeys[]{60,64,62,60};
    const Phone phrasePhones[]{{0,vowelOnly},{0,vowelOnly},{0,m},{1,vowelOnly}};
    for (int i=0; i<4; ++i) {
        phraseEvents.addEvent(phoneMessage(1,phraseKeys[i],phrasePhones[i],.072),i*3840);
        phraseEvents.addEvent(juce::MidiMessage::noteOn(1,phraseKeys[i],juce::uint8(100)),i*3840);
        phraseEvents.addEvent(juce::MidiMessage::noteOff(1,phraseKeys[i]),i*3840+3456);
    }
    for (int pos=0; pos<shortPhrase.getNumSamples(); pos+=256) {
        const int size=std::min(256,shortPhrase.getNumSamples()-pos);
        juce::AudioBuffer<float> part(shortPhrase.getArrayOfWritePointers(),2,pos,size);
        juce::MidiBuffer events;
        events.addEvents(phraseEvents,pos,size,-pos);
        singer->processBlock(part,events);
    }
    const double shortOnset=measuredHz(shortPhrase,3840+50), shortSettled=measuredHz(shortPhrase,3840+1450);
    const float nasalOnset=shortPhrase.getRMSLevel(0,7680,240);
    std::cout << "Mei short phrase, onset / settled Hz: " << shortOnset << " / " << shortSettled << '\n';
    if (shortOnset<255. || shortOnset>310. || std::abs(shortSettled-329.63)>5.
        || nasalOnset<.085f || shortPhrase.getMagnitude(0,shortPhrase.getNumSamples()-960,960) != 0.f) return 63;
    if (argc==4 && juce::String(argv[3])=="short-mei") {
        juce::File output(juce::String::fromUTF8(argv[2]));
        if (output.exists()) return 11;
        auto writer=wavWriter(output,48000);
        return writer && writer->writeFromAudioSampleBuffer(shortPhrase,0,shortPhrase.getNumSamples()) ? 0 : 13;
    }
    const auto early=measuredHz(joined,50), settled=measuredHz(joined,1450), fresh=measuredHz(detached,50);
    std::cout<<"Mei C4 to E4, connected onset / settled / fresh onset Hz: "<<early<<" / "<<settled<<" / "<<fresh<<'\n';
    if (!(early>255. && early<310. && std::abs(settled-329.63)<5. && std::abs(fresh-329.63)<5.)) return 57;
    auto* depth=dynamic_cast<juce::AudioParameterFloat*>(singer->getParameters()[0]);
    if (!depth || depth->paramID!="pitchExpressionDepth" || depth->get()!=100.f) return 58;
    const auto falling = renderPhone({0,vowelOnly,0,fall,127},64,.18);
    const auto attackPhrase = renderPhone({0,vowelOnly,0,attackAccent,127},64,.18);
    const auto dry = renderPhone({0,vowelOnly},64,.18);
    if (measuredHz(falling,7050) >= measuredHz(dry,7050)-5.
        || attackPhrase.getRMSLevel(0,240,960) <= dry.getRMSLevel(0,240,960)*1.05f) return 65;
    const Phone slide{0,vowelOnly,0,scoop,127};
    const auto full=renderPhone(slide,64);
    *depth=40.f;
    const auto subtle=renderPhone(slide,64);
    juce::MemoryBlock depthState; singer->getStateInformation(depthState);
    *depth=0.f;
    const auto straight=renderPhone(slide,64);
    const auto neutral=renderPhone({0,vowelOnly},64);
    const auto steadyVibrato=renderPhone({0,vowelOnly,0,vibrato,127},64);
    for (int i=0;i<neutral.getNumSamples();++i)
        if (straight.getSample(0,i)!=neutral.getSample(0,i) || steadyVibrato.getSample(0,i)!=neutral.getSample(0,i)) return 59;
    const auto fullHz=measuredHz(full,50), subtleHz=measuredHz(subtle,50), straightHz=measuredHz(straight,50);
    std::cout<<"Scored scoop, 100 / 40 / 0 percent onset Hz: "<<fullHz<<" / "<<subtleHz<<" / "<<straightHz<<'\n';
    if (!(fullHz+5.<subtleHz && subtleHz+3.<straightHz)) return 60;
    singer->setStateInformation(depthState.getData(),int(depthState.getSize()));
    if (depth->get()!=40.f) return 61;
    *depth=100.f;
    if (std::abs(measuredHz(vowelChange(true,768),50)-fresh)>5.
            || std::abs(measuredHz(vowelChange(true,0,slide),50)-fullHz)>5.) return 62;
    bool cleanStops = true;
    for (int consonant : {16,18,21}) { // English B, D, G
        Phone phone;
        phone.english = consonant;
        const auto sound = renderPhone(phone,60,.080);
        const auto closureLevel = sound.getRMSLevel(0,960,1920);
        const auto tailLevel = sound.getRMSLevel(0,5040,1920);
        std::cout << "Mei voiced stop " << consonant << " closure/tail RMS "
                  << closureLevel << " / " << tailLevel << '\n';
        cleanStops &= closureLevel > .001f && tailLevel < .0001f;
    }
    if (!cleanStops) return 55;
    // A short Japanese syllable must reach its pitched vowel while the key is held.
    const auto shortLow=renderPhone({1,sh},55,.045), shortHigh=renderPhone({1,sh},67,.045);
    double shortPitchDifference=0.;
    for (int frame=1440;frame<2160;++frame) shortPitchDifference+=std::pow(shortLow.getSample(0,frame)-shortHigh.getSample(0,frame),2);
    shortPitchDifference=std::sqrt(shortPitchDifference/720.);
    std::cout<<"Mei 45 ms shi, final 15 ms difference between pitches: "<<shortPitchDifference<<'\n';
    if (shortPitchDifference<.003) return 54;
    // At the end of an English nasal the mouth is still closed. Changing the
    // following vowel hint should not turn a held /m/, /n/ or /ng/ into it.
    const auto* nasalSample=factory.find({2,moraN});
    std::cout << "Mei recorded nasal: " << (nasalSample ? "available" : "absent") << '\n';
    bool closedNasals=nasalSample!=nullptr;
    for (int arpabet : {26,27,28}) {
        Phone beforeA{0}, beforeI{1};
        beforeA.english=beforeI.english=arpabet;
        const auto a=renderPhone(beforeA,60), i=renderPhone(beforeI,60);
        double difference=0;
        for (int frame=5760;frame<7680;++frame)
            difference+=std::pow(a.getSample(0,frame)-i.getSample(0,frame),2);
        difference=std::sqrt(difference/1920);
        std::cout << "Nasal " << arpabet << " sustained context difference " << difference
                  << ", level " << a.getRMSLevel(0,5760,1920) << '\n';
        closedNasals &= difference<.0005 && a.getRMSLevel(0,5760,1920)>.001f;
    }
    if (!closedNasals) return 51;
    auto accented = render({0,0,0,plain,0,65,250});
    auto unaccented = render({0,0,0,plain,0,1,250});
    if (!(accented.getRMSLevel(0,512,1536) > 1.04f * unaccented.getRMSLevel(0,512,1536))) return 30;
    // The same simple vowel must use the selected singer in either language.
    // The Japanese approximation of English AA differs only by its unstressed gain.
    const auto meiJapanese = render({0,vowelOnly,0,plain,0,0,250});
    auto distance = [](const auto& a,const auto& b,float gain) {
        double sum = 0;
        for (int i=0;i<a.getNumSamples();++i)
            sum += std::abs(a.getSample(0,i)*gain - b.getSample(0,i));
        return sum/a.getNumSamples();
    };
    if (distance(meiJapanese,unaccented,.94f) > .0001) return 31;
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(singer->createEditorAndMakeActive());
        juce::ComboBox* choice = nullptr;
        for (auto* child : editor->getChildren())
            if (child->getTitle() == "Singer voice") choice = dynamic_cast<juce::ComboBox*>(child);
        if (!choice || choice->getSelectedId() != 1) return 32;
        choice->setSelectedId(2,juce::sendNotificationSync);
        const auto kalJapanese = render({0,vowelOnly,0,plain,0,0,250});
        const auto kalEnglish = render({0,0,0,plain,0,1,250});
        const auto peak = kalJapanese.getMagnitude(0,0,2048);
        const auto sameSingerError = distance(kalJapanese,kalEnglish,.94f);
        const auto otherSingerError = distance(meiJapanese,kalJapanese,1);
        if (peak < .008f || sameSingerError > .0001 || otherSingerError < .005) {
            std::cerr << "KAL16 vowel peak " << peak << ", same singer difference " << sameSingerError
                      << ", other singer difference " << otherSingerError << '\n';
            return 33;
        }
        juce::MemoryBlock recall;
        singer->getStateInformation(recall);
        choice->setSelectedId(1,juce::sendNotificationSync);
        singer->setStateInformation(recall.getData(),int(recall.getSize()));
        dynamic_cast<juce::ChangeBroadcaster&>(*singer).dispatchPendingMessages();
        if (choice->getSelectedId() != 2 || distance(render({0,0,0,plain,0,1,250}),kalEnglish,1) > .0001) return 34;
        choice->setSelectedId(1,juce::sendNotificationSync);
    }
    const auto word = lyricPhones("light");
    const auto city = lyricsFor(juce::JSON::parse(R"({"lyrics":{
        "phrases":[{"id":"line","text":"city"}],
        "units":[{"id":"first","phraseId":"line","text":"ci"},{"id":"last","phraseId":"line","text":"ty"}],
        "alignments":[{"unitIds":["first"],"noteIds":["a"]},{"unitIds":["last"],"noteIds":["b"]}]}})"));
    if (city.at("a").size() != 2 || city.at("b").size() != 2
        || (city.at("a").front().english & 63) != 31 || (city.at("b").front().english & 63) != 33) return 21;
    if (word.size() != 3 || (word[0].english & 63) != 25 || (word[1].english & 63) != 6
        || (word[2].english & 63) != 33 || !isPhone(phoneMessage(1, 60, word[2]))) return 18;
    const auto timed = phoneMessage(1,60,word[1],.730);
    {
        Phone p{0,vowelOnly};
        p.setDelivery(attackAccent,110);
        p.windows[attackAccent-scoop] = {80,140,false};
        const auto packet = phoneMessage(1,60,p,.30);
        const auto* bytes = packet.getSysExData();
        if (packet.getSysExDataSize() != windowedPhoneBytes || !isPhoneData(bytes,windowedPhoneBytes)
            || isPhoneData(bytes,windowedPhoneBytes-1) || isPhoneData(bytes,0)
            || readSingerTime(bytes+40) != 80 || readSingerTime(bytes+43) != 140) return 131;
    }
    {
        ostfstudio::TempoMap clock(960);
        clock.append(0, 120.);
        clock.append(1440, 60.);
        Phone p{0, vowelOnly};
        p.delivery = vibrato;
        const auto planned = noteArticulation({p},"note",960,2400,clock,{},{{{"note",vibrato},{1200,1920,127}}});
        // The note starts at 0.5 s. The scored gesture spans 0.625–1.25 s.
        if (planned.phones.size()!=1 || planned.phones[0].vibratoStartMs!=125
            || planned.phones[0].vibratoEndMs!=750) return 130;
    }
    {
        auto p = word[1];
        p.vibratoStartMs = 370;
        p.vibratoEndMs = 600;
        juce::MidiBuffer events;
        addSingerPhone(events, phoneMessage(1,60,p,.730), 32);
        if (events.getNumEvents() != 2) return 129;
        auto at = events.cbegin();
        const auto legacy = (*at).getMessage();
        if ((*at).samplePosition != 32 || !isPhone(legacy) || legacy.getSysExDataSize() != 14
            || !std::equal(timed.getSysExData(), timed.getSysExData()+14, legacy.getSysExData())) return 129;
        ++at;
        if ((*at).samplePosition != 32 || !isPhone((*at).getMessage()) || (*at).getMessage().getSysExDataSize() != 20) return 129;
    }
    if (!isPhone(timed) || timed.getSysExDataSize()!=14
        || timed.getSysExData()[12] + 128*timed.getSysExData()[13] != 730) return 22;
    // The single-source splice starts at the last rendered sample of the previous phone.
    const auto previous = render(word[1]);
    const auto lastSample = previous.getSample(0,previous.getNumSamples()-1);
    midi.addEvent(phoneMessage(1,60,{1,0}),0);
    singer->processBlock(audio,midi);
    if (std::abs(audio.getSample(0,0)-lastSample) > 1.e-5f) return 23;
    const auto cluster = lyricPhones("fast");
    const auto timing = articulationPositions(cluster, .5);
    if (cluster.size() != 4 || timing[1] <= 1. - timing[3] || std::abs(timing.back() - 1.) > 1.e-10) return 27;
    const auto edges = articulationPositions(word, .8);
    if (edges[2] - edges[1] < .8 || edges.back() != 1.) return 19;
    const auto vowel = render(word[1]), stop = render(word[2]);
    if (vowel.getMagnitude(0, 0, 2048) <= .01f || stop.getMagnitude(0, 0, 2048) <= .001f) return 20;
    const auto a = render({0,0}), i = render({1,0}), scooped = render({0,0,0,scoop,100});
    // The voiced onset is pitch-synchronous immediately, including a sustained
    // note played live without an encoded phone duration.
    const auto* vowelA = factory.find({0,vowelOnly});
    if (!vowelA || vowelA->pitchMarks.size()<3) return 17;
    std::cout << "Factory A vowel, loop / voiced source (samples): "
              << vowelA->loopEnd - vowelA->period - vowelA->loopStart << " / "
              << vowelA->vowelLast - vowelA->vowelFirst << '\n';
    const int cycle = juce::roundToInt(48000. / juce::MidiMessage::getMidiNoteInHertz(60));
    double periodicError=0, energy=0;
    for (int n=600+cycle; n<a.getNumSamples(); ++n) {
        const double x=a.getSample(0,n), d=x-a.getSample(0,n-cycle);
        periodicError+=d*d; energy+=x*x;
    }
    if (energy<.001 || periodicError>energy*.55) {std::cerr << "Onset energy " << energy << ", period residual " << periodicError << ", pitch marks " << vowelA->pitchMarks.size() << '\n'; return 17;}
    double difference = 0;
    for (int n = 0; n < audio.getNumSamples(); ++n) difference += std::abs(a.getSample(0,n) - i.getSample(0,n));
    if (!std::isfinite(difference) || difference < 1) return 4;
    double inflection = 0;
    for (int n = 0; n < audio.getNumSamples(); ++n) inflection += std::abs(a.getSample(0,n) - scooped.getSample(0,n));
    if (!std::isfinite(inflection) || inflection < 1) return 15;
    Head head;
    singer->setPlayHead(&head);
    juce::XmlElement state("OSTFSinger");
    state.setAttribute("part",0); state.addTextElement(source);
    juce::MemoryBlock blob;
    juce::AudioProcessor::copyXmlToBinary(state,blob);
    singer->setStateInformation(blob.getData(),int(blob.getSize()));
    blob.reset(); singer->getStateInformation(blob);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter());
    restored->setRateAndBufferSizeDetails(48000,2048);
    restored->prepareToPlay(48000,2048); restored->setPlayHead(&head);
    restored->setStateInformation(blob.getData(),int(blob.getSize()));
    head.position.setBpm(100); head.position.setPpqPosition(parts.front().syllables.front().start);
    head.position.setIsPlaying(true); restored->processBlock(audio,midi);
    if (!(audio.getMagnitude(0,0,2048) > .01f)) return 5;
    head.position.setIsPlaying(false); restored->processBlock(audio,midi);
    if (audio.getMagnitude(0,0,2048) != 0) return 6;
    head.position.setIsPlaying(true); head.position.setPpqPosition(-2); restored->processBlock(audio,midi);
    if (audio.getMagnitude(0,0,2048) != 0) return 7;
    if (argc >= 3) {
        const bool bilingual = argc == 4 && juce::String(argv[3]).startsWith("bilingual-");
        const bool subtleBridge=argc==4 && juce::String(argv[3])=="bridge-mei-40";
        const bool bridge = argc == 4 && (juce::String(argv[3]) == "bridge-mei" || subtleBridge);
        if (bilingual || bridge) {
            state.setAttribute("builtinVoice",bridge ? "mei" : juce::String(argv[3]).fromFirstOccurrenceOf("-",false,false));
            state.setAttribute("pitchExpressionDepth",subtleBridge ? 40 : 100);
            juce::AudioProcessor::copyXmlToBinary(state,blob);
            restored->setStateInformation(blob.getData(),int(blob.getSize()));
        } else if (argc == 4) {
            juce::String error;
            const juce::File folder(juce::String::fromUTF8(argv[3]));
            auto bank = VoiceBank::load(folder, error);
            if (!bank || !bank->find({0,vowelOnly}) || !bank->find({0,velar})) return 14;
            std::cout << bank->sounds.size() << " Japanese CV samples loaded\n";
            state.setAttribute("voiceFolder", folder.getFullPathName());
            juce::AudioProcessor::copyXmlToBinary(state,blob);
            restored->setStateInformation(blob.getData(),int(blob.getSize()));
        }
        const auto file = juce::File(juce::String::fromUTF8(argv[2]));
        if (file.exists()) return 11;
        auto writer = wavWriter(file, 48000);
        if (!writer) return 11;
        const double bpm = double(juce::JSON::parse(source)["timeline"]["tempoChanges"][0]["bpm"]);
        if (!(bpm > 0)) return 12;
        head.position.setBpm(bpm);
        double start = parts.front().syllables.front().start;
        if (bridge || bilingual) {
            const auto score = juce::JSON::parse(source);
            const auto sections = items(score["timeline"]["sections"]);
            const auto it = std::find_if(sections.begin(), sections.end(), [&](const auto& s){ return s["name"].toString() == (bridge ? "Bridge" : "Pre-Chorus"); });
            if (it == sections.end()) return 39;
            start = double((*it)["start"]) / double(score["ppq"]);
        }
        for (int pos = 0; pos < int(16 * 60 * 48000 / bpm); pos += audio.getNumSamples()) {
            head.position.setPpqPosition(start + pos * bpm / (60 * 48000));
            restored->processBlock(audio,midi);
            if (!writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples())) return 13;
        }
    }
    if (argc == 2 && !testSingerMonitor()) { std::cerr << "Singer monitor mismatch\n"; return 201; }
    return 0;
}
