#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace ostfstudio::projectgenerator {
inline constexpr std::array genres{"Pop", "Rock", "Electronic", "Jazz", "Acoustic"};
inline constexpr std::array moods{"Balanced", "Calm", "Bright", "Energetic", "Reflective"};
inline constexpr std::array forms{"Full song", "Short loop", "Instrumental"};
inline constexpr std::array roots{"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
struct Part {
    const char* id;
    const char* name;
    const char* role;
    const char* type;
};
inline constexpr std::array parts{
    Part{"lead","Lead melody","melody","melodic"}, Part{"keys","Keys","harmony","melodic"},
    Part{"guitar","Guitar","harmony","melodic"}, Part{"bass","Bass","bass","melodic"},
    Part{"drums","Drums","drums","drum"}, Part{"pad","Pad","harmony","melodic"}
};
struct SectionKind { const char* name; const char* role; };
inline constexpr std::array sectionKinds{
    SectionKind{"Intro","intro"}, SectionKind{"Verse 1","verse"}, SectionKind{"Chorus","chorus"},
    SectionKind{"Verse 2","verse"}, SectionKind{"Bridge","bridge"}, SectionKind{"Final chorus","chorus"},
    SectionKind{"Outro","outro"}, SectionKind{"Loop","loop"}, SectionKind{"Theme","theme"},
    SectionKind{"Development","development"}, SectionKind{"Reprise","reprise"}
};

struct Section { int kind, bars; };
struct Draft {
    int bpm, beats, key;
    bool minor;
    std::vector<Section> sections;
    std::vector<int> tracks;
};

inline bool integerIn(const juce::var& value, int low, int high) {
    return value.isInt() && int(value) >= low && int(value) <= high;
}

inline std::optional<Draft> readDraft(const juce::var& value) {
    if (!integerIn(value["bpm"], 40, 220) || !integerIn(value["beats"], 3, 4)
        || !integerIn(value["key"], 0, 11) || !value["minor"].isBool()) return {};
    const auto* sections = value["sections"].getArray();
    const auto* tracks = value["tracks"].getArray();
    if (!sections || sections->isEmpty() || sections->size() > int(sectionKinds.size())
        || !tracks || tracks->isEmpty() || tracks->size() > int(parts.size())) return {};
    Draft draft{int(value["bpm"]), int(value["beats"]), int(value["key"]), bool(value["minor"]), {}, {}};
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
inline constexpr auto packagePath = "org.ostf.new-project-generator/2.0.0";
inline constexpr auto entryPoint = "ostf_generate_structure_template_v2";
}
