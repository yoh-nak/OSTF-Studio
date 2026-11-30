#pragma once
#include "ui/SdkExchange.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
struct SdkClipDestination {
    juce::StringArray tracks;
    int selected = 0;
    std::function<std::pair<juce::int64, juce::int64>()> playheadAndEnd;
    std::function<juce::Result(const SdkScoreInspection&, size_t, size_t, int, juce::int64)> place;
};
void showSdkProviders(juce::Component& owner, juce::File python, std::function<void(std::function<void()>)> schedule,
                      SdkClipDestination destination = {});
void showSdkGenerationJob(juce::Component& owner, juce::File python, std::function<void(std::function<void()>)> schedule,
    SdkGenerationJob job, juce::File directory, SdkClipDestination destination = {});
void readSdkProposalStatus(juce::Component& owner, juce::MemoryBlock reply, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened);
void reviewSdkProposal(juce::Component& owner, juce::MemoryBlock proposal, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened);
void showSdkExchange(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
    juce::MemoryBlock inventory, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened = {});
}
