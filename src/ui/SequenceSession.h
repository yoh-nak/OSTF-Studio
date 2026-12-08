#pragma once
#include "plugins/tools/SequencePlan.h"
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct SequenceSession {
    struct Draft {
        int number{};
        std::vector<tools::sequence::Note> notes;
        bool committed=false;
    };
    struct Section {
        juce::String id, label;
        juce::Range<juce::int64> ticks;
        std::vector<tools::sequence::Chord> chords;
        juce::Array<juce::var> chordLabels;
        std::vector<Draft> drafts;
        int selected=-1, nextNumber=1;
        juce::String bank;
        const Draft* activeDraft() const {
            const auto found=std::find_if(drafts.begin(),drafts.end(),[&](const auto& draft){return draft.number==selected;});
            return found==drafts.end()?nullptr:&*found;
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
