#include "Catalogue.h"
#include "../SectionPlan.h"
#include <cstring>

namespace {
using namespace juce;
using namespace ostfstudio::projectgenerator;
using ostfstudio::tools::toolObject;

var makeDraft(const var& request) {
    if (!integerIn(request["genre"], 0, int(genres.size()) - 1)
        || !integerIn(request["mood"], 0, int(moods.size()) - 1)) return {};
    const auto& genre = genres[size_t(int(request["genre"]))];
    if (!integerIn(request["form"], 0, int(genre.forms.size()) - 1)) return {};
    const auto& form = genre.forms[size_t(int(request["form"]))];
    const int mood = int(request["mood"]);
    constexpr std::array tempoOffsets{0, -18, 8, 17, -10};
    const bool minor = mood == 2 ? false : mood == 4 || genre.minor;
    const auto key = (genre.key + (genre.minor == minor ? 0 : minor ? 9 : 3)) % 12;
    Array<var> sections, tracks;
    for (int i = 0; i < form.count; ++i) {
        const auto& section = form.sections[size_t(i)];
        sections.add(toolObject({{"kind",section.kind},{"bars",section.bars}}));
    }
    for (const auto track : genre.tracks)
        if (track >= 0) tracks.add(track);
    return toolObject({{"bpm",genre.bpm + tempoOffsets[size_t(mood)]},{"meter",form.meter >= 0 ? form.meter : genre.meter},
                       {"key",key},{"minor",minor},{"sections",sections},{"tracks",tracks}});
}
}

#if JUCE_WINDOWS
#define OSTF_TOOL_EXPORT __declspec(dllexport)
#else
#define OSTF_TOOL_EXPORT __attribute__((visibility("default")))
#endif

extern "C" OSTF_TOOL_EXPORT int ostf_generate_structure_template_v3(const char* input, int bytes,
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
