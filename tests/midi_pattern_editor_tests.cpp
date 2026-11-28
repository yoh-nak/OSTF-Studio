#include "../src/plugins/tools/MidiPattern.h"
#include "../src/plugins/tools/TrackTool.h"
#include <juce_audio_processors/juce_audio_processors.h>
using namespace juce;
using namespace ostfstudio::tools;
AudioProcessor *JUCE_CALLTYPE createPluginFilter();

namespace {
struct Fixture {
  unsigned capability;
  bool applied = false;
  var reply(const var &request) {
    if (request["action"] == "patternApply")
      applied =
          request["section"] == "selected" && request["stamp"] == "fixture";
    DynamicObject::Ptr response = new DynamicObject();
    auto s = request["settings"];
    pattern::Settings settings{int(s[0]), int(s[1]), int(s[2]),s.size()>3 ? int(s[3]) : 0};
    Array<var> notes;
    auto add = [&](int64 at, int64 end, int pitch, int64 before) {
      DynamicObject::Ptr note = new DynamicObject();
      note->setProperty("at", at);
      note->setProperty("end", end);
      note->setProperty("pitch", pitch);
      note->setProperty("before", before);
      notes.add(var(note.get()));
    };
    if (capability == rhythmNotes) {
      for (auto pulse : pattern::rhythm(0, 1920, settings))
        add(pulse.at, pulse.end, settings.extra, pulse.at);
    } else if (capability == arpeggioNotes) {
      std::vector<pattern::ArpStep> steps;
      pattern::arpeggiate(0, 1920, 3, 480, settings, 8192, steps);
      constexpr int pitches[]{60,64,67};
      for (const auto& step : steps) add(step.start,step.end,pitches[step.voice],0);
    } else if (capability == legatoNotes) {
      constexpr int pitches[]{60,62,64,67};
      for (int i=0;i<4;++i) {
        const auto at=i*480;
        add(at,pattern::legatoEnd(at,at+120,at+480,480,settings),pitches[i],at);
      }
    } else {
      constexpr int roots[]{60, 65, 67, 62};
      for (int i = 0; i < 4; ++i) {
        const int before = i * 480 + (i % 2 ? 26 : 41);
        if (capability == chordNotes)
          for (auto p : pattern::chord(roots[i], settings))
            add(before, before + 360, p, before);
        else if (capability == transposeNotes) {
          const auto pitch = pattern::transposePitch(roots[i], settings);
          add(before, before + 360, pitch, before);
          notes.getReference(notes.size() - 1).getDynamicObject()->setProperty("sourcePitch", roots[i]);
        } else {
          const auto at = pattern::quantize(before, 0, 1920, 480, settings);
          add(at, at + 300, roots[i], before);
        }
      }
    }
    response->setProperty("barStart", 0);
    response->setProperty("barEnd", 1920);
    response->setProperty("stamp", "fixture");
    response->setProperty("preview", notes);
    response->setProperty("count", notes.size());
    response->setProperty(
        "target", capability == rhythmNotes ? "Bar 1" : "4 selected notes");
    return var(response.get());
  }
};
} // namespace
int main(int argc, char **argv) {
  ScopedJuceInitialiser_GUI gui;
  std::unique_ptr<AudioProcessor> processor(createPluginFilter());
  void *raw = nullptr;
  if (processor->getVST3ClientExtensions()->queryIAudioProcessor(
          sectionToolId, &raw) != Steinberg::kResultOk)
    return 1;
  auto *tool = static_cast<SectionTool *>(raw);
  Fixture fixture{tool->capabilities()};
  SectionHost host{&fixture, [](void *context, const char *json, void *out,
                                SectionReply receive) {
                     const auto reply = static_cast<Fixture *>(context)->reply(
                         JSON::parse(json));
                     receive(out, JSON::toString(reply, true).toRawUTF8());
                   }};
  tool->attach(&host);
  tool->release();
  std::unique_ptr<AudioProcessorEditor> editor(
      processor->createEditorIfNeeded());
  auto *button =
      dynamic_cast<TextButton *>(editor->findChildWithID("apply-pattern"));
  if (!button || !button->isEnabled())
    return 2;
  if (argc == 2) {
    FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(
        String::fromUTF8(argv[1])));
    if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
        !PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds()), out))
      return 3;
  }
  button->onClick();
  return fixture.applied ? 0 : 4;
}
