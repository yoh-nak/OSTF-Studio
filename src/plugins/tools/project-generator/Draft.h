#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace ostfstudio::projectgenerator {
using juce::String;
using juce::var;
struct Draft {
    String title;
    int bpm = 108, bars = 8, beats = 4, key = 0;
    bool minor = false;
    std::vector<int> progression;
};

inline std::optional<Draft> readAiDraft(const var& value) {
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


using GenerateDraft = int (*)(int mode, const char* input, int bytes, char* output, int capacity);
inline constexpr auto toolId = "new-project-generator";
inline constexpr auto packagePath = "org.ostf.new-project-generator/1.0.0";
inline constexpr auto entryPoint = "ostf_generate_project_draft_v1";
}
