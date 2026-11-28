#pragma once
#include "ui/OstfpPreview.h"
#include <atomic>

struct MotifAiReply {
    std::atomic_bool ready{false};
    juce::var notes;
    juce::String error;
};

struct MotifSession {
    juce::var source, idea;
    std::vector<ostfstudio::PitchedNote> originals;
    std::map<juce::String,juce::Range<juce::int64>> clipBounds;
    juce::Range<juce::int64> footprint, copyRange;
    juce::String comp, label, error;
    int legacyTake=1;
    bool hasLinkedLyrics=false;
    uint64_t generation=0, revision=0;
    size_t historyCursor=0;
    std::shared_ptr<MotifAiReply> pending;
};
