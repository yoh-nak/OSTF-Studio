#include "ui/SdkScoreOverview.h"
#include "ostf/ostfp_read_only.hpp"
#include "ostf/ostfp_deflate_zlib.hpp"
#include "ostf/ostfp_unicode15.hpp"
#include <map>
#if ! JUCE_WINDOWS
#include <juce_cryptography/juce_cryptography.h>

// The upstream native SHA-256 backend uses Windows CNG. Supply the same byte
// identity contract with the host's existing cryptography module elsewhere.
ostf::ArtifactIdentity ostf::ByteSequence::identify() const {
    return {byteLength(), juce::SHA256(bytes_.data(), bytes_.size()).toHexString().toStdString()};
}
#endif

namespace ostfstudio {
namespace {
constexpr std::uint64_t mib = 1024 * 1024;
constexpr ostf::OstfpReadOnlyLimits limits{64 * mib, 1024, 128 * mib, 4 * mib, 64 * mib};

juce::String shortLabel(const std::string& text) {
    return juce::String::fromUTF8(text.c_str()).replaceCharacters("\r\n\t", "   ").substring(0, 88);
}

juce::String keyLabel(const ostf::OstfKeyOverview& key) {
    if (key.label && !key.label->empty()) return shortLabel(*key.label);
    if (!key.tonic) return key.state == "atonal" ? TRANS("Atonal") : TRANS("Unspecified");
    const auto alter = int(key.tonic->alter);
    return juce::String::charToString(key.tonic->step) + juce::String::repeatedString(alter < 0 ? "b" : "#", std::abs(alter))
           + " " + shortLabel(key.mode.value_or(""));
}

juce::String describe(const ostf::OstfScoreOverview& score) {
    juce::StringArray lines;
    auto version = "OSTF " + juce::String(score.version);
    if (score.version == "6.0.0") version += " (" + TRANS("candidate") + ")";
    lines.add(version + "  /  " + shortLabel(score.title));
    lines.add("PPQ " + juce::String(score.ppq) + "   " + TRANS("Tracks") + " " + juce::String(score.tracks.size()));
    const auto& timeline = score.timeline;
    if (timeline.initialKey) lines.add(TRANS("Initial key") + "  " + keyLabel(*timeline.initialKey));
    if (!timeline.keyChanges.empty()) {
        const auto first = std::min_element(timeline.keyChanges.begin(), timeline.keyChanges.end(),
            [](const auto& a, const auto& b) { return a.atTick < b.atTick; });
        lines.add(TRANS("Key changes") + "  " + juce::String(timeline.keyChanges.size()) + "   /   "
                  + TRANS("First change") + "  " + keyLabel(first->key) + "  (" + juce::String(first->atTick) + " " + TRANS("Ticks") + ")");
    }
    if (!timeline.sections.empty()) {
        juce::StringArray names;
        for (const auto& section : timeline.sections) {
            if (names.size() == 4) { names.add(juce::String::fromUTF8("…")); break; }
            names.add(shortLabel(section.name.empty() ? section.id : section.name).substring(0, 24));
        }
        lines.add(TRANS("Sections") + "  " + juce::String(timeline.sections.size()) + "   /   " + names.joinIntoString(", "));
    }
    if (!score.timeline.tempos.empty())
        lines.add(TRANS("First tempo") + "  " + juce::String(score.timeline.tempos.front().bpm, 1) + " BPM");
    if (!score.timeline.meters.empty()) {
        const auto& meter = score.timeline.meters.front();
        lines.add(TRANS("First meter") + "  " + juce::String(int(meter.numerator)) + "/" + juce::String(int(meter.denominator)));
    }
    if (const auto duration = score.timeline.durationTicks) {
        auto length = TRANS("Score duration") + "  " + juce::String(*duration) + " " + TRANS("Ticks");
        try {
            length += "  /  " + juce::String(ostf::ostfElapsedScoreSeconds(score, 0, *duration), 3) + " s";
        } catch (const ostf::ByteError&) {
            // The declared tick length is still useful when the tempo map cannot resolve elapsed time.
        }
        lines.add(length);
    }
    lines.add({});
    constexpr std::size_t maxRows = 8;
    for (std::size_t i = 0; i < std::min(score.tracks.size(), maxRows); ++i) {
        const auto& track = score.tracks[i];
        std::size_t notes = 0;
        for (const auto& clip : track.clips) notes += clip.noteCount;
        lines.add(shortLabel(track.name.empty() ? track.id : track.name) + "   " + TRANS("Clips") + " " + juce::String(track.clipCount)
                  + "   " + TRANS("Notes") + " " + juce::String(notes));
    }
    if (score.tracks.size() > maxRows) lines.add("+ " + juce::String(score.tracks.size() - maxRows) + " " + TRANS("more tracks"));
    return lines.joinIntoString("\n");
}

SdkScoreInspection inspectScore(const ostf::ByteSequence& bytes) {
    SdkScoreInspection result;
    result.score = std::make_shared<const ostf::OstfScoreOverview>(ostf::inspectOstfScoreOverview(bytes));
    result.description = describe(*result.score);
    return result;
}
}

juce::String sdkFramePosition(const ostf::OstfScoreOverview& score, std::uint64_t tick, std::uint32_t sampleRate) {
    try {
        const auto frame = ostf::ostfElapsedSampleFrames(score, 0, tick, sampleRate);
        auto text = juce::String(frame.numerator);
        if (frame.denominator != 1) text += "/" + juce::String(frame.denominator);
        return text;
    } catch (const ostf::ByteError&) {
        return TRANS("Unavailable");
    }
}

bool hasSdkPackageOverview(const juce::var& manifest) {
    return ostf::classifyOstfpVersions(manifest["packageVersion"].toString().toStdString(),
                                       manifest["score"]["version"].toString().toStdString()) != ostf::OstfpVersionFamily::unsupported;
}

SdkScoreInspection inspectSdkPackage(juce::InputStream& input) {
    // Read once. The displayed metadata and the extractable bytes come from the same verified member.
    auto archive = [&] {
        const auto initial = input.getPosition();
        const auto length = input.getTotalLength();
        if (initial < 0 || length < 0) throw ostf::ByteError("SDK.INPUT_READ_FAILED");
        if (static_cast<std::uint64_t>(length) > limits.archiveBytes) throw ostf::ByteError("SDK.RESOURCE_LIMIT");
        ostf::ByteSequence::Bytes bytes(static_cast<size_t>(length));
        if (!input.setPosition(0)) throw ostf::ByteError("SDK.INPUT_READ_FAILED");
        try {
            for (size_t offset = 0; offset < bytes.size();) {
                const auto wanted = static_cast<int>(std::min<size_t>(65536, bytes.size() - offset));
                const auto count = input.read(bytes.data() + offset, wanted);
                if (count <= 0 || count > wanted) throw ostf::ByteError("SDK.INPUT_READ_FAILED");
                offset += static_cast<size_t>(count);
            }
        } catch (...) {
            if (!input.setPosition(initial)) throw ostf::ByteError("SDK.INPUT_READ_FAILED");
            throw;
        }
        if (!input.setPosition(initial)) throw ostf::ByteError("SDK.INPUT_READ_FAILED");
        return ostf::inspectOstfpZip(bytes, limits.archiveBytes, limits.members, limits.expandedBytes,
                                     ostf::inflateOstfpWithZlib, ostf::ostfpUnicode15PathKey);
    }();
    const auto versions = ostf::identifyOstfpDeclaredVersions(archive, limits.manifestBytes);
    if (ostf::classifyOstfpVersions(versions.packageVersion, versions.scoreVersion) == ostf::OstfpVersionFamily::unsupported)
        throw ostf::ByteError("SDK.UNSUPPORTED_VERSION");
    const auto verified = ostf::prepareOstfpReadOnlyScore(archive, limits.manifestBytes, limits.memberBytes);
    auto inspection = inspectScore(verified.score);
    inspection.embeddedScore = verified.score.copyBytes();
    const auto manifest = ostf::decodeOstfpManifestJson(archive.readMember("manifest.json", limits.manifestBytes));
    std::multimap<std::string, const ostf::OstfpResourceBinding*> bindings;
    for (const auto& binding : manifest.bindings) bindings.emplace(binding.assetId, &binding);
    std::shared_ptr<const ostf::OstfpStoredZipInspection> snapshot;
    for (const auto& asset : manifest.assets) {
        if (asset.mediaType != "audio/wav") continue;
        if (!snapshot) snapshot = std::make_shared<ostf::OstfpStoredZipInspection>(std::move(archive));
        const auto label = shortLabel(asset.path);
        const auto [begin, end] = bindings.equal_range(asset.assetId);
        if (begin == end) {
            inspection.waveAssets.push_back({label, [snapshot, id = asset.assetId] {
                return ostf::readOstfpEmbeddedAsset(*snapshot, id, limits.manifestBytes, limits.memberBytes).copyBytes();
            }});
        }
        for (auto it = begin; it != end; ++it) {
            const auto& binding = *it->second;
            const auto source = label + "  /  " + shortLabel(binding.documentPath) + "  /  " + shortLabel(binding.resourceId);
            inspection.waveAssets.push_back({source, [snapshot, binding] {
                return ostf::readOstfpDeclaredResource(*snapshot, binding.documentPath, binding.resourceKind, binding.resourceId,
                                                       limits.manifestBytes, limits.memberBytes).copyBytes();
            }});
        }
    }
    return inspection;
}

static juce::Result writeExtractedFile(const juce::File& destination, const std::vector<std::uint8_t>& bytes) {
    if (bytes.empty()) return juce::Result::fail(TRANS("Could not write the extracted file."));
    juce::TemporaryFile temporary(destination);
    {
        juce::FileOutputStream output(temporary.getFile());
        if (!output.openedOk() || !output.write(bytes.data(), bytes.size())) return juce::Result::fail(TRANS("Could not write the extracted file."));
        output.flush();
        if (output.getStatus().failed()) return output.getStatus();
    }
    if (!temporary.overwriteTargetFileWithTemporary()) return juce::Result::fail(TRANS("Could not replace the destination file"));
    return juce::Result::ok();
}

juce::Result saveInspectedScore(const juce::File& destination, const std::vector<std::uint8_t>& bytes) {
    if (!destination.hasFileExtension("ostf"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("ostf") + TRANS(" filename"));
    return writeExtractedFile(destination, bytes);
}

juce::Result saveInspectedWave(const juce::File& destination, const SdkWaveAsset& asset) {
    if (!destination.hasFileExtension("wav"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("wav") + TRANS(" filename"));
    try {
        return writeExtractedFile(destination, asset.readVerifiedBytes());
    } catch (const std::exception& e) {
        return juce::Result::fail(juce::String::fromUTF8(e.what()));
    }
}

SdkScoreInspection inspectSdkScore(const juce::MemoryBlock& bytes) {
    const auto* data = static_cast<const std::uint8_t*>(bytes.getData());
    return inspectScore(ostf::ByteSequence::capture({data, data + bytes.getSize()}, 4 * mib));
}
}
