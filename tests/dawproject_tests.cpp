#include "ui/DawProject.h"
#include <iostream>
#include <juce_audio_formats/juce_audio_formats.h>

namespace {
using namespace juce;
using namespace ostfstudio;
void check(bool ok, const String &message) {
    if (!ok)
        throw std::runtime_error(message.toStdString());
}
void ok(Result r) {
    check(r.wasOk(), r.getErrorMessage());
}
MemoryBlock archive(const String &xml) {
    ZipFile::Builder zip;
    zip.addEntry(std::make_unique<MemoryInputStream>(xml.toRawUTF8(), xml.getNumBytesAsUTF8(), true), 6, "project.xml",
                 {});
    MemoryOutputStream data;
    check(zip.writeToStream(data, nullptr), "fixture ZIP");
    return data.getMemoryBlock();
}
std::unique_ptr<OstfpPreview> read(const MemoryBlock &bytes) {
    MemoryInputStream s(bytes, false);
    StringArray warnings;
    std::unique_ptr<OstfpPreview> draft;
    ok(readDawProject(s, "Exchange.dawproject", draft, warnings));
    return draft;
}
MemoryBlock write(const OstfpPreview &p, const File &file) {
    MemoryOutputStream output;
    StringArray warnings;
    ok(writeDawProject(p, p.savedMix.value_or(SessionMix{}), output, warnings));
    check(file.replaceWithData(output.getData(), output.getDataSize()), "write exchange test output");
    return output.getMemoryBlock();
}
} // namespace
int dawProjectTests(const char *root, const char *output) try {
    using namespace juce;
    using namespace ostfstudio;
    const File dir(output);
    ok(dir.createDirectory());
    const String independent = R"(<Project version="1.0"><Application name="Fixture" version="1"/>
<Transport><Tempo id="t" unit="bpm" value="120"/><TimeSignature numerator="4" denominator="4"/></Transport>
<Structure><Track id="a" name="Keys" contentType="notes"><Channel role="regular" solo="true"><Pan id="pan1" unit="normalized" value=".25"/><Volume unit="linear" value=".5"/></Channel></Track></Structure>
<Arrangement><Lanes timeUnit="beats"><Lanes track="a"><Clips><Clip name="Motif" time="2" duration="4" playStart="1" loopStart="0" loopEnd="2"><Notes><Note channel="2" time="1" key="60" duration=".5" vel=".75"/></Notes></Clip></Clips><Points unit="normalized"><Target parameter="pan1"/><RealPoint time="0" value=".25" interpolation="hold"/><RealPoint time="3" value=".8" interpolation="hold"/></Points></Lanes></Lanes>
<Markers><Marker time="0" name="Intro"/><Marker time="4" name="Verse"/></Markers><TempoAutomation timeUnit="beats"><Target parameter="t"/><RealPoint time="4" value="90" interpolation="hold"/></TempoAutomation></Arrangement></Project>)";
    auto p = read(archive(independent));
    check(p->sourceTrackCount() == 1 && p->pitchedNotes[0].size() == 2 &&
              p->pitchedNotes[0][0].startTick == 2 * p->ppq && p->pitchedNotes[0][1].startTick == 4 * p->ppq &&
              p->durationTicks == 6 * p->ppq,
          "loop, offset or arrangement length");
    check(p->savedMix && p->savedMix->tracks[0].soloed && p->savedMix->tracks[0].pan == -.5f, "mixer");
    auto again = read(write(*p, dir.getChildFile("motif.dawproject")));
    check(again->pitchedNotes[0].size() == 2 && again->clock.bpmAt(4 * again->ppq) == 90 &&
              again->sourceMidiChannels[0] == 3 && again->pitchedNotes[0][0].velocity == 95,
          "round-trip notes, channel, tempo or velocity");
    const auto &pan = again->panAutomation.at(again->trackIds[0]);
    check(!pan.linear && pan.points.size() == 2 && pan.points[1].tick == 3 * again->ppq &&
              std::abs(pan.points[1].value - .6) < .00001,
          "pan automation");
    check(again->contextAt(TimelineLane::section, 4 * again->ppq) == "Verse", "section marker");
    for (const String bad :
         {independent.replace("version=\"1.0\"", "version=\"2.0\""), independent.replace("time=\"2\"", "time=\"NaN\""),
          independent.replace("<Notes>", "<Notes><Note time=\"0\" duration=\"1\" channel=\"17\" key=\"60\"/>")}) {
        auto bytes = archive(bad);
        MemoryInputStream s(bytes, false);
        StringArray warnings;
        auto *original = again.get();
        auto res = readDawProject(s, "Invalid.dawproject", again, warnings);
        check(res.failed() && original == again.get(), "malformed input replaced the open project");
    }
    // A second clip shares the first note timeline by ID and uses seconds across a tempo change.
    const auto alias = independent.replace("<Notes>", "<Notes id=\"shared\">")
                           .replace("</Clips>", "<Clip time=\"6\" duration=\"2\" reference=\"shared\"/></Clips>");
    auto linked = read(archive(alias));
    check(linked->pitchedNotes[0].size() == 3 && linked->pitchedNotes[0].back().startTick == 7 * linked->ppq,
          "linked clip reference");
    const auto seconds = independent.replace("<Clips>", "<Clips timeUnit=\"seconds\">")
                             .replace("time=\"2\" duration=\"4\" playStart=\"1\" loopStart=\"0\" loopEnd=\"2\"",
                                      "time=\"2\" duration=\"2\" contentTimeUnit=\"beats\"");
    auto timed = read(archive(seconds));
    check(timed->pitchedNotes[0][0].startTick == 5 * timed->ppq && timed->durationTicks == 7 * timed->ppq,
          "seconds through a tempo change");
    for (auto extension : {"flac", "aiff"}) {
        MemoryBlock sample;
        std::unique_ptr<OutputStream> dest = std::make_unique<MemoryOutputStream>(sample, false);
        AudioFormatManager formats;
        formats.registerBasicFormats();
        auto *fmt = formats.findFormatForFileExtension(extension);
        check(fmt != nullptr, "decoder fixture");
        auto encoder = fmt->createWriterFor(
            dest, AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(1).withBitsPerSample(16));
        AudioBuffer<float> signal(1, 2400);
        for (int i = 0; i < signal.getNumSamples(); ++i)
            signal.setSample(0, i, .2f * float(std::sin(i * .1)));
        check(encoder && encoder->writeFromAudioSampleBuffer(signal, 0, signal.getNumSamples()),
              "write compressed source");
        encoder.reset();
        const auto path = String("media/tone.") + extension;
        const auto xml = String("<Project version=\"1.0\"><Application name=\"test\" version=\"1\"/><Structure><Track "
                                "id=\"a\" contentType=\"audio\"/></Structure>") +
                         "<Arrangement><Lanes track=\"a\" timeUnit=\"seconds\"><Clips><Clip time=\"1\" "
                         "duration=\".04\" playStart=\".01\">"
                         "<Audio channels=\"1\" sampleRate=\"48000\" duration=\".05\"><File path=\"" +
                         path + "\"/></Audio></Clip></Clips></Lanes></Arrangement></Project>";
        ZipFile::Builder zip;
        zip.addEntry(std::make_unique<MemoryInputStream>(sample, false), 0, path, {});
        zip.addEntry(std::make_unique<MemoryInputStream>(xml.toRawUTF8(), xml.getNumBytesAsUTF8(), true), 0,
                     "project.xml", {});
        MemoryOutputStream bytes;
        check(zip.writeToStream(bytes, nullptr), "embedded audio archive");
        auto imported = read(bytes.getMemoryBlock());
        const auto &audio = imported->audio.at(0);
        check(audio.sampleRate == 48000 && audio.startFrame == 480 && audio.frameCount == 1920 &&
                  audio.startTick == 1920 && audio.path.endsWithIgnoreCase(".wav"),
              "convert embedded audio and retain source offset");
    }
    const auto demo = File(root).getChildFile("examples/demo-songs/paper-lantern-replies.ostfp");
    FileInputStream stream(demo);
    std::unique_ptr<OstfpPreview> source;
    ok(readOstfpPreview(stream, source));
    auto copy = read(write(*source, dir.getChildFile("paper-lantern.dawproject")));
    check(copy->title == source->title && copy->sourceTrackCount() == source->sourceTrackCount(),
          "demo track count/title");
    check(!copy->audio.empty() && copy->audio.size() == source->audio.size() && !copy->audio.front().embedded.isEmpty(),
          "demo embedded audio");
    for (size_t i = 0; i < copy->sourceTrackCount(); ++i)
        check(copy->pitchedNotes[i].size() == source->pitchedNotes[i].size() &&
                  copy->drumNotes[i].size() == source->drumNotes[i].size(),
              "demo note counts");
    MemoryOutputStream native;
    ok(writeOstfpPreview(*copy, *copy->savedMix, native));
    MemoryInputStream restore(native.getData(), native.getDataSize(), false);
    std::unique_ptr<OstfpPreview> reopened;
    ok(readOstfpPreview(restore, reopened));
    check(reopened->audio.size() == copy->audio.size(), "reopen converted OSTFP");
    std::cout << "DAWproject exchange passed\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << "\n";
    return 1;
}

int dawProjectFileTest(const char *input, const char *output) try {
    using namespace juce;
    using namespace ostfstudio;
    FileInputStream file{File(input)};
    std::unique_ptr<OstfpPreview> p;
    StringArray warnings;
    ok(readDawProject(file, File(input).getFileName(), p, warnings));
    auto copy = read(write(*p, File(output)));
    check(p->sourceTrackCount() == copy->sourceTrackCount() && p->audio.size() == copy->audio.size(),
          "foreign arrangement round trip");
    std::cout << copy->sourceTrackCount() << " tracks, " << copy->audio.size() << " audio regions\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << "\n";
    return 1;
}
