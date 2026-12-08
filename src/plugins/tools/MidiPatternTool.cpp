#include "../StudioToolEditor.h"
#include "MidiPattern.h"
#include "SectionToolPanel.h"
#include "SelectionToolProcessor.h"
#if !defined(OSTF_NATIVE_TOOL)
#include "StudioToolDiscovery.h"
#endif

namespace {
using namespace juce;
using namespace ostfstudio::tools;
#if defined(OSTF_NATIVE_TOOL)
constexpr unsigned capability = patternTools;
#elif OSTF_Transpose
constexpr auto kind = pattern::Kind::transpose;
constexpr auto capability = transposeNotes;
#elif OSTF_ChordTrigger
constexpr auto kind = pattern::Kind::chord;
constexpr auto capability = chordNotes;
#elif OSTF_RhythmGenerator
constexpr auto kind = pattern::Kind::rhythm;
constexpr auto capability = rhythmNotes;
#elif OSTF_Arpeggiator
constexpr auto kind = pattern::Kind::arpeggio;
constexpr auto capability = arpeggioNotes;
#elif OSTF_Legato
constexpr auto kind = pattern::Kind::legato;
constexpr auto capability = legatoNotes;
#else
constexpr auto kind = pattern::Kind::quantize;
constexpr auto capability = quantizeNotes;
#endif

class PatternProcessor final : public SelectionToolProcessor<capability> {
public:
  PatternProcessor(String label, pattern::Kind toolKind, unsigned toolCapability)
      : SelectionToolProcessor(std::move(label)), kind(toolKind), flags(toolCapability) {}
  const pattern::Kind kind;
#if defined(OSTF_NATIVE_TOOL)
  unsigned capabilities() const override { return flags; }
#elif OSTF_Transpose
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        if (!std::memcmp(id,draft::discovery_iid,16)) {
            constexpr auto descriptor=R"({"revisions":[1],"operations":[{"operation":"org.ostf.studio.transpose-notes","target":"note-selection","requiredHostFeatures":["org.ostf.studio.section-tool","edit-transaction"]}]})";
            *out=static_cast<draft::IToolDiscovery*>(new StudioToolDiscovery(descriptor));
            return Steinberg::kResultOk;
        }
        return SelectionToolProcessor::queryIAudioProcessor(id,out);
    }
#endif
    AudioProcessorEditor *createEditor() override;
private:
    const unsigned flags;
};

class Editor final : public ostfstudio::StudioToolEditor {
public:
  explicit Editor(PatternProcessor &processor)
      : StudioToolEditor(processor), proc(processor), kind(processor.kind) {
    title.setText(proc.name, dontSendNotification);
    title.setFont(FontOptions(22.f, Font::bold));
    for (auto *c : std::initializer_list<Component *>{&title, &choices, &status,
                                                      &refresh, &listen, &stop, &apply})
      addAndMakeVisible(c);
    auto saved = proc.settings.read();
    if (saved.isArray() && saved.size() >= 3) {
      pattern::Settings decoded{int(saved[0]), int(saved[1]), int(saved[2])};
      if (kind == pattern::Kind::rhythm) if (saved.size()>4) decoded.rotation=int(saved[4]);
      if (pattern::valid(kind, decoded))
        values = decoded;
      if (saved.size() > 3)
        selectedSound = saved[3].toString();
    }
    if (kind == pattern::Kind::transpose) {
      choices.setItems({{0,"−12"},{1,"−7"},{2,"0"},{3,"+7"},{4,"+12"}});
      setup(0, toolText("Fine (semitones)", "調整（半音）"), -12, 12, values.amount);
    } else if (kind == pattern::Kind::chord) {
      choices.setItems({{0, toolText("Major", "長三和音")},
                        {1, toolText("Minor", "短三和音")},
                        {2, "Sus4"},
                        {3, "7"},
                        {4, "Maj7"},
                        {5, "m7"}, {6, "Sus2"}, {7, "Dim"}, {8, "Aug"}});
      setup(0, toolText("Inversion", "転回形"), 0, 2, values.amount);
    } else if (kind == pattern::Kind::rhythm) {
      choices.setItems(
          {{8, "8"}, {12, "12"}, {16, "16"}, {24, "24"}, {32, "32"}});
      setup(0, toolText("Hits per bar", "小節内の打数"), 1, values.choice,
            values.amount);
      setup(1, toolText("MIDI pitch", "MIDI音高"), 0, 127, values.extra);
      setup(2, toolText("Rotate (steps)", "開始位置をずらす（ステップ）"), 0, values.choice-1, values.rotation);
    } else if (kind == pattern::Kind::arpeggio) {
      choices.setItems({{0, toolText("Up", "上行")}, {1, toolText("Down", "下行")},
                        {2, toolText("Up / Down", "往復")}});
      setup(0, toolText("Steps per quarter", "四分音符の分割数"), 1, 8, values.amount);
      setup(1, toolText("Gate (%)", "ゲート（%）"), 5, 100, values.extra);
    } else if (kind == pattern::Kind::legato) {
      choices.setItems({{0, "100%"}, {1, "90%"}, {2, "75%"}});
      setup(0, toolText("Max gap (quarters)", "最大間隔（四分音符）"), 1, 16, values.amount);
    } else {
      choices.setItems(
          {{0, "1/4"}, {1, "1/8"}, {2, "1/16"}, {3, "1/8 T"}, {4, "1/16 T"}});
      setup(0, toolText("Strength (%)", "補正量（%）"), 0, 100, values.amount);
      setup(1, toolText("Swing (%)", "スウィング（%）"), 0, 50, values.extra);
    }
    addChildComponent(kit);
    kit.setTitle(toolText("Drum sound", "ドラム音色"));
    kit.onChange = [this] {
      const int i = kit.getSelectedItemIndex();
      if (i >= 0 && i < soundIds.size()) {
        selectedSound = soundIds[i];
        changed();
      }
    };
    choices.select(values.choice);
    choices.changed = [this](int choice) {
      values.choice = choice;
      if (kind == pattern::Kind::rhythm) {
        values.rotation %= choice;
        sliders[2].setRange(0,choice-1,1);
        sliders[2].setValue(values.rotation,dontSendNotification);
        values.amount = std::min(values.amount, choice);
        sliders[0].setRange(1, choice, 1);
        sliders[0].setValue(values.amount, dontSendNotification);
      }
      changed();
    };
    refresh.setButtonText(
        kind == pattern::Kind::rhythm
            ? toolText("Read cursor bar", "カーソルの小節を取得")
            : toolText("Read selection", "選択を取得"));
    refresh.onClick = [this] { preview(); };
    listen.setButtonText(toolText("Audition","試聴"));
    stop.setButtonText(toolText("Stop","停止"));
    listen.onClick=[this] {
      const auto reply=request("patternListen");
      if (reply.hasProperty("error")) {preview();status.setText(reply["error"].toString(),dontSendNotification);}
    };
    stop.onClick=[this] {request("stop");};
    apply.setComponentID("apply-pattern");
    apply.setButtonText(toolText("Apply", "適用"));
    apply.onClick = [this] {
      const auto reply = request("patternApply");
      if (reply.hasProperty("error")) {
        preview();
        status.setText(reply["error"].toString(), dontSendNotification);
      } else
        preview();
    };
    setResizable(true, true);
    setResizeLimits(560, 310, 1200, 780);
    setSize(700, 380);
    preview();
  }
  void resized() override {
    auto area = getLocalBounds().reduced(16);
    auto header = area.removeFromTop(34);
    refresh.setBounds(header.removeFromRight(150));
    title.setBounds(header);
    area.removeFromTop(5);
    choices.setBounds(area.removeFromTop(32));
    area.removeFromTop(6);
    for (int i = 0; i < 3; ++i)
      if (labels[i].isVisible()) {
        auto row = area.removeFromTop(32);
        labels[i].setBounds(row.removeFromLeft(135));
        sliders[i].setBounds(row);
        if (i == 1)
          kit.setBounds(row);
      }
    auto foot = area.removeFromBottom(32);
    apply.setBounds(foot.removeFromRight(104));
    stop.setBounds(foot.removeFromRight(64).reduced(2));
    listen.setBounds(foot.removeFromRight(90).reduced(2));
    status.setBounds(foot);
    graph = area.reduced(1, 7);
  }
  void paint(Graphics &g) override {
    StudioToolEditor::paint(g);
    g.setColour(ostfstudio::console::ToolPalette(face).surface);
    g.fillRoundedRectangle(graph.toFloat(), 5);
    auto area = graph.reduced(10);
    if (const auto *notes = snapshot["preview"].getArray();
        notes && !notes->isEmpty()) {
      int lo = 127, hi = 0;
      int64 first = (*notes)[0]["at"], last = first + 1;
      for (const auto &n : *notes) {
        lo = std::min(lo, int(n["pitch"]));
        hi = std::max(hi, int(n["pitch"]));
        if (kind==pattern::Kind::transpose) {
          lo=std::min(lo,int(n.getProperty("sourcePitch",n["pitch"])));
          hi=std::max(hi,int(n.getProperty("sourcePitch",n["pitch"])));
        }
        first = std::min(first, std::min(int64(n["at"]), int64(n["before"])));
        last = std::max(last, int64(n["end"]));
      }
      if (kind == pattern::Kind::rhythm) {
        first = snapshot["barStart"];
        last = snapshot["barEnd"];
        if (last <= first)
          return;
      }
      auto x = [&](int64 at) {
        return area.getX() +
               area.getWidth() * float(double(at - first) / (last - first));
      };
      if (kind == pattern::Kind::rhythm) {
        for (int i = 0; i < values.choice; ++i) {
          const float pos =
              area.getX() + float(i) * area.getWidth() / values.choice;
          g.setColour(Colour(i == 0 ? 0xff81a3b2 : 0xff3a515e));
          g.drawVerticalLine(roundToInt(pos), float(area.getY() + 14),
                             float(area.getBottom()));
          if (values.choice <= 16 || i % 2 == 0) {
            g.setColour(Colour(0xffb9cbd2));
            g.setFont(12.f);
            g.drawText(String(i + 1), roundToInt(pos) + 2, area.getY(), 24, 14,
                       Justification::centredLeft);
          }
        }
      }
      float row = std::min(14.f, float(area.getHeight()) / (hi - lo + 1));
      for (auto &n : *notes) {
        float y = area.getCentreY() +
                  (0.5f * (hi + lo) - int(n["pitch"])) * row - row / 2;
        g.setColour(Colour(0xff84ddc2));
        g.fillRect(x(n["at"]), y + 2,
                   std::max(2.f, x(n["end"]) - x(n["at"]) - 1),
                   std::max(2.f, row - 4));
        if (kind==pattern::Kind::transpose) {
          const float sourceY=y+(int(n["pitch"])-int(n.getProperty("sourcePitch",n["pitch"])))*row;
          g.setColour(Colour(0xffffbd69));
          g.drawHorizontalLine(roundToInt(sourceY+row/2),x(n["at"]),x(n["end"]));
        }
        if (kind == pattern::Kind::quantize) {
          g.setColour(Colour(0xffffbd69));
          g.fillRect(x(n["before"]), y, 2.f, row);
        }
      }
    } else {
      g.setColour(Colour(0xffb9cbd2));
      g.drawFittedText(
          emptyMessage(),
          area, Justification::centred, 2);
    }
  }

private:
  String emptyMessage() const {
    if (snapshot.hasProperty("error")) return snapshot["error"].toString();
    if (kind == pattern::Kind::rhythm)
      return toolText("This bar already contains the requested hits.", "この小節には指定した打点があります。");
    if (int(snapshot["selected"]) == 0)
      return toolText("Select notes in the piano roll, then read the selection.", "ピアノロールでノートを選び、「選択を取得」を押してください。");
    if (kind == pattern::Kind::arpeggio)
      return toolText("Select simultaneous notes long enough for a full cycle.", "1巡できる長さの和音を選択してください。");
    if (kind == pattern::Kind::legato)
      return toolText("Select consecutive notes in one clip within the maximum gap.", "同じクリップで最大間隔以内に続くノートを選択してください。");
    return toolText("The selection already matches these settings.", "選択したノートはすでにこの設定に一致しています。");
  }
  PatternProcessor &proc;
  const pattern::Kind kind;
  pattern::Settings values = pattern::defaults(kind);
  var snapshot;
  ComboBox kit;
  StringArray soundIds;
  String selectedSound;
  Label title, status, labels[3];
  Slider sliders[3];
  ToolTabs choices;
  TextButton refresh, listen, stop, apply;
  Rectangle<int> graph;
  void setup(int i, String caption, int low, int high, int current) {
    auto &slider = sliders[i];
    addAndMakeVisible(slider);
    addAndMakeVisible(labels[i]);
    labels[i].setText(caption, dontSendNotification);
    slider.setTitle(caption);
    slider.setRange(low, high, 1);
    slider.setValue(current, dontSendNotification);
    slider.setSliderStyle(Slider::LinearHorizontal);
    slider.setTextBoxStyle(Slider::TextBoxRight, false, 52, 23);
    slider.onValueChange = [this, i] {
      const int value=int(sliders[i].getValue());
      if (i==0) values.amount=value;
      else if (i==1) values.extra=value;
      else values.rotation=value;
      changed();
    };
  }
  var encode() const {
    Array<var> result{values.choice, values.amount, values.extra};
    if (kind==pattern::Kind::rhythm) if (values.rotation) result.add(values.rotation);
    return result;
  }
  var request(const String &action) {
    if (!proc.host.request)
      return toolObject(
          {{"error",
            toolText(
                "Open this tool on a MIDI track in OSTF Studio.",
                "OSTF StudioのMIDIトラックでこのツールを開いてください。")}});
    auto msg = toolObject({{"action", action},
                           {"section", "selected"},
                           {"slot", selectedSound},
                           {"settings", encode()},
                           {"stamp", snapshot["stamp"]}});
    var reply;
    proc.host.request(proc.host.context, JSON::toString(msg, true).toRawUTF8(),
                      &reply, [](void *out, const char *bytes) {
                        *static_cast<var *>(out) =
                            JSON::parse(String::fromUTF8(bytes));
                      });
    return reply;
  }
  void changed() {
    request("stop");
    Array<var> state{values.choice,values.amount,values.extra,selectedSound};
    if (kind==pattern::Kind::rhythm) state.add(values.rotation);
    proc.settings.replace(state);
    request("settingsChanged");
    preview();
  }
  void preview() {
    snapshot = request("patternPreview");
    if (kind == pattern::Kind::rhythm) {
      const auto drums = snapshot["drums"];
      const bool useKit = drums.size() > 0;
      kit.setVisible(useKit);
      sliders[1].setVisible(!useKit);
      labels[1].setText(useKit ? toolText("Drum sound", "ドラム音色")
                               : toolText("MIDI pitch", "MIDI音高"),
                        dontSendNotification);
      if (useKit) {
        kit.clear(dontSendNotification);
        soundIds.clear();
        for (int i = 0; i < drums.size(); ++i) {
          soundIds.add(drums[i]["id"].toString());
          kit.addItem(drums[i]["label"].toString(), i + 1);
        }
        selectedSound = snapshot["slot"].toString();
        kit.setSelectedItemIndex(soundIds.indexOf(selectedSound),
                                 dontSendNotification);
      }
      resized();
    }
    auto message = snapshot["error"].toString();
    if (message.isEmpty())
      message = snapshot["target"].toString() + "  ·  " +
                snapshot["count"].toString() +
                toolText(" changes", " 件の変更");
    status.setText(message, dontSendNotification);
    status.setTooltip(message);
    apply.setEnabled(int(snapshot["count"]) > 0);
    listen.setEnabled(apply.isEnabled());
    repaint();
  }
};
AudioProcessorEditor *PatternProcessor::createEditor() {
  return new Editor(*this);
}
} // namespace
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeTranspose() {
    return std::make_unique<PatternProcessor>("OSTF Transpose", pattern::Kind::transpose, transposeNotes);
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeChordTrigger() {
    return std::make_unique<PatternProcessor>("OSTF Chord Trigger", pattern::Kind::chord, chordNotes);
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeRhythmGenerator() {
    return std::make_unique<PatternProcessor>("OSTF Rhythm Generator", pattern::Kind::rhythm, rhythmNotes);
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeQuantize() {
    return std::make_unique<PatternProcessor>("OSTF Quantize", pattern::Kind::quantize, quantizeNotes);
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeArpeggiator() {
    return std::make_unique<PatternProcessor>("OSTF Arpeggiator", pattern::Kind::arpeggio, arpeggioNotes);
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeLegato() {
    return std::make_unique<PatternProcessor>("OSTF Legato", pattern::Kind::legato, legatoNotes);
}
#else
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new PatternProcessor(JucePlugin_Name, kind, capability);
}
#endif
