#include "ui/MainComponent.h"
#include "BinaryData.h"
#include "plugins/tools/SectionPlan.h"
#include "ui/OptionalToolModule.h"
#include "plugins/tools/project-generator/Catalogue.h"
#define OSTF_NATIVE_TOOL 1
#include "plugins/tools/SelectionToolProcessor.h"

namespace {
using namespace juce;
using namespace ostfstudio::projectgenerator;
using ostfstudio::OstfpPreview;
using ostfstudio::tools::toolObject;
constexpr auto generatorTitle = "New Project Generator";

struct AuthoredSection {
    int kind, bars;
    String name;
};

Result writeTemplate(const String& title, int genre, int mood, int bpm, int meterIndex, int key, bool minor,
                     const std::vector<AuthoredSection>& plan, const std::vector<int>& trackPlan, MemoryBlock& bytes) {
    auto score = JSON::parse(String::fromUTF8(BinaryData::NewProject_ostf, BinaryData::NewProject_ostfSize));
    const auto timing = meters[size_t(meterIndex)];
    const auto barTicks = int(score["ppq"]) * 4 * timing.numerator / timing.denominator;
    Array<var> sections, tracks;
    int start = 0;
    for (const auto& section : plan) {
        const auto duration = section.bars * barTicks;
        sections.add(toolObject({{"id","section-" + String(sections.size() + 1)}, {"name",section.name},
                                 {"role",sectionKinds[size_t(section.kind)].role}, {"start",start}, {"duration",duration}}));
        start += duration;
    }
    auto& timeline = *score["timeline"].getDynamicObject();
    timeline.setProperty("duration", start);
    timeline.setProperty("sections", sections);
    timeline.setProperty("meterChanges", Array<var>{toolObject({{"at",0},{"numerator",timing.numerator},{"denominator",timing.denominator}})});
    timeline.setProperty("tempoChanges", Array<var>{toolObject({{"at",0},{"bpm",bpm}})});

    const String tonic(roots[size_t(key)]);
    const auto mode = minor ? "minor" : "major";
    auto& song = *score["song"].getDynamicObject();
    song.setProperty("title", title);
    song.setProperty("genres", Array<var>{toolObject({{"id","template-genre"},{"name",genres[size_t(genre)].name}})});
    song.setProperty("moods", Array<var>{toolObject({{"id","template-mood"},{"name",moods[size_t(mood)]}})});
    song.setProperty("key", toolObject({{"state","tonal"},{"mode",mode},{"label",tonic + " " + mode},
        {"tonic",toolObject({{"step",tonic.substring(0,1)},{"alter",tonic.endsWith("#") ? 1 : tonic.endsWith("b") ? -1 : 0}})}}));

    for (const auto index : trackPlan) {
        const auto& part = parts[size_t(index)];
        tracks.add(toolObject({{"id",part.id},{"name",TRANS(part.name)},{"trackType",part.type},
                               {"role",part.role},{"clips",Array<var>{}}}));
        if (index == 0) song.setProperty("primaryMelodyTrackId", part.id);
    }
    score.getDynamicObject()->setProperty("tracks", tracks);
    const auto json = JSON::toString(score, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    std::unique_ptr<OstfpPreview> checked;
    const auto status = ostfstudio::readOstfPreview(stream, checked);
    if (status.wasOk()) bytes = checked->sourceScore;
    return status;
}

class GeneratorModule {
public:
    bool open() {
        const auto file = generatorModuleFile();
        if (!file.existsAsFile() || !library.open(file.getFullPathName())) return false;
        generate = reinterpret_cast<GenerateDraft>(library.getFunction(entryPoint));
        return generate != nullptr;
    }

    std::optional<Draft> run(int genre, int mood, int form) const {
        const auto input = JSON::toString(toolObject({{"genre",genre},{"mood",mood},{"form",form}}), true);
        std::array<char,4096> output{};
        const auto count = generate(input.toRawUTF8(), int(input.getNumBytesAsUTF8()), output.data(), int(output.size()));
        if (count <= 0 || count > int(output.size())) return {};
        return readDraft(JSON::parse(String::fromUTF8(output.data(), count)));
    }

private:
    DynamicLibrary library;
    GenerateDraft generate = nullptr;
};

class GeneratorEditor final : public AudioProcessorEditor {
public:
    GeneratorEditor(AudioProcessor& processor, std::unique_ptr<Component> content)
        : AudioProcessorEditor(processor), panel(std::move(content)) {
        addAndMakeVisible(*panel);
        setResizable(true, false);
        limits.setMinimumSize(750, 570);
        setConstrainer(&limits);
        setSize(panel->getWidth(), panel->getHeight());
    }
    ~GeneratorEditor() override { setConstrainer(nullptr); }
    void resized() override { panel->setBounds(getLocalBounds()); }
private:
    std::unique_ptr<Component> panel;
    ComponentBoundsConstrainer limits;
};

class GeneratorProcessor final : public ostfstudio::tools::SelectionToolProcessor<ostfstudio::tools::globalScope> {
public:
    using MakePanel = std::function<std::unique_ptr<Component>()>;
    explicit GeneratorProcessor(MakePanel make) : SelectionToolProcessor(generatorTitle), makePanel(std::move(make)) {}
    AudioProcessorEditor* createEditor() override { return new GeneratorEditor(*this, makePanel()); }
private:
    MakePanel makePanel;
};

struct SectionRow final : Component {
    SectionRow(Section section, int index, std::function<void()> update)
        : kind(section.kind) {
        addAndMakeVisible(name);
        name.setTitle(TRANS("Section name"));
        name.setInputRestrictions(64);
        name.setText(TRANS(sectionKinds[size_t(kind)].name), false);
        addAndMakeVisible(length);
        length.setTitle(TRANS("Bars"));
        length.setComponentID("template-section-bars-" + String(index + 1));
        length.setSliderStyle(Slider::IncDecButtons);
        length.setTextBoxStyle(Slider::TextBoxLeft, false, 42, 27);
        length.setRange(1, 32, 1);
        length.setValue(section.bars, dontSendNotification);
        length.onValueChange = std::move(update);
        addAndMakeVisible(range);
        addAndMakeVisible(actions);
        actions.setTitle(TRANS("Section actions"));
        range.setJustificationType(Justification::centredLeft);
        range.setInterceptsMouseClicks(false, false);
    }
    AuthoredSection section() const {
        auto sectionName = name.getText().trim();
        if (sectionName.isEmpty()) sectionName = TRANS(sectionKinds[size_t(kind)].name);
        return {kind, roundToInt(length.getValue()), sectionName};
    }
    void resized() override {
        auto row = getLocalBounds().reduced(0, 3);
        actions.setBounds(row.removeFromRight(36).withTrimmedLeft(5));
        range.setBounds(row.removeFromRight(74).withTrimmedLeft(10));
        length.setBounds(row.removeFromRight(97));
        name.setBounds(row.withTrimmedRight(10));
    }
    const int kind;
    TextEditor name;
    Slider length;
    Label range;
    TextButton actions{String::charToString(0x2026)};
};

class GeneratorPanel final : public Component {
public:
    using BuildTemplate = std::function<std::optional<MemoryBlock>()>;
    using OpenTemplate = std::function<void(Component&, BuildTemplate)>;

    GeneratorPanel(std::shared_ptr<GeneratorModule> generator, OpenTemplate create,
                   const ostfstudio::console::Finish& finish = ostfstudio::console::finishes[0])
        : module(std::move(generator)), style(finish), background(finish.background), surface(finish.panel), accent(finish.accent) {
        setLookAndFeel(&style);
        for (auto* child : std::array<Component*,15>{&title,&genre,&mood,&form,&tempo,&meter,&key,&mode,
                &previewForm,&generate,&open,&status,&summary,&viewport,&addSection}) addAndMakeVisible(child);
        title.setTitle(TRANS("Song title"));
        title.setInputRestrictions(96);
        title.setText(TRANS("New song"), false);
        std::array<const char*, genres.size()> genreNames{};
        for (size_t i = 0; i < genres.size(); ++i) genreNames[i] = genres[i].name;
        populate(genre, genreNames, TRANS("Genre"), "template-genre");
        populate(mood, moods, TRANS("Mood"), "template-mood");
        form.setTitle(TRANS("Song form"));
        form.setComponentID("template-form");
        refreshForms();
        populate(key, roots, TRANS("Key"), "template-key");
        populate(mode, std::array{"Major","Minor"}, TRANS("Mode"), "template-mode");
        std::array<const char*, meters.size()> meterNames{};
        for (size_t i = 0; i < meters.size(); ++i) meterNames[i] = meters[i].label;
        populate(meter, meterNames, TRANS("Time signature"), "template-meter");
        tempo.setTitle(TRANS("Tempo (BPM)"));
        tempo.setComponentID("template-tempo");
        tempo.setSliderStyle(Slider::IncDecButtons);
        tempo.setTextBoxStyle(Slider::TextBoxLeft, false, 48, 28);
        tempo.setRange(40, 220, 1);
        viewport.setComponentID("template-sections");
        viewport.setViewedComponent(&sectionGrid, false);
        viewport.setScrollBarsShown(true, false);
        status.setMinimumHorizontalScale(.85f);
        summary.setJustificationType(Justification::centredLeft);
        summary.setMinimumHorizontalScale(.72f);
        summary.setColour(Label::textColourId, accent);
        for (size_t i = 0; i < partChecks.size(); ++i) {
            auto& button = partChecks[i];
            button.setButtonText(TRANS(parts[i].name));
            button.setComponentID("template-part-" + String(parts[i].id));
            button.onClick = [this] { updatePreview(); };
            addAndMakeVisible(button);
        }
        generate.setComponentID("template-generate");
        open.setComponentID("template-open");
        open.setColour(TextButton::buttonColourId, surface.interpolatedWith(accent, .32f));
        previewForm.setComponentID("template-preview");
        previewForm.onClick = [this] { regenerate(); };
        generate.onClick = [this, create] {
            create(*this, [safe = SafePointer<GeneratorPanel>(this)]() -> std::optional<MemoryBlock> {
                if (!safe || (!safe->templateCurrent() && !safe->regenerate())) return {};
                return safe->buildTemplate();
            });
        };
        addSection.onClick = [this] {
            PopupMenu menu;
            for (size_t i = 0; i < sectionKinds.size(); ++i)
                menu.addItem(int(i + 1), TRANS(sectionKinds[i].name));
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&addSection),
                [safe = SafePointer<GeneratorPanel>(this)](int item) {
                    if (!safe || !item || !safe->templateCurrent() || safe->sectionRows.size() >= maxSections) return;
                    safe->appendSection({item - 1, 4});
                    safe->layoutSections();
                    safe->viewport.setViewPosition(0, safe->sectionGrid.getHeight());
                    safe->updatePreview();
                });
        };
        for (auto* field : {&genre,&mood,&form})
            field->onChange = [this] {
                refreshForms();
                updatePreview();
                if (!templateCurrent())
                    status.setText(TRANS("Preview the selected form or create and open its template."), dontSendNotification);
            };
        open.onClick = [this, create] {
            if (!templateCurrent()) return;
            create(*this, [safe = SafePointer<GeneratorPanel>(this)]() -> std::optional<MemoryBlock> {
                return safe ? safe->buildTemplate() : std::nullopt;
            });
        };
        setSize(902, 594);
        regenerate();
    }

    ~GeneratorPanel() override { viewport.setViewedComponent(nullptr, false); setLookAndFeel(nullptr); }

    void paint(Graphics& g) override {
        g.fillAll(background.darker(.13f));
        ColourGradient wash(background.interpolatedWith(surface, .36f), 0.f, 0.f,
                            background.darker(.22f), float(getWidth()), 63.f, false);
        g.setGradientFill(wash);
        g.fillRect(getLocalBounds().removeFromTop(65));
        g.setColour(accent.withAlpha(.45f));
        g.drawHorizontalLine(65, 0.f, float(getWidth()));
        label(g, TRANS(generatorTitle), {22, 8, 410, 31}, 24, true);
        label(g, TRANS("Build the song structure and choose parts before writing music."), {22, 39, 635, 20}, 13);
        drawPanel(g, settings);
        drawPanel(g, preview);
        label(g, TRANS("Choose a starting point"), settings.reduced(14).removeFromTop(22), 17, true);
        label(g, TRANS("Section plan"), preview.reduced(14).removeFromTop(22), 17, true);
        label(g, TRANS("Section name"), columns, 12);
        label(g, TRANS("Bars"), columns.withLeft(columns.getRight() - 206), 12);
        label(g, TRANS("Song position"), columns.withLeft(columns.getRight() - 100), 12);
        label(g, TRANS("Empty tracks to create"), partHeading, 14, true);
        for (const auto* item : std::array<const Component*,8>{&title,&genre,&mood,&form,&tempo,&meter,&key,&mode})
            label(g, item->getTitle(), item->getBounds().translated(0,-17).withHeight(16), 12);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(16);
        area.removeFromTop(63);
        auto bottom = area.removeFromBottom(40);
        open.setBounds(bottom.removeFromRight(190).reduced(0,4));
        status.setBounds(bottom.withTrimmedRight(8));
        area.removeFromBottom(8);
        settings = area.removeFromLeft(jlimit(258,330,area.getWidth() * 37 / 100));
        area.removeFromLeft(12);
        preview = area;
        auto left = settings.reduced(14);
        left.removeFromTop(43);
        const auto single = [&](Component& c) { c.setBounds(left.removeFromTop(27)); left.removeFromTop(23); };
        single(title);
        single(genre);
        single(mood);
        single(form);
        auto actions = left.removeFromTop(32);
        previewForm.setBounds(actions.removeFromLeft(actions.getWidth() / 2).withTrimmedRight(4));
        generate.setBounds(actions.withTrimmedLeft(4));
        left.removeFromTop(24);
        const auto pair = [&](Component& a, Component& b) {
            auto row = left.removeFromTop(27);
            a.setBounds(row.removeFromLeft(row.getWidth()/2).withTrimmedRight(6));
            b.setBounds(row.withTrimmedLeft(6));
            left.removeFromTop(23);
        };
        pair(tempo,meter);
        pair(key,mode);

        auto right = preview.reduced(14);
        right.removeFromTop(30);
        summary.setBounds(right.removeFromTop(25));
        columns = right.removeFromTop(18);
        columns.removeFromRight(viewport.getScrollBarThickness());
        auto tracks = right.removeFromBottom(24 + int((partChecks.size() + 1) / 2) * 26);
        partHeading = tracks.removeFromTop(24);
        for (size_t i = 0; i < partChecks.size(); i += 2) {
            auto row = tracks.removeFromTop(26);
            partChecks[i].setBounds(row.removeFromLeft(row.getWidth()/2));
            if (i + 1 < partChecks.size()) partChecks[i+1].setBounds(row);
        }
        auto add = right.removeFromBottom(30);
        addSection.setBounds(add.removeFromLeft(132).reduced(0, 2));
        viewport.setBounds(right);
        layoutSections();
    }

private:
    template<size_t N>
    static void populate(ComboBox& box, const std::array<const char*,N>& names, const String& caption, const char* id) {
        box.setTitle(caption);
        box.setComponentID(id);
        for (size_t i = 0; i < names.size(); ++i) box.addItem(TRANS(names[i]), int(i + 1));
        box.setSelectedId(1, dontSendNotification);
    }

    void label(Graphics& g, const String& text, Rectangle<int> box, float size, bool strong = false) const {
        g.setColour(strong ? accent : ostfstudio::console::controlText.withAlpha(.81f));
        g.setFont(Font(FontOptions(size,strong ? Font::bold : Font::plain)));
        g.drawFittedText(text, box, Justification::centredLeft, 1);
    }

    void drawPanel(Graphics& g, Rectangle<int> box) const {
        g.setColour(background.interpolatedWith(surface,.23f));
        g.fillRoundedRectangle(box.toFloat(),8.f);
        g.setColour(surface.brighter(.12f));
        g.drawRoundedRectangle(box.toFloat().reduced(.5f),8.f,1.f);
    }

    std::array<int, 3> selection() const {
        return {genre.getSelectedId() - 1, mood.getSelectedId() - 1, form.getSelectedId() - 1};
    }

    bool templateCurrent() const { return appliedSelection && *appliedSelection == selection(); }

    void refreshForms() {
        const auto index = genre.getSelectedId() - 1;
        if (listedGenre == index || index < 0) return;
        listedGenre = index;
        form.clear(dontSendNotification);
        for (const auto& pattern : genres[size_t(index)].forms)
            form.addItem(TRANS(pattern.name), form.getNumItems() + 1);
        form.setSelectedId(1, dontSendNotification);
    }

    std::optional<MemoryBlock> buildTemplate() {
        if (!templateCurrent()) return {};
        std::vector<AuthoredSection> plan;
        for (auto* section : sectionRows) plan.push_back(section->section());
        auto songTitle = title.getText().trim();
        if (songTitle.isEmpty()) songTitle = TRANS("New song");
        MemoryBlock bytes;
        const auto result = writeTemplate(songTitle, genre.getSelectedId() - 1, mood.getSelectedId() - 1,
            roundToInt(tempo.getValue()), meter.getSelectedId() - 1, key.getSelectedId() - 1,
            mode.getSelectedId() == 2, plan, selectedParts(), bytes);
        if (result.wasOk()) return bytes;
        status.setText(result.getErrorMessage(), dontSendNotification);
        return {};
    }

    bool regenerate() {
        refreshForms();
        const auto choice = selection();
        const auto draft = module->run(choice[0], choice[1], choice[2]);
        if (!draft) {
            appliedSelection.reset();
            updatePreview();
            status.setText(TRANS("The structure template could not be created."), dontSendNotification);
            return false;
        }
        tempo.setValue(draft->bpm, dontSendNotification);
        meter.setSelectedId(draft->meter+1, dontSendNotification);
        key.setSelectedId(draft->key+1, dontSendNotification);
        mode.setSelectedId(draft->minor ? 2 : 1, dontSendNotification);
        for (size_t i = 0; i < partChecks.size(); ++i)
            partChecks[i].setToggleState(std::find(draft->tracks.begin(), draft->tracks.end(), int(i)) != draft->tracks.end(),
                                         dontSendNotification);
        sectionRows.clear();
        for (const auto& section : draft->sections) appendSection(section);
        appliedSelection = choice;
        layoutSections();
        viewport.setViewPosition(0,0);
        updatePreview();
        status.setText(TRANS("Form preview updated") + " · " + genre.getText() + " / " + form.getText(), dontSendNotification);
        return true;
    }

    void appendSection(Section section) {
        auto* row = sectionRows.add(new SectionRow(section, sectionRows.size(), [this] { updatePreview(); }));
        sectionGrid.addAndMakeVisible(row);
        row->actions.onClick = [this,row] {
            const int index = sectionRows.indexOf(row);
            PopupMenu menu;
            menu.addItem(1, TRANS("Move section up"), index > 0);
            menu.addItem(2, TRANS("Move section down"), index < sectionRows.size() - 1);
            menu.addItem(3, TRANS("Remove section"), sectionRows.size() > 1);
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&row->actions),
                [safe = SafePointer<GeneratorPanel>(this), anchor = SafePointer<SectionRow>(row)](int item) {
                    if (!safe || !anchor || !item || !safe->templateCurrent()) return;
                    const int at = safe->sectionRows.indexOf(anchor.getComponent());
                    if (item == 1 && at > 0) safe->sectionRows.move(at,at - 1);
                    if (item == 2 && at < safe->sectionRows.size() - 1) safe->sectionRows.move(at,at + 1);
                    if (item == 3 && safe->sectionRows.size() > 1) safe->sectionRows.remove(at);
                    safe->layoutSections();
                    safe->updatePreview();
                });
        };
    }

    void layoutSections() {
        const int width = jmax(1, viewport.getWidth() - viewport.getScrollBarThickness());
        sectionGrid.setSize(width, sectionRows.size() * 34);
        for (int i = 0; i < sectionRows.size(); ++i) sectionRows[i]->setBounds(0, i * 34, width, 34);
    }

    std::vector<int> selectedParts() const {
        std::vector<int> selected;
        for (size_t i = 0; i < partChecks.size(); ++i)
            if (partChecks[i].getToggleState()) selected.push_back(int(i));
        return selected;
    }

    void updatePreview() {
        int bar = 1;
        for (auto* row : sectionRows) {
            const int next = bar + row->section().bars;
            row->range.setText(String(bar) + "–" + String(next - 1), dontSendNotification);
            bar = next;
        }
        const auto count = int(selectedParts().size());
        const auto presetName = appliedSelection
            ? TRANS(genres[size_t((*appliedSelection)[0])].forms[size_t((*appliedSelection)[2])].name) + "   /   "
            : String{};
        summary.setText(presetName + String(bar - 1) + " " + TRANS("bars") + "   /   " + String(count) + " "
            + TRANS("empty tracks"), dontSendNotification);
        const bool current = templateCurrent();
        for (auto* row : sectionRows) row->actions.setEnabled(current);
        addSection.setEnabled(current && sectionRows.size() < maxSections);
        open.setEnabled(current && count > 0);
        generate.setColour(TextButton::buttonColourId, current ? surface : surface.interpolatedWith(accent, .38f));
    }

    std::shared_ptr<GeneratorModule> module;
    ostfstudio::console::LookAndFeel style;
    Colour background, surface, accent;
    TextEditor title;
    ComboBox genre,mood,form,meter,key,mode;
    Slider tempo;
    TextButton previewForm{TRANS("Preview form")}, generate{TRANS("Create template")}, open{TRANS("Open template")}, addSection{TRANS("Add section")};
    Label status, summary;
    std::array<ToggleButton, parts.size()> partChecks;
    Component sectionGrid;
    Viewport viewport;
    OwnedArray<SectionRow> sectionRows;
    Rectangle<int> settings,preview,columns,partHeading;
    int listedGenre = -1;
    std::optional<std::array<int, 3>> appliedSelection;
};
}

std::unique_ptr<ostfstudio::tools::NativeTool> MainComponent::createProjectGeneratorTool() {
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return {};
    return std::make_unique<GeneratorProcessor>([this,module]() -> std::unique_ptr<Component> {
        const auto safe = Component::SafePointer<MainComponent>(this);
        const auto generation = projectGeneration_;
        auto open = [safe, generation](juce::Component& panel, GeneratorPanel::BuildTemplate build) {
            auto owner = juce::Component::SafePointer<juce::Component>(&panel);
            if (!safe || safe->recordTrack_ || safe->projectGeneration_ != generation) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS(generatorTitle),
                    TRANS("The open project changed. Reopen the generator to continue."), TRANS("OK"), &panel);
                return;
            }
            auto apply = [safe, generation, build = std::move(build), owner](int accepted) {
                if (!accepted || !safe || !owner || safe->recordTrack_ || safe->projectGeneration_ != generation) return;
                const auto bytes = build();
                if (!bytes) return;
                juce::MemoryInputStream stream(*bytes, false);
                if (safe->openPreview(stream, {}, true)) {
                    safe->setWorkspaceMode(WorkspaceMode::arrangement);
                    safe->markSessionEdited();
                    safe->statusLabel_.setText(TRANS("Template opened. Add chords in the timeline or edit the tracks with OSTF Tools."),
                                               juce::dontSendNotification);
                }
            };
            if (safe->project_) {
                const bool unsaved = safe->sessionEdited_ || safe->savedScore_ != safe->project_->sourceScore;
                const auto message = unsaved
                    ? TRANS("Replace the current project with the template and discard unsaved changes?")
                    : TRANS("Replace the current project with the template?");
                juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS(generatorTitle),
                    message, TRANS("Open template"), TRANS("Cancel"), &panel,
                    juce::ModalCallbackFunction::create(std::move(apply)));
            } else juce::MessageManager::callAsync([apply = std::move(apply)] { apply(1); });
        };
        return std::make_unique<GeneratorPanel>(module, std::move(open), finish());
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
    auto* toolEditor = dynamic_cast<AudioProcessorEditor*>(slot.editor->getContentComponent());
    const auto* constrainer = toolEditor ? toolEditor->getConstrainer() : nullptr;
    if (!constrainer || constrainer->getMaximumWidth() < 10000 || constrainer->getMaximumHeight() < 10000) return 27;
    studio.itemDropped(drop);
    if (studio.globalTools_.toolSlots.size() != 1) return 18;
    auto module = std::make_shared<GeneratorModule>();
    if (!module->open()) return generatorModuleFile().existsAsFile() ? 12 : 11;
    const auto shortPop = module->run(0,0,0);
    const auto longPop = module->run(0,0,3);
    const auto chorusPop = module->run(0,0,4);
    const auto jazz = module->run(3,1,0);
    const auto acoustic = module->run(4,4,0);
    if (!shortPop || !longPop || !chorusPop || !jazz || !acoustic || module->run(-1,0,0) || module->run(0,0,5)
        || shortPop->sections.front().bars != 4 || longPop->sections.front().bars != 16
        || chorusPop->sections.front().kind != chorus || jazz->meter != 0 || jazz->bpm != 88
        || acoustic->tracks.size() != 3 || !acoustic->minor) return 1;
    for (int i = 0; i < int(genres.size()); ++i) {
        StringArray signatures;
        for (int j = 0; j < int(genres[size_t(i)].forms.size()); ++j) {
            const auto draft = module->run(i,0,j);
            if (!draft) return 28;
            String signature = String(draft->meter) + ":";
            for (const auto& section : draft->sections)
                signature += String(section.kind) + "/" + String(section.bars) + ";";
            if (signatures.contains(signature)) return 29;
            signatures.add(signature);
        }
    }

    var applied;
    bool approve = true;
    GeneratorPanel panel(module, [&](Component&, GeneratorPanel::BuildTemplate build) {
        if (approve)
            if (const auto bytes = build()) applied = JSON::parse(bytes->toString());
    });
    auto* genre = dynamic_cast<ComboBox*>(panel.findChildWithID("template-genre"));
    auto* generate = dynamic_cast<Button*>(panel.findChildWithID("template-generate"));
    auto* open = dynamic_cast<Button*>(panel.findChildWithID("template-open"));
    auto* preview = dynamic_cast<Button*>(panel.findChildWithID("template-preview"));
    auto* form = dynamic_cast<ComboBox*>(panel.findChildWithID("template-form"));
    if (!genre || !form || !generate || !open || !preview || !open->isEnabled()) return 2;
    form->setSelectedId(4, sendNotificationSync);
    if (open->isEnabled()) return 36;
    approve = false;
    generate->onClick();
    if (applied.isObject() || open->isEnabled()) return 36;
    approve = true;
    generate->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 37;
    form->onChange(); // Deliver a queued notification after applying the current selection.
    if (!open->isEnabled()) return 30;
    open->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 31;
    form->setSelectedId(5, sendNotificationSync);
    if (open->isEnabled()) return 32;
    generate->onClick();
    open->onClick();
    if (applied["timeline"]["sections"][0]["role"] != "chorus") return 33;
    form->setSelectedId(1, sendNotificationSync);
    for (int id = 1; id <= int(genres.size()); ++id) {
        genre->setSelectedId(id, sendNotificationSync);
        for (int pattern = 1; pattern <= form->getNumItems(); ++pattern) {
            form->setSelectedId(pattern, sendNotificationSync);
            applied = var{};
            generate->onClick();
            if (!open->isEnabled()) return 3;
            if (!applied.isObject() || applied["harmony"]["chords"].size() != 0
                || applied["tracks"].size() == 0) return 4;
            const auto draft = module->run(id - 1,0,pattern - 1);
            if (!draft) return 34;
            const auto timing = meters[size_t(draft->meter)];
            if (int(applied["timeline"]["meterChanges"][0]["numerator"]) != timing.numerator
                || int(applied["timeline"]["meterChanges"][0]["denominator"]) != timing.denominator
                || int(applied["timeline"]["sections"][0]["duration"]) != draft->sections[0].bars * 4 * 960
                    * timing.numerator / timing.denominator) return 35;
            for (const auto& track : *applied["tracks"].getArray())
                if (track["clips"].size() != 0) return 5;
        }
    }
    genre->setSelectedId(4, sendNotificationSync);
    if (open->isEnabled()) return 6;
    applied = var{};
    preview->onClick();
    if (applied.isObject() || !open->isEnabled()) return 38;
    const auto snapshot = [&](const char* variable) {
        const auto path = SystemStats::getEnvironmentVariable(variable, {});
        if (path.isEmpty()) return true;
        FileOutputStream image{File(path)};
        return image.openedOk() && image.setPosition(0) && image.truncate().wasOk()
            && PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()), image);
    };
    if (!snapshot("OSTF_GENERATOR_START_PNG")) return 7;
    auto* tempo = dynamic_cast<Slider*>(panel.findChildWithID("template-tempo"));
    auto* drums = dynamic_cast<ToggleButton*>(panel.findChildWithID("template-part-drums"));
    auto* viewport = dynamic_cast<Viewport*>(panel.findChildWithID("template-sections"));
    auto* first = viewport ? dynamic_cast<SectionRow*>(viewport->getViewedComponent()->getChildComponent(0)) : nullptr;
    if (!tempo || !drums || !drums->getToggleState() || !first) return 8;
    first->length.setValue(6, sendNotificationSync);
    tempo->setValue(90, dontSendNotification);
    drums->setToggleState(false, dontSendNotification);
    open->onClick();
    if (int(applied["timeline"]["tempoChanges"][0]["bpm"]) != 90
        || int(applied["timeline"]["meterChanges"][0]["numerator"]) != 3
        || int(applied["timeline"]["sections"][0]["duration"]) != 6 * 3 * 960
        || int(applied["timeline"]["sections"][1]["start"]) != 6 * 3 * 960
        || applied["tracks"].size() != 4 || applied["song"]["primaryMelodyTrackId"] != "lead") return 9;
    if (!snapshot("OSTF_GENERATOR_PNG")) return 10;
    const auto json = JSON::toString(applied, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    if (!studio.openPreview(stream, {}, true)) return 19;
    auto& editor = studio.globalEditor_;
    const auto lane = ostfstudio::TimelineLane::chord;
    editor.commit = [&](Array<var> oldEvents, Array<var> newEvents) {
        studio.applyGlobalChange(lane, oldEvents, newEvents);
    };
    editor.bind(applied, lane, 0, *studio.project_, true);
    TextEditor* chord = nullptr;
    TextButton* apply = nullptr;
    for (auto* child : editor.getChildren()) {
        if (child->getTitle() == TRANS("Chord"))
            if (auto* field = dynamic_cast<TextEditor*>(child)) chord = field;
        if (child->getTitle() == TRANS("Apply")) apply = dynamic_cast<TextButton*>(child);
    }
    if (!chord || !apply || !apply->isEnabled()) return 21;
    chord->setText("Fmaj7", false);
    apply->onClick();
    const auto edited = JSON::parse(studio.project_->sourceScore.toString());
    if (edited["harmony"]["chords"].size() != 1 || edited["harmony"]["chords"][0]["label"] != "Fmaj7"
        || edited["tracks"][0]["clips"].size() != 0) return 22;
    return 0;
}
