#pragma once
#include "ui/OstfpPreview.h"

namespace ostfstudio {
juce::Result readDawProject(juce::InputStream &, const juce::String &filename, std::unique_ptr<OstfpPreview> &,
                            juce::StringArray &warnings);
juce::Result writeDawProject(const OstfpPreview &, const SessionMix &, juce::OutputStream &,
                             juce::StringArray &warnings);
} // namespace ostfstudio
