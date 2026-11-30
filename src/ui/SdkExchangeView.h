#pragma once
#include "ui/SdkExchange.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
void showSdkProviders(juce::Component& owner, juce::File python, std::function<void(std::function<void()>)> schedule);
void showSdkGenerationJob(juce::Component& owner, juce::File python, std::function<void(std::function<void()>)> schedule,
    SdkGenerationJob job, juce::File directory);
void readSdkProposalStatus(juce::Component& owner, juce::MemoryBlock reply, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened);
void reviewSdkProposal(juce::Component& owner, juce::MemoryBlock proposal, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened);
void showSdkExchange(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
    juce::MemoryBlock inventory, juce::File source, juce::File python,
    std::function<void(std::function<void()>)> schedule, std::function<void(bool)> opened = {});
}
