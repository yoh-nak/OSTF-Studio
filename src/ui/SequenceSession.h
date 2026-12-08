#pragma once
#include "plugins/tools/SequencePlan.h"
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SequenceSession {
    struct Section {
        juce::String id, label;
        juce::Range<juce::int64> ticks;
        std::vector<tools::sequence::Chord> chords;
        juce::Array<juce::var> chordLabels;
        juce::String bank;
        juce::StringArray emptyTakes;
        std::vector<std::vector<tools::sequence::Note>> candidates;
        int candidate=-1;
        const std::vector<tools::sequence::Note>* idea() const {
            return juce::isPositiveAndBelow(candidate,int(candidates.size()))?&candidates[size_t(candidate)]:nullptr;
        }
    };
    std::uint64_t generation=0, revision=0;
    std::size_t historyCursor=0;
    bool loaded=false;
    juce::var score;
    std::vector<Section> sections;
    juce::String section, message;
    bool wholePlayback=false;
};
}
