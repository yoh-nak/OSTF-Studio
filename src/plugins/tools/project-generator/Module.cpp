#include "Draft.h"
#include "../SectionPlan.h"
#include <cstring>

namespace {
using namespace juce;
using namespace ostfstudio::projectgenerator;
using ostfstudio::tools::toolObject;

struct GenreProfile {
    int bpm, beats, key;
    bool minor;
    int shortSection, mainSection;
    std::array<int, 5> tracks;
};

constexpr std::array profiles{
    GenreProfile{108, 4, 0, false, 4, 8, {0,1,3,4,5}},
    GenreProfile{124, 4, 4, false, 4, 8, {0,2,3,4,-1}},
    GenreProfile{126, 4, 9, true, 8, 16, {0,1,3,4,5}},
    GenreProfile{106, 3, 5, false, 4, 8, {0,1,3,4,-1}},
    GenreProfile{92, 4, 7, false, 4, 8, {0,2,3,-1,-1}}
};

var makeDraft(const var& request) {
    if (!integerIn(request["genre"], 0, int(genres.size()) - 1)
        || !integerIn(request["mood"], 0, int(moods.size()) - 1)
        || !integerIn(request["form"], 0, int(forms.size()) - 1)) return {};
    const auto& genre = profiles[size_t(int(request["genre"]))];
    const int mood = int(request["mood"]);
    constexpr std::array tempoOffsets{0, -18, 8, 17, -10};
    const bool minor = mood == 2 ? false : mood == 4 || genre.minor;
    const auto key = (genre.key + (genre.minor == minor ? 0 : minor ? 9 : 3)) % 12;
    const auto shortPart = genre.shortSection;
    const auto mainPart = genre.mainSection;
    std::vector<Section> form;
    switch (int(request["form"])) {
        case 1: form = {{7, mainPart}}; break;
        case 2: form = {{0, shortPart}, {8, mainPart}, {9, mainPart}, {10, mainPart}, {6, shortPart}}; break;
        default: form = {{0, shortPart}, {1, mainPart}, {2, mainPart}, {3, mainPart}, {2, mainPart},
                         {4, shortPart}, {5, mainPart}, {6, shortPart}}; break;
    }
    Array<var> sections, tracks;
    for (const auto& section : form)
        sections.add(toolObject({{"kind",section.kind},{"bars",section.bars}}));
    for (const auto track : genre.tracks)
        if (track >= 0) tracks.add(track);
    return toolObject({{"bpm",genre.bpm + tempoOffsets[size_t(mood)]},{"beats",genre.beats},
                       {"key",key},{"minor",minor},{"sections",sections},{"tracks",tracks}});
}
}

#if JUCE_WINDOWS
#define OSTF_TOOL_EXPORT __declspec(dllexport)
#else
#define OSTF_TOOL_EXPORT __attribute__((visibility("default")))
#endif

extern "C" OSTF_TOOL_EXPORT int ostf_generate_structure_template_v2(const char* input, int bytes,
                                                                   char* output, int capacity) noexcept {
    if (!input || bytes <= 0 || bytes > 4096 || !output || capacity <= 0
        || std::memchr(input, 0, size_t(bytes)) || !juce::CharPointer_UTF8::isValidString(input, bytes)) return 0;
    try {
        const auto draft = makeDraft(juce::JSON::parse(juce::String::fromUTF8(input, bytes)));
        if (draft.isVoid()) return 0;
        const auto text = juce::JSON::toString(draft, true);
        const auto count = text.getNumBytesAsUTF8();
        if (count > size_t(capacity)) return 0;
        std::memcpy(output, text.toRawUTF8(), count);
        return int(count);
    } catch (...) {
        return 0;
    }
}
