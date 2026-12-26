#pragma once
#include "../ui/ToolControlLookAndFeel.h"
#include <ToolAppearanceData.h>

namespace ostfstudio {
inline juce::String toolBrowserStyles(const console::Finish& finish) {
    const console::ToolPalette p(finish);
    juce::String css = "<style data-studio-tool-theme>:root{";
    const auto token = [&](const char* name, juce::Colour tint) {
        css << "--tool-" << name << ":#" << tint.toDisplayString(false) << ";";
    };
    token("background",p.background);
    token("sidebar",p.background.interpolatedWith(p.panel,.25f));
    token("surface",p.surface);
    token("control",p.control);
    token("top",p.control.brighter(.12f));
    token("bottom",p.control.darker(.10f));
    token("outline",p.outline);
    token("input",p.input);
    token("active",p.selected);
    token("active-top",p.selected.brighter(.12f));
    token("accent",p.accent);
    token("text",console::controlText);
    token("muted",console::controlText.interpolatedWith(p.panel,.32f));
    css << "}" << juce::String::fromUTF8(ToolAppearanceData::ToolControls_css,ToolAppearanceData::ToolControls_cssSize)
        << "</style>";
    return css;
}
}
