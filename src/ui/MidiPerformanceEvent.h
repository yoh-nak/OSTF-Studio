#pragma once
#include "ui/ScoreImportData.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace ostfstudio {
// Shared message-thread conversion for SMF import and recorded performance data.
inline juce::var performanceEvent(const juce::MidiMessage& msg) {
    using scoreimport::obj;
    juce::var control;
    if (msg.isProgramChange()) control = obj({{"type","programChange"}, {"program",msg.getProgramChangeNumber()}});
    else if (msg.isController() && msg.getControllerNumber() < 120)
        control = obj({{"type","controlChange"}, {"controller",msg.getControllerNumber()}, {"value",msg.getControllerValue()}});
    else if (msg.isPitchWheel()) control = obj({{"type","pitchBend"}, {"value14",msg.getPitchWheelValue()}});
    else if (msg.isChannelPressure()) control = obj({{"type","channelPressure"}, {"value",msg.getChannelPressureValue()}});
    else if (msg.isAftertouch()) control = obj({{"type","polyPressure"}, {"pitch",msg.getNoteNumber()}, {"value",msg.getAfterTouchValue()}});
    return control;
}
}
