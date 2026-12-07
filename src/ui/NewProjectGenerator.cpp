#include "ui/MainComponent.h"
#include "BinaryData.h"
#include "plugins/tools/SectionPlan.h"
#include <array>
#include <regex>

namespace {
using namespace juce;
using ostfstudio::OstfpPreview;
using ostfstudio::tools::toolObject;

constexpr std::array<const char*, 12> roots{"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
constexpr auto generatorTitle = "New Project Generator";

struct Draft {
    String title;
    int bpm = 108, bars = 8, beats = 4, key = 0;
    bool minor = false;
    std::vector<int> progression;
};

Draft offlineDraft(const String& prompt) {
    const auto text = prompt.toLowerCase();
    const auto utf8 = text.toStdString();
    const auto contains = [&](std::initializer_list<const char*> words) {
        return std::any_of(words.begin(), words.end(), [&](const auto* word) { return text.contains(String::fromUTF8(word)); });
    };
    const auto number = [&](const std::regex& pattern, int fallback, int lower, int upper) {
        std::smatch match;
        return std::regex_search(utf8, match, pattern) ? std::clamp(String(match[1].str()).getIntValue(), lower, upper) : fallback;
    };
    const bool quiet = contains({"slow", "ballad", "calm", "ゆっくり", "静か", "バラード"});
    const bool fast = contains({"fast", "energetic", "速い", "アップテンポ"});
    Draft draft;
    draft.title = prompt.upToFirstOccurrenceOf("\n", false, false).trim().substring(0, 96);
    draft.minor = contains({"minor", "マイナー", "短調", "dark", "切ない"});
    static const std::regex tempoPattern(R"(\b(\d{2,3})\s*bpm\b)");
    static const std::regex lengthPattern(R"(\b(\d{1,3})\s*(?:bars?\b|小節))");
    static const std::regex keyPattern(R"((?:\bkey(?: of)?[ :]+|\bin\s+)([a-g])([#b]?)(?![a-z])|(?:^|\s)([a-g])([#b]?)\s*(?:major|minor|メジャー|マイナー|長調|短調))");
    draft.bpm = number(tempoPattern, quiet ? 74 : fast ? 138 : 108, 40, 220);
    draft.bars = number(lengthPattern, 8, 1, 64);
    draft.beats = contains({"3/4", "waltz", "ワルツ", "三拍子"}) ? 3 : 4;
    std::smatch key;
    if (std::regex_search(utf8, key, keyPattern)) {
        const std::string letter = key[1].matched ? key[1].str() : key[3].str();
        const std::string accidental = key[1].matched ? key[2].str() : key[4].str();
        static constexpr std::array letterPitches{9, 11, 0, 2, 4, 5, 7};
        draft.key = (12 + letterPitches[size_t(letter[0] - 'a')] + (accidental == "#" ? 1 : accidental == "b" ? -1 : 0)) % 12;
    } else if (draft.minor) draft.key = 9;
    if (contains({"jazz", "ジャズ"})) draft.progression = {2,5,1,6};
    else if (contains({"rock", "ロック"})) draft.progression = {1,4,6,5};
    else if (draft.minor) draft.progression = {1,6,3,7};
    else if (quiet) draft.progression = {1,6,4,5};
    else draft.progression = {1,5,6,4};
    return draft;
}

constexpr auto draftSchema = R"({"type":"object","additionalProperties":false,"required":["title","bpm","bars","beats","key","minor","degrees"],"properties":{
  "title":{"type":"string"},"bpm":{"type":"integer"},"bars":{"type":"integer"},"beats":{"type":"integer"},
  "key":{"type":"integer"},"minor":{"type":"boolean"},"degrees":{"type":"array","items":{"type":"integer"}}
}})";

std::optional<Draft> readAiDraft(const var& value) {
    const auto integer = [&](const char* name, int low, int high) {
        return value[name].isInt() && int(value[name]) >= low && int(value[name]) <= high;
    };
    const auto title = value["title"].toString().trim();
    const auto* degrees = value["degrees"].getArray();
    if (!value["title"].isString() || title.isEmpty() || title.length() > 96 || !integer("bpm",40,220)
        || !integer("bars",1,64) || !integer("beats",3,4) || !integer("key",0,11) || !value["minor"].isBool()
        || !degrees || degrees->isEmpty() || degrees->size() > int(value["bars"])) return {};
    Draft draft{title, int(value["bpm"]), int(value["bars"]), int(value["beats"]), int(value["key"]), bool(value["minor"]), {}};
    for (const auto& degree : *degrees) {
        if (!degree.isInt() || int(degree) < 1 || int(degree) > 7) return {};
        draft.progression.push_back(int(degree));
    }
    return draft;
}

struct Proposal {
    MemoryBlock bytes;
    String description, error;
};

Proposal makeProposal(const Draft& draft) {
    auto score = JSON::parse(String::fromUTF8(BinaryData::NewProject_ostf, BinaryData::NewProject_ostfSize));
    const auto ppq = int(score["ppq"]);
    const auto barTicks = ppq * draft.beats;
    const auto duration = draft.bars * barTicks;
    const std::array scale = draft.minor ? std::array{0,2,3,5,7,8,10} : std::array{0,2,4,5,7,9,11};
    Array<var> chords, notes, sections;
    StringArray labels;
    for (int bar = 0; bar < draft.bars; ++bar) {
        const auto degree = size_t(draft.progression[size_t(bar) % draft.progression.size()] - 1);
        const auto root = (draft.key + scale[degree]) % 12;
        const auto interval = [&](size_t offset) { return (12 + scale[(degree + offset) % 7] - scale[degree]) % 12; };
        const int third = interval(2), fifth = interval(4);
        const String label = String(roots[size_t(root)]) + (fifth == 6 ? "dim" : third == 3 ? "m" : "");
        const auto suffix = String(bar + 1);
        const int start = bar * barTicks;
        chords.add(toolObject({{"id","chord-" + suffix},{"label",label},{"start",start},{"duration",barTicks}}));
        labels.add(label);
        for (const int offset : {0,third,fifth}) {
            const int pitch = 48 + root + offset;
            notes.add(toolObject({{"id","note-" + suffix + "-" + String(pitch)},{"pitch",pitch},
                                  {"start",start},{"duration",barTicks - ppq / 16},{"velocity",offset == 0 ? 79 : 68}}));
        }
    }
    const int split = draft.bars >= 8 ? draft.bars / 2 * barTicks : duration;
    sections.add(toolObject({{"id","verse"},{"name",TRANS("Verse")},{"start",0},{"duration",split}}));
    if (split < duration)
        sections.add(toolObject({{"id","chorus"},{"name",TRANS("Chorus")},{"start",split},{"duration",duration-split}}));
    const String tonic(roots[size_t(draft.key)]);
    const auto mode = draft.minor ? "minor" : "major";
    auto& song = *score["song"].getDynamicObject();
    song.setProperty("title", draft.title);
    song.setProperty("key", toolObject({{"state","tonal"},{"mode",mode},{"label",tonic + " " + mode},
        {"tonic",toolObject({{"step",tonic.substring(0,1)},{"alter",tonic.endsWith("#") ? 1 : tonic.endsWith("b") ? -1 : 0}})}}));
    auto& timeline = *score["timeline"].getDynamicObject();
    timeline.setProperty("duration", duration);
    timeline.setProperty("sections", sections);
    timeline.setProperty("meterChanges", Array<var>{toolObject({{"at",0},{"numerator",draft.beats},{"denominator",4}})});
    timeline.setProperty("tempoChanges", Array<var>{toolObject({{"at",0},{"bpm",draft.bpm}})});
    score["harmony"].getDynamicObject()->setProperty("chords", chords);
    const auto clip = toolObject({{"id","backing-clip"},{"start",0},{"duration",duration},{"notes",notes}});
    score.getDynamicObject()->setProperty("tracks", Array<var>{toolObject({{"id","backing"},{"name",TRANS("Chord backing")},
        {"trackType","melodic"},{"clips",Array<var>{clip}}})});
    const auto text = JSON::toString(score, true);
    MemoryInputStream stream(text.toRawUTF8(), text.getNumBytesAsUTF8(), false);
    std::unique_ptr<OstfpPreview> checked;
    const auto status = ostfstudio::readOstfPreview(stream, checked);
    if (status.failed()) return {{}, {}, status.getErrorMessage()};
    return {checked->sourceScore, draft.title + "\n" + String(roots[size_t(draft.key)]) + " " + (draft.minor ? TRANS("Minor") : TRANS("Major"))
        + "  |  " + String(draft.bpm) + " BPM  |  " + String(draft.beats) + "/4  |  " + String(draft.bars) + " " + TRANS("bars")
        + "\n\n" + labels.joinIntoString("  /  "), {}};
}

class GeneratorPanel final : public Component {
public:
    using Generate = std::function<void(String, bool, std::function<void(Proposal)>)>;
    GeneratorPanel(Generate generate, std::function<void(MemoryBlock, Component&)> create, bool connected,
                   const ostfstudio::console::Finish& finish = ostfstudio::console::finishes[0])
        : style(finish), background(finish.background) {
        setLookAndFeel(&style);
        for (auto* editor : {&prompt, &preview}) {
            editor->setColour(TextEditor::backgroundColourId, background.brighter(.08f));
            editor->setColour(TextEditor::textColourId, ostfstudio::console::controlText);
        }
        for (auto* child : std::array<Component*, 6>{&prompt, &preview, &offline, &ai, &open, &info}) addAndMakeVisible(child);
        prompt.setMultiLine(true);
        prompt.setReturnKeyStartsNewLine(true);
        prompt.setTextToShowWhenEmpty(TRANS("Example: A quiet 8-bar A minor ballad at 76 BPM."), Colours::lightgrey);
        prompt.setTitle(TRANS("Project prompt"));
        prompt.setComponentID("generator-prompt");
        preview.setMultiLine(true);
        preview.setReadOnly(true);
        preview.setTitle(TRANS("Project preview"));
        info.setText(connected ? TRANS("Generate a draft to review its chords and timing.")
                               : TRANS("Offline is available. Use Studio AI settings to enable AI generation."), dontSendNotification);
        offline.setComponentID("generator-offline");
        ai.setComponentID("generator-ai");
        open.setComponentID("generator-open");
        ai.setEnabled(connected);
        open.setEnabled(false);
        const auto run = [this, generate, connected](bool online) {
            const auto text = prompt.getText().trim();
            if (text.isEmpty() || text.length() > 2000) {
                info.setText(TRANS("Enter a prompt between 1 and 2000 characters."), dontSendNotification);
                return;
            }
            proposal = {};
            preview.clear();
            open.setEnabled(false);
            ai.setEnabled(false);
            offline.setEnabled(false);
            prompt.setReadOnly(true);
            info.setText(TRANS("Generating project draft..."), dontSendNotification);
            generate(text, online, [safe = SafePointer<GeneratorPanel>(this), connected](Proposal next) {
                if (!safe) return;
                safe->proposal = std::move(next);
                safe->preview.setText(safe->proposal.description);
                safe->info.setText(safe->proposal.error.isEmpty() ? TRANS("Review the draft before opening it.")
                                                                 : safe->proposal.error, dontSendNotification);
                safe->open.setEnabled(!safe->proposal.bytes.isEmpty());
                safe->offline.setEnabled(true);
                safe->prompt.setReadOnly(false);
                safe->ai.setEnabled(connected);
            });
        };
        prompt.onTextChange = [this] { proposal = {}; preview.clear(); open.setEnabled(false); };
        offline.onClick = [run] { run(false); };
        ai.onClick = [run] { run(true); };
        open.onClick = [this, create] { if (!proposal.bytes.isEmpty()) create(proposal.bytes, *this); };
        setSize(650, 400);
    }
    ~GeneratorPanel() override { setLookAndFeel(nullptr); }
    void paint(Graphics& g) override { g.fillAll(background); }
    void resized() override {
        auto area = getLocalBounds().reduced(14);
        prompt.setBounds(area.removeFromTop(area.getHeight() / 3));
        auto actions = area.removeFromTop(42).reduced(0, 6);
        offline.setBounds(actions.removeFromLeft(145));
        ai.setBounds(actions.removeFromLeft(145).reduced(5, 0));
        open.setBounds(actions.removeFromRight(175));
        info.setBounds(area.removeFromBottom(32));
        preview.setBounds(area);
    }
private:
    ostfstudio::console::LookAndFeel style;
    Colour background;
    TextEditor prompt, preview;
    TextButton offline{TRANS("Generate offline")}, ai{TRANS("Generate with AI")}, open{TRANS("Open generated project")};
    Label info;
    Proposal proposal;
};
}

void MainComponent::showProjectGenerator() {
    if (recordTrack_) return;
    const auto safe = juce::Component::SafePointer<MainComponent>(this);
    auto generate = [safe](juce::String prompt, bool online, std::function<void(Proposal)> reply) {
        if (!safe) return;
        if (!online) { reply(makeProposal(offlineDraft(prompt))); return; }
        const auto connection = safe->activeAi_;
        if (!connection) { reply({{}, {}, TRANS("Connect Studio AI before generating.")}); return; }
        safe->aiConnectionWorker_.addJob([connection, prompt, reply] {
            juce::var data;
            const auto response = connection->request(
                "Compose a playable song outline. Return a title, BPM 40-220, 1-64 bars, beats per bar 3 or 4, tonic pitch class C=0 through B=11, "
                "minor true or false, and an array of diatonic chord degrees 1-7. Use one degree per bar or a short sequence to repeat. "
                "The user brief is:\n" + prompt, draftSchema, {}, data);
            Proposal proposal;
            if (response.failed()) proposal.error = response.getErrorMessage();
            else if (const auto draft = readAiDraft(data)) proposal = makeProposal(*draft);
            else proposal.error = TRANS("AI returned an invalid project draft. Try another prompt.");
            juce::MessageManager::callAsync([reply, proposal = std::move(proposal)]() mutable { reply(std::move(proposal)); });
        });
    };
    const auto generation = projectGeneration_;
    auto open = [safe, generation](juce::MemoryBlock bytes, juce::Component& panel) {
        auto owner = juce::Component::SafePointer<juce::Component>(&panel);
        if (!safe || safe->recordTrack_ || safe->projectGeneration_ != generation) {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS(generatorTitle),
                TRANS("The open project changed. Reopen the generator to continue."), TRANS("OK"), &panel);
            return;
        }
        auto apply = [safe, generation, bytes = std::move(bytes), owner](int accepted) {
            if (!accepted || !safe || !owner || safe->recordTrack_ || safe->projectGeneration_ != generation) return;
            juce::MemoryInputStream stream(bytes, false);
            if (safe->openPreview(stream, {}, true)) {
                safe->setWorkspaceMode(WorkspaceMode::arrangement);
                safe->markSessionEdited();
                if (!safe->loadGeneratedBackingInstrument())
                    safe->statusLabel_.setText(TRANS("Generated project opened. Choose an instrument for the chord backing."),
                                               juce::dontSendNotification);
                if (auto* window = owner->findParentComponentOfClass<juce::DialogWindow>()) window->exitModalState(1);
            }
        };
        if (safe->project_ && (safe->sessionEdited_ || safe->savedScore_ != safe->project_->sourceScore))
            juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS(generatorTitle),
                TRANS("Open the generated project and discard unsaved changes?"), TRANS("Open project"), TRANS("Cancel"),
                &panel, juce::ModalCallbackFunction::create(std::move(apply)));
        else apply(1);
    };
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new GeneratorPanel(std::move(generate), std::move(open), activeAi_ != nullptr, finish()));
    options.dialogTitle = TRANS(generatorTitle);
    options.dialogBackgroundColour = juce::Colour(finish().background);
    options.useNativeTitleBar = true;
    options.resizable = true;
    options.escapeKeyTriggersCloseButton = true;
    options.componentToCentreAround = this;
    options.launchAsync();
}

int checkProjectGenerator() {
    auto proposal = makeProposal(offlineDraft(String::fromUTF8("A minor 8小節 76 BPM 3/4")));
    if (!proposal.error.isEmpty() || proposal.bytes.isEmpty()) return 1;
    const auto score = JSON::parse(proposal.bytes.toString());
    if (score["harmony"]["chords"].size() != 8 || score["harmony"]["chords"][0]["label"] != "Am"
        || int(score["timeline"]["tempoChanges"][0]["bpm"]) != 76 || int(score["timeline"]["meterChanges"][0]["numerator"]) != 3
        || score["song"]["key"]["label"] != "A minor" || score["timeline"]["sections"].size() != 2 || score["tracks"][0]["clips"][0]["notes"].size() != 24) return 2;
    const auto valid = JSON::parse(R"({"title":"Quartet","bpm":111,"bars":4,"beats":4,"key":5,"minor":false,"degrees":[2,5,1]})");
    const auto ai = readAiDraft(valid);
    if (!ai || makeProposal(*ai).bytes.isEmpty() || readAiDraft(JSON::parse(R"({"bpm":40})"))) return 3;
    bool applied = false;
    GeneratorPanel panel([](String prompt, bool online, auto done) {
        if (online) done({{}, {}, "Test provider unavailable"});
        else done(makeProposal(offlineDraft(prompt)));
    }, [&](MemoryBlock bytes, Component&) { applied = !bytes.isEmpty(); }, true);
    auto* input = dynamic_cast<TextEditor*>(panel.findChildWithID("generator-prompt"));
    auto* offline = dynamic_cast<Button*>(panel.findChildWithID("generator-offline"));
    auto* online = dynamic_cast<Button*>(panel.findChildWithID("generator-ai"));
    auto* open = dynamic_cast<Button*>(panel.findChildWithID("generator-open"));
    if (!input || !offline || !online || !open || open->isEnabled()) return 4;
    input->setText("Quiet 8 bars in A minor at 76 BPM");
    offline->onClick();
    if (!open->isEnabled()) return 5;
    open->onClick();
    if (!applied) return 6;
    if (const auto path = SystemStats::getEnvironmentVariable("OSTF_GENERATOR_PNG", {}); path.isNotEmpty()) {
        FileOutputStream image{File(path)};
        if (!image.openedOk() || !image.setPosition(0) || image.truncate().failed()
            || !PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()), image)) return 7;
    }
    online->onClick();
    if (open->isEnabled() || !online->isEnabled() || !offline->isEnabled()) return 8;
    return 0;
}
