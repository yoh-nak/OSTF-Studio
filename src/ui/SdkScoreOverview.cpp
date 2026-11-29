#include "ui/SdkScoreOverview.h"
#include "inspect_ostfp_juce_stream.hpp"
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

juce::String inspectSdkPackage(juce::InputStream& input) {
    const auto inspection = ostf::examples::inspectJuceOstfpStream(input, limits);
    if (!inspection.overview) throw ostf::ByteError("SDK.UNSUPPORTED_VERSION");
    return describe(*inspection.overview);
}

juce::String inspectSdkScore(const juce::MemoryBlock& bytes) {
    const auto* data = static_cast<const std::uint8_t*>(bytes.getData());
    return describe(ostf::inspectOstfScoreOverview(ostf::ByteSequence::capture({data, data + bytes.getSize()}, 4 * mib)));
}
}
