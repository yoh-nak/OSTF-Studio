#pragma once

#include <juce_core/juce_core.h>

namespace ostfstudio {
juce::String ensureScoreDrumSlot(juce::var score, juce::var track, int pitch);
}
