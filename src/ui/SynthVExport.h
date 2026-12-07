#pragma once
#include <juce_core/juce_core.h>

namespace ostfstudio {
struct OstfpPreview;
enum class VocalProjectFormat { vsqx, ustx };
enum class SynthVParts { lead, chorus, all };
juce::Result writeVocalProject(const OstfpPreview&, SynthVParts, VocalProjectFormat, juce::OutputStream&);
juce::Result writeSynthV(const OstfpPreview&, SynthVParts, juce::OutputStream&);
}
