#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace ostfstudio {
juce::Result buildSdkEntryMidi(const juce::var& bus, juce::MidiBuffer& output);
juce::Result saveSdkEntryMidi(const juce::MidiBuffer&, const juce::File&);
}
