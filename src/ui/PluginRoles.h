#pragma once

#include "core/MidiGeneratorPattern.h"
#include "StockEffects.h"
#include "plugins/tools/NativeTool.h"
#include <juce_audio_processors/juce_audio_processors.h>

// A scan hint only. Insertion also queries the live component interface.
inline bool advertisesTrackTool(const juce::PluginDescription& plugin) {
    return plugin.pluginFormatName == ostfstudio::tools::nativeToolFormat
        || (plugin.pluginFormatName == "VST3" && juce::StringArray::fromTokens(plugin.category,"|",{}).contains("OstfTool"));
}
inline bool isOstfGenerator(const juce::PluginDescription& plugin) {
    return plugin.pluginFormatName == "VST3" && plugin.name == ostfstudio::midiGeneratorName
        && (plugin.manufacturerName == "OSTF Studio" || plugin.manufacturerName == "OSTF");
}

inline bool isOstfArranger(const juce::PluginDescription& plugin) {
    return plugin.pluginFormatName == "VST3" && plugin.name == "OSTF Arranger"
        && plugin.manufacturerName == "OSTF Studio";
}

inline bool isStudioWorkstation(const juce::PluginDescription& plugin) {
    return plugin.pluginFormatName == "VST3" && plugin.name == "OSTF Studio" && plugin.manufacturerName == "OSTF Studio";
}

inline const juce::PluginDescription& retiredPadDescription() {
    static const auto description = [] {
        const ostfstudio::StockEffect oldPad{"SUPER KNOBBER PAD", "Skp1"};
        juce::PluginDescription plugin;
        plugin.name = oldPad.name;
        plugin.manufacturerName = "OSTF Studio";
        plugin.pluginFormatName = "VST3";
        plugin.isInstrument = true;
        plugin.uniqueId = oldPad.chainId().fromLastOccurrenceOf("|", false, false).getIntValue();
        return plugin;
    }();
    return description;
}

inline bool matchesVst3Instrument(const juce::var& reference, const juce::PluginDescription& description) {
    if (reference["format"] != "vst3" || !description.isInstrument || description.pluginFormatName != "VST3") return false;
    const auto requestedName = reference["name"].toString();
    const auto matchesName = [&] {
        if (description.name == requestedName) return true;
        if (description.manufacturerName != "OSTF Studio") return false;
        if (requestedName == "OSTF " + description.name || description.name == "OSTF " + requestedName) return true;
        for (const auto& device : ostfstudio::stockInstruments) {
            if (!device.label || description.name != device.label) continue;
            if (requestedName == device.name || requestedName == device.originalDisplayName()) return true;
            if (description.name.startsWith("PM Synth ")) {
                const auto instrument = description.name.substring(9);
                return requestedName == "Physical Modeling Synth - " + instrument || requestedName == "PM " + instrument;
            }
        }
        return false;
    };
    if (!matchesName()) return false;
    const auto vendor = reference["vendor"].toString();
    if (vendor.isNotEmpty() && description.manufacturerName != vendor) return false;
    const auto id = reference["pluginId"].toString();
    if (reference["namespace"] == "org.juce.vst3.uid")
        return id.equalsIgnoreCase(juce::String::toHexString(description.uniqueId));
    if (!reference["namespace"].isVoid() || id.length() != 32 || !id.containsOnly("0123456789abcdefABCDEF")) return false;
    // JUCE hashes the four normalized 32-bit words of a VST3 component class ID.
    std::uint32_t hash = 0;
    for (int i = 0; i < 32; i += 8)
        hash = hash * 31u + static_cast<std::uint32_t>(id.substring(i, i + 8).getHexValue32());
    return hash == static_cast<std::uint32_t>(description.uniqueId);
}

inline bool isRetiredPadAssignment(const juce::var& reference) {
    auto description = retiredPadDescription();
    if (reference["name"] == "Legacy Pad") description.name = "Legacy Pad";
    return matchesVst3Instrument(reference, description);
}
