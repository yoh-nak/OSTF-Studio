#pragma once
#include "ui/SdkExchange.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
void showSdkConversion(juce::Component&, const juce::File& python);
void showSdkClipPlacement(juce::Component&, std::shared_ptr<const SdkScoreInspection>, const SdkClipDestination&,
    std::function<void(juce::String)> feedback, const juce::String& onlyTrack = {}, const juce::String& onlyClip = {});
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
