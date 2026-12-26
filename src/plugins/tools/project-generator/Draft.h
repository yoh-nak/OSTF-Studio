#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace ostfstudio::projectgenerator {
inline constexpr std::array moods{"Balanced", "Calm", "Bright", "Energetic", "Reflective"};
struct Meter { const char* label; int numerator, denominator; };
inline constexpr std::array meters{Meter{"3/4",3,4}, Meter{"4/4",4,4}, Meter{"6/8",6,8}, Meter{"12/8",12,8},
                                   Meter{"5/4",5,4}, Meter{"7/8",7,8}};
inline constexpr int maxSections = 32;
inline constexpr std::array roots{"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
struct Part {
    const char* id;
    const char* name;
    const char* role;
    const char* type;
};
inline constexpr std::array parts{
    Part{"lead","Lead melody","melody","melodic"}, Part{"keys","Keyboard part","harmony","melodic"},
    Part{"guitar","Guitar","harmony","melodic"}, Part{"bass","Bass","bass","melodic"},
    Part{"drums","Drums","drums","drum"}, Part{"pad","Pad","harmony","melodic"},
    Part{"percussion","Percussion","drums","drum"}, Part{"strings","Strings","harmony","melodic"},
    Part{"brass","Brass","harmony","melodic"}, Part{"synth","Synth","harmony","melodic"}
};
enum SectionType { intro, verse1, chorus, verse2, bridge, finalChorus, outro, loop, theme, development, reprise,
                   preChorus, hook, riff, solo, buildUp, drop, breakdown, head, trading, turnaround,
                   groove, interlude, transition, coda, exposition, response, cSection };
struct SectionKind { const char* name; const char* role; };
inline constexpr std::array sectionKinds{
    SectionKind{"Intro","intro"}, SectionKind{"Verse 1","verse"}, SectionKind{"Chorus","chorus"},
    SectionKind{"Verse 2","verse"}, SectionKind{"Bridge","bridge"}, SectionKind{"Final chorus","chorus"},
    SectionKind{"Outro","outro"}, SectionKind{"Loop","loop"}, SectionKind{"Theme","theme"},
    SectionKind{"Development","development"}, SectionKind{"Reprise","reprise"},
    SectionKind{"Pre-chorus","pre-chorus"}, SectionKind{"Hook","hook"}, SectionKind{"Riff","riff"},
    SectionKind{"Solo","solo"}, SectionKind{"Build-up","build-up"}, SectionKind{"Drop","drop"},
    SectionKind{"Breakdown","breakdown"}, SectionKind{"Head","head"}, SectionKind{"Trading fours","trading"},
    SectionKind{"Turnaround","turnaround"}, SectionKind{"Groove","groove"}, SectionKind{"Interlude","interlude"},
    SectionKind{"Transition","transition"}, SectionKind{"Coda","coda"}, SectionKind{"Exposition","exposition"},
    SectionKind{"Response","response"}, SectionKind{"C section","c-section"}
};

struct Section { int kind, bars; };
struct Draft {
    int bpm, meter, key;
    bool minor;
    std::vector<Section> sections;
    std::vector<int> tracks;
};

inline bool integerIn(const juce::var& value, int low, int high) {
    return value.isInt() && int(value) >= low && int(value) <= high;
}

inline std::optional<Draft> readDraft(const juce::var& value) {
    if (!integerIn(value["bpm"], 40, 220) || !integerIn(value["meter"], 0, int(meters.size()) - 1)
        || !integerIn(value["key"], 0, 11) || !value["minor"].isBool()) return {};
    const auto* sections = value["sections"].getArray();
    const auto* tracks = value["tracks"].getArray();
    if (!sections || sections->isEmpty() || sections->size() > maxSections
        || !tracks || tracks->isEmpty() || tracks->size() > int(parts.size())) return {};
    Draft draft{int(value["bpm"]), int(value["meter"]), int(value["key"]), bool(value["minor"]), {}, {}};
    for (const auto& section : *sections) {
        if (!integerIn(section["kind"], 0, int(sectionKinds.size()) - 1) || !integerIn(section["bars"], 1, 32)) return {};
        draft.sections.push_back({int(section["kind"]), int(section["bars"])});
    }
    for (const auto& track : *tracks) {
        if (!integerIn(track, 0, int(parts.size()) - 1)
            || std::find(draft.tracks.begin(), draft.tracks.end(), int(track)) != draft.tracks.end()) return {};
        draft.tracks.push_back(int(track));
    }
    return draft;
}

using GenerateDraft = int (*)(const char* input, int bytes, char* output, int capacity);
inline constexpr auto toolId = "new-project-generator";
inline constexpr auto packagePath = "org.ostf.new-project-generator/3.2.0";
inline constexpr auto entryPoint = "ostf_generate_structure_template_v3";
}
