#pragma once
#include "plugins/tools/NativeTool.h"
#include "plugins/tools/project-generator/Draft.h"

namespace ostfstudio::projectgenerator {
inline juce::File generatorModuleFile() {
    using F = juce::File;
#if JUCE_WINDOWS
    constexpr auto name = "New Project Generator.dll";
#else
    constexpr auto name = "New Project Generator.so";
#endif
    auto applicationDirectory = F::getSpecialLocation(F::currentExecutableFile).getParentDirectory();
#if JUCE_MAC
    applicationDirectory = applicationDirectory.getParentDirectory().getParentDirectory().getParentDirectory();
#endif
    const auto local = applicationDirectory.getChildFile("Tools").getChildFile(packagePath).getChildFile(name);
#if JUCE_MAC
    const auto installed = F("/Library/Application Support/OSTF/Tools").getChildFile(packagePath).getChildFile(name);
    if (!local.existsAsFile()) return installed;
#endif
    return local;
}

inline juce::PluginDescription generatorDescription() {
    return tools::nativeToolDescription({"New Project Generator", toolId, false, nullptr, "|OstfGlobal|OstfProject"});
}

inline bool isProjectGenerator(const juce::PluginDescription& description) {
    return description.pluginFormatName == tools::nativeToolFormat && description.fileOrIdentifier == toolId;
}
}
