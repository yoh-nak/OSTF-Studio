#pragma once
#include "ToolHost.h"
#include <algorithm>
#include <juce_audio_processors/juce_audio_processors.h>

namespace ostfstudio::tools {
class NativeTool : public juce::AudioProcessor {
public:
    using AudioProcessor::AudioProcessor;
    virtual unsigned capabilities() const = 0;
    virtual void attachTool(const Host*) = 0;
    virtual void attachTool(const SectionHost*) = 0;
    using ScaleCommit = std::function<bool(const char*, const char*, int)>;
    virtual void syncScale(const juce::String&, ScaleCommit) {}
    virtual std::string descriptor() const { return {}; }
    virtual juce::Result propose(const std::string&, std::string&) {
        return juce::Result::fail(TRANS("Unsupported OSTF tool contract."));
    }
};
std::unique_ptr<NativeTool> makeScaleEditor();
std::unique_ptr<NativeTool> makeSequenceGenerator();
std::unique_ptr<NativeTool> makeNoteSplit();
std::unique_ptr<NativeTool> makeGuitarVoicer();
std::unique_ptr<NativeTool> makeMotifExpander();
std::unique_ptr<NativeTool> makePracticeDrummer();
std::unique_ptr<NativeTool> makeScaleGuide();
std::unique_ptr<NativeTool> makeCagedGuide();
std::unique_ptr<NativeTool> makeChordVoicingGuide();
std::unique_ptr<NativeTool> makeTranspose();
std::unique_ptr<NativeTool> makeChordTrigger();
std::unique_ptr<NativeTool> makeRhythmGenerator();
std::unique_ptr<NativeTool> makeQuantize();
std::unique_ptr<NativeTool> makeArpeggiator();
std::unique_ptr<NativeTool> makeLegato();
std::unique_ptr<NativeTool> makeVelocityRange();
std::unique_ptr<NativeTool> makeVelocityShaper();

inline constexpr auto nativeToolFormat = "OSTF Tool";
struct NativeToolEntry {
    const char* name;
    const char* id;
    bool pitched;
    std::unique_ptr<NativeTool> (*create)();
    const char* extraCategories = "";
};
inline constexpr NativeToolEntry nativeTools[] {
    {"Note Split", "note-split", false, makeNoteSplit},
    {"Guitar Voicer", "guitar-voicer", true, makeGuitarVoicer},
    {"Motif Expander", "motif-expander", true, makeMotifExpander},
    {"Practice Drummer", "practice-drummer", false, makePracticeDrummer},
    {"Sequence Generator", "sequence-generator", true, makeSequenceGenerator},
    {"Transpose", "transpose", true, makeTranspose},
    {"Chord Trigger", "chord-trigger", true, makeChordTrigger},
    {"Rhythm Generator", "rhythm-generator", false, makeRhythmGenerator},
    {"Quantize", "quantize", false, makeQuantize},
    {"Arpeggiator", "arpeggiator", true, makeArpeggiator},
    {"Legato", "legato", true, makeLegato},
    {"Velocity Range", "velocity-range", false, makeVelocityRange},
    {"Velocity Shaper", "velocity-shaper", false, makeVelocityShaper},
    {"Scale Editor", "scale-editor", false, makeScaleEditor, "|OstfGlobal|OstfAudio|OstfVoicing"},
    {"Scale Guide", "scale-guide", true, makeScaleGuide, "|OstfLearning"},
    {"CAGED Guitar Chord Scale Guide", "caged-guide", true, makeCagedGuide, "|OstfLearning"},
    {"Chord Voicing Guide", "chord-voicing-guide", true, makeChordVoicingGuide, "|OstfLearning"},
};
inline const NativeToolEntry* findNativeTool(const juce::String& id) {
    for (const auto& entry : nativeTools)
        if (id == entry.id) return &entry;
    return nullptr;
}
inline bool isReplacedTool(const juce::PluginDescription& type) {
    return type.pluginFormatName == "VST3" && type.manufacturerName == "OSTF Studio"
        && std::any_of(std::begin(nativeTools), std::end(nativeTools), [&](const auto& entry) { return type.name == juce::String("OSTF ") + entry.name || type.name == entry.name; });
}
inline juce::PluginDescription nativeToolDescription(const NativeToolEntry& entry) {
    juce::PluginDescription type;
    type.name = type.descriptiveName = entry.name;
    type.fileOrIdentifier = entry.id;
    type.pluginFormatName = nativeToolFormat;
    type.manufacturerName = "OSTF Studio";
    type.uniqueId = type.fileOrIdentifier.hashCode();
    type.category = juce::String(entry.pitched ? "OstfTool|OstfPitched" : "OstfTool") + entry.extraCategories;
    return type;
}
}
