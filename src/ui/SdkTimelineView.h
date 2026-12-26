#pragma once

#include "ui/SdkScoreOverview.h"
#include "ui/SdkEntryMidi.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio {
void showSdkSessionParts(juce::AlertWindow& owner, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                         std::function<void(std::function<void()>)> schedule);
void showSdkDurationWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                           std::function<void(std::function<void()>)> schedule);
void showSdkNoteWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                       std::function<void(std::function<void()>)> schedule);
void showSdkPackageReadiness(juce::Component& owner, std::shared_ptr<const SdkScoreInspection>, juce::File python,
                             juce::File source, std::function<void(std::function<void()>)> schedule);
using SdkCopyTool = std::function<juce::Result(SdkCopyProposal&, juce::String& preview)>;
using SdkClipSaver = std::function<void(size_t, size_t, juce::AlertWindow&)>;
using SdkRangeReader = std::function<void(SdkRangeQuery, std::function<void(juce::String)>)>;
using SdkFrameReader = std::function<void(std::uint64_t, std::uint64_t, std::uint32_t, std::function<void(juce::String)>)>;
using SdkCompReviewCallback = std::function<void(juce::Result, juce::var)>;
enum class SdkAudioQuery { savedComp, visit };
using SdkAudioInspector = std::function<void(SdkAudioQuery, juce::String, juce::var, SdkCompReviewCallback)>;
enum class SdkEntryAction { saveMidi, sendMidi };
struct SdkEntryOutput {
    std::function<void(SdkEntryAction, const juce::MidiBuffer&, juce::AlertWindow&)> perform;
    bool externalMidi;
};
void showSdkAudioReport(juce::AlertWindow& owner, const juce::String& report,
                       const SdkScoreInspection&, juce::Array<juce::var> groups, std::shared_ptr<SdkCopyEdits>, SdkAudioInspector, SdkEntryOutput,
                       juce::Array<juce::var> regions = {});
std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner,
    std::shared_ptr<SdkCopyEdits>, SdkCopyTool, SdkClipSaver = {}, SdkRangeReader = {}, SdkFrameReader = {});
}
