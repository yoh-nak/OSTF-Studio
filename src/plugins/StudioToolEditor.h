#pragma once
#include "StudioPluginEditor.h"
#include "../ui/ToolControlLookAndFeel.h"

namespace ostfstudio {
class StudioToolEditor : public StudioPluginEditor {
public:
    explicit StudioToolEditor(juce::AudioProcessor& processor)
        : StudioPluginEditor(processor), toolLookAndFeel(face) {
        setLookAndFeel(&toolLookAndFeel);
    }
    ~StudioToolEditor() override { setLookAndFeel(nullptr); }

private:
    console::ToolControlLookAndFeel toolLookAndFeel;
};
}
