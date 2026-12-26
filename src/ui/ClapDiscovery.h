#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../../third_party/clap/include/clap/entry.h"
#include "../../third_party/clap/include/clap/factory/plugin-factory.h"

#if JUCE_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif

namespace ostfstudio {

// Discovery runs in the scanner process. Instances are unavailable until a
// playback adapter can supply CLAP's lifecycle, events and state callbacks.
class ClapDiscoveryFormat final : public juce::AudioPluginFormat {
public:
    juce::String getName() const override { return "CLAP"; }
    bool canScanForPlugins() const override { return true; }
    bool isTrivialToScan() const override { return false; }
    bool requiresUnblockedMessageThreadDuringCreation(const juce::PluginDescription&) const override { return false; }

    bool fileMightContainThisPluginType(const juce::String& identifier) override {
        const juce::File file(identifier);
#if JUCE_MAC
        return file.hasFileExtension("clap") && file.isDirectory();
#else
        return file.hasFileExtension("clap") && file.existsAsFile();
#endif
    }

    juce::String getNameOfPluginFromIdentifier(const juce::String& identifier) override {
        return juce::File(identifier).getFileName();
    }

    bool doesPluginStillExist(const juce::PluginDescription& description) override {
        return fileMightContainThisPluginType(description.fileOrIdentifier);
    }

    bool pluginNeedsRescanning(const juce::PluginDescription& description) override {
        return juce::File(description.fileOrIdentifier).getLastModificationTime() != description.lastFileModTime;
    }

    juce::FileSearchPath getDefaultLocationsToSearch() override {
        juce::FileSearchPath locations;
#if JUCE_WINDOWS
        for (const auto* variable : {"CommonProgramFiles", "LOCALAPPDATA"}) {
            const auto directory = juce::SystemStats::getEnvironmentVariable(variable, {});
            if (directory.isNotEmpty()) {
                const auto root = juce::File(directory);
                locations.add(root.getChildFile(juce::String(variable) == "LOCALAPPDATA" ? "Programs/Common/CLAP" : "CLAP"));
            }
        }
#elif JUCE_MAC
        locations.add(juce::File("/Library/Audio/Plug-Ins/CLAP"));
        locations.add(juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                          .getChildFile("Library/Audio/Plug-Ins/CLAP"));
#endif
        const juce::FileSearchPath configured(juce::SystemStats::getEnvironmentVariable("CLAP_PATH", {}));
        locations.addPath(configured);
        locations.removeRedundantPaths();
        return locations;
    }

    juce::StringArray searchPathsForPlugins(const juce::FileSearchPath& locations, bool recursive, bool) override {
        juce::StringArray matches;
        for (int i = 0; i < locations.getNumPaths(); ++i)
            collect(locations[i], matches, recursive);
        return matches;
    }

    void findAllTypesForFile(juce::OwnedArray<juce::PluginDescription>& results, const juce::String& identifier) override {
        if (!fileMightContainThisPluginType(identifier)) return;
        const juce::File file(identifier);
        juce::DynamicLibrary module;
        if (!module.open(executable(file))) return;
        const auto* entry = static_cast<const clap_plugin_entry_t*>(module.getFunction("clap_entry"));
        if (!entry || !clap_version_is_compatible(entry->clap_version)
            || !entry->init || !entry->deinit || !entry->get_factory || !entry->init(identifier.toRawUTF8())) return;
        const juce::ScopeGuard release{[entry] { entry->deinit(); }};
        const auto* factory = static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
        if (!factory || !factory->get_plugin_count || !factory->get_plugin_descriptor) return;
        const auto count = factory->get_plugin_count(factory);
        for (uint32_t index = 0; index < count; ++index) {
            const auto* descriptor = factory->get_plugin_descriptor(factory, index);
            if (!descriptor || !clap_version_is_compatible(descriptor->clap_version)
                || !descriptor->id || !*descriptor->id || !descriptor->name || !*descriptor->name) continue;
            const auto id = juce::String::fromUTF8(descriptor->id);
            auto info = std::make_unique<juce::PluginDescription>();
            info->name = juce::String::fromUTF8(descriptor->name);
            info->descriptiveName = info->name;
            info->manufacturerName = juce::String::fromUTF8(descriptor->vendor);
            info->version = juce::String::fromUTF8(descriptor->version);
            info->pluginFormatName = getName();
            info->fileOrIdentifier = identifier;
            info->uniqueId = id.hashCode();
            info->lastFileModTime = file.getLastModificationTime();
            info->lastInfoUpdateTime = juce::Time::getCurrentTime();
            info->hasSharedContainer = count > 1;
            if (descriptor->features)
                for (auto feature = descriptor->features; *feature; ++feature)
                    if (juce::String::fromUTF8(*feature) == CLAP_PLUGIN_FEATURE_INSTRUMENT) info->isInstrument = true;
            info->category = info->isInstrument ? "Instrument" : "Effect";
            results.add(info.release());
        }
    }

private:
    void createPluginInstance(const juce::PluginDescription&, double, int, PluginCreationCallback callback) override {
        callback(nullptr, TRANS("CLAP playback is unavailable in this build."));
    }

    void collect(const juce::File& folder, juce::StringArray& matches, bool recursive) {
        for (const auto& item : juce::RangedDirectoryIterator(folder, false, "*", juce::File::findFilesAndDirectories)) {
            const auto& file = item.getFile();
            if (fileMightContainThisPluginType(file.getFullPathName()))
                matches.addIfNotAlreadyThere(file.getFullPathName());
            else if (recursive && file.isDirectory() && !file.isSymbolicLink())
                collect(file, matches, true);
        }
    }

    static juce::String executable(const juce::File& file) {
#if JUCE_MAC
        const auto path = file.getFullPathName();
        const auto url = CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault,
            reinterpret_cast<const UInt8*>(path.toRawUTF8()), path.getNumBytesAsUTF8(), true);
        if (!url) return {};
        const juce::ScopeGuard releaseUrl{[url] { CFRelease(url); }};
        const auto bundle = CFBundleCreate(kCFAllocatorDefault, url);
        if (!bundle) return {};
        const juce::ScopeGuard releaseBundle{[bundle] { CFRelease(bundle); }};
        const auto binary = CFBundleCopyExecutableURL(bundle);
        if (!binary) return {};
        const juce::ScopeGuard releaseBinary{[binary] { CFRelease(binary); }};
        UInt8 bytes[4096]{};
        if (!CFURLGetFileSystemRepresentation(binary, true, bytes, sizeof(bytes))) return {};
        return juce::String::fromUTF8(reinterpret_cast<const char*>(bytes));
#else
        return file.getFullPathName();
#endif
    }
};

} // namespace ostfstudio
