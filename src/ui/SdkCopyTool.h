#pragma once
#include "ui/SdkScoreOverview.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace ostfstudio {
juce::Result readSdkCopyTool(juce::AudioPluginFormatManager&, const juce::PluginDescription&,
                             const SdkScoreInspection&, SdkCopyProposal&, juce::String& preview);
}
