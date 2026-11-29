#include "ui/SdkEntryMidi.h"

namespace ostfstudio {
juce::Result buildSdkEntryMidi(const juce::var& bus, juce::MidiBuffer& output) {
    const auto* rows = bus["messages"].getArray();
    if (!bool(bus["ready"]) || !rows || rows->isEmpty())
        return juce::Result::fail("SDK.MIDI_ENTRY_UNAVAILABLE");
    juce::MidiBuffer verified;
    for (const auto& row : *rows) {
        const int channel = row["channel"], value = row["value"], cc = row["controller"];
        const auto kind = row["kind"].toString();
        if (!row["channel"].isInt() || channel < 1 || channel > 16 || !row["value"].isInt()
            || value < 0 || row["ordering"].toString() != "unique-key" || row["route"].toString() != "resolved")
            return juce::Result::fail("SDK.INVALID_MIDI_ENTRY");
        juce::MidiMessage message;
        if (kind == "controlChange" && row["controller"].isInt() && cc >= 0 && cc < 120 && value < 128)
            message = juce::MidiMessage::controllerEvent(channel, cc, value);
        else if (kind == "programChange" && value < 128 && row["bank"].toString() != "ambiguous-order")
            message = juce::MidiMessage::programChange(channel, value);
        else if (kind == "pitchBend" && value < 16384)
            message = juce::MidiMessage::pitchWheel(channel, value);
        else return juce::Result::fail("SDK.INVALID_MIDI_ENTRY");
        if (!verified.addEvent(message, 0)) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    }
    output.swapWith(verified);
    return juce::Result::ok();
}

juce::Result saveSdkEntryMidi(const juce::MidiBuffer& setup, const juce::File& destination) {
    if (setup.isEmpty() || !destination.hasFileExtension("mid;midi"))
        return juce::Result::fail(TRANS("Choose a MIDI file (.mid)."));
    juce::MidiMessageSequence sequence;
    for (const auto data : setup) sequence.addEvent(data.getMessage());
    juce::MidiFile file;
    file.setTicksPerQuarterNote(480);
    file.addTrack(sequence);
    juce::TemporaryFile temp(destination);
    {
        auto stream = temp.getFile().createOutputStream();
        if (!stream || !file.writeTo(*stream, 0)) return juce::Result::fail(TRANS("Could not write MIDI file."));
        stream->flush();
        if (stream->getStatus().failed()) return stream->getStatus();
    }
    return temp.overwriteTargetFileWithTemporary() ? juce::Result::ok() : juce::Result::fail(TRANS("Could not write MIDI file."));
}
}
