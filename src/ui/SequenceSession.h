#pragma once
#include "plugins/tools/SequencePlan.h"
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SequenceSession {
    struct Section {
        juce::String id, label;
        juce::Range<juce::int64> ticks;
    };
    struct Draft {
        int number{};
        std::vector<tools::sequence::Note> notes;
        bool committed=false;
    };
    std::uint64_t generation=0, revision=0;
    std::size_t historyCursor=0;
    bool loaded=false;
    juce::var score;
    std::vector<Section> sections;
    std::vector<Draft> drafts;
    juce::String section, message;
    int nextNumber=1;
};
}
