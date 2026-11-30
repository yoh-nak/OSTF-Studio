#pragma once
// The legacy banks have different control orders. Resolve the shared DSP member
// once, preserving the Lead bank's program and automation indices.
#if OSTF_ASTERISM
#include "PadPrograms.h"
#endif

namespace knobber {
#if OSTF_ASTERISM
inline constexpr auto& activeSections = padBank::sectionNames;
inline constexpr auto activeControls = [] {
    std::array<Control, std::size(controls) + 4> result{};
    std::copy_n(controls, std::size(controls), result.begin());
    size_t i = std::size(controls);
    for (const auto& c : padBank::controls)
        if (c.section == 19)
            result.at(i++) = {c.id, c.name, c.section, c.low, c.high, c.initial,
                              c.discrete, c.scale, c.offset, c.labels, c.member};
    return result;
}();
inline const auto padControlIndex = [] {
    std::array<int, activeControls.size()> indices{};
    indices.fill(-1);
    for (size_t i = 0; i < indices.size(); ++i)
        for (size_t j = 0; j < std::size(padBank::controls); ++j)
            if (activeControls[i].member == padBank::controls[j].member)
                indices[i] = static_cast<int>(j);
    return indices;
}();
inline constexpr int leadCount = static_cast<int>(std::size(programs));
inline constexpr int factoryCount = leadCount + static_cast<int>(std::size(padBank::programs));
inline const char* factoryName(int i) {
    return i < leadCount ? programs[i].name : padBank::programs[i-leadCount].name;
}
inline juce::String factoryGenre(int i) {
    return i < leadCount ? juce::String("Lead / ") + programs[i].genre
                         : juce::String("Pad / ") + padBank::programs[i-leadCount].genre;
}
inline float factoryValue(int program, size_t control) {
    if (program < leadCount && control < std::size(controls))
        return programs[program].values[control];
    if (program >= leadCount && padControlIndex[control] >= 0)
        return padBank::programs[program-leadCount].values[padControlIndex[control]];
    return activeControls[control].initial;
}
#else
inline constexpr auto& activeControls = controls;
inline constexpr auto& activeSections = sectionNames;
inline constexpr int factoryCount = static_cast<int>(std::size(programs));
inline const char* factoryName(int i) { return programs[i].name; }
inline const char* factoryGenre(int i) { return programs[i].genre; }
inline float factoryValue(int i, size_t c) { return programs[i].values[c]; }
#endif
} // namespace knobber
