#include <juce_audio_processors/juce_audio_processors.h>
#include "../src/ui/InstrumentProgramWatch.h"
#include "ui/PreviewTransport.h"
#include <bitset>
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace {
std::bitset<16> litChannels(juce::AudioProcessorEditor& editor) {
    const auto image = editor.createComponentSnapshot(editor.getLocalBounds());
    const juce::Image::BitmapData pixels(image, juce::Image::BitmapData::readOnly);
    std::bitset<16> lit;
    for (int ch = 0; ch < 16; ++ch) {
        const int x = 16 + (2 * ch + 1) * (image.getWidth() - 32) / 32;
        for (int y = 0; y < image.getHeight(); ++y) {
            if (pixels.getPixelColour(x, y) == juce::Colour(0xff69dfb4)) {
                lit.set(ch);
                break;
            }
        }
    }
    return lit;
}

int checkDemoMeters(const juce::File& file) {
    juce::FileInputStream input(file);
    std::unique_ptr<ostfstudio::OstfpPreview> score;
    if (ostfstudio::readOstfpPreview(input, score).failed() || !score->savedMix) return 10;
    std::vector<PreviewTransport::TrackSetup> routes(score->trackLanes.size());
    std::vector<std::unique_ptr<juce::AudioProcessor>> instruments;
    std::vector<std::unique_ptr<juce::AudioProcessorEditor>> editors;
    const auto& mix = *score->savedMix;
    PreviewTransport transport;
    for (size_t i = 0; i < score->sourceTrackCount(); ++i) {
        routes[i].outputTrack = mix.midiRoutes[i].destination;
        routes[i].midiChannel = mix.midiRoutes[i].channel;
        if (mix.instruments[i]["name"].toString() == "OSTF GM Sound Module") {
            instruments.emplace_back(createPluginFilter());
            routes[i].instrument = instruments.back().get();
            editors.emplace_back(instruments.back()->createEditorIfNeeded());
            if (!editors.back()) return 12;
        }
        transport.setChannelMix(i, mix.tracks[i], true, 0);
    }
    if (editors.size() != 2) return 13;
    transport.setOutputMix(mix.routing);
    if (transport.preparePlayback(*score, routes, {}, 44100, 512).failed()) return 14;
    // At bar 17 the two GM instances play hook/brass/strings and bass/comp.
    // The remaining parts have their own FM, drum and wavetable instruments.
    transport.seekToTick(16LL * 4 * score->ppq);
    std::array<std::bitset<16>, 2> expected, seen;
    for (int ch : {1, 7, 8}) expected[0].set(ch - 1);
    for (int ch : {3, 6}) expected[1].set(ch - 1);
    juce::AudioBuffer<float> block(2, 512);
    bool simultaneous = false;
    for (int frame = 0; frame < 1600; ++frame) {
        transport.renderBlock(block.getArrayOfWritePointers(), 2, 512);
        if (frame % 12 != 0) continue;
        std::array<std::bitset<16>, 2> lit;
        for (size_t i = 0; i < editors.size(); ++i) {
            lit[i] = litChannels(*editors[i]);
            if ((lit[i] & ~expected[i]).any()) return 15;
            seen[i] |= lit[i];
        }
        simultaneous |= lit[0].count() >= 2 && lit[1].count() >= 2;
        if (block.getMagnitude(0, 512) > 0.001f && simultaneous && seen == expected) return 0;
    }
    std::cerr << "GM meter masks (Ch 16..1): " << seen[0] << " / " << seen[1]
              << ", simultaneous: " << simultaneous << '\n';
    return 16;
}
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc == 4 && juce::String(argv[1]) == "--capture") {
        std::unique_ptr<juce::AudioProcessor> gm(createPluginFilter());
        gm->prepareToPlay(48000, 256);
        std::unique_ptr<juce::AudioProcessorEditor> editor(gm->createEditorIfNeeded());
        juce::MidiBuffer notes;
        for (const auto [channel, program, note] : std::array<std::array<int, 3>, 7>{{
                {1, 0, 60}, {2, 33, 45}, {3, 17, 65}, {4, 26, 67}, {7, 48, 72}, {10, 0, 36}, {12, 81, 77}}}) {
            notes.addEvent(juce::MidiMessage::programChange(channel, program), 0);
            notes.addEvent(juce::MidiMessage::controllerEvent(channel, 10, 54 + channel * 2), 0);
            notes.addEvent(juce::MidiMessage::noteOn(channel, note, juce::uint8(107 - channel * 3)), 0);
        }
        juce::AudioBuffer<float> block(2, 256);
        gm->processBlock(block, notes);
        notes.clear();
        for (int i = 0; i < 9; ++i) gm->processBlock(block, notes);
        juce::Thread::sleep(105);
        juce::Timer::callPendingTimersSynchronously();
        auto capture = [&](const char* path) {
            const juce::File file(juce::String::fromUTF8(path));
            juce::MemoryOutputStream encoded;
            return juce::PNGImageFormat{}.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()), encoded)
                && file.replaceWithData(encoded.getData(), encoded.getDataSize());
        };
        if (!capture(argv[2])) return 20;
        auto* part = dynamic_cast<juce::Button*>(editor->findChildWithID("gm-channel-4"));
        if (!part) return 21;
        part->onClick();
        return capture(argv[3]) ? 0 : 22;
    }
    if (argc != 2) return 9;
    ostfstudio::VolumeUnit vu;
    constexpr int rate = 48000;
    std::vector<float> tone(rate);
    for (int i = 0; i < rate; ++i)
        tone[i] = float(std::sin(juce::MathConstants<double>::twoPi * 1000. * i / rate) * std::pow(10., -.9));
    vu.prepare(rate);
    if (std::abs(vu.process(tone.data(), rate, 1) - 1.f) > .015f) return 17;
    if (vu.process(tone.data(), rate, 0) > .001f) return 18;
    if (auto result = checkDemoMeters(juce::File(argv[1]))) return result;
    std::unique_ptr<juce::AudioProcessor> gm(createPluginFilter());
    gm->setRateAndBufferSizeDetails(48000,256);
    gm->prepareToPlay(48000,256);
    std::unique_ptr<juce::AudioProcessorEditor> editor(gm->createEditorIfNeeded());
    auto shows = [&](juce::String text) {
        for (auto* c : editor->getChildren())
            if (auto* l = dynamic_cast<juce::Label*>(c); l && l->getText().contains(text)) return true;
        return false;
    };
    std::vector<std::pair<int,int>> changes;
    ostfstudio::InstrumentProgramWatch watcher(*gm, [] { return true; }, [] { return true; },
        [&](int ch, int program) { changes.emplace_back(ch, program); });
    juce::MidiBuffer events;
    events.addEvent(juce::MidiMessage::programChange(2, 17), 0);
    juce::AudioBuffer<float> block(2,256);
    for (int ch : {2,4}) events.addEvent(juce::MidiMessage::noteOn(ch, 60 + ch, juce::uint8(100)), 0);
    gm->processBlock(block, events);
    events.clear();
    juce::Thread::sleep(400);
    gm->processBlock(block, events);
    juce::Timer::callPendingTimersSynchronously();
    if (!shows("EDIT CH 1") || !shows("Playing Ch: 2, 4")) return 1;
    if (litChannels(*editor) != std::bitset<16>(0b1010)) return 6;
    if (!changes.empty()) return 3;
    for (int ch = 1; ch <= 16; ++ch) {
        const auto number = juce::String(ch);
        auto* picker = dynamic_cast<juce::ComboBox*>(editor->findChildWithID("gm-program-" + number));
        auto* volume = dynamic_cast<juce::Slider*>(editor->findChildWithID("gm-control-" + number + "-0"));
        if (!picker || !picker->isVisible() || !volume || !volume->isVisible()) return 4;
        volume->setValue(63 + ch, juce::sendNotificationSync);
        if (ch == 1) picker->setSelectedId(36, juce::sendNotificationSync);
    }
    juce::Thread::sleep(100);
    juce::Timer::callPendingTimersSynchronously();
    if (changes != std::vector<std::pair<int,int>>{{1,35}}) return 5;
    auto* last = dynamic_cast<juce::Button*>(editor->findChildWithID("gm-channel-16"));
    auto* mixer = dynamic_cast<juce::Button*>(editor->findChildWithID("gm-mixer"));
    if (!last || !mixer) return 23;
    last->onClick();
    auto* partProgram = dynamic_cast<juce::ComboBox*>(editor->findChildWithID("gm-part-program"));
    auto* bankLsb = dynamic_cast<juce::Slider*>(editor->findChildWithID("gm-advanced-1"));
    auto* transpose = dynamic_cast<juce::Slider*>(editor->findChildWithID("gm-advanced-2"));
    auto* master = dynamic_cast<juce::Slider*>(editor->findChildWithID("gm-advanced-4"));
    if (!shows("EDIT CH 16") || last->isVisible() || !partProgram || !partProgram->isVisible()
        || !bankLsb || !bankLsb->isVisible() || !transpose || !transpose->isVisible() || !master || !master->isVisible()) return 24;
    partProgram->setSelectedId(57, juce::sendNotificationSync);
    bankLsb->setValue(1, juce::sendNotificationSync);
    transpose->setValue(12, juce::sendNotificationSync);
    master->setValue(8192, juce::sendNotificationSync);

    juce::MemoryBlock state;
    gm->getStateInformation(state);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter());
    restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    juce::MemoryBlock roundTrip;
    restored->getStateInformation(roundTrip);
    const auto xml = juce::AudioProcessor::getXmlFromBinary(roundTrip.getData(), static_cast<int>(roundTrip.getSize()));
    if (!xml || xml->getIntAttribute("p15") != 56 || xml->getIntAttribute("masterVolume") != 8192) return 25;
    int checked = 0;
    for (const auto* part : xml->getChildWithTagNameIterator("part")) {
        const auto ch = part->getIntAttribute("channel");
        if (part->getIntAttribute("c0") != 64 + ch || part->getIntAttribute("coarse") != (ch == 15 ? 76 : 64)
            || part->getIntAttribute("bankLsb") != (ch == 15 ? 1 : 0)) return 26;
        ++checked;
    }
    if (checked != 16) return 27;
    master->setValue(0, juce::sendNotificationSync);
    events.clear();
    gm->processBlock(block, events);
    if (block.getMagnitude(0, block.getNumSamples()) != 0.f) return 29;
    master->setValue(16383, juce::sendNotificationSync);
    gm->processBlock(block, events);
    if (block.getMagnitude(0, block.getNumSamples()) <= 0.f) return 30;
    mixer->onClick();
    if (!last->isVisible() || partProgram->isVisible()) return 28;
    gm->reset();
    juce::Thread::sleep(120);
    juce::Timer::callPendingTimersSynchronously();
    return shows("Playing Ch: -") ? 0 : 2;
}
