#include "ui/MainComponent.h"
#include "ui/GlobalTimelineEdit.h"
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
enum class Destination { templateOnly, chords, song };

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

    constexpr std::array programs{80, 0, 27, 33, 0, 89, 0, 48, 61, 81};
    constexpr std::array channels{1, 2, 3, 4, 10, 6, 10, 8, 9, 11};
    for (const auto index : trackPlan) {
        const auto& part = parts[size_t(index)];
        const auto patch = toolObject({{"id",String(part.id) + "-program"}, {"type","programChange"},
                                       {"start",0}, {"program",programs[size_t(index)]}});
        const auto setup = toolObject({{"id",String(part.id) + "-setup"}, {"start",0}, {"duration",barTicks},
                                      {"notes",Array<var>{}}, {"midiEvents",Array<var>{patch}}});
        const auto midi = toolObject({{"mode","singleChannel"},{"channel",channels[size_t(index)]}});
        tracks.add(toolObject({{"id",part.id},{"name",TRANS(part.name)},{"trackType",part.type},
                               {"role",part.role},{"midi",midi},{"clips",Array<var>{setup}}}));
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

constexpr auto compositionSchema = R"({"type":"object","additionalProperties":false,"required":["sections"],"properties":{
"sections":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["id","chords","parts"],"properties":{
"id":{"type":"string"},"chords":{"type":"array","items":{"type":"string"}},"parts":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["id","bars","notes"],"properties":{
"id":{"type":"string"},"bars":{"type":"integer"},"notes":{"type":"array","items":{
"type":"object","additionalProperties":false,"required":["step","length","pitch","velocity"],"properties":{
"step":{"type":"integer"},"length":{"type":"integer"},"pitch":{"type":"integer"},"velocity":{"type":"integer"}}}}}}}}}}}})";

int stepsInBar(const var& score) {
    const auto meter = score["timeline"]["meterChanges"];
    if (meter.size() != 1 || int(meter[0]["at"]) != 0) return 0;
    const auto beats = int(meter[0]["numerator"]);
    const auto unit = int(meter[0]["denominator"]);
    return (unit == 4 || unit == 8) && beats >= 1 && beats <= 12 ? beats * 16 / unit : 0;
}

String compositionPrompt(const var& score, const String& brief, bool wholeSong) {
    Array<var> tracks;
    if (wholeSong)
        for (const auto& track : *score["tracks"].getArray())
            tracks.add(toolObject({{"id",track["id"]},{"role",track["role"]},{"name",track["name"]},
                                   {"type",track["trackType"]}}));
    const auto chords = score["harmony"]["chords"];
    const auto context = toolObject({{"title",score["song"]["title"]},{"key",score["song"]["key"]["label"]},
        {"genres",score["song"]["genres"]},{"moods",score["song"]["moods"]},{"stepsPerBar",stepsInBar(score)},
        {"tickPerStep",int(score["ppq"])/4},{"timeline",score["timeline"]},{"tracks",tracks},
        {"existingChords",wholeSong ? chords : var{Array<var>{}}}});
    const String instructions = wholeSong
        ? "Compose a complete MIDI arrangement for this fixed template. Include contrasting section energy and a recognizable lead motif. "
          "Use parts with exact track IDs, omit resting parts, and make each track play somewhere. Each part is a repeating phrase of 1 to 4 bars. "
          "Use up to 32 notes per phrase. A note has a zero-based sixteenth-note step, positive length in sixteenths, MIDI pitch and velocity. "
          "Stay inside the phrase. Use General MIDI drum pitches for drum parts. Fit pitched parts to the chords. "
          "If existingChords is non-empty, honor it and return empty chords arrays."
        : "Compose only a chord progression for this fixed template. Return empty parts arrays.";
    return instructions + "\nReturn every section in the supplied order and use its exact ID. "
        "When supplying chords, return one standard chord symbol per bar of a repeating pattern of one to four bars, "
        "never longer than the section. Use Studio chord symbols such as C, Am7, F#dim or G7(b9). Use supported qualities: major (no suffix), m, 5, dim, aug, sus2, sus4, 6, m6, 7, maj7, m7, m7b5, dim7, 9, maj9, m9, add9, 11, 13, 7(b9). Make phrase endings intentional. "
        "Only propose music. The host owns titles, timing, structure and track settings.\nTemplate:\n"
        + JSON::toString(context, true) + "\nMusical brief:\n" + brief;
}

Result writeComposition(const MemoryBlock& before, const var& response, bool wholeSong, MemoryBlock& output) {
    auto score = JSON::parse(before.toString());
    const auto sections = score["timeline"]["sections"];
    const auto planned = response["sections"];
    auto tracks = score["tracks"];
    const auto stepTicks = int(score["ppq"]) / 4;
    const auto barTicks = stepsInBar(score) * stepTicks;
    const auto invalid = [] { return Result::fail(TRANS("The AI proposal did not match the template.")); };
    if (!sections.isArray() || sections.size() == 0 || !tracks.isArray() || tracks.size() == 0
        || !planned.isArray() || planned.size() != sections.size() || barTicks <= 0) return invalid();

    const bool keepChords = wholeSong && score["harmony"]["chords"].size() > 0;
    Array<var> chords;
    StringArray writtenTracks;
    if (wholeSong) {
        for (auto& track : *tracks.getArray()) {
            auto clips = track["clips"];
            if (!clips.isArray()) return invalid();
            for (int j = clips.size(); --j >= 0;)
                if (clips[j]["id"].toString().startsWith("generator-music-")) clips.getArray()->remove(j);
        }
    }
    for (int index = 0; index < sections.size(); ++index) {
        const auto section = sections[index];
        const auto proposal = planned[index];
        const auto cycle = proposal["chords"];
        const auto performances = proposal["parts"];
        const int start = int(section["start"]), duration = int(section["duration"]);
        const int bars = duration / barTicks;
        const auto suffix = String(index + 1);
        if (proposal["id"] != section["id"] || !cycle.isArray() || !performances.isArray()
            || bars < 1 || bars > maxSections || duration % barTicks != 0
            || (!keepChords && (cycle.size() < 1 || cycle.size() > (wholeSong ? std::min(4, bars) : bars)))
            || (!wholeSong && performances.size() > 0) || performances.size() > tracks.size()) return invalid();
        if (!keepChords) {
            for (int bar = 0; bar < bars; ++bar) {
                const auto label = cycle[bar % cycle.size()].toString().trim();
                auto event = toolObject({{"id","generator-chord-" + suffix + "-" + String(bar + 1)},
                                         {"start", start + bar * barTicks},{"duration",barTicks}});
                if (!cycle[bar % cycle.size()].isString() || label.length() > 24) return invalid();
                if (const auto edit = ostfstudio::editChordSymbol(event, label); edit.failed())
                    return Result::fail(TRANS("Unsupported chord symbol") + " / " + section["name"].toString() + " / " + label);
                chords.add(event);
            }
        }
        StringArray sectionTracks;
        for (const auto& performance : *performances.getArray()) {
            const auto id = performance["id"].toString();
            auto dest = std::find_if(tracks.getArray()->begin(), tracks.getArray()->end(),
                                     [&](const auto& track) { return track["id"] == id; });
            const auto list = performance["notes"];
            if (dest == tracks.getArray()->end() || sectionTracks.contains(id)
                || !integerIn(performance["bars"], 1, std::min(4, bars))
                || !list.isArray() || list.size() < 1 || list.size() > 32) return invalid();
            const int phraseSteps = int(performance["bars"]) * stepsInBar(score);
            for (const auto& note : *list.getArray()) {
                if (!integerIn(note["step"],0,phraseSteps - 1)
                    || !integerIn(note["length"],1,phraseSteps - int(note["step"]))
                    || !integerIn(note["pitch"],0,127) || !integerIn(note["velocity"],1,127)) return invalid();
            }
            const auto clipId = "generator-music-" + id + "-" + suffix;
            Array<var> notes;
            for (int base = 0; base < duration; base += phraseSteps * stepTicks) {
                for (const auto& note : *list.getArray()) {
                    const int at = base + int(note["step"]) * stepTicks;
                    if (at >= duration) continue;
                    notes.add(toolObject({{"id",clipId + "-note-" + String(notes.size() + 1)},{"start",at},
                        {"duration",std::min(duration - at, int(note["length"]) * stepTicks)},
                        {"pitch",note["pitch"]},{"velocity",note["velocity"]}}));
                }
            }
            auto clips = (*dest)["clips"];
            clips.getArray()->add(toolObject({{"id",clipId},{"start",start},{"duration",duration},{"notes",notes}}));
            sectionTracks.add(id);
            writtenTracks.addIfNotAlreadyThere(id);
        }
    }
    if (wholeSong && writtenTracks.size() != tracks.size()) return invalid();
    if (!keepChords) score["harmony"].getDynamicObject()->setProperty("chords", chords);
    auto document = score["document"];
    if (auto* metadata = document.getDynamicObject()) {
        metadata->setProperty("parents", Array<var>{toolObject({{"documentId",document["id"]},
            {"revisionId",document["revisionId"]},{"sha256",SHA256(before).toHexString()}})});
        metadata->setProperty("revisionId", "studio-" + Uuid().toString());
        metadata->setProperty("modifiedBy", toolObject({{"name","OSTF Studio"}}));
    }
    const auto json = JSON::toString(score, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    std::unique_ptr<OstfpPreview> checked;
    const auto result = ostfstudio::readOstfPreview(stream, checked);
    if (result.wasOk()) output = checked->sourceScore;
    return result;
}

Array<var> chordPatterns(const MemoryBlock& bytes) {
    const auto score = JSON::parse(bytes.toString());
    const auto sections = score["timeline"]["sections"];
    const auto chords = score["harmony"]["chords"];
    const auto ticks = stepsInBar(score) * (int(score["ppq"]) / 4);
    Array<var> rows;
    int event = 0;
    for (int i = 0; i < sections.size(); ++i) {
        const auto section = sections[i];
        const auto start = int(section["start"]);
        const auto duration = int(section["duration"]);
        Array<var> cells;
        for (; event < chords.size() && int(chords[event]["start"]) < start + duration; ++event)
            if (int(chords[event]["start"]) >= start) cells.add(chords[event]["label"]);
        rows.add(toolObject({{"id",section["id"]},{"name",section["name"]},{"role",section["role"]},
            {"first",ticks > 0 ? start / ticks + 1 : 0},{"bars",ticks > 0 ? duration / ticks : 0},
            {"chords",cells},{"parts",Array<var>{}}}));
    }
    return rows;
}

Array<var> localPattern(const var& score, const var& section, int variation) {
    const auto tonic = score["song"]["key"]["tonic"];
    const auto spelling = tonic["step"].toString() + (int(tonic["alter"]) == -1 ? "b" : int(tonic["alter"]) == 1 ? "#" : "");
    int key = 0;
    if (const auto parsed = ostfstudio::parseSpelling(spelling); parsed.isObject()) {
        const auto step = String("C D EF G A B").indexOfChar(spelling[0]);
        key = (step + int(tonic["alter"]) + 12) % 12;
    }
    const bool minor = score["song"]["key"]["mode"] == "minor";
    const auto role = section["role"].toString();
    const bool jazz = score["song"]["genres"][0]["name"].toString().containsIgnoreCase("jazz");
    const bool cadence = role == "outro" || role == "coda" || role == "turnaround";
    const bool lift = role == "chorus" || role == "hook" || role == "drop";
    constexpr std::array<std::array<int,4>,3> home{{{0,5,3,4},{0,3,1,4},{0,4,5,3}}};
    constexpr std::array<std::array<int,4>,3> contrast{{{3,4,0,5},{5,3,0,4},{0,3,5,4}}};
    auto degrees = (lift ? contrast : home)[size_t(variation % 3)];
    if (jazz) degrees = variation % 3 == 1 ? std::array{0,5,1,4} : std::array{1,4,0,variation % 3 == 2 ? 5 : 0};
    if (cadence) degrees = {0,variation % 3 == 1 ? 3 : 1,4,0};
    constexpr std::array major{0,2,4,5,7,9,11}, naturalMinor{0,2,3,5,7,8,10};
    const std::array<const char*,7> majorQuality = jazz
        ? std::array{"maj7","m7","m7","maj7","7","m7","m7b5"}
        : std::array{"","m","m","","","m","dim"};
    const std::array<const char*,7> minorQuality = jazz
        ? std::array{"m7","m7b5","maj7","m7","7","maj7","7"}
        : std::array{"m","dim","","m","","",""};
    Array<var> result;
    const int length = cadence ? int(section["bars"]) : std::min(4,int(section["bars"]));
    for (int bar = 0; bar < length; ++bar) {
        const auto d = size_t(cadence && bar == length - 1 ? 0 : degrees[size_t(bar % 4)]);
        result.add(String(roots[size_t((key + (minor ? naturalMinor[d] : major[d]) + 12) % 12)])
                   + (minor ? minorQuality[d] : majorQuality[d]));
    }
    return result;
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

struct CompositionProposal {
    MemoryBlock before, after;
    String error;
};

String describeComposition(const MemoryBlock& bytes) {
    const auto score = JSON::parse(bytes.toString());
    const auto chords = score["harmony"]["chords"];
    StringArray rows;
    for (const auto& section : *score["timeline"]["sections"].getArray()) {
        StringArray labels;
        const auto first = int(section["start"]);
        for (const auto& chord : *chords.getArray())
            if (int(chord["start"]) >= first && int(chord["start"]) < first + int(section["duration"]))
                labels.add(chord["label"].toString());
        rows.add(section["name"].toString() + "    " + labels.joinIntoString("  /  "));
    }
    StringArray parts;
    for (const auto& track : *score["tracks"].getArray()) {
        int count = 0;
        for (const auto& clip : *track["clips"].getArray()) count += clip["notes"].size();
        if (count > 0)
            parts.add(track["name"].toString() + "    " + String(count) + " " + TRANS("notes"));
    }
    if (parts.size() > 0) rows.add("\n" + TRANS("Track performances") + "\n" + parts.joinIntoString("\n"));
    return rows.joinIntoString("\n");
}

class ProgressionMap final : public Component {
public:
    std::function<void(int)> selectSection;

    void bind(Array<var> next, int selected, int width) {
        rows = std::move(next);
        active = selected;
        resizeToWidth(width);
    }

    void resizeToWidth(int width) {
        columns = jmax(3,(width - 22) / 83);
        int height = 0;
        for (const auto& row : rows) height += rowHeight(row);
        setSize(jmax(1,width),height);
        repaint();
    }

    void paint(Graphics& g) override {
        int y = 0;
        for (int index = 0; index < rows.size(); ++index) {
            const auto& row = rows.getReference(index);
            const auto area = Rectangle<int>(0,y,getWidth(),rowHeight(row) - 6);
            y += rowHeight(row);
            if (!g.clipRegionIntersects(area)) continue;
            const bool selected = active == index;
            g.setColour(selected ? Colour(0xff294953) : Colour(0xff243238));
            g.fillRoundedRectangle(area.toFloat(),6.f);
            g.setColour(selected ? Colour(0xffa7e5de) : Colour(0xffd4e0e3));
            g.setFont(FontOptions(14.f,Font::bold));
            const int start = int(row["first"]);
            const int bars = int(row["bars"]);
            g.drawFittedText(row["name"].toString() + "  /  " + String(start) + " - " + String(start + bars - 1),
                             area.reduced(10,0).removeFromTop(26),Justification::centredLeft,1);
            const auto chords = row["chords"];
            const int width = (getWidth() - 16) / columns;
            for (int bar = 0; bar < bars; ++bar) {
                const auto tile = Rectangle<int>(8 + bar % columns * width, area.getY() + 28 + bar / columns * 34,
                                                  width - 4, 30);
                g.setColour(Colour(0xff152327));
                g.fillRoundedRectangle(tile.toFloat(),3.f);
                g.setFont(FontOptions(10.f));
                g.setColour(Colour(0xffa1b5bd));
                g.drawText(String(start + bar),tile.reduced(5,0).removeFromTop(12),Justification::centredLeft);
                g.setFont(FontOptions(14.f,Font::bold));
                g.setColour(Colour(0xffdef1f1));
                g.drawFittedText(chords.size() > 0 ? chords[bar % chords.size()].toString() : String("-"),
                                 tile.reduced(5,0).removeFromBottom(19),Justification::centredLeft,1);
            }
        }
    }

    void mouseDown(const MouseEvent& event) override {
        int bottom = 0;
        for (int i = 0; i < rows.size(); ++i) {
            bottom += rowHeight(rows.getReference(i));
            if (event.y >= bottom) continue;
            if (selectSection) selectSection(i);
            break;
        }
    }

private:
    int rowHeight(const var& row) const { return 38 + 34 * ((int(row["bars"]) + columns - 1) / columns); }
    int columns = 3, active = -1;
    Array<var> rows;
};

class GeneratorPanel final : public Component {
public:
    using BuildTemplate = std::function<std::optional<MemoryBlock>()>;
    using OpenTemplate = std::function<void(Component&, BuildTemplate, Destination)>;

    using GenerateMusic = std::function<void(String, bool, std::function<void(CompositionProposal)>)>;
    using ApplyMusic = std::function<Result(const CompositionProposal&)>;

    GeneratorPanel(std::shared_ptr<GeneratorModule> generator, OpenTemplate create,
                   const ostfstudio::console::Finish& finish = ostfstudio::console::finishes[0],
                   GenerateMusic compose = {}, ApplyMusic apply = {})
        : module(std::move(generator)), style(finish), background(finish.background), surface(finish.panel), accent(finish.accent) {
        setLookAndFeel(&style);
        for (auto* child : std::array<Component*,15>{&title,&genre,&mood,&form,&tempo,&meter,&key,&mode,&destination,
                &previewForm,&generate,&status,&summary,&viewport,&addSection}) addAndMakeVisible(child);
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
        populate(destination, std::array{"Template only","Continue to chord progression","Continue to full-song generation"},
                 TRANS("After creating the template"), "template-destination");
        generate.setComponentID("template-generate");
        generate.setColour(TextButton::buttonColourId, surface.interpolatedWith(accent, .32f));
        previewForm.setComponentID("template-preview");
        previewForm.onClick = [this] { regenerate(); };
        generate.onClick = [this, create] {
            create(*this, [safe = SafePointer<GeneratorPanel>(this)]() -> std::optional<MemoryBlock> {
                if (!safe || (!safe->templateCurrent() && !safe->regenerate())) return {};
                return safe->buildTemplate();
            }, static_cast<Destination>(destination.getSelectedId() - 1));
        };
        addSection.setComponentID("template-add-section");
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
        for (auto* child : compositionControls()) addChildComponent(child);
        brief.setTitle(TRANS("Musical brief"));
        brief.setMultiLine(true);
        brief.setReturnKeyStartsNewLine(true);
        brief.setInputRestrictions(2000);
        brief.setTextToShowWhenEmpty(TRANS("Describe the sound or leave blank to use the template settings."), accent.withAlpha(.8f));
        review.setTitle(TRANS("Generated music preview"));
        review.setMultiLine(true);
        review.setReadOnly(true);
        review.setScrollbarsShown(true);
        review.setTextToShowWhenEmpty(TRANS("Generated chords and track performances appear here before you apply them."), accent.withAlpha(.8f));
        const auto run = [this, compose](bool wholeSong) {
            if (!compose || composing) return;
            composing = true;
            if (wholeSong) {
                composition = {};
                review.clear();
            }
            syncCompositionControls();
            status.setText(TRANS("Generating music with Studio AI…"), dontSendNotification);
            compose(brief.getText().trim(), wholeSong, [safe = SafePointer<GeneratorPanel>(this)](CompositionProposal next) {
                if (!safe) return;
                safe->composing = false;
                if (next.error.isEmpty() && next.after.getSize() > 0) {
                    if (safe->stage == Destination::chords) safe->loadProgression(next.after);
                    safe->review.setText(describeComposition(next.after), false);
                    safe->status.setText(TRANS("Review the proposal, then apply it to the arrangement."), dontSendNotification);
                } else {
                    safe->status.setText(next.error, dontSendNotification);
                }
                if (next.error.isEmpty() || safe->stage == Destination::song) safe->composition = std::move(next);
                safe->syncCompositionControls();
            });
        };
        localAll.onClick = [this] {
            const auto score = JSON::parse(composition.before.toString());
            for (auto& row : progression)
                row.getDynamicObject()->setProperty("chords", localPattern(score, row, 0));
            rebuildProgression();
        };
        variation.onClick = [this] {
            const int index = sectionChoice.getSelectedItemIndex();
            if (!isPositiveAndBelow(index, progression.size())) return;
            const auto score = JSON::parse(composition.before.toString());
            progression.getReference(index).getDynamicObject()->setProperty("chords",
                localPattern(score, progression[index], ++variations[size_t(index)]));
            rebuildProgression();
        };
        sectionChoice.setComponentID("progression-section");
        sectionChoice.setTitle(TRANS("Section"));
        sectionChoice.onChange = [this] { showPattern(); };
        mapView.setViewedComponent(&progressionMap, false);
        mapView.setScrollBarsShown(true, false);
        progressionMap.selectSection = [this](int index) { sectionChoice.setSelectedItemIndex(index,sendNotificationSync); };
        pattern.setComponentID("progression-pattern");
        pattern.setTitle(TRANS("Chords per bar"));
        pattern.setInputRestrictions(800);
        pattern.setTextToShowWhenEmpty(TRANS("Enter chord symbols separated by spaces, e.g. Dm7 G7 Cmaj7"), accent);
        updatePattern.setComponentID("progression-update");
        updatePattern.onClick = [this] {
            const int index = sectionChoice.getSelectedItemIndex();
            if (!isPositiveAndBelow(index, progression.size())) return;
            Array<var> symbols;
            for (const auto& token : StringArray::fromTokens(pattern.getText(), " ,|", ""))
                if (token.isNotEmpty()) symbols.add(token);
            auto* row = progression.getReference(index).getDynamicObject();
            const auto previous = row->getProperty("chords");
            row->setProperty("chords", symbols);
            if (!rebuildProgression()) {
                row->setProperty("chords", previous);
                showPattern();
            }
        };
        chordsOnly.setComponentID("compose-chords");
        wholeSong.setComponentID("compose-song");
        applyMusic.setComponentID("compose-apply");
        chordsOnly.onClick = [run] { run(false); };
        wholeSong.onClick = [run] { run(true); };
        applyMusic.onClick = [this, apply] {
            if (!apply || composition.after.getSize() == 0) return;
            const auto committed = composition.after;
            const auto result = apply(composition);
            status.setText(result.wasOk() ? TRANS("Generated music applied to the arrangement.") : result.getErrorMessage(),
                           dontSendNotification);
            composition.after.reset();
            if (result.wasOk() && stage == Destination::chords) composition.before = committed;
            syncCompositionControls();
        };
        tuneTemplate.setComponentID("compose-new-template");
        tuneTemplate.onClick = [this] {
            composition = {};
            review.clear();
            showStage(Destination::templateOnly);
            status.setText(TRANS("Create a template to continue to music generation."), dontSendNotification);
        };
        setSize(902, 594);
        regenerate();
    }

    ~GeneratorPanel() override {
        mapView.setViewedComponent(nullptr, false);
        viewport.setViewedComponent(nullptr, false);
        setLookAndFeel(nullptr);
    }

    void showComposition(Destination next, const MemoryBlock& score) {
        composition = {score, {}, {}};
        if (next == Destination::chords) loadProgression(score);
        showStage(next);
        if (next == Destination::chords) localAll.onClick();
        else status.setText(TRANS("Template opened. Generate a MIDI arrangement when ready."), dontSendNotification);
    }

    void paint(Graphics& g) override {
        g.fillAll(background.darker(.13f));
        ColourGradient wash(background.interpolatedWith(surface, .36f), 0.f, 0.f,
                            background.darker(.22f), float(getWidth()), 63.f, false);
        g.setGradientFill(wash);
        g.fillRect(getLocalBounds().removeFromTop(65));
        g.setColour(accent.withAlpha(.45f));
        g.drawHorizontalLine(65, 0.f, float(getWidth()));
        label(g, TRANS(generatorTitle), {22, 8, 410, 31}, 24, true);
        const auto subtitle = stage == Destination::chords ? TRANS("Chord progression")
                            : stage == Destination::song ? TRANS("Full-song generation")
                            : TRANS("Build the song structure and choose parts before writing music.");
        label(g, subtitle, {22, 39, 635, 20}, 13);
        if (stage != Destination::templateOnly) return;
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
        if (stage != Destination::templateOnly) {
            applyMusic.setBounds(bottom.removeFromRight(186).reduced(0,4));
            tuneTemplate.setBounds(bottom.removeFromLeft(150).reduced(0,4));
            status.setBounds(bottom.reduced(10,0));
            auto controls = area.removeFromTop(42);
            if (stage == Destination::chords) {
                localAll.setBounds(controls.removeFromLeft(180).reduced(0,4));
                chordsOnly.setBounds(controls.removeFromLeft(180).reduced(6,4));
                auto row = area.removeFromTop(38);
                sectionChoice.setBounds(row.removeFromLeft(190).reduced(0,4));
                variation.setBounds(row.removeFromRight(140).reduced(4,4));
                updatePattern.setBounds(row.removeFromRight(120).reduced(4,4));
                pattern.setBounds(row.reduced(6,4));
            } else {
                wholeSong.setBounds(controls.removeFromLeft(190).reduced(0,4));
                brief.setBounds(area.removeFromTop(90).withTrimmedTop(6));
            }
            const auto content = area.withTrimmedTop(12).withTrimmedBottom(8);
            if (stage == Destination::chords) {
                mapView.setBounds(content);
                progressionMap.resizeToWidth(mapView.getMaximumVisibleWidth());
            } else review.setBounds(content);
            return;
        }
        generate.setBounds(bottom.removeFromRight(190).reduced(0,4));
        destination.setBounds(bottom.removeFromRight(263).reduced(6,4));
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
        previewForm.setBounds(left.removeFromTop(32));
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
    std::array<Component*,12> compositionControls() {
        return {&brief,&review,&chordsOnly,&wholeSong,&applyMusic,&tuneTemplate,
                &localAll,&variation,&sectionChoice,&pattern,&updatePattern,&mapView};
    }

    void loadProgression(const MemoryBlock& score) {
        const int oldIndex = jmax(0,sectionChoice.getSelectedItemIndex());
        progression = chordPatterns(score);
        variations.assign(size_t(progression.size()), 0);
        sectionChoice.clear(dontSendNotification);
        for (const auto& row : progression)
            sectionChoice.addItem(row["name"].toString() + " / " + String(int(row["first"])), sectionChoice.getNumItems() + 1);
        sectionChoice.setSelectedItemIndex(jmin(oldIndex,progression.size() - 1),dontSendNotification);
        showPattern();
    }

    void showPattern() {
        StringArray cells;
        const int index = sectionChoice.getSelectedItemIndex();
        if (isPositiveAndBelow(index, progression.size()))
            if (const auto* values = progression[index]["chords"].getArray())
                for (const auto& value : *values) cells.add(value.toString());
        pattern.setText(cells.joinIntoString(" "), false);
        progressionMap.bind(progression, index, mapView.getMaximumVisibleWidth());
    }

    bool rebuildProgression() {
        MemoryBlock bytes;
        const auto result = writeComposition(composition.before, toolObject({{"sections",progression}}), false, bytes);
        if (result.failed()) {
            status.setText(result.getErrorMessage(), dontSendNotification);
            return false;
        }
        composition.after = std::move(bytes);
        showPattern();
        review.setText(describeComposition(composition.after), false);
        status.setText(TRANS("Review the progression and apply it to the chord lane."), dontSendNotification);
        syncCompositionControls();
        return true;
    }

    void syncCompositionControls() {
        for (auto* button : {&chordsOnly,&wholeSong,&tuneTemplate,&localAll,&variation,&updatePattern}) button->setEnabled(!composing);
        sectionChoice.setEnabled(!composing);
        pattern.setReadOnly(composing);
        applyMusic.setEnabled(!composing && composition.after.getSize() > 0);
    }

    void showStage(Destination next) {
        stage = next;
        const bool music = next != Destination::templateOnly;
        for (auto* child : getChildren()) child->setVisible(!music);
        for (auto* child : compositionControls()) child->setVisible(false);
        if (music) {
            for (auto* child : std::array<Component*,2>{&applyMusic,&tuneTemplate}) child->setVisible(true);
            if (next == Destination::chords) {
                for (auto* child : std::array<Component*,7>{&chordsOnly,&localAll,&variation,&sectionChoice,&pattern,&updatePattern,&mapView})
                    child->setVisible(true);
            } else {
                wholeSong.setVisible(true);
                brief.setVisible(true);
                review.setVisible(true);
            }
        }
        status.setVisible(true);
        syncCompositionControls();
        resized();
        repaint();
    }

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
        generate.setEnabled(!current || count > 0);
    }

    std::shared_ptr<GeneratorModule> module;
    ostfstudio::console::LookAndFeel style;
    Colour background, surface, accent;
    TextEditor title;
    ComboBox genre,mood,form,meter,key,mode,destination,sectionChoice;
    Slider tempo;
    TextButton previewForm{TRANS("Preview form")}, generate{TRANS("Create template")}, addSection{TRANS("Add section")};
    Label status, summary;
    TextEditor brief, review, pattern;
    TextButton chordsOnly{TRANS("Generate chords only")}, wholeSong{TRANS("Generate entire song")};
    TextButton applyMusic{TRANS("Apply music")}, tuneTemplate{TRANS("New template")};
    TextButton localAll{TRANS("Generate locally")}, variation{TRANS("Try variation")}, updatePattern{TRANS("Update section")};
    Destination stage = Destination::templateOnly;
    bool composing = false;
    Array<var> progression;
    std::vector<int> variations;
    ProgressionMap progressionMap;
    Viewport mapView;
    CompositionProposal composition;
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
        auto generation = std::make_shared<decltype(projectGeneration_)>(projectGeneration_);
        const auto current = [safe, generation] { return safe && safe->projectGeneration_ == *generation; };
        const auto canCompose = [safe, current] {
            return current() && safe->project_ && !safe->recordTrack_ && safe->project_->addedClips.empty();
        };
        auto open = [safe, generation, current](Component& panel, GeneratorPanel::BuildTemplate build, Destination destination) {
            auto owner = Component::SafePointer<GeneratorPanel>(dynamic_cast<GeneratorPanel*>(&panel));
            if (!current() || safe->recordTrack_) return;
            auto apply = [safe, generation, current, build = std::move(build), owner, destination](int accepted) {
                if (!accepted || !current() || !owner || safe->recordTrack_) return;
                const auto bytes = build();
                if (!bytes) return;
                auto* window = owner->findParentComponentOfClass<DocumentWindow>();
                auto& slots = safe->globalTools_.toolSlots;
                const auto slot = std::find_if(slots.begin(), slots.end(),
                    [window](const auto& entry) { return window && entry->editor.get() == window; });
                if (slot == slots.end()) return;
                // Keep the current tool and editor alive across adoption of the new score.
                auto generator = std::move(*slot);
                slots.erase(slot);
                MemoryInputStream stream(*bytes, false);
                const bool opened = safe->openPreview(stream, {}, true);
                slots.push_back(std::move(generator));
                safe->globalTools_.tools.setButtonText(TRANS("Global Tools") + " " + String(int(slots.size())));
                if (!opened) return;
                *generation = safe->projectGeneration_;
                safe->setWorkspaceMode(WorkspaceMode::arrangement);
                safe->markSessionEdited();
                if (destination == Destination::templateOnly) {
                    window->setVisible(false);
                    safe->statusLabel_.setText(TRANS("Template created."), dontSendNotification);
                } else {
                    owner->showComposition(destination, safe->project_->sourceScore);
                    window->toFront(true);
                }
            };
            if (safe->project_) {
                const bool unsaved = safe->sessionEdited_ || safe->savedScore_ != safe->project_->sourceScore;
                const auto message = unsaved
                    ? TRANS("Replace the current project with the template and discard unsaved changes?")
                    : TRANS("Replace the current project with the template?");
                AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon, TRANS(generatorTitle),
                    message, TRANS("Open template"), TRANS("Cancel"), &panel,
                    ModalCallbackFunction::create(std::move(apply)));
            } else MessageManager::callAsync([apply = std::move(apply)] { apply(1); });
        };
        auto compose = [safe, canCompose](String brief, bool wholeSong, std::function<void(CompositionProposal)> reply) {
            if (!canCompose()) {
                reply({{}, {}, TRANS("Finish recording or consolidate added clips before generating music.")});
                return;
            }
            const auto provider = safe->activeAi_;
            if (!provider) {
                reply({{}, {}, TRANS("Connect Studio AI before generating.")});
                return;
            }
            auto before = safe->project_->sourceScore;
            const auto score = JSON::parse(before.toString());
            if (stepsInBar(score) == 0 || score["timeline"]["sections"].size() == 0 || score["tracks"].size() == 0) {
                reply({{}, {}, TRANS("The generator needs an open template with sections, tracks and a single meter.")});
                return;
            }
            const auto prompt = compositionPrompt(score, brief, wholeSong);
            safe->aiConnectionWorker_.addJob([provider, prompt, wholeSong, before = std::move(before), reply = std::move(reply)] {
                var response;
                CompositionProposal proposal{before, {}, {}};
                const auto result = provider->request(prompt, compositionSchema, {}, response);
                const auto checked = result.wasOk() ? writeComposition(before, response, wholeSong, proposal.after) : result;
                if (checked.failed()) proposal.error = checked.getErrorMessage();
                MessageManager::callAsync([reply, proposal = std::move(proposal)]() mutable { reply(std::move(proposal)); });
            });
        };
        auto applyMusic = [safe, canCompose](const CompositionProposal& proposal) {
            if (!canCompose() || safe->project_->sourceScore != proposal.before)
                return Result::fail(TRANS("The score changed during generation. Generate a new proposal."));
            const bool playing = safe->transportActive_;
            if (playing) safe->stopTransport();
            const auto result = safe->project_->restoreNoteScore(proposal.after);
            if (result.wasOk()) {
                safe->rememberScoreEdit(proposal.before, "Apply generated music");
                safe->theory_.reset();
                safe->refreshTheory();
            }
            safe->finishNoteEdit(playing);
            return result;
        };
        return std::make_unique<GeneratorPanel>(module, std::move(open), finish(), std::move(compose), std::move(applyMusic));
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
    Destination selectedDestination = Destination::templateOnly;
    GeneratorPanel panel(module, [&](Component&, GeneratorPanel::BuildTemplate build, Destination destination) {
        selectedDestination = destination;
        if (approve)
            if (const auto bytes = build()) applied = JSON::parse(bytes->toString());
    });
    auto* genre = dynamic_cast<ComboBox*>(panel.findChildWithID("template-genre"));
    auto* generate = dynamic_cast<Button*>(panel.findChildWithID("template-generate"));
    auto* preview = dynamic_cast<Button*>(panel.findChildWithID("template-preview"));
    auto* form = dynamic_cast<ComboBox*>(panel.findChildWithID("template-form"));
    if (!genre || !form || !generate || !preview || !generate->isEnabled()
        || panel.findChildWithID("compose-chords")->isVisible() || panel.findChildWithID("compose-song")->isVisible()) return 2;
    auto* route = dynamic_cast<ComboBox*>(panel.findChildWithID("template-destination"));
    if (!route || route->getSelectedId() != 1) return 57;
    for (const auto next : {Destination::chords, Destination::song, Destination::templateOnly}) {
        route->setSelectedId(int(next) + 1,dontSendNotification);
        generate->onClick();
        if (!applied.isObject() || selectedDestination != next) return 58;
    }
    applied = var{};
    auto* addSection = dynamic_cast<Button*>(panel.findChildWithID("template-add-section"));
    if (!addSection) return 36;
    form->setSelectedId(4, sendNotificationSync);
    if (addSection->isEnabled()) return 36;
    approve = false;
    generate->onClick();
    if (applied.isObject() || addSection->isEnabled()) return 36;
    approve = true;
    generate->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 37;
    form->onChange(); // Deliver a queued notification after applying the current selection.
    if (!addSection->isEnabled()) return 30;
    generate->onClick();
    if (int(applied["timeline"]["sections"][0]["duration"]) != 16 * 4 * 960) return 31;
    form->setSelectedId(5, sendNotificationSync);
    if (addSection->isEnabled()) return 32;
    generate->onClick();
    generate->onClick();
    if (applied["timeline"]["sections"][0]["role"] != "chorus") return 33;
    form->setSelectedId(1, sendNotificationSync);
    for (int id = 1; id <= int(genres.size()); ++id) {
        genre->setSelectedId(id, sendNotificationSync);
        for (int pattern = 1; pattern <= form->getNumItems(); ++pattern) {
            form->setSelectedId(pattern, sendNotificationSync);
            applied = var{};
            generate->onClick();
            if (!addSection->isEnabled()) return 3;
            if (!applied.isObject() || applied["harmony"]["chords"].size() != 0
                || applied["tracks"].size() == 0) return 4;
            const auto draft = module->run(id - 1,0,pattern - 1);
            if (!draft) return 34;
            const auto timing = meters[size_t(draft->meter)];
            if (int(applied["timeline"]["meterChanges"][0]["numerator"]) != timing.numerator
                || int(applied["timeline"]["meterChanges"][0]["denominator"]) != timing.denominator
                || int(applied["timeline"]["sections"][0]["duration"]) != draft->sections[0].bars * 4 * 960
                    * timing.numerator / timing.denominator) return 35;
            for (const auto& track : *applied["tracks"].getArray()) {
                const auto clip = track["clips"][0];
                const auto program = clip["midiEvents"][0];
                if (track["clips"].size() != 1 || clip["notes"].size() != 0
                    || clip["midiEvents"].size() != 1 || program["type"] != "programChange"
                    || int(program["start"]) != 0 || !integerIn(program["program"],0,127)
                    || (track["trackType"] == "drum" && int(track["midi"]["channel"]) != 10)) return 5;
            }
        }
    }
    genre->setSelectedId(4, sendNotificationSync);
    if (addSection->isEnabled()) return 6;
    applied = var{};
    preview->onClick();
    if (applied.isObject() || !addSection->isEnabled()) return 38;
    const auto snapshot = [&](const char* variable, Component& target) {
        const auto path = SystemStats::getEnvironmentVariable(variable, {});
        if (path.isEmpty()) return true;
        FileOutputStream image{File(path)};
        return image.openedOk() && image.setPosition(0) && image.truncate().wasOk()
            && PNGImageFormat().writeImageToStream(target.createComponentSnapshot(target.getLocalBounds()), image);
    };
    if (!snapshot("OSTF_GENERATOR_START_PNG", panel)) return 7;
    auto* tempo = dynamic_cast<Slider*>(panel.findChildWithID("template-tempo"));
    auto* drums = dynamic_cast<ToggleButton*>(panel.findChildWithID("template-part-drums"));
    auto* viewport = dynamic_cast<Viewport*>(panel.findChildWithID("template-sections"));
    auto* first = viewport ? dynamic_cast<SectionRow*>(viewport->getViewedComponent()->getChildComponent(0)) : nullptr;
    if (!tempo || !drums || !drums->getToggleState() || !first) return 8;
    first->length.setValue(6, sendNotificationSync);
    tempo->setValue(90, dontSendNotification);
    drums->setToggleState(false, dontSendNotification);
    generate->onClick();
    if (int(applied["timeline"]["tempoChanges"][0]["bpm"]) != 90
        || int(applied["timeline"]["meterChanges"][0]["numerator"]) != 3
        || int(applied["timeline"]["sections"][0]["duration"]) != 6 * 3 * 960
        || int(applied["timeline"]["sections"][1]["start"]) != 6 * 3 * 960
        || applied["tracks"].size() != 4 || applied["song"]["primaryMelodyTrackId"] != "lead") return 9;
    if (!snapshot("OSTF_GENERATOR_PNG", panel)) return 10;
    const auto json = JSON::toString(applied, true);
    MemoryInputStream stream(json.toRawUTF8(), json.getNumBytesAsUTF8(), false);
    if (!studio.openPreview(stream, {}, true)) return 19;
    const auto before = studio.project_->sourceScore;
    if (studio.project_->programChanges[0].size() != 1 || studio.project_->programChanges[0][0].program != 80
        || studio.trackControls_[0]->instrumentAssignment.isObject()) return 39;

    studio.showPatch(0,0);
    auto* midiDialog = dynamic_cast<AlertWindow*>(Component::getCurrentlyModalComponent());
    if (!midiDialog) return 59;
    auto* initialProgram = midiDialog->getTextEditor(TRANS("Program number"));
    auto* bank = midiDialog->getTextEditor("Bank MSB (CC 0)");
    if (!initialProgram || initialProgram->getText() != "80" || !bank || bank->getText().isNotEmpty()) return 60;
    midiDialog->exitModalState(0);
    midiDialog->setVisible(false);

    Array<var> chordSections, songSections;
    for (const auto& section : *applied["timeline"]["sections"].getArray()) {
        const auto cycle = Array<var>{"F", "Bb"};
        chordSections.add(toolObject({{"id",section["id"]},{"chords",cycle},{"parts",Array<var>{}}}));
        Array<var> performances;
        for (const auto& track : *applied["tracks"].getArray()) {
            const auto note = toolObject({{"step",0},{"length",4},{"pitch",60},{"velocity",90}});
            performances.add(toolObject({{"id",track["id"]},{"bars",1},{"notes",Array<var>{note}}}));
        }
        songSections.add(toolObject({{"id",section["id"]},{"chords",Array<var>{}},{"parts",performances}}));
    }
    const auto chordsProposal = toolObject({{"sections",chordSections}});
    MemoryBlock chordsBytes, fullBytes, regenerated;
    if (writeComposition(before, chordsProposal, false, chordsBytes).failed()) return 40;
    const auto chordsDocument = JSON::parse(chordsBytes.toString());
    const auto matches = [](const var& a, const var& b) { return JSON::toString(a, true) == JSON::toString(b, true); };
    if (!matches(chordsDocument["tracks"], applied["tracks"]) || !matches(chordsDocument["timeline"], applied["timeline"])
        || chordsDocument["harmony"]["chords"][0]["label"] != "F") return 41;
    const auto songProposal = toolObject({{"sections",songSections}});
    if (writeComposition(chordsBytes, songProposal, true, fullBytes).failed()) return 42;
    const auto fullDocument = JSON::parse(fullBytes.toString());
    if (!matches(fullDocument["harmony"], chordsDocument["harmony"])
        || fullDocument["tracks"][0]["clips"][1]["notes"].size() != 6
        || !matches(fullDocument["tracks"][0]["clips"][0], chordsDocument["tracks"][0]["clips"][0])
        || studio.project_->restoreNoteScore(fullBytes).failed()) return 43;
    if (writeComposition(fullBytes, songProposal, true, regenerated).failed()
        || JSON::parse(regenerated.toString())["tracks"][0]["clips"].size() != fullDocument["tracks"][0]["clips"].size()
        || studio.project_->restoreNoteScore(before).failed()) return 44;
    if (writeComposition(before, songProposal, false, regenerated).wasOk()) return 45;
    auto directSong = JSON::parse(JSON::toString(songProposal, true));
    for (int i = 0; i < directSong["sections"].size(); ++i)
        directSong["sections"][i].getDynamicObject()->setProperty("chords", chordSections[i]["chords"]);
    if (writeComposition(before, directSong, true, regenerated).failed()) return 46;
    const auto directDocument = JSON::parse(regenerated.toString());
    if (!matches(directDocument["harmony"], chordsDocument["harmony"])
        || directDocument["tracks"][0]["clips"][1]["notes"].size() != 6) return 47;

    bool didApply = false;
    std::optional<bool> requested;
    GeneratorPanel musicPanel(module, {}, ostfstudio::console::finishes[0],
        [&](String, bool whole, std::function<void(CompositionProposal)> reply) {
            requested = whole;
            reply({before, whole ? regenerated : chordsBytes, {}});
        },
        [&](const CompositionProposal& proposal) {
            didApply = proposal.after == regenerated;
            return Result::ok();
        });
    musicPanel.showComposition(Destination::chords, before);
    auto* generateChords = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-chords"));
    auto* generateSong = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-song"));
    auto* applyMusic = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-apply"));
    if (!generateChords || !generateSong || !applyMusic || !applyMusic->isEnabled()
        || !generateChords->isVisible() || generateSong->isVisible()) return 48;
    generateChords->onClick();
    if (requested != false || didApply || !applyMusic->isEnabled()) return 49;
    auto* pattern = dynamic_cast<TextEditor*>(musicPanel.findChildWithID("progression-pattern"));
    auto* update = dynamic_cast<Button*>(musicPanel.findChildWithID("progression-update"));
    if (!pattern || !update || !pattern->isVisible()) return 54;
    const auto originalPattern = pattern->getText();
    pattern->setText("Cunknown");
    update->onClick();
    if (pattern->getText() != originalPattern || !applyMusic->isEnabled()) return 55;
    pattern->setText("Dm7 G7 Cmaj7");
    update->onClick();
    if (pattern->getText() != "Dm7 G7 Cmaj7" || !applyMusic->isEnabled()) return 56;
    if (!snapshot("OSTF_GENERATOR_MUSIC_PNG", musicPanel)) return 50;
    musicPanel.showComposition(Destination::song, before);
    if (generateChords->isVisible() || !generateSong->isVisible()) return 50;
    generateSong->onClick();
    if (requested != true || didApply || !applyMusic->isEnabled()) return 50;
    applyMusic->onClick();
    if (!didApply || applyMusic->isEnabled()) return 51;
    auto* newTemplate = dynamic_cast<Button*>(musicPanel.findChildWithID("compose-new-template"));
    if (!newTemplate || generateChords->isVisible() || !generateSong->isVisible()) return 52;
    newTemplate->onClick();
    if (generateChords->isVisible() || generateSong->isVisible()
        || !musicPanel.findChildWithID("template-generate")->isVisible()) return 53;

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
        || edited["tracks"][0]["clips"][0]["notes"].size() != 0) return 22;
    return 0;
}
