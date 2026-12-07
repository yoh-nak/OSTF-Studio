#include "ui/MainComponent.h"
#include "BinaryData.h"
#include "plugins/tools/SectionPlan.h"
#include <array>
#include "plugins/tools/project-generator/Draft.h"
#include "ui/OptionalToolModule.h"
#define OSTF_NATIVE_TOOL 1
#include "plugins/tools/SelectionToolProcessor.h"

namespace {
using namespace juce;
using ostfstudio::OstfpPreview;
using ostfstudio::tools::toolObject;

constexpr std::array<const char*, 12> roots{"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
constexpr auto generatorTitle = "New Project Generator";

using namespace ostfstudio::projectgenerator;

constexpr auto draftSchema = R"({"type":"object","additionalProperties":false,"required":["title","bpm","bars","beats","key","minor","degrees"],"properties":{
  "title":{"type":"string"},"bpm":{"type":"integer"},"bars":{"type":"integer"},"beats":{"type":"integer"},
  "key":{"type":"integer"},"minor":{"type":"boolean"},"degrees":{"type":"array","items":{"type":"integer"}}
}})";

struct Proposal {
    MemoryBlock bytes;
    String error;
    std::optional<Draft> draft;
};

struct Chord {
    int root, third, fifth;
    String label() const {
        return String(roots[size_t(root)]) + (fifth == 6 ? "dim" : third == 3 ? "m" : "");
    }
};

Chord chordFor(const Draft& draft, int degree) {
    const auto i = size_t(degree - 1);
    const std::array scale = draft.minor ? std::array{0,2,3,5,7,8,10} : std::array{0,2,4,5,7,9,11};
    const auto interval = [&](size_t offset) { return (12 + scale[(i + offset) % 7] - scale[i]) % 12; };
    return {(draft.key + scale[i]) % 12, interval(2), interval(4)};
}

int verseBars(const Draft& draft) { return draft.bars >= 8 ? draft.bars / 2 : draft.bars; }

Proposal makeProposal(const Draft& draft) {
    auto score = JSON::parse(String::fromUTF8(BinaryData::NewProject_ostf, BinaryData::NewProject_ostfSize));
    const auto ppq = int(score["ppq"]);
    const auto barTicks = ppq * draft.beats;
    const auto duration = draft.bars * barTicks;
    Array<var> chords, notes, sections;
    for (int bar = 0; bar < draft.bars; ++bar) {
        const auto [root, third, fifth] = chordFor(draft, draft.progression[size_t(bar) % draft.progression.size()]);
        const auto label = Chord{root, third, fifth}.label();
        const auto suffix = String(bar + 1);
        const int start = bar * barTicks;
        chords.add(toolObject({{"id","chord-" + suffix},{"label",label},{"start",start},{"duration",barTicks}}));
        for (const int offset : {0,third,fifth}) {
            const int pitch = 48 + root + offset;
            notes.add(toolObject({{"id","note-" + suffix + "-" + String(pitch)},{"pitch",pitch},
                                  {"start",start},{"duration",barTicks - ppq / 16},{"velocity",offset == 0 ? 79 : 68}}));
        }
    }
    const int split = verseBars(draft) * barTicks;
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
    if (status.failed()) return {{}, status.getErrorMessage(), {}};
    return {checked->sourceScore, {}, draft};
}

class GeneratorModule {
public:
    bool open() {
        const auto file = ostfstudio::projectgenerator::generatorModuleFile();
        if (!file.existsAsFile() || !library.open(file.getFullPathName())) return false;
        generate = reinterpret_cast<GenerateDraft>(library.getFunction(entryPoint));
        return generate != nullptr;
    }
    Proposal run(const String& input, bool online) {
        std::array<char, 8192> output{};
        const auto count = generate(int(online), input.toRawUTF8(), int(input.getNumBytesAsUTF8()), output.data(), int(output.size()));
        if (count > 0 && count <= int(output.size())) {
            if (const auto draft = readAiDraft(JSON::parse(String::fromUTF8(output.data(), count)))) return makeProposal(*draft);
        }
        return {{}, TRANS("The generator returned an invalid project draft."), {}};
    }
private:
    juce::DynamicLibrary library;
    GenerateDraft generate = nullptr;
};

class GeneratorEditor final : public juce::AudioProcessorEditor {
public:
    GeneratorEditor(juce::AudioProcessor& processor, std::unique_ptr<juce::Component> content)
        : AudioProcessorEditor(processor), panel(std::move(content)) {
        addAndMakeVisible(*panel);
        setSize(panel->getWidth(), panel->getHeight());
        setResizable(true, false);
        setResizeLimits(720, 500, 1600, 1000);
    }
    void resized() override { panel->setBounds(getLocalBounds()); }
private:
    std::unique_ptr<juce::Component> panel;
};

class GeneratorProcessor final : public ostfstudio::tools::SelectionToolProcessor<ostfstudio::tools::globalScope> {
public:
    using MakePanel = std::function<std::unique_ptr<juce::Component>()>;
    explicit GeneratorProcessor(MakePanel make) : SelectionToolProcessor("New Project Generator"), makePanel(std::move(make)) {}
    juce::AudioProcessorEditor* createEditor() override { return new GeneratorEditor(*this, makePanel()); }
private:
    MakePanel makePanel;
};

class GeneratorPanel final : public Component {
public:
    using Generate = std::function<void(String, bool, std::function<void(Proposal)>)>;
    GeneratorPanel(Generate generate, std::function<void(MemoryBlock, Component&)> create, bool connected,
                   const ostfstudio::console::Finish& finish = ostfstudio::console::finishes[0])
        : style(finish), background(finish.background), surface(finish.panel), accent(finish.accent) {
        setLookAndFeel(&style);
        for (auto* child : std::array<Component*, 12>{&prompt, &offline, &ai, &open, &info, &title, &tempo,
              &length, &meter, &key, &mode, &viewport}) addAndMakeVisible(child);
        for (auto* editor : {&prompt, &title}) {
            editor->setColour(TextEditor::backgroundColourId, background.darker(.24f));
            editor->setColour(TextEditor::textColourId, ostfstudio::console::controlText);
            editor->setColour(TextEditor::outlineColourId, surface);
            editor->setColour(TextEditor::focusedOutlineColourId, accent);
        }
        prompt.setMultiLine(true);
        prompt.setReturnKeyStartsNewLine(true);
        prompt.setIndents(9, 8);
        prompt.setTextToShowWhenEmpty(juce::translate("Example: A quiet 8-bar A minor ballad at 76 BPM.",
            "Example: A minor, 76 BPM, 8 bars"), accent.withAlpha(.7f));
        prompt.setTitle(TRANS("Project prompt"));
        prompt.setComponentID("generator-prompt");
        title.setTitle(TRANS("Song title"));
        title.setComponentID("generator-title");
        title.setInputRestrictions(96);
        for (auto* control : {&tempo, &length}) {
            control->setSliderStyle(Slider::IncDecButtons);
            control->setTextBoxStyle(Slider::TextBoxLeft, false, 48, 28);
            control->onValueChange = [this] { reviseSettings(); };
        }
        tempo.setRange(40, 220, 1);
        tempo.setTitle(TRANS("Tempo (BPM)"));
        tempo.setComponentID("generator-tempo");
        length.setRange(1, 64, 1);
        length.setTitle(TRANS("Bars"));
        length.setComponentID("generator-bars");
        meter.addItem("3/4", 3);
        meter.addItem("4/4", 4);
        meter.setTitle(TRANS("Time signature"));
        for (int i = 0; i < int(roots.size()); ++i) key.addItem(roots[size_t(i)], i + 1);
        key.setTitle(TRANS("Key"));
        mode.addItem(TRANS("Major"), 1);
        mode.addItem(TRANS("Minor"), 2);
        mode.setTitle(TRANS("Mode"));
        for (auto* control : {&meter, &key, &mode}) control->onChange = [this] { reviseSettings(); };
        title.onReturnKey = title.onFocusLost = [this] { reviseSettings(); };

        viewport.setViewedComponent(&grid, false);
        viewport.setScrollBarsShown(true, false);
        info.setText(TRANS("Choose a starting point or write your own brief."), dontSendNotification);
        offline.setComponentID("generator-offline");
        ai.setComponentID("generator-ai");
        open.setComponentID("generator-open");
        open.setColour(TextButton::buttonColourId, surface.interpolatedWith(accent, .34f));
        ai.setEnabled(connected);
        open.setEnabled(false);
        setFieldsEnabled(false);
        const auto run = [this, generate, connected](bool online) {
            const auto text = prompt.getText().trim();
            if (text.isEmpty() || text.length() > 2000) {
                info.setText(TRANS("Enter a prompt between 1 and 2000 characters."), dontSendNotification);
                return;
            }
            clearDraft();
            for (auto& button : starterButtons) button.setEnabled(false);
            fromSettings.setEnabled(false);
            ai.setEnabled(false);
            offline.setEnabled(false);
            prompt.setReadOnly(true);
            info.setText(TRANS("Generating project draft..."), dontSendNotification);
            generate(text, online, [safe = SafePointer<GeneratorPanel>(this), connected](Proposal next) {
                if (!safe) return;
                safe->showDraft(std::move(next));
                for (auto& button : safe->starterButtons) button.setEnabled(true);
                safe->fromSettings.setEnabled(true);
                safe->offline.setEnabled(true);
                safe->prompt.setReadOnly(false);
                safe->ai.setEnabled(connected);
            });
        };
        prompt.onTextChange = [this] {
            clearDraft();
            info.setText(TRANS("Generate a new draft from this brief."), dontSendNotification);
        };
        offline.onClick = [run] { run(false); };
        ai.onClick = [run] { run(true); };
        for (size_t i = 0; i < starterButtons.size(); ++i) {
            auto& button = starterButtons[i];
            button.setButtonText(TRANS(starters[i].name));
            button.setColour(TextButton::buttonColourId, surface.interpolatedWith(accent, .17f));
            button.setComponentID("generator-starter-" + String(int(i + 1)));
            button.onClick = [this, run, i] {
                prompt.setText(TRANS(starters[i].brief), false);
                run(false);
            };
            addAndMakeVisible(button);
        }

        fromSettings.setComponentID("generator-from-settings");
        fromSettings.setColour(TextButton::buttonColourId, surface.interpolatedWith(accent, .35f));
        fromSettings.onClick = [this] {
            showDraft(makeProposal({TRANS("New song"), 108, 8, 4, 0, false, {1, 5, 6, 4}}));
        };
        addAndMakeVisible(fromSettings);
        open.onClick = [this, create] {
            reviseSettings();
            if (!proposal.bytes.isEmpty()) create(proposal.bytes, *this);
        };
        setSize(904, 546);
    }
    ~GeneratorPanel() override { viewport.setViewedComponent(nullptr, false); setLookAndFeel(nullptr); }

    void paint(Graphics& g) override {
        g.fillAll(background.darker(.13f));
        ColourGradient wash(background.interpolatedWith(surface, .35f), 0.f, 0.f,
                            background.darker(.22f), float(getWidth()), 80.f, false);
        g.setGradientFill(wash);
        g.fillRect(getLocalBounds().removeFromTop(68));
        g.setColour(accent.withAlpha(.4f));
        g.drawHorizontalLine(68, 0.f, float(getWidth()));
        drawText(g, TRANS(generatorTitle), {22, 10, 360, 30}, 24.f, accent, true);
        drawText(g, TRANS("Write a brief, build a song outline, then shape its harmony."),
                 {22, 41, 530, 18}, 13.f, ostfstudio::console::controlText.withAlpha(.78f));
        drawPanel(g, briefArea);
        drawPanel(g, scoreArea);
        drawText(g, TRANS("1. Describe the song"), briefArea.reduced(14).removeFromTop(24), 16.f, accent, true);
        if (proposal.draft) drawText(g, TRANS("Project settings"), settingsHeading, 15.f, accent, true);
        drawText(g, proposal.draft ? TRANS("2. Shape the draft") : TRANS("Choose how to start"),
                 scoreArea.reduced(16).removeFromTop(23), 17.f, accent, true);
        drawText(g, proposal.draft ? TRANS("Choose a bar to edit its chord.") : TRANS("Create from song settings or try an offline example."),
                 scoreHint, 13.f, ostfstudio::console::controlText.withAlpha(.76f));
        for (const auto* field : std::array<Component*, 6>{&title, &tempo, &length, &meter, &key, &mode}) {
            if (!field->isVisible()) continue;
            auto label = field->getBounds().translated(0, -18).withHeight(17);
            drawText(g, field->getTitle(), label, 12.f, ostfstudio::console::controlText.withAlpha(.76f));
        }
        if (proposal.draft) {
            const auto& draft = *proposal.draft;
            const auto verse = verseBars(draft);
            const String structure = TRANS("Verse") + "  1-" + String(verse)
                + (verse == draft.bars ? String{} : "     /     " + TRANS("Chorus") + "  " + String(verse + 1) + "-" + String(draft.bars));
            drawText(g, structure, scoreOutline, 13.f, accent, true);
        } else {
            for (size_t i = 0; i < starterButtons.size(); ++i)
                drawText(g, TRANS(starters[i].details), starterDescriptions[i], 13.f, ostfstudio::console::controlText.withAlpha(.78f));
            drawText(g, TRANS("Next: edit the settings and chords, then open the project."),
                     starterHelp, 13.f, ostfstudio::console::controlText.withAlpha(.78f));
        }
    }

    void resized() override {
        auto area = getLocalBounds().reduced(16);
        area.removeFromTop(66);
        auto bottom = area.removeFromBottom(40);
        open.setBounds(bottom.removeFromRight(205).reduced(0, 4));
        info.setBounds(bottom.withTrimmedRight(8));
        area.removeFromBottom(7);
        briefArea = area.removeFromLeft(jlimit(277, 380, area.getWidth() * 38 / 100));
        area.removeFromLeft(12);
        scoreArea = area;
        auto left = briefArea.reduced(14);
        left.removeFromTop(30);
        prompt.setBounds(left.removeFromTop(jlimit(72, 176, left.getHeight() - 216)));
        auto actions = left.removeFromTop(42).reduced(0, 5);
        offline.setBounds(actions.removeFromLeft((actions.getWidth() - 8) / 2));
        ai.setBounds(actions.withTrimmedLeft(8));
        left.removeFromTop(3);
        settingsHeading = left.removeFromTop(18);
        left.removeFromTop(22);
        title.setBounds(left.removeFromTop(28));
        left.removeFromTop(22);
        auto settings = left.removeFromTop(28);
        const auto place = [](Rectangle<int>& row, Component& control, int width) {
            control.setBounds(row.removeFromLeft(width).withTrimmedRight(6));
        };
        const auto width = settings.getWidth() / 3;
        place(settings, tempo, width);
        place(settings, length, width);
        meter.setBounds(settings);
        left.removeFromTop(22);
        auto harmony = left.removeFromTop(28);
        place(harmony, key, (harmony.getWidth() + 2) / 3);
        mode.setBounds(harmony);
        auto right = scoreArea.reduced(16);
        right.removeFromTop(31);
        scoreHint = right.removeFromTop(20);
        scoreOutline = right.removeFromTop(26);
        viewport.setBounds(right);
        auto choices = scoreArea.reduced(16).withTrimmedTop(60);
        auto setup = choices.removeFromTop(37);
        fromSettings.setBounds(setup.withWidth(jmin(260, setup.getWidth())));
        choices.removeFromTop(14);
        for (size_t i = 0; i < starterButtons.size(); ++i) {
            auto entry = choices.removeFromTop(62);
            starterButtons[i].setBounds(entry.removeFromTop(34).withTrimmedRight(jmax(0, entry.getWidth() - 260)));
            starterDescriptions[i] = entry.removeFromTop(20);
        }
        starterHelp = choices.removeFromTop(24);
        layoutGrid();
    }

private:
    static void drawText(Graphics& g, const String& text, Rectangle<int> bounds, float size, Colour colour, bool bold = false) {
        g.setColour(colour);
        g.setFont(Font(FontOptions(size, bold ? Font::bold : Font::plain)));
        g.drawFittedText(text, bounds, Justification::centredLeft, 1);
    }
    void drawPanel(Graphics& g, Rectangle<int> bounds) const {
        g.setColour(background.interpolatedWith(surface, .22f));
        g.fillRoundedRectangle(bounds.toFloat(), 8.f);
        g.setColour(surface.brighter(.12f));
        g.drawRoundedRectangle(bounds.toFloat().reduced(.5f), 8.f, 1.f);
    }
    void setFieldsEnabled(bool enabled) {
        for (auto* field : std::array<Component*, 6>{&title, &tempo, &length, &meter, &key, &mode}) {
            field->setEnabled(enabled);
            field->setVisible(enabled);
        }
        for (auto& button : starterButtons) button.setVisible(!enabled);
        fromSettings.setVisible(!enabled);
        viewport.setVisible(enabled);
    }
    void clearDraft() {
        proposal = {};
        open.setEnabled(false);
        title.clear();
        setFieldsEnabled(false);
        tiles.clear();
        grid.setSize(0, 0);
        repaint();
    }
    void showDraft(Proposal next) {
        const auto previousScroll = viewport.getViewPosition();
        proposal = std::move(next);
        const bool valid = proposal.draft.has_value();
        setFieldsEnabled(valid);
        open.setEnabled(valid);
        info.setText(valid ? TRANS("Review the draft, then open it as an editable project.") : proposal.error, dontSendNotification);
        tiles.clear();
        if (valid) {
            const auto& draft = *proposal.draft;
            title.setText(draft.title, false);
            tempo.setValue(draft.bpm, dontSendNotification);
            length.setValue(draft.bars, dontSendNotification);
            meter.setSelectedId(draft.beats, dontSendNotification);
            key.setSelectedId(draft.key + 1, dontSendNotification);
            mode.setSelectedId(draft.minor ? 2 : 1, dontSendNotification);
            for (int i = 0; i < draft.bars; ++i) {
                const auto chord = chordFor(draft, draft.progression[size_t(i) % draft.progression.size()]).label();
                auto* tile = tiles.add(new TextButton(String(i + 1) + "  " + chord));
                tile->setComponentID("generator-chord-" + String(i + 1));
                tile->setTooltip(TRANS("Choose a chord for bar") + " " + String(i + 1));
                tile->setColour(TextButton::buttonColourId,
                    surface.interpolatedWith(accent, i < verseBars(draft) ? .12f : .30f));
                tile->onClick = [this, i, tile] { chooseChord(i, *tile); };
                grid.addAndMakeVisible(tile);
            }
        }
        layoutGrid();
        viewport.setViewPosition(previousScroll);
        repaint();
    }
    void layoutGrid() {
        const auto width = jmax(1, viewport.getWidth() - viewport.getScrollBarThickness());
        const auto columns = jlimit(3, 8, width / 74);
        const auto cell = width / columns;
        const auto rows = (tiles.size() + columns - 1) / columns;
        for (int i = 0; i < tiles.size(); ++i)
            tiles[i]->setBounds((i % columns) * cell, (i / columns) * 44, cell - 6, 37);
        grid.setSize(width, rows * 44);
    }
    void reviseSettings() {
        if (!proposal.draft) return;
        auto draft = *proposal.draft;
        const auto newTitle = title.getText().trim();
        if (newTitle.isEmpty()) title.setText(draft.title, false);
        if (newTitle.isNotEmpty()) draft.title = newTitle;
        draft.bpm = roundToInt(tempo.getValue());
        draft.bars = roundToInt(length.getValue());
        draft.beats = meter.getSelectedId();
        draft.key = key.getSelectedId() - 1;
        draft.minor = mode.getSelectedId() == 2;
        const auto& previous = *proposal.draft;
        if (draft.title == previous.title && draft.bpm == previous.bpm && draft.bars == previous.bars
            && draft.beats == previous.beats && draft.key == previous.key && draft.minor == previous.minor) return;
        showDraft(makeProposal(draft));
    }
    void chooseChord(int bar, TextButton& tile) {
        if (!proposal.draft) return;
        PopupMenu menu;
        for (int degree = 1; degree <= 7; ++degree) {
            const auto& draft = *proposal.draft;
            menu.addItem(degree, chordFor(draft, degree).label(), true,
                         degree == draft.progression[size_t(bar) % draft.progression.size()]);
        }
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&tile),
            [safe = SafePointer<GeneratorPanel>(this), anchor = SafePointer<TextButton>(&tile), bar](int degree) {
                if (!safe || !anchor || !safe->proposal.draft || degree == 0) return;
                safe->setChord(bar, degree);
            });
    }

public:
    void setChord(int bar, int degree) {
        auto draft = *proposal.draft;
        const auto pattern = draft.progression;
        draft.progression.resize(size_t(draft.bars));
        for (int i = 0; i < draft.bars; ++i) draft.progression[size_t(i)] = pattern[size_t(i) % pattern.size()];
        draft.progression[size_t(bar)] = degree;
        showDraft(makeProposal(draft));
    }

private:
    ostfstudio::console::LookAndFeel style;
    Colour background, surface, accent;
    TextEditor prompt, title;
    Slider tempo, length;
    ComboBox meter, key, mode;
    TextButton offline{TRANS("Generate offline")}, ai{TRANS("Generate with AI")}, open{TRANS("Open generated project")};
    struct Starter { const char* name; const char* brief; const char* details; };
    static constexpr std::array<Starter, 3> starters{{
        {"Quiet ballad", "Quiet Ballad\nA quiet ballad in A minor, 8 bars, 76 BPM, 4/4.", "A minor  /  76 BPM  /  8 bars"},
        {"Guitar rock", "Guitar Rock\nEnergetic rock in E major, 16 bars, 124 BPM, 4/4.", "E major  /  124 BPM  /  16 bars"},
        {"Jazz waltz", "Jazz Waltz\nA jazz waltz in F major, 8 bars, 100 BPM, 3/4.", "F major  /  100 BPM  /  8 bars in 3/4"}
    }};
    std::array<TextButton, starters.size()> starterButtons;
    std::array<Rectangle<int>, starters.size()> starterDescriptions;
    TextButton fromSettings{TRANS("Start from song settings")};
    Label info;
    Component grid;
    Viewport viewport;
    OwnedArray<TextButton> tiles;
    Rectangle<int> briefArea, scoreArea, settingsHeading, scoreHint, scoreOutline, starterHelp;
    Proposal proposal;
};
}

std::unique_ptr<ostfstudio::tools::NativeTool> MainComponent::createProjectGeneratorTool() {
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return {};
    return std::make_unique<GeneratorProcessor>([this, module]() -> std::unique_ptr<juce::Component> {
        const auto safe = juce::Component::SafePointer<MainComponent>(this);
        auto generate = [safe, module](juce::String prompt, bool online, std::function<void(Proposal)> reply) {
            if (!safe) return;
            if (!online) { reply(module->run(prompt, false)); return; }
            const auto connection = safe->activeAi_;
            if (!connection) { reply({{}, TRANS("Connect Studio AI before generating."), {}}); return; }
            safe->aiConnectionWorker_.addJob([connection, prompt, reply, module] {
                juce::var data;
                const auto response = connection->request(
                    "Compose a playable song outline. Return a title, BPM 40-220, 1-64 bars, beats per bar 3 or 4, tonic pitch class C=0 through B=11, "
                    "minor true or false, and an array of diatonic chord degrees 1-7. Use one degree per bar or a short sequence to repeat. "
                    "The user brief is:\n" + prompt, draftSchema, {}, data);
                Proposal proposal;
                if (response.failed()) proposal.error = response.getErrorMessage();
                else proposal = module->run(juce::JSON::toString(data, true), true);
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
                }
            };
            if (safe->project_ && (safe->sessionEdited_ || safe->savedScore_ != safe->project_->sourceScore))
                juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS(generatorTitle),
                    TRANS("Open the generated project and discard unsaved changes?"), TRANS("Open project"), TRANS("Cancel"),
                    &panel, juce::ModalCallbackFunction::create(std::move(apply)));
            else juce::MessageManager::callAsync([apply = std::move(apply)] { apply(1); });
        };
        return std::make_unique<GeneratorPanel>(std::move(generate), std::move(open), activeAi_ != nullptr, finish());
    });
}

int checkProjectGenerator(bool expectInstalled) {
    MainComponent studio;
    studio.setSize(1300, 830);
    studio.setVisible(true);
    studio.newProject();
    studio.setWorkspaceMode(MainComponent::WorkspaceMode::arrangement);
    auto& browser = studio.ensurePluginBrowser();
    const auto description = generatorDescription();
    const auto advertised = browser.find(description.createIdentifierString());
    if (advertised.has_value() != expectInstalled) return 13;
    if (!expectInstalled) {
        studio.restoreTools(MainComponent::globalToolOwner, juce::JSON::parse(
            R"([{"class":"ostf-tool:new-project-generator","name":"New Project Generator","enabled":true}])"));
        auto& slot = *studio.globalTools_.toolSlots.back();
        studio.openTool(MainComponent::globalToolOwner, slot);
        return slot.processor() || slot.editor || slot.key != "ostf-tool:new-project-generator" ? 14 : 0;
    }
    const auto id = "ostf-tool:" + description.createIdentifierString();
    const juce::DragAndDropTarget::SourceDetails drop(id, &browser, studio.rowOverlay_.getBounds().getCentre());
    studio.itemDragMove(drop);
    if (!studio.globalToolDropHighlight_) return 15;
    studio.itemDropped(drop);
    if (studio.globalTools_.toolSlots.size() != 1) return 16;
    const auto& slot = *studio.globalTools_.toolSlots.front();
    if (!slot.native || slot.plugin || !slot.editor || slot.key != "ostf-tool:new-project-generator") return 17;
    studio.itemDropped(drop);
    if (studio.globalTools_.toolSlots.size() != 1) return 18;
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return ostfstudio::projectgenerator::generatorModuleFile().existsAsFile() ? 12 : 11;
    auto proposal = module->run(String::fromUTF8("A minor 8小節 76 BPM 3/4"), false);
    if (!proposal.error.isEmpty() || proposal.bytes.isEmpty()) return 1;
    const auto score = JSON::parse(proposal.bytes.toString());
    if (score["harmony"]["chords"].size() != 8 || score["harmony"]["chords"][0]["label"] != "Am"
        || int(score["timeline"]["tempoChanges"][0]["bpm"]) != 76 || int(score["timeline"]["meterChanges"][0]["numerator"]) != 3
        || score["song"]["key"]["label"] != "A minor" || score["timeline"]["sections"].size() != 2 || score["tracks"][0]["clips"][0]["notes"].size() != 24) return 2;
    const auto valid = JSON::parse(R"({"title":"Quartet","bpm":111,"bars":4,"beats":4,"key":5,"minor":false,"degrees":[2,5,1]})");
    const auto ai = readAiDraft(valid);
    if (!ai || module->run(JSON::toString(valid), true).bytes.isEmpty() || !module->run(R"({"bpm":40})", true).bytes.isEmpty()) return 3;
    var applied;
    GeneratorPanel panel([module](String prompt, bool online, auto done) {
        if (online) done({{}, "Test provider unavailable", {}});
        else done(module->run(prompt, false));
    }, [&](MemoryBlock bytes, Component&) { applied = JSON::parse(bytes.toString()); }, true);
    auto* input = dynamic_cast<TextEditor*>(panel.findChildWithID("generator-prompt"));
    auto* offline = dynamic_cast<Button*>(panel.findChildWithID("generator-offline"));
    auto* online = dynamic_cast<Button*>(panel.findChildWithID("generator-ai"));
    auto* open = dynamic_cast<Button*>(panel.findChildWithID("generator-open"));
    if (!input || !offline || !online || !open || open->isEnabled()) return 4;
    auto* starter = dynamic_cast<Button*>(panel.findChildWithID("generator-starter-1"));
    if (!starter || !starter->isVisible()) return 10;
    if (const auto path = SystemStats::getEnvironmentVariable("OSTF_GENERATOR_START_PNG", {}); path.isNotEmpty()) {
        FileOutputStream image{File(path)};
        if (!image.openedOk() || !image.setPosition(0) || image.truncate().failed()
            || !PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()), image)) return 19;
    }
    for (const auto examples : {std::array{2, 124, 16, 4}, std::array{3, 100, 8, 3}}) {
        auto* choice = dynamic_cast<Button*>(panel.findChildWithID("generator-starter-" + String(examples[0])));
        if (!choice || !choice->isVisible()) return 21;
        choice->onClick();
        if (!open->isEnabled()) return 22;
        open->onClick();
        if (int(applied["timeline"]["tempoChanges"][0]["bpm"]) != examples[1]
            || applied["harmony"]["chords"].size() != examples[2]
            || int(applied["timeline"]["meterChanges"][0]["numerator"]) != examples[3]) return 23;
        input->setText({}, false);
        input->onTextChange();
    }
    auto* fromSettings = dynamic_cast<Button*>(panel.findChildWithID("generator-from-settings"));
    if (!fromSettings || !fromSettings->isVisible() || !input->getText().isEmpty()) return 24;
    fromSettings->onClick();
    if (!open->isEnabled()) return 25;
    open->onClick();
    if (applied["harmony"]["chords"].size() != 8 || int(applied["timeline"]["tempoChanges"][0]["bpm"]) != 108) return 26;
    input->onTextChange();
    starter->onClick();
    if (starter->isVisible() || input->getText().isEmpty()) return 20;
    if (!open->isEnabled()) return 5;
    auto* tempo = dynamic_cast<Slider*>(panel.findChildWithID("generator-tempo"));
    if (!tempo) return 9;
    tempo->setValue(94, sendNotificationSync);
    panel.setChord(1, 1);
    open->onClick();
    if (applied["harmony"]["chords"][1]["label"] != "Am"
        || int(applied["timeline"]["tempoChanges"][0]["bpm"]) != 94
        || int(applied["tracks"][0]["clips"][0]["notes"][3]["pitch"]) != 57) return 6;
    if (const auto path = SystemStats::getEnvironmentVariable("OSTF_GENERATOR_PNG", {}); path.isNotEmpty()) {
        FileOutputStream image{File(path)};
        if (!image.openedOk() || !image.setPosition(0) || image.truncate().failed()
            || !PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()), image)) return 7;
    }
    online->onClick();
    if (open->isEnabled() || !online->isEnabled() || !offline->isEnabled()) return 8;
    return 0;
}
