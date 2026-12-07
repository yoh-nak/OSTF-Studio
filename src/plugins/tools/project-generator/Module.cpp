#include "Draft.h"
#include "../SectionPlan.h"
#include <array>
#include <cstring>
#include <regex>

namespace {
using namespace juce;
using namespace ostfstudio::projectgenerator;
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
    if (draft.progression.size() > size_t(draft.bars)) draft.progression.resize(size_t(draft.bars));
    return draft;
}

}
#if JUCE_WINDOWS
#define OSTF_TOOL_EXPORT __declspec(dllexport)
#else
#define OSTF_TOOL_EXPORT __attribute__((visibility("default")))
#endif

// UTF-8, caller-owned buffers. Returns the written byte count or zero on error.
extern "C" OSTF_TOOL_EXPORT int ostf_generate_project_draft_v1(int mode, const char* input, int bytes,
                                                              char* output, int capacity) noexcept {
    using namespace juce;
    using namespace ostfstudio::projectgenerator;
    if (!input || bytes <= 0 || bytes > 16000 || !output || capacity <= 0
        || std::memchr(input, 0, size_t(bytes)) || !CharPointer_UTF8::isValidString(input, bytes)) return 0;
    try {
        const auto text = String::fromUTF8(input, bytes).trim();
        std::optional<Draft> draft;
        if (mode == 0 && text.isNotEmpty() && text.length() <= 2000) draft = offlineDraft(text);
        else if (mode == 1) draft = readAiDraft(JSON::parse(text));
        if (!draft) return 0;
        Array<var> degrees;
        for (auto degree : draft->progression) degrees.add(degree);
        const auto json = JSON::toString(ostfstudio::tools::toolObject({
            {"title",draft->title},{"bpm",draft->bpm},{"bars",draft->bars},{"beats",draft->beats},
            {"key",draft->key},{"minor",draft->minor},{"degrees",degrees}}), true);
        const auto count = json.getNumBytesAsUTF8();
        if (count > size_t(capacity)) return 0;
        std::memcpy(output, json.toRawUTF8(), count);
        return int(count);
    } catch (...) { return 0; }
}
