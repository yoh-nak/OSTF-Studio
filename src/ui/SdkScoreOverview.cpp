#include "ui/SdkScoreOverview.h"
#include "ostf/ostfp_read_only.hpp"
#include "ostf/ostfp_deflate_zlib.hpp"
#include "ostf/ostfp_unicode15.hpp"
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

juce::String describe(const ostf::OstfScoreOverview& score) {
    juce::StringArray lines;
    auto version = "OSTF " + juce::String(score.version);
    if (score.version == "6.0.0") version += " (" + TRANS("candidate") + ")";
    lines.add(version + "  /  " + shortLabel(score.title));
    lines.add("PPQ " + juce::String(score.ppq) + "   " + TRANS("Tracks") + " " + juce::String(score.tracks.size()));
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
}

bool hasSdkPackageOverview(const juce::var& manifest) {
    return ostf::classifyOstfpVersions(manifest["packageVersion"].toString().toStdString(),
                                       manifest["score"]["version"].toString().toStdString()) != ostf::OstfpVersionFamily::unsupported;
}

SdkScoreInspection inspectSdkPackage(juce::InputStream& input) {
    // Read once. The displayed metadata and the extractable bytes come from the same verified member.
    const auto archive = [&] {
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
    return {describe(ostf::inspectOstfScoreOverview(verified.score)), verified.score.copyBytes()};
}

juce::Result saveInspectedScore(const juce::File& destination, const std::vector<std::uint8_t>& bytes) {
    if (bytes.empty()) return juce::Result::fail(TRANS("Could not write the extracted score."));
    if (!destination.hasFileExtension("ostf"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("ostf") + TRANS(" filename"));
    juce::TemporaryFile temporary(destination);
    {
        juce::FileOutputStream output(temporary.getFile());
        if (!output.openedOk() || !output.write(bytes.data(), bytes.size())) return juce::Result::fail(TRANS("Could not write the extracted score."));
        output.flush();
        if (output.getStatus().failed()) return output.getStatus();
    }
    if (!temporary.overwriteTargetFileWithTemporary()) return juce::Result::fail(TRANS("Could not replace the destination file"));
    return juce::Result::ok();
}

juce::String inspectSdkScore(const juce::MemoryBlock& bytes) {
    const auto* data = static_cast<const std::uint8_t*>(bytes.getData());
    return describe(ostf::inspectOstfScoreOverview(ostf::ByteSequence::capture({data, data + bytes.getSize()}, 4 * mib)));
}
}
