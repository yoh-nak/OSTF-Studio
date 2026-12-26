#include "ui/SdkScoreOverview.h"
#include "ui/SdkExchange.h"
#include "ui/SdkLite.h"
#include "ui/SdkProjectHistory.h"
#include "ui/SdkPerformanceTools.h"
#include "ui/OstfpPreview.h"
#include "ToolSdkData.h"
#include "WriterSdkData.h"
#include "ui/AnalysisService.h"
#include "ui/SdkJavascriptText.h"
#include <juce_javascript/juce_javascript.h>
#include "ostf/ostfp_read_only.hpp"
#include "ostf/ostfp_deflate_zlib.hpp"
#include "ostf/ostfp_unicode15.hpp"
#include <map>
#include <bit>
#include <cmath>
#include <juce_audio_formats/juce_audio_formats.h>
#include <filesystem>
#include <span>
#include <juce_cryptography/juce_cryptography.h>

#if ! JUCE_WINDOWS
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

juce::String spelled(ostf::OstfSpelledPitchClass p) {
    return juce::String::charToString(p.step) + juce::String::repeatedString(p.alter < 0 ? "b" : "#", std::abs(int(p.alter)));
}

juce::String pitches(const std::vector<std::uint8_t>& values) {
    juce::StringArray result;
    for (auto value : values) result.add(juce::String(int(value)));
    return result.joinIntoString(" ");
}

// Bound the text handed to JUCE without limiting the underlying score or edit targets.
class DetailPage {
public:
    void add(juce::String line) {
        if (lines.size() < 256) lines.add(line.substring(0, 1024));
        else ++omitted;
    }
    void finish(SdkScoreInspection& result, const juce::String& title) {
        if (lines.isEmpty()) return;
        if (omitted) lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
        result.details.push_back({title, lines.joinIntoString("\n")});
    }
private:
    juce::StringArray lines;
    int omitted = 0;
};

void describeMusicalContext(SdkScoreInspection& result) {
    const auto& score = *result.score;
    DetailPage harmony, directions, voices, plans;
    if (score.songScale) {
        const auto& scale = *score.songScale;
        harmony.add(TRANS("Song scale") + "  " + shortLabel(scale.label.value_or(scale.id)) + "   "
                    + spelled(scale.tonic) + "  [" + pitches(scale.intervals) + "]");
    }
    const auto addSpans = [&](const auto& spans, const juce::String& kind) {
        for (const auto& span : spans) {
            auto line = kind + "  " + shortLabel(span.label.value_or(span.id)) + "   [" + juce::String(span.startTick)
                + ", " + juce::String(span.startTick + span.durationTicks) + ") " + TRANS("Ticks");
            if (span.root) line += "   " + spelled(*span.root);
            if (span.bass) line += "/" + spelled(*span.bass);
            if (span.tonic) line += "   " + spelled(*span.tonic);
            if (!span.intervals.empty()) line += "   [" + pitches(span.intervals) + "]";
            if (span.voicing) line += "   MIDI " + pitches(span.voicing->pitches);
            for (const auto& target : span.targets) {
                if (line.length() > 1000) { line += " ..."; break; }
                line += "   " + shortLabel(target.type) + "/" + shortLabel(target.id);
            }
            harmony.add(line);
        }
    };
    addSpans(score.chords, TRANS("Chord"));
    addSpans(score.scales, TRANS("Scale"));
    harmony.finish(result, TRANS("Harmony"));
    for (const auto& track : score.tracks) {
        if (track.directions.empty()) continue;
        directions.add(shortLabel(track.name.empty() ? track.id : track.name));
        for (const auto& d : track.directions) {
            auto line = "    " + juce::String(d.startTick);
            if (d.durationTicks) line += " + " + juce::String(*d.durationTicks);
            line += "   " + shortLabel(d.type);
            if (d.label) line += "   " + shortLabel(*d.label);
            if (d.playingRole) line += "   " + shortLabel(*d.playingRole);
            if (d.pitchRange) line += "   MIDI " + juce::String(int(d.pitchRange->lowPitch)) + " - "
                + juce::String(int(d.pitchRange->highPitch)) + "   " + shortLabel(d.pitchRange->constraint);
            if (d.improvisation) {
                line += "   " + shortLabel(d.improvisation->sourceType) + " / " + shortLabel(d.improvisation->adherence);
                if (d.improvisation->explicitTonic) line += "   " + spelled(*d.improvisation->explicitTonic)
                    + " [" + pitches(d.improvisation->explicitIntervals) + "]";
                for (const auto& id : d.improvisation->scaleIds) {
                    if (line.length() > 1000) break;
                    line += "   " + shortLabel(id);
                }
            }
            if (d.phrasing) for (const auto* text : {&d.phrasing->development, &d.phrasing->contour, &d.phrasing->energyShape})
                if (*text) line += "   " + shortLabel(**text);
            if (d.vocalFreedom) line += "   " + shortLabel(d.vocalFreedom->voiceId) + " / "
                + shortLabel(d.vocalFreedom->textPolicy) + " / " + shortLabel(d.vocalFreedom->melodyPolicy);
            if (d.vendor) line += "   " + shortLabel(d.vendor->namespaceId) + "/" + shortLabel(d.vendor->name);
            directions.add(line);
        }
    }
    directions.finish(result, TRANS("Performance directions"));
    if (score.primaryMelodyTrackId) voices.add(TRANS("Primary melody") + "   " + shortLabel(*score.primaryMelodyTrackId));
    if (score.primaryLyricDocumentId) voices.add(TRANS("Primary lyrics") + "   " + shortLabel(*score.primaryLyricDocumentId));
    for (const auto& track : score.specialTracks) {
        auto line = shortLabel(track.name.empty() ? track.id : track.name) + "   " + shortLabel(track.kind);
        for (const auto* id : {&track.documentId, &track.voiceId, &track.trackId}) if (*id) line += "   " + shortLabel(**id);
        for (const auto* ids : {&track.memberTrackIds, &track.voiceIds}) for (const auto& id : *ids) {
            if (line.length() > 1000) break;
            line += "   " + shortLabel(id);
        }
        voices.add(line);
    }
    voices.finish(result, TRANS("Melody and lyrics"));
    for (const auto& plan : score.performancePlans) {
        plans.add(shortLabel(plan.id) + "   " + shortLabel(plan.defaultRealization));
        for (const auto& visit : plan.visits) {
            plans.add("    " + shortLabel(visit.id));
            for (const auto& segment : visit.segments) plans.add("        " + TRANS("Source ticks") + " " + juce::String(segment.sourceStartTick)
                + "   /   " + TRANS("Performance tick") + " " + juce::String(segment.performanceStartTick)
                + "   /   " + TRANS("Duration") + " " + juce::String(segment.durationTicks));
            for (const auto& part : visit.parts) plans.add("        " + shortLabel(part.trackId) + "   " + shortLabel(part.realization)
                + (part.role ? "   " + shortLabel(*part.role) : juce::String{}));
        }
    }
    plans.finish(result, TRANS("Performance plans"));
}

juce::String describe(const ostf::OstfScoreOverview& score, const ostf::ByteSequence& original) {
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
            const auto seconds = ostf::ostfElapsedSourceSampleFrames(original, 0, *duration, 1);
            length += "  /  " + juce::String(double(seconds.numerator) / double(seconds.denominator), 3) + " s";
        } catch (const ostf::ByteError&) {
            // Preserve the overview for older scores and fractions outside the exact clock's range.
            try {
                length += "  /  " + juce::String(ostf::ostfElapsedScoreSeconds(score, 0, *duration), 3) + " s";
            } catch (const ostf::ByteError&) {}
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

SdkScoreInspection inspectScore(const ostf::ByteSequence& bytes, bool packaged = false) {
    SdkScoreInspection result;
    result.score = std::make_shared<const ostf::OstfScoreOverview>(ostf::inspectOstfScoreOverview(bytes));
    result.description = describe(*result.score, bytes);
    describeMusicalContext(result);
    result.scoreBytes = bytes.copyBytes();
    // Project the additional fields on the same worker that reads the score.
    const auto data = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(result.scoreBytes.data()),
                                                               int(result.scoreBytes.size())));
    auto harmony = std::make_unique<juce::DynamicObject>();
    harmony->setProperty("ppq", static_cast<juce::int64>(result.score->ppq));
    // Public Scale Editor requests carry complete authored events, including fields outside the native projection.
    harmony->setProperty("harmony", data["harmony"]);
    result.harmonyContext = juce::var(harmony.release());
    result.takeGroups = data["takeGroups"];
    result.voices = data["lyrics"]["voices"];
    if (result.score->version == "5.4.0") {
        if (const auto* sources = data["interchange"]["sources"].getArray()) {
            for (const auto& source : *sources) {
                const auto id = source["id"].toString();
                const auto media = source["mediaType"].toString();
                const auto hash = source["sha256"].toString();
                if (!source["originalPreserved"].isBool() || !bool(source["originalPreserved"])
                    || !source["id"].isString() || id.isEmpty() || hash.length() != 64) continue;
                // Never use the filename or URI from the score as an output path.
                const auto extension = (media == "application/xml" || media == "text/xml") ? "xml"
                    : media == "application/vnd.recordare.musicxml+xml" ? "musicxml"
                    : media == "application/vnd.recordare.musicxml" ? "mxl"
                    : media == "application/pdf" ? "pdf"
                    : (media == "audio/midi" || media == "audio/x-midi") ? "mid" : media == "audio/wav" ? "wav" : "bin";
                result.originals.push_back({id, media, hash, extension});
            }
        }
    }
    if (const auto* resources = data["resources"].getArray())
        for (const auto& resource : *resources)
            if (resource["id"].isString() && resource["id"].toString().isNotEmpty())
                result.resourceIds.add(resource["id"].toString());
    if (const auto* resources = data["resources"].getArray()) result.scoreHasNoResources = resources->isEmpty();
    // The SDK reference alignment operates on an independent standalone Core score.
    if (!packaged && result.score->version == "6.0.0" && result.scoreHasNoResources && result.scoreBytes.size() <= 1000000) {
        juce::StringArray groupedTracks;
        if (const auto* groups = result.takeGroups.getArray())
            for (const auto& group : *groups) groupedTracks.addIfNotAlreadyThere(group["trackId"].toString());
        if (const auto* tracks = data["tracks"].getArray())
            for (const auto& track : *tracks) {
                const auto trackId = track["id"].toString();
                const auto enabled = track["enabled"];
                if (track["trackType"].toString() != "melodic" || (enabled.isBool() && !bool(enabled))
                    || groupedTracks.contains(trackId)) continue;
                if (const auto* clips = track["clips"].getArray())
                    for (const auto& clip : *clips) {
                        const auto clipEnabled = clip["enabled"];
                        if (clip["notes"].isArray() && clip["notes"].size() == 0 && (!clipEnabled.isBool() || bool(clipEnabled)))
                            result.audioNoteTargets.push_back({trackId, clip["id"].toString(), juce::int64(clip["start"])});
                    }
            }
    }
    result.subtitle = data["song"]["subtitle"].toString();
    if (packaged && result.score->version == "5.4.0") {
        if (const auto* sources = data["interchange"]["sources"].getArray()) {
            for (const auto& row : *sources) {
                if (row["originalPreserved"].isBool() && bool(row["originalPreserved"]) && row["id"].isString())
                    result.interchangeOriginals.push_back({row["id"].toString(), row["mediaType"].toString()});
            }
        }
    }
    if (result.score->version == "5.4.0")
        for (const auto* field : { "subtitle", "description", "languages" })
            if (data["song"].hasProperty(field)) result.liteSongFields.add(field);
    return result;
}
}

juce::String sdkEffectiveScale(const ostf::OstfScoreOverview& score, std::uint64_t tick) {
    if (const auto key = ostf::ostfEffectiveKeyScale(score, tick))
        return spelled(key->tonic) + "   [" + pitches(key->intervals) + "]";
    return {};
}

bool isSdkCandidateScore(const SdkScoreInspection& inspection) {
    return inspection.score && inspection.score->version == "6.0.0";
}

juce::String sdkScoreTitle(const SdkScoreInspection& inspection) {
    if (!inspection.score) return {};
    const auto& title = inspection.score->title;
    if (title.find('\0') == std::string::npos) return juce::String::fromUTF8(title.c_str());
    std::string display;
    for (const char c : title) {
        if (c == '\0') display += "\xe2\x90\x80"; // Visible U+2400 for a JSON-escaped NUL in a text field.
        else display += c;
    }
    return juce::String::fromUTF8(display.c_str());
}

static juce::String framePositionLabel(const ostf::OstfSampleFrameFraction& frame) {
    auto text = juce::String(frame.numerator);
    if (frame.denominator != 1) text += "/" + juce::String(frame.denominator);
    return text;
}

juce::String sdkFramePosition(const ostf::OstfScoreOverview& score, std::uint64_t tick, std::uint32_t sampleRate) {
    try {
        return framePositionLabel(ostf::ostfElapsedSampleFrames(score, 0, tick, sampleRate));
    } catch (const ostf::ByteError&) {
        return TRANS("Unavailable");
    }
}

juce::String sdkExactFrameRange(const SdkScoreInspection& inspection, std::uint64_t start, std::uint64_t end, std::uint32_t sampleRate) {
    try {
        const auto bytes = ostf::ByteSequence::capture(inspection.scoreBytes, 4 * mib);
        const auto first = ostf::ostfElapsedSourceSampleFrames(bytes, 0, start, sampleRate);
        const auto last = ostf::ostfElapsedSourceSampleFrames(bytes, 0, end, sampleRate);
        return framePositionLabel(first) + " - " + framePositionLabel(last);
    } catch (const ostf::ByteError&) {
        return {};
    }
}

bool hasSdkPackageOverview(const juce::var& manifest) {
    return ostf::classifyOstfpVersions(manifest["packageVersion"].toString().toStdString(),
                                       manifest["score"]["version"].toString().toStdString()) != ostf::OstfpVersionFamily::unsupported;
}

SdkScoreInspection inspectSdkPackage(juce::InputStream& input,
                                    std::shared_ptr<const ostf::OstfpStoredZipInspection>* rejected) {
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
    const auto family = ostf::classifyOstfpVersions(versions.packageVersion, versions.scoreVersion);
    if (family == ostf::OstfpVersionFamily::unsupported)
        throw ostf::ByteError("SDK.UNSUPPORTED_VERSION");
    const auto verified = [&] {
        try {
            return ostf::prepareOstfpReadOnlyScore(archive, limits.manifestBytes, limits.memberBytes);
        } catch (const ostf::ByteError& error) {
            if (rejected && family == ostf::OstfpVersionFamily::candidate60
                && std::string_view(error.code()) == "SDK.INVALID_MANIFEST")
                *rejected = std::make_shared<const ostf::OstfpStoredZipInspection>(std::move(archive));
            throw;
        }
    }();
    auto inspection = inspectScore(verified.score, true);
    const auto manifestBytes = archive.readMember("manifest.json", limits.manifestBytes);
    const auto manifest = ostf::decodeOstfpManifestJson(manifestBytes);
    const auto manifestText = manifestBytes.copyBytes();
    const auto manifestJson = juce::JSON::parse(juce::String::fromUTF8(
        reinterpret_cast<const char*>(manifestText.data()), static_cast<int>(manifestText.size())));
    const auto* manifestObject = manifestJson.getDynamicObject();
    if (manifestObject != nullptr && manifestObject->hasProperty("externalAssets")) {
        const auto externalAssets = manifestJson["externalAssets"];
        inspection.hasExternalAssets = externalAssets.size() > 0;
        if (!externalAssets.isArray() || externalAssets.size() > 0) {
            DetailPage external;
            try {
                const auto readiness = ostf::preflightOstfpExternalAssets(archive, {},
                    limits.manifestBytes, limits.memberBytes, 0);
                for (const auto& finding : readiness.findings)
                    external.add(TRANS("Required asset not supplied") + "   " + shortLabel(finding.targetId)
                                 + "   " + shortLabel(finding.code) + "   " + shortLabel(finding.pointer));
                for (const auto& id : readiness.unresolvedOptionalAssetIds)
                    external.add(TRANS("Optional asset not supplied") + "   " + shortLabel(id));
                if (const auto* rows = externalAssets.getArray(); rows != nullptr && rows->size() <= 4096)
                    for (const auto& row : *rows)
                        inspection.externalAssets.push_back({row["id"].toString(), row["purpose"].toString(), row["sha256"].toString()});
            } catch (const ostf::ByteError& error) {
                external.add(TRANS("Could not check external assets.") + "   " + juce::String(error.what()));
            }
            external.finish(inspection, TRANS("External asset readiness"));
        }
    }
    inspection.scoreUsesPackageAssets = std::any_of(manifest.bindings.begin(), manifest.bindings.end(),
        [&](const auto& binding) { return binding.documentPath == manifest.score.path; });
    if (verified.family == ostf::OstfpVersionFamily::candidate60 &&
        std::any_of(manifest.documents.begin(), manifest.documents.end(), [](const auto& doc) { return doc.role == "distributedSession"; })) {
        juce::String anchor;
        try {
            if (const auto route = ostf::inspectCandidatePreparedSessionRoute(archive, limits.manifestBytes, limits.memberBytes)) {
                inspection.preparedVisit = SdkScoreInspection::PreparedVisit{juce::String(route->plan.id),
                    juce::String(route->plan.visits.at(route->anchorIndex).id)};
                anchor = TRANS("Performance plan") + "   " + shortLabel(route->plan.id) + "\n" + TRANS("Starting visit")
                    + "   " + shortLabel(route->plan.visits.at(route->anchorIndex).id);
            }
        } catch (const ostf::ByteError& error) {
            anchor = TRANS("Could not verify the session route.") + "   " + juce::String(error.what());
        }
        if (anchor.isNotEmpty()) inspection.details.push_back({TRANS("Prepared session"), anchor});
    }
    for (const auto& document : manifest.documents)
        inspection.companions.push_back({juce::String(document.role), juce::String(document.path)});
    std::multimap<std::string, const ostf::OstfpResourceBinding*> bindings;
    for (const auto& binding : manifest.bindings) bindings.emplace(binding.assetId, &binding);
    const auto snapshot = std::make_shared<const ostf::OstfpStoredZipInspection>(std::move(archive));
    inspection.package = snapshot;
    for (const auto& asset : manifest.assets) {
        if (asset.mediaType != "audio/wav") continue;
        const auto label = shortLabel(asset.path);
        const auto [begin, end] = bindings.equal_range(asset.assetId);
        if (begin == end) {
            inspection.waveAssets.push_back({label, [snapshot, id = asset.assetId] {
                return ostf::readOstfpEmbeddedAsset(*snapshot, id, limits.manifestBytes, limits.memberBytes).copyBytes();
            }});
        }
        for (auto it = begin; it != end; ++it) {
            const auto& binding = *it->second;
            if (verified.family == ostf::OstfpVersionFamily::candidate60 && asset.purpose == "audioSource"
                && binding.resourceKind == "productionAsset"
                && std::any_of(manifest.documents.begin(), manifest.documents.end(), [&](const auto& doc) {
                    return doc.role == "productionSession" && doc.path == binding.documentPath;
                }))
                inspection.productionPcmIds.addIfNotAlreadyThere(juce::String(binding.resourceId));
            const auto source = label + "  /  " + shortLabel(binding.documentPath) + "  /  " + shortLabel(binding.resourceId);
            inspection.waveAssets.push_back({source, [snapshot, binding] {
                return ostf::readOstfpDeclaredResource(*snapshot, binding.documentPath, binding.resourceKind, binding.resourceId,
                                                       limits.manifestBytes, limits.memberBytes).copyBytes();
            }});
        }
    }
    return inspection;
}

static juce::Result writeExtractedFile(const juce::File& destination, std::span<const std::uint8_t> bytes, bool allowEmpty = false) {
    if (bytes.empty() && !allowEmpty) return juce::Result::fail(TRANS("Could not write the extracted file."));
    juce::TemporaryFile temporary(destination);
    {
        juce::FileOutputStream output(temporary.getFile());
        if (!output.openedOk() || (!bytes.empty() && !output.write(bytes.data(), bytes.size()))) return juce::Result::fail(TRANS("Could not write the extracted file."));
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

bool canCopySdkClip(const ostf::OstfScoreOverview& score, size_t track, size_t clip) {
    if (track >= score.tracks.size() || clip >= score.tracks[track].clips.size()) return false;
    const auto& notes = score.tracks[track].clips[clip].notes;
    return !notes.empty() && std::all_of(notes.begin(), notes.end(), [](const auto& n) {
        return n.pitch.has_value() && !n.soundSlotId.has_value();
    });
}

juce::Result checkSdkCopyDestination(const juce::File& destination, const juce::File& sourceFile) {
    if (destination == sourceFile) return juce::Result::fail(TRANS("Choose a different file from the open project."));
    if (destination.exists() && sourceFile.exists()) {
        std::error_code ec;
        if (std::filesystem::equivalent(std::filesystem::u8path(destination.getFullPathName().toRawUTF8()),
                                        std::filesystem::u8path(sourceFile.getFullPathName().toRawUTF8()), ec) || ec)
            return juce::Result::fail(TRANS("Choose a different file from the open project."));
    }
    return juce::Result::ok();
}

juce::Result saveRetitledScore(const juce::File& destination, const juce::File& sourceFile,
                              const SdkScoreInspection& inspected, const juce::String& title) {
    if (auto status = checkSdkCopyDestination(destination, sourceFile); status.failed()) return status;
    if (!inspected.score || inspected.scoreBytes.empty()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (inspected.scoreBytes.size() > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const auto& bytes = inspected.scoreBytes;
    auto source = juce::String::fromUTF8(reinterpret_cast<const char*>(bytes.data()), static_cast<int>(bytes.size()));
    if (source.getNumBytesAsUTF8() != bytes.size() || std::memcmp(source.toRawUTF8(), bytes.data(), bytes.size()) != 0)
        return juce::Result::fail("SDK.INVALID_JSON");
    // The input is the immutable snapshot retained by File > Open. Only the original title
    // token is replaced, preserving unrelated number spellings, whitespace and references.
    static constexpr auto bridge = R"js(
function editScoreTitle(text, version, title, budget, keepTitle) {
    if (version !== "5.4.0" && version !== "6.0.0") throw Error("SDK.UNSUPPORTED_FORMAT");
    try {
        requireCoreTitle(title);
        const bytes = new TextEncoder().encode(text);
        const original = ByteSequence.capture(bytes, budget);
        const core = inspectCoreVersion(original, parseJson(bytes), version);
        const edited = titleEditedBytes(core, keepTitle ? core.title : title, budget);
        if (edited === original) return text;
        if (version === "6.0.0") requireCandidateMetadataExtensionReview(bytes);
        const result = edited.copyBytes();
        validateCoreVocalReferences(result, budget);
        return new TextDecoder().decode(result);
    } catch (err) { throw Error(err.diagnostic ? err.diagnostic.code + " / " + err.message : String(err)); }
}
)js";
    juce::JavascriptEngine engine;
    auto result = engine.execute(juce::String::fromUTF8(ToolSdkData::scoremetadata_js, ToolSdkData::scoremetadata_jsSize) + sdkJavascriptText + bridge);
    if (result.failed()) return result;
    const juce::var args[]{source, juce::String(inspected.score->version), title, static_cast<juce::int64>(4 * mib),
                           title == sdkScoreTitle(inspected)};
    const auto edited = engine.callFunction("editScoreTitle", {juce::var{}, args, 5}, &result);
    if (result.failed()) return result;
    if (!edited.isString()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    const auto text = edited.toString();
    const auto* begin = reinterpret_cast<const std::uint8_t*>(text.toRawUTF8());
    return saveInspectedScore(destination, {begin, begin + text.getNumBytesAsUTF8()});
}

struct SdkDspInputs { juce::MemoryBlock main, detector; };

static juce::Result runSdkWorker(std::span<const std::uint8_t> bytes, const juce::File& python,
        const juce::var& request, AnalysisWorkspace& workspace, const juce::Array<juce::File>& messages = {},
        int projectAttachments = 0, const SdkDspInputs* renderInput = nullptr) {
    const auto needPython = TRANS("Select Python 3.11 or later in Settings > SDK writer Python.");
    if (!python.existsAsFile()) return juce::Result::fail(needPython);
    const auto& dir = workspace.dir;
    if (auto result = dir.createDirectory(); result.failed()) return result;
#if ! JUCE_WINDOWS
    std::error_code ec;
    std::filesystem::permissions(std::filesystem::u8path(dir.getFullPathName().toRawUTF8()),
        std::filesystem::perms::owner_all, std::filesystem::perm_options::replace, ec);
    if (ec) return juce::Result::fail(TRANS("Could not prepare the SDK writer."));
#endif
    const auto input = dir.getChildFile("input");
    if (renderInput) {
        const auto& [main, detector] = *renderInput;
        if (!dir.getChildFile("render-input").replaceWithData(main.getData(), main.getSize())
            || (!detector.isEmpty() && !dir.getChildFile("render-detector").replaceWithData(detector.getData(), detector.getSize())))
            return juce::Result::fail("SDK.INPUT_READ_FAILED");
    }
    if (messages.size() > 256) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const bool pcmEvidence = request["operation"].toString() == "pcm-evidence";
    const auto operation = request["operation"].toString();
    const bool externalAsset = operation == "check-external-asset" || operation == "package-readiness"
        || operation == "extract-reviewed-fallback" || operation == "assess-native-restore";
    const int metadataCount = bool(request["audit"]) ? 2 : 1;
    juce::int64 total = 0;
    for (int i = 0; i < messages.size(); ++i) {
        juce::FileInputStream stream(messages.getReference(i));
        const auto size = stream.getTotalLength();
        if (!stream.openedOk() || size < 0 || (size == 0 && !externalAsset)) return juce::Result::fail("SDK.INPUT_READ_FAILED");
        const auto limit = (pcmEvidence && i >= metadataCount ? 16 : externalAsset || i < projectAttachments ? 64 : 2) * mib;
        if (size > limit || (total += size) > (pcmEvidence ? 64 + 2 * metadataCount : 128) * mib)
            return juce::Result::fail("SDK.RESOURCE_LIMIT");
        juce::FileOutputStream staged(dir.getChildFile("message-" + juce::String(i)));
        if (!staged.openedOk() || staged.writeFromInputStream(stream, size) != size || !stream.isExhausted())
            return juce::Result::fail("SDK.INPUT_READ_FAILED");
        staged.flush();
        if (staged.getStatus().failed()) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    }
    const auto script = dir.getChildFile("writer.py");
    if (!input.replaceWithData(bytes.data(), bytes.size())
        || !dir.getChildFile("sdk.zip").replaceWithData(WriterSdkData::writersdk_zip, WriterSdkData::writersdk_zipSize)
        || !script.replaceWithData(WriterSdkData::sdk_writer_py, WriterSdkData::sdk_writer_pySize))
        return juce::Result::fail(TRANS("Could not prepare the SDK writer."));
    if (!dir.getChildFile("request.json").replaceWithText(juce::JSON::toString(request)))
        return juce::Result::fail(TRANS("Could not prepare the SDK writer."));
    juce::ChildProcess worker;
    if (!worker.start({python.getFullPathName(), "-I", "-S", "-X", "utf8", script.getFullPathName()}))
        return juce::Result::fail(needPython);
    if (!worker.waitForProcessToFinish(120000)) {
        worker.kill();
        worker.waitForProcessToFinish(2000);
        return juce::Result::fail(TRANS("The SDK writer timed out."));
    }
    const auto diagnostic = worker.readAllProcessOutput().trim().substring(0, 750);
    if (worker.getExitCode() != 0) return juce::Result::fail(diagnostic.isEmpty() ? needPython : diagnostic);
    return juce::Result::ok();
}

static juce::Result runSdkWorker(const SdkScoreInspection& inspected, const juce::File& python,
        bool packaged, const juce::var& request, AnalysisWorkspace& workspace) {
    if (packaged) return runSdkWorker(inspected.package->original.copyBytes(), python, request, workspace);
    return runSdkWorker(inspected.scoreBytes, python, request, workspace);
}

juce::Result discoverSdkProvider(const juce::File& python, const juce::String& endpoint,
        const juce::Array<juce::File>& savedMessages, SdkProviderCatalogue& result) {
    if (savedMessages.size() != (endpoint.isEmpty() ? 2 : 0)) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    auto command = std::make_unique<juce::DynamicObject>();
    command->setProperty("operation", "discover-provider");
    command->setProperty("endpoint", endpoint);
    AnalysisWorkspace workspace;
    if (auto run = runSdkWorker({}, python, juce::var(command.release()), workspace, savedMessages); run.failed()) return run;
    SdkProviderCatalogue catalogue;
    catalogue.report = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    if (!catalogue.report["capabilities"].isArray()
        || !workspace.dir.getChildFile("query").loadFileAsData(catalogue.query)
        || !workspace.dir.getChildFile("reply").loadFileAsData(catalogue.reply))
        return juce::Result::fail("SDK.INPUT_READ_FAILED");
    result = std::move(catalogue);
    return juce::Result::ok();
}

juce::Result compareSdkProviderOffer(const juce::File& python, const SdkProviderCatalogue& catalogue,
        const juce::File& project, const juce::File& submit, const juce::String& member, juce::var& result) {
    if (member.isEmpty() || catalogue.query.isEmpty() || catalogue.reply.isEmpty()) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    if (catalogue.query.getSize() > 2 * mib || catalogue.reply.getSize() > 2 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    auto pair = catalogue.query;
    pair.append(catalogue.reply.getData(), catalogue.reply.getSize());
    auto command = std::make_unique<juce::DynamicObject>();
    command->setProperty("operation", "compare-provider-offer");
    command->setProperty("querySize", int(catalogue.query.getSize()));
    command->setProperty("member", member);
    AnalysisWorkspace workspace;
    const auto run = runSdkWorker({static_cast<const std::uint8_t*>(pair.getData()), pair.getSize()},
        python, juce::var(command.release()), workspace, {project, submit}, 1);
    if (run.failed()) return run;
    auto report = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    if (!report["findings"].isArray()) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    result = std::move(report);
    return juce::Result::ok();
}

juce::Result runSdkGenerationJob(const juce::File& python, const juce::File& directory, const SdkGenerationJob& job,
        const juce::String& action, const juce::File& envelope, const juce::File& candidate, juce::var& result,
        SdkExchangeFile* reviewedOutput) {
    if (reviewedOutput) *reviewedOutput = {};
    const bool online = action == "send" || action == "poll" || action == "cancel";
    const bool compareEdits = action == "compare-edits";
    const bool publication = action == "candidate" || compareEdits;
    const bool import = publication || action == "receipt" || action == "state";
    if ((!online && !import && action != "view") || (online && job.endpoint.isEmpty())
        || job.member.isEmpty() || directory == juce::File{}) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    juce::Array<juce::File> messages{job.project};
    if (publication) messages.add(candidate);
    if (compareEdits) messages.add(job.editedProject);
    const auto projectCount = messages.size();
    messages.add(job.submit);
    if (import) messages.add(envelope);
    auto command = std::make_unique<juce::DynamicObject>();
    command->setProperty("operation", "generation-job");
    command->setProperty("prepareOutput", reviewedOutput != nullptr);
    if (compareEdits && job.parameterResolution.isObject())
        command->setProperty("resolution", job.parameterResolution);
    command->setProperty("action", action);
    command->setProperty("member", job.member);
    command->setProperty("endpoint", job.endpoint);
    command->setProperty("jobDirectory", directory.getFullPathName());
    command->setProperty("messageCount", messages.size());
    AnalysisWorkspace workspace;
    auto status = runSdkWorker({}, python, juce::var(command.release()), workspace, messages, projectCount);
    if (status.failed()) return status;
    auto report = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    if (!report["disposition"].isString()) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    if (reviewedOutput && publication && bool(report["candidate"]["canSaveOutput"])) {
        const auto file = workspace.dir.getChildFile("output");
        juce::MemoryBlock bytes;
        if (file.getSize() <= 0 || file.getSize() > 64 * mib || !file.loadFileAsData(bytes)
            || juce::SHA256(bytes).toHexString() != report["candidate"]["saveSha256"].toString())
            return juce::Result::fail("SDK.STALE_ARTIFACT");
        reviewedOutput->bytes = std::move(bytes);
        reviewedOutput->report = report["candidate"];
    }
    result = std::move(report);
    return juce::Result::ok();
}

juce::Result checkReviewedGenerationOutput(const SdkExchangeFile& reviewed, const SdkGenerationJob& job) {
    if (reviewed.bytes.isEmpty() || !bool(reviewed.report["canSaveOutput"]))
        return juce::Result::fail("SDK.INVALID_ARGUMENT");
    if (job.editedProject != juce::File{}) {
        const auto& expected = reviewed.report["comparison"]["editedSource"];
        juce::FileInputStream stream(job.editedProject);
        const auto size = stream.getTotalLength();
        if (!stream.openedOk() || size <= 0 || size > 64 * mib || size != static_cast<juce::int64>(expected["byteLength"])
            || juce::SHA256(stream, size).toHexString() != expected["sha256"].toString())
            return juce::Result::fail(TRANS("The edited project changed. Compare the candidate again."));
    }
    return juce::Result::ok();
}

juce::Result saveSdkGenerationOutput(const SdkExchangeFile& reviewed, const juce::File& destination,
        const SdkGenerationJob& job, const juce::File& envelope, const juce::File& candidate) {
    if (!destination.hasFileExtension("ostfp")) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    if (auto status = checkReviewedGenerationOutput(reviewed, job); status.failed()) return status;
    juce::Array<juce::File> inputs{job.submit, envelope, candidate};
    if (job.editedProject != juce::File{}) inputs.add(job.editedProject);
    return saveSdkExchange(reviewed, destination, job.project, inputs);
}

juce::Result prepareSdkExchange(const SdkScoreInspection* project, const juce::MemoryBlock& inventory,
        const juce::File& python, juce::String action, juce::String member, int offset, int length,
        const juce::Array<juce::File>& messages, SdkExchangeFile& result, bool musicalSnapshot,
        const juce::File& reviewDatabase) {
    if (project && (!project->package || isSdkCandidateScore(*project))) return juce::Result::fail("SDK.UNSUPPORTED_VERSION");
    if (!project && inventory.getSize() > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const bool author = action == "propose-title" || action == "propose-intent";
    const bool verifyProjects = action == "verify-proposal" || action == "approve-proposal";
    const bool review = verifyProjects || action == "inspect-proposal" || action == "discard-proposal";
    const bool reply = action == "inspect-reply" || action == "match-reply" || action == "advance-reply";
    if ((author && (!project || messages.size() != (action == "propose-title" ? 1 : 2)))
        || (review && (project || messages.size() != (verifyProjects ? 2 : 0)))
        || (reply && (project || messages.size() != (action == "inspect-reply" ? 0 : 1))))
        return juce::Result::fail("SDK.INVALID_ARGUMENT");
    if ((review || reply) && inventory.getSize() > 2 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "project-exchange");
    request->setProperty("musicalSnapshot", musicalSnapshot);
    request->setProperty("package", project != nullptr);
    request->setProperty("action", action);
    request->setProperty("member", member);
    request->setProperty("offset", offset);
    request->setProperty("length", length);
    request->setProperty("messageCount", messages.size());
    if (review && reviewDatabase != juce::File{})
        request->setProperty("reviewDatabase", reviewDatabase.getFullPathName());
    const juce::var command(request.release());
    AnalysisWorkspace workspace;
    const auto run = project ? runSdkWorker(project->package->original.copyBytes(), python, command, workspace, messages, author ? 1 : 0)
        : runSdkWorker({static_cast<const std::uint8_t*>(inventory.getData()), inventory.getSize()}, python, command, workspace, messages,
                       verifyProjects ? 2 : 0);
    if (run.failed()) return run;
    SdkExchangeFile verified;
    verified.report = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    const auto identity = verified.report["output"];
    const auto output = workspace.dir.getChildFile("output");
    const auto size = output.getSize();
    if (!output.existsAsFile() || size > 64 * mib || !identity.hasProperty("byteLength") || size != juce::int64(identity["byteLength"]))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    if (size > 0 && (!output.loadFileAsData(verified.bytes) || verified.bytes.getSize() != size_t(size)))
        return juce::Result::fail("SDK.INPUT_READ_FAILED");
    if (juce::SHA256(verified.bytes).toHexString() != identity["sha256"].toString())
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    result = std::move(verified);
    return juce::Result::ok();
}

juce::Result saveSdkExchange(const SdkExchangeFile& prepared, const juce::File& destination,
        const juce::File& source, const juce::Array<juce::File>& messages) {
    if (auto check = checkSdkCopyDestination(destination, source); check.failed()) return check;
    for (const auto& message : messages)
        if (auto check = checkSdkCopyDestination(destination, message); check.failed()) return check;
    return writeExtractedFile(destination, {static_cast<const std::uint8_t*>(prepared.bytes.getData()), prepared.bytes.getSize()}, true);
}

static juce::Result readScoreOutput(const juce::File& folder, juce::MemoryBlock& bytes) {
    const auto file = folder.getChildFile("output");
    const auto size = file.getSize();
    if (size <= 0 || size > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    return file.loadFileAsData(bytes) && bytes.getSize() == size_t(size)
        ? juce::Result::ok() : juce::Result::fail("SDK.INPUT_READ_FAILED");
}

bool canCreateSdkProject(const SdkScoreInspection& inspected) {
    return !inspected.package && inspected.score && (inspected.score->version == "5.4.0" || inspected.score->version == "6.0.0");
}

bool supportsSdkLiteCopy(const SdkScoreInspection& inspected) {
    return inspected.score && inspected.score->version == "5.4.0";
}

juce::Result readSdkLiteScore(juce::InputStream& input, const juce::File& python, SdkScoreInspection& inspected) {
    const auto length = input.getTotalLength();
    if (length <= 0 || length > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    juce::MemoryBlock data;
    if (input.readIntoMemoryBlock(data, static_cast<int>(length)) != size_t(length))
        return juce::Result::fail("SDK.INPUT_READ_FAILED");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "expand-lite");
    request->setProperty("package", false);
    AnalysisWorkspace workspace;
    auto status = runSdkWorker({static_cast<const std::uint8_t*>(data.getData()), data.getSize()},
                               python, juce::var(request.release()), workspace);
    if (status.failed()) return status;
    juce::MemoryBlock output;
    if (auto read = readScoreOutput(workspace.dir, output); read.failed()) return read;
    try {
        auto expanded = inspectSdkScore(output);
        if (!supportsSdkLiteCopy(expanded)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
        expanded.description = TRANS("Expanded from OSTF Lite 1.0") + "\n" + expanded.description;
        expanded.originalLite = std::move(data);
        inspected = std::move(expanded);
        return juce::Result::ok();
    } catch (const std::exception& error) { return juce::Result::fail(juce::String::fromUTF8(error.what())); }
}

std::vector<SdkDurationTarget> sdkDurationTargets(const SdkScoreInspection& inspected) {
    std::vector<SdkDurationTarget> targets;
    if (!inspected.score || !inspected.originalLite.isEmpty()) return targets;
    const auto& score = *inspected.score;
    if (isSdkCandidateScore(inspected) && score.timeline.durationTicks.value_or(0) > 0)
        targets.push_back({SdkDurationTarget::sourceTicks, {}, {}, 0, *score.timeline.durationTicks});
    for (const auto& plan : score.performancePlans)
        for (const auto& visit : plan.visits)
            if (!visit.segments.empty()) {
                const auto& last = visit.segments.back();
                targets.push_back({SdkDurationTarget::visitTicks, juce::String(plan.id), juce::String(visit.id),
                    visit.segments.front().performanceStartTick, last.performanceStartTick + last.durationTicks});
            }
    for (const auto& id : inspected.productionPcmIds)
        targets.push_back({SdkDurationTarget::sourceFrames, {}, id});
    return targets;
}

juce::Result compareSdkOfferDuration(const SdkScoreInspection& inspected, const juce::File& python,
    const juce::File& offer, const SdkDurationTarget& target, const juce::String& start, const juce::String& end,
    bool& withinLimit) {
    const bool frames = target.clock == SdkDurationTarget::sourceFrames;
    const bool visit = target.clock == SdkDurationTarget::visitTicks;
    if (!inspected.score || !inspected.originalLite.isEmpty() || (!visit && !isSdkCandidateScore(inspected))
        || (frames && !inspected.package)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "compare-offer-duration");
    request->setProperty("package", frames);
    request->setProperty("clock", frames ? "source-frames" : visit ? "visit-ticks" : "source-ticks");
    request->setProperty("plan", target.planId);
    request->setProperty("item", target.itemId);
    request->setProperty("start", start.trim());
    request->setProperty("end", end.trim());
    AnalysisWorkspace workspace;
    const juce::var command(request.release());
    const auto status = frames ? runSdkWorker(inspected.package->original.copyBytes(), python, command, workspace, {offer})
                               : runSdkWorker(inspected.scoreBytes, python, command, workspace, {offer});
    if (status.failed()) return status;
    const auto verdict = workspace.dir.getChildFile("duration-result").loadFileAsString();
    if (verdict != "within-limit" && verdict != "incompatible") return juce::Result::fail("SDK.INVALID_STRUCTURE");
    withinLimit = verdict == "within-limit";
    return juce::Result::ok();
}

juce::Result readSdkNoteWindow(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& start,
                              const juce::String& end, const juce::String& track, const juce::String& clip, juce::var& result,
                              const juce::String& performancePlan) {
    result = juce::var();
    const bool lite = !inspected.originalLite.isEmpty();
    if (!lite && !isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if ((lite && performancePlan.isNotEmpty()) || ((lite || performancePlan.isNotEmpty()) && (track.isNotEmpty() || clip.isNotEmpty())))
        return juce::Result::fail("SDK.INVALID_ARGUMENT");
    const std::span<const std::uint8_t> bytes = lite
        ? std::span(static_cast<const std::uint8_t*>(inspected.originalLite.getData()), inspected.originalLite.getSize())
        : std::span(inspected.scoreBytes);
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", performancePlan.isNotEmpty() ? "core-visit-part-note-window" : lite ? "lite-note-window" : "core-note-window");
    request->setProperty("plan", performancePlan);
    request->setProperty("track", track);
    request->setProperty("clip", clip);
    request->setProperty("package", false);
    request->setProperty("start", start.trim());
    request->setProperty("end", end.trim());
    AnalysisWorkspace workspace;
    if (auto run = runSdkWorker(bytes, python, juce::var(request.release()), workspace); run.failed()) return run;
    const auto file = workspace.dir.getChildFile("report.json");
    if (file.getSize() <= 0 || file.getSize() > mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    auto report = juce::JSON::parse(file);
    if (!report["notes"].isArray() || !report["count"].isInt() || int(report["count"]) < report["notes"].size())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    result = std::move(report);
    return juce::Result::ok();
}

juce::Result reviewSdkLiteCopy(const SdkScoreInspection& inspected, const juce::File& python, bool omitWrapperId,
                              const juce::StringArray& omitSongFields, SdkLiteCopy& copy) {
    copy = {};
    if (!supportsSdkLiteCopy(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    const bool packaged = inspected.package != nullptr;
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "review-lite-copy");
    request->setProperty("omitWrapperId", omitWrapperId);
    request->setProperty("omitSongFields", juce::var(omitSongFields));
    request->setProperty("version", "5.4.0");
    request->setProperty("package", packaged);
    AnalysisWorkspace workspace;
    if (auto status = runSdkWorker(inspected, python, packaged, juce::var(request.release()), workspace); status.failed())
        return status;
    const auto file = workspace.dir.getChildFile("report.json");
    if (file.getSize() <= 0 || file.getSize() > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const auto data = juce::JSON::parse(file);
    if (const auto* blocked = data["blocked"].getArray(); blocked && !blocked->isEmpty()) {
        juce::StringArray lines{TRANS("OSTF Lite cannot preserve these parts of the saved document.")};
        for (const auto& issue : *blocked) lines.add(issue["pointer"].toString() + "   " + issue["reason"].toString());
        if (static_cast<bool>(data["truncated"])) lines.add(TRANS("Additional findings were truncated."));
        copy.summary = lines.joinIntoString("\n");
        return juce::Result::ok();
    }
    const auto report = data["conversion"];
    const auto provider = data["provider"].toString();
    const auto providerLine = provider.isEmpty() ? juce::String{} : "\n" + TRANS("SDK capability declaration") + "  " + provider;
    if (report["policy"] != (omitSongFields.isEmpty() ? "strict" : "allow-loss") || !report["losses"].isArray())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    const auto inputId = packaged ? inspected.package->original.identify()
                                  : ostf::ByteSequence::capture(inspected.scoreBytes, 4 * mib).identify();
    if (report["source"]["sha256"].toString().toStdString() != inputId.sha256 ||
        static_cast<juce::int64>(report["source"]["byteLength"]) != static_cast<juce::int64>(inputId.byteLength))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    if (report["status"] == "rejected") {
        juce::StringArray lines{TRANS("OSTF Lite cannot preserve these parts of the saved document.")};
        if (packaged && !omitWrapperId)
            lines.add(TRANS("To share the score without its project ID, select Omit project ID in Lite copy and review again."));
        for (const auto& loss : *report["losses"].getArray())
            lines.add(loss["code"].toString() + "   " + loss["documentPath"].toString() + "   " + loss["pointer"].toString());
        if (report["details"].toString().isNotEmpty()) lines.add(report["details"].toString());
        copy.summary = lines.joinIntoString("\n") + providerLine;
        return juce::Result::ok();
    }
    if (report["status"] != "completed" || report["losses"].size() != omitSongFields.size() ||
        (packaged && data["wrapperId"].toString().isEmpty())) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    juce::StringArray pointers;
    for (int i = 0; i < omitSongFields.size(); ++i) {
        const auto loss = report["losses"][i];
        const auto pointer = "/song/" + omitSongFields[i];
        if (loss["pointer"] != pointer || loss["severity"] != "information-loss" ||
            loss["documentPath"] != report["source"]["uri"]) return juce::Result::fail("SDK.INVALID_STRUCTURE");
        pointers.add(pointer);
    }
    juce::MemoryBlock output;
    if (auto read = readScoreOutput(workspace.dir, output); read.failed()) return read;
    const auto* begin = static_cast<const std::uint8_t*>(output.getData());
    const auto identity = ostf::ByteSequence::capture({begin, begin + output.getSize()}, 4 * mib).identify();
    if (report["output"]["sha256"].toString().toStdString() != identity.sha256 ||
        static_cast<juce::int64>(report["output"]["byteLength"]) != static_cast<juce::int64>(output.getSize()))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    if (pointers.isEmpty()) {
        copy.summary = TRANS("The saved score can be reconstructed exactly from this Lite copy.") + providerLine;
    } else {
        if (report["output"]["uri"] != "score.ostfl.json") return juce::Result::fail("SDK.INVALID_STRUCTURE");
        copy.lossReport = juce::JSON::toString(report) + "\n";
        copy.summary = TRANS("The Lite copy omits the following fields. The remaining score round-trips exactly.")
                     + "\n" + pointers.joinIntoString("\n") + "\n" + TRANS("The ZIP includes the Lite score and its conversion report.");
    }
    if (packaged) copy.summary += "\n" + TRANS("Saving omits the package wrapper and its project ID:") + " " + data["wrapperId"].toString();
    copy.bytes = std::move(output);
    return juce::Result::ok();
}

juce::Result saveSdkLiteCopy(const juce::File& destination, const juce::File& source, const SdkLiteCopy& copy) {
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    if (copy.bytes.isEmpty()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (copy.lossReport.isNotEmpty()) {
        if (!destination.hasFileExtension("zip")) return juce::Result::fail(TRANS("Choose a .zip filename for the score and report."));
        juce::ZipFile::Builder archive;
        const auto timestamp = juce::Time::getCurrentTime();
        archive.addEntry(std::make_unique<juce::MemoryInputStream>(copy.bytes, false), 6, "score.ostfl.json", timestamp);
        archive.addEntry(std::make_unique<juce::MemoryInputStream>(copy.lossReport.toRawUTF8(), copy.lossReport.getNumBytesAsUTF8(), false),
                         6, "conversion-report.json", timestamp);
        juce::MemoryOutputStream output;
        if (!archive.writeToStream(output, nullptr)) return juce::Result::fail(TRANS("Could not write the Lite ZIP."));
        return writeExtractedFile(destination, {static_cast<const std::uint8_t*>(output.getData()), output.getDataSize()});
    }
    if (!destination.getFileName().endsWithIgnoreCase(".ostfl.json"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("ostfl.json") + TRANS(" filename"));
    return writeExtractedFile(destination, {static_cast<const std::uint8_t*>(copy.bytes.getData()), copy.bytes.getSize()});
}

static juce::Result readSdkReportFile(const AnalysisWorkspace& workspace, juce::var& data) {
    const auto output = workspace.dir.getChildFile("report.json");
    if (output.getSize() <= 0 || output.getSize() > 4 * mib) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    data = juce::JSON::parse(output);
    return data.isObject() ? juce::Result::ok() : juce::Result::fail("SDK.INVALID_STRUCTURE");
}

static juce::Result runSdkReport(AnalysisWorkspace& workspace, const SdkScoreInspection& inspected, const juce::File& python,
                                std::unique_ptr<juce::DynamicObject> request, juce::var& data, bool packaged,
                                const juce::Array<juce::File>& inputs, int projectAttachments = 0) {
    if (!inspected.score || (packaged && !inspected.package)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    request->setProperty("package", packaged);
    request->setProperty("version", juce::String(inspected.score->version));
    auto result = packaged ? runSdkWorker(inspected.package->original.copyBytes(), python, juce::var(request.release()), workspace, inputs, projectAttachments)
                           : runSdkWorker(inspected, python, false, juce::var(request.release()), workspace);
    return result.failed() ? result : readSdkReportFile(workspace, data);
}

static juce::Result readSdkReport(const SdkScoreInspection& inspected, const juce::File& python,
                                 std::unique_ptr<juce::DynamicObject> request, juce::var& data, bool packaged = true,
                                 const juce::Array<juce::File>& inputs = {}) {
    AnalysisWorkspace workspace;
    return runSdkReport(workspace, inspected, python, std::move(request), data, packaged, inputs);
}

juce::Result checkSdkResource(const SdkScoreInspection& inspected, const juce::String& id,
                              const juce::File& selected, juce::String& report) {
    report.clear();
    if (!inspected.score || inspected.package || !inspected.resourceIds.contains(id))
        return juce::Result::fail("SDK.UNRESOLVED_RESOURCE");
    // Only read the file explicitly supplied by the user. The saved URI is descriptive.
    juce::FileInputStream input(selected);
    if (!input.openedOk()) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    const auto size = input.getTotalLength();
    if (size < 0 || static_cast<std::uint64_t>(size) > limits.memberBytes)
        return juce::Result::fail("SDK.RESOURCE_LIMIT");
    ostf::ByteSequence::Bytes bytes(static_cast<size_t>(size));
    if ((size > 0 && input.read(bytes.data(), int(size)) != size) || selected.getSize() != size)
        return juce::Result::fail("SDK.INPUT_READ_FAILED");
    try {
        const auto resource = ostf::inspectSuppliedCoreResource(
            ostf::ByteSequence::capture(inspected.scoreBytes, 4 * mib), id.toStdString(),
            ostf::ByteSequence::capture(bytes, limits.memberBytes));
        report = id + "   " + juce::String(resource.kind) + "\n" + selected.getFileName() + "   "
            + juce::String(resource.identity.byteLength) + " bytes\n"
            + (resource.declaredSha256 ? TRANS("Matches the saved SHA-256.") : TRANS("No saved SHA-256. Identity is unconfirmed."))
            + "\n" + juce::String(resource.identity.sha256);
        return juce::Result::ok();
    } catch (const ostf::ByteError& error) {
        if (std::string_view(error.code()) == "SDK.STALE_ARTIFACT")
            return juce::Result::fail(TRANS("The selected file does not match the saved SHA-256.") + "  SDK.STALE_ARTIFACT");
        return juce::Result::fail(juce::String(error.what()));
    }
}

juce::Result inspectSdkRange(const SdkScoreInspection& inspected, const juce::File& python,
                             const SdkRangeQuery& query, juce::String& report) {
    report.clear();
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "inspect-range");
    request->setProperty("kind", query.kind);
    request->setProperty("track", query.track);
    request->setProperty("clip", query.clip);
    request->setProperty("voice", query.voice);
    request->setProperty("plan", query.plan);
    request->setProperty("rate", query.rate);
    request->setProperty("start", query.start);
    request->setProperty("end", query.end);
    juce::var data;
    request->setProperty("frame", query.frame);
    const bool region = query.isFramePoint() && query.region.isNotEmpty();
    if (region) request->setProperty("region", query.region);
    const bool needsPackage = query.kind == "planFrame" || region;
    if (auto status = readSdkReport(inspected, python, std::move(request), data, needsPackage); status.failed()) return status;
    const auto* rows = data["rows"].getArray();
    if (!rows || !data["count"].isInt() || int(data["count"]) < rows->size())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    juce::StringArray lines;
    if (query.isFramePoint()) {
        lines.add(TRANS("Audio frame") + "   " + juce::String(query.frame) + "   " + juce::String(query.rate) + " Hz");
        lines.add(query.kind == "planFrame" ? TRANS("Visit / exact source tick") : TRANS("Exact source tick"));
    } else lines.add((query.kind == "performance" || query.kind == "route" ? TRANS("Performance ticks") : TRANS("Source ticks"))
              + "  [" + juce::String(query.start) + ", " + juce::String(query.end) + ")");
    if (query.kind == "frames") lines.add(TRANS("Tick / exact frame / nearest frame") + "   " + juce::String(query.rate) + " Hz");
    else if (query.kind == "notes") lines.add(TRANS("Note / source ticks / pitch or slot"));
    else if (query.kind == "route") lines.add(TRANS("Visit / performance ticks / source ticks"));
    else if (query.kind == "performance") lines.add(TRANS("Visit / performance ticks / track / clip / note / source ticks / pitch or slot"));
    else if (query.kind == "phonemes") lines.add(TRANS("Source ticks / clip offset / alphabet / phoneme / unit"));
    else if (query.kind == "lyrics") lines.add(TRANS("Alignment / lyrics / notes"));
    if (rows->isEmpty()) lines.add(TRANS("No events in this range."));
    for (const auto& row : *rows) lines.add(row.toString());
    if (region) {
        if (!data.hasProperty("assetFrame") || !data["regionMode"].isString())
            return juce::Result::fail("SDK.INVALID_STRUCTURE");
        lines.add(TRANS("Source asset frame") + "   " + query.region + " / " + data["regionMode"].toString());
        lines.add(data["assetFrame"].isVoid() ? TRANS("No source frame at this position.") : data["assetFrame"].toString());
    }
    if (int(data["count"]) > rows->size())
        lines.add(TRANS("Additional rows") + "  " + juce::String(int(data["count"]) - rows->size()));
    report = lines.joinIntoString("\n");
    return juce::Result::ok();
}

juce::Result readSdkSessionParts(const SdkScoreInspection& inspected, const juce::File& python, juce::var& report) {
    if (!inspected.preparedVisit) return juce::Result::fail(TRANS("Could not verify the session route."));
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "prepared-session-parts");
    if (auto status = readSdkReport(inspected, python, std::move(request), report); status.failed()) return status;
    const auto* visits = report["visits"].getArray();
    const auto* people = report["participants"].getArray();
    const int start = report["startVisit"];
    if (!visits || !people || !report["startVisit"].isInt() || !juce::isPositiveAndBelow(start, visits->size())
        || report["plan"].toString() != inspected.preparedVisit->planId
        || visits->getReference(start)["id"].toString() != inspected.preparedVisit->visitId)
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    for (const auto& visit : *visits)
        if (!visit["segments"].isArray() || !visit["parts"].isArray()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    for (const auto& person : *people)
        if (!person["assignedTrackIds"].isArray()) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    return juce::Result::ok();
}

juce::Result inspectSdkProjectHistory(const SdkScoreInspection& inspected, const juce::File& python, juce::var& report) {
    if (!isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "list-history");
    auto status = readSdkReport(inspected, python, std::move(request), report);
    if (status.wasOk() && (!report["entries"].isArray() || !report["evidenceRoles"].isArray()))
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    return status;
}

static juce::Result saveSdkVerifiedMember(const juce::File& destination, const SdkScoreInspection& inspected,
                                         const juce::File& python, std::unique_ptr<juce::DynamicObject> request,
                                         const SdkDspInputs* renderInput = nullptr, juce::var* receipt = nullptr,
                                         const juce::Array<juce::File>& inputs = {}) {
    const bool allowEmpty = request->getProperty("operation").toString() == "extract-interchange-original";
    request->setProperty("package", true);
    request->setProperty("version", juce::String(inspected.score->version));
    AnalysisWorkspace workspace;
    auto run = runSdkWorker(inspected.package->original.copyBytes(), python, juce::var(request.release()), workspace, inputs, 0, renderInput);
    if (run.failed()) return run;
    const auto output = workspace.dir.getChildFile("output");
    const auto size = output.getSize();
    if (!output.existsAsFile() || (size == 0 && !allowEmpty) || size > static_cast<juce::int64>(limits.archiveBytes))
        return juce::Result::fail("SDK.RESOURCE_LIMIT");
    const auto identity = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    juce::MemoryBlock bytes;
    if (!output.loadFileAsData(bytes) || bytes.getSize() != size_t(size)) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    if (!identity.hasProperty("byteLength") || juce::int64(identity["byteLength"]) != size || juce::SHA256(bytes).toHexString() != identity["sha256"].toString())
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    const auto saved = writeExtractedFile(destination, {static_cast<const std::uint8_t*>(bytes.getData()), bytes.getSize()}, allowEmpty);
    if (saved.wasOk() && receipt) *receipt = identity;
    return saved;
}

juce::Result sdkPerformanceCatalog(const SdkScoreInspection& inspected, const juce::File& python, juce::var& catalog, bool equalityOnly) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", equalityOnly ? "equality-catalog" : "performance-catalog");
    if (!equalityOnly || inspected.externalAssets.empty())
        return readSdkReport(inspected, python, std::move(request), catalog);

    // A strict project open can refuse unresolved required assets. The native
    // preflight has already validated these declarations against the snapshot.
    catalog = juce::var{};
    juce::String inspectionError;
    if (python.existsAsFile())
        inspectionError = readSdkReport(inspected, python, std::move(request), catalog).getErrorMessage();
    if (!catalog.isObject()) {
        catalog = new juce::DynamicObject();
        catalog.getDynamicObject()->setProperty("claims", juce::Array<juce::var>{});
    }
    juce::Array<juce::var> externalRows;
    for (const auto& asset : inspected.externalAssets) {
        juce::var row(new juce::DynamicObject());
        row.getDynamicObject()->setProperty("id", asset.id);
        row.getDynamicObject()->setProperty("label", asset.id + "  /  " + asset.purpose);
        externalRows.add(row);
    }
    catalog.getDynamicObject()->setProperty("external", externalRows);
    if (inspectionError.isNotEmpty()) catalog.getDynamicObject()->setProperty("catalogWarning", inspectionError);
    return juce::Result::ok();
}

juce::Result compareSdkFallbackWave(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& id,
                                    const juce::File& other, juce::var& report) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "compare-dsp-fallback");
    request->setProperty("id", id);
    AnalysisWorkspace workspace;
    return runSdkReport(workspace, inspected, python, std::move(request), report, true, {other}, 1);
}

juce::Result saveSdkFallbackWave(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& id,
                                 const juce::File& source, const juce::File& destination) {
    if (!inspected.package || !inspected.score) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    if (!destination.hasFileExtension("wav"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("wav") + TRANS(" filename"));
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "extract-dsp-fallback");
    request->setProperty("id", id);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request));
}

juce::Result checkSdkExternalAsset(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& id,
                                   const juce::File& supplied, juce::var& report) {
    if (inspected.package && !inspected.externalAssets.empty()) {
        const auto selected = std::find_if(inspected.externalAssets.begin(), inspected.externalAssets.end(),
            [&](const auto& asset) { return asset.id == id; });
        if (selected == inspected.externalAssets.end()) return juce::Result::fail("SDK.UNRESOLVED_RESOURCE");
        juce::FileInputStream stream(supplied);
        const auto size = stream.getTotalLength();
        if (!stream.openedOk() || size < 0) return juce::Result::fail("SDK.INPUT_READ_FAILED");
        if (size > static_cast<juce::int64>(limits.memberBytes)) return juce::Result::fail("SDK.RESOURCE_LIMIT");
        ostf::ByteSequence::Bytes input(static_cast<size_t>(size));
        if ((size > 0 && stream.read(input.data(), static_cast<int>(size)) != size) || !stream.isExhausted())
            return juce::Result::fail("SDK.INPUT_READ_FAILED");

        try {
            std::vector<ostf::OstfpSuppliedExternalAsset> snapshot;
            snapshot.push_back({id.toStdString(), ostf::ByteSequence::capture(input, limits.memberBytes)});
            const auto readiness = ostf::preflightOstfpExternalAssets(*inspected.package, snapshot,
                limits.manifestBytes, limits.memberBytes, limits.memberBytes);
            for (const auto& finding : readiness.findings) {
                if (finding.targetId != snapshot.front().id) continue;
                // Keep reporting a local digest when the project has no reference hash.
                if (selected->sha256.isEmpty() && finding.code == "SDK.UNRESOLVED_RESOURCE"
                    && finding.pointer.ends_with("/sha256")) continue;
                return juce::Result::fail(juce::String(finding.code));
            }
            const auto identityJson = [](const ostf::ArtifactIdentity& identity) {
                juce::var value(new juce::DynamicObject());
                value.getDynamicObject()->setProperty("byteLength", static_cast<juce::int64>(identity.byteLength));
                value.getDynamicObject()->setProperty("sha256", juce::String(identity.sha256));
                return value;
            };
            report = new juce::DynamicObject();
            auto* result = report.getDynamicObject();
            result->setProperty("assetId", id);
            result->setProperty("archiveIdentity", identityJson(readiness.originalIdentity));
            result->setProperty("identity", identityJson(snapshot.front().bytes.identify()));
            result->setProperty("declaredSha256", selected->sha256.isEmpty() ? juce::var{} : juce::var(selected->sha256));
            return juce::Result::ok();
        } catch (const ostf::ByteError& error) {
            return juce::Result::fail(juce::String(error.what()));
        }
    }
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "check-external-asset");
    request->setProperty("id", id);
    return readSdkReport(inspected, python, std::move(request), report, true, {supplied});
}

juce::Result sdkPcmEvidence(const SdkScoreInspection& inspected, const juce::File& python, const juce::var& parameters,
                            const juce::Array<juce::File>& inputs, juce::var& result) {
    if (!parameters.isObject() || inputs.isEmpty()) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    auto request = std::make_unique<juce::DynamicObject>(*parameters.getDynamicObject());
    request->setProperty("operation", "pcm-evidence");
    return readSdkReport(inspected, python, std::move(request), result, true, inputs);
}

juce::Result saveSdkPcmAudit(const juce::var& audit, const juce::File& destination, const juce::Array<juce::File>& inputs) {
    if (audit["kind"].toString() != "ostf-sdk-pcm-comparison-audit" || !destination.hasFileExtension("json"))
        return juce::Result::fail("SDK.INVALID_ARGUMENT");
    for (const auto& file : inputs)
        if (auto status = checkSdkCopyDestination(destination, file); status.failed()) return status;
    const auto text = juce::JSON::toString(audit) + "\n";
    return writeExtractedFile(destination, {reinterpret_cast<const std::uint8_t*>(text.toRawUTF8()), text.getNumBytesAsUTF8()});
}

juce::Result reviewSdkExpressionVelocity(const SdkScoreInspection& inspected, const juce::File& python,
                                        const juce::String& plan, juce::var& review,
                                        std::shared_ptr<const SdkScoreInspection>* clipSource) {
    if (clipSource) clipSource->reset();
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "interpret-velocity");
    request->setProperty("id", plan);
    request->setProperty("prepareClip", clipSource != nullptr);
    AnalysisWorkspace workspace;
    auto status = runSdkReport(workspace, inspected, python, std::move(request), review, true, {});
    if (status.failed() || !clipSource || review["report"]["evaluations"][0]["status"] != "proposed") return status;
    juce::MemoryBlock edited;
    if (auto read = readScoreOutput(workspace.dir, edited); read.failed()) return read;
    if (juce::SHA256(edited).toHexString() != review["clipScoreSha256"].toString())
        return juce::Result::fail("SDK.STALE_ARTIFACT");
    try {
        *clipSource = std::make_shared<SdkScoreInspection>(inspectSdkScore(edited));
    } catch (const std::exception& e) { return juce::Result::fail(e.what()); }
    return juce::Result::ok();
}

juce::Result saveSdkEqualityReport(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& claim,
                                  const juce::File& source, const juce::File& destination, juce::var& receipt) {
    if (!inspected.package || !inspected.score) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (!destination.hasFileExtension("json")) return juce::Result::fail(TRANS("Choose a .") + juce::String("json") + TRANS(" filename"));
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "verify-equality");
    request->setProperty("id", claim);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request), nullptr, &receipt);
}

juce::Result sampleSdkExpression(const SdkScoreInspection& inspected, const juce::File& python,
                                 const juce::String& lane, const juce::String& tick, juce::var& sample) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "sample-expression");
    request->setProperty("id", lane);
    request->setProperty("tick", tick);
    return readSdkReport(inspected, python, std::move(request), sample);
}

struct DspWaveFormat { double rate = 0; unsigned channels = 0; juce::int64 frames = 0; };

static juce::Result readDspWave(const juce::File& wave, juce::MemoryBlock& raw, DspWaveFormat& format,
                                const DspWaveFormat* main = nullptr) {
    auto stream = wave.createInputStream();
    if (!stream) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    std::unique_ptr<juce::AudioFormatReader> audio(juce::WavAudioFormat{}.createReaderFor(stream.release(), true));
    if (!audio || audio->numChannels < 1 || audio->numChannels > 2 || audio->lengthInSamples < 1)
        return juce::Result::fail(TRANS("Select a mono or stereo WAV containing audio."));
    if (audio->lengthInSamples > 4194304 || audio->sampleRate < 1 || audio->sampleRate > 768000)
        return juce::Result::fail("SDK.RESOURCE_LIMIT");
    format = {audio->sampleRate, audio->numChannels, audio->lengthInSamples};
    if (main && (format.rate != main->rate || format.frames != main->frames))
        return juce::Result::fail(TRANS("The sidechain WAV must match the main WAV's sample rate and frame count."));
    juce::MemoryOutputStream out(raw, false);
    out.preallocate(size_t(audio->lengthInSamples) * audio->numChannels * sizeof(double));
    constexpr int block = 4096;
    int data[2][block];
    int* channels[]{data[0], data[1]};
    for (juce::int64 offset = 0; offset < audio->lengthInSamples; offset += block) {
        const int count = int(std::min<juce::int64>(block, audio->lengthInSamples - offset));
        if (!audio->read(channels, int(audio->numChannels), offset, count, false)) return juce::Result::fail("SDK.INPUT_READ_FAILED");
        for (int frame = 0; frame < count; ++frame)
            for (unsigned channel = 0; channel < audio->numChannels; ++channel) {
                const int sample = data[channel][frame];
                out.writeDouble(audio->usesFloatingPointData ? double(std::bit_cast<float>(sample)) : std::ldexp(double(sample), -31));
            }
    }
    out.flush();
    return juce::Result::ok();
}

juce::Result renderSdkDspWave(const SdkScoreInspection& inspected, const juce::File& python, const juce::String& graph,
                              const juce::File& project, const juce::File& wave, const juce::File& destination, bool tail,
                              const SdkDspSidechain& sidechain) {
    if (!inspected.package || !inspected.score) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (!destination.hasFileExtension("wav")) return juce::Result::fail(TRANS("Choose a .") + juce::String("wav") + TRANS(" filename"));
    for (const auto& source : {project, wave})
        if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    if (sidechain.portId.isEmpty() != (sidechain.wave == juce::File{})) return juce::Result::fail("SDK.INVALID_ARGUMENT");
    SdkDspInputs raw;
    DspWaveFormat main;
    if (auto status = readDspWave(wave, raw.main, main); status.failed()) return status;
    if (sidechain.portId.isNotEmpty()) {
        if (auto status = checkSdkCopyDestination(destination, sidechain.wave); status.failed()) return status;
        DspWaveFormat detector;
        if (auto status = readDspWave(sidechain.wave, raw.detector, detector, &main); status.failed()) return status;
    }
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "render-serial-dsp");
    request->setProperty("id", graph);
    request->setProperty("rate", int(main.rate));
    request->setProperty("channels", int(main.channels));
    request->setProperty("tail", tail);
    if (sidechain.portId.isNotEmpty()) request->setProperty("sidechainPort", sidechain.portId);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request), &raw);
}

juce::Result saveSdkHistoryCopy(const juce::File& destination, const juce::File& source, const SdkScoreInspection& inspected,
                                const juce::File& python, std::optional<int> index, bool reissueEvidence) {
    if (!inspected.package || !isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (auto check = checkSdkCopyDestination(destination, source); check.failed()) return check;
    if (!destination.hasFileExtension("ostfp"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("ostfp") + TRANS(" filename"));
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", index ? "restore-history" : "append-checkpoint");
    if (index) request->setProperty("index", *index);
    request->setProperty("reissue", reissueEvidence);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request));
}

juce::Result saveSdkInterchangeOriginal(const juce::File& destination, const juce::File& source, const SdkScoreInspection& inspected,
                                       const juce::File& python, const juce::String& sourceId) {
    if (!inspected.package || !inspected.score || inspected.score->version != "5.4.0")
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (auto check = checkSdkCopyDestination(destination, source); check.failed()) return check;
    const auto original = std::find_if(inspected.originals.begin(), inspected.originals.end(),
                                       [&](const auto& item) { return item.id == sourceId; });
    if (original == inspected.originals.end()) return juce::Result::fail("SDK.UNRESOLVED_RESOURCE");
    if (destination.getFileExtension().isNotEmpty() && !destination.hasFileExtension(original->extension))
        return juce::Result::fail(TRANS("Invalid file extension") + " (." + original->extension + ")");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "extract-interchange-original");
    request->setProperty("sourceId", sourceId);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request));
}

juce::Result saveSdkCompanionCopy(const juce::File& destination, const juce::File& source, const SdkScoreInspection& inspected,
                                  const juce::File& python, const juce::String& path) {
    if (!inspected.package || !inspected.score) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (auto check = checkSdkCopyDestination(destination, source); check.failed()) return check;
    if (!destination.hasFileExtension("json"))
        return juce::Result::fail(TRANS("Choose a .") + juce::String("json") + TRANS(" filename"));
    if (std::none_of(inspected.companions.begin(), inspected.companions.end(), [&](const auto& doc) { return path == doc.path; }))
        return juce::Result::fail("SDK.UNRESOLVED_RESOURCE");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "extract-document");
    request->setProperty("path", path);
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request));
}

static juce::String formatSdkFindings(const juce::String& title, const juce::var& report) {
    if (report.hasProperty("error")) return title + "   " + report["error"].toString();
    const auto* rows = report["rows"].getArray();
    if (!rows || !report["count"].isInt()) return title + "   SDK.INVALID_STRUCTURE";
    juce::StringArray lines;
    lines.add(title + "   " + report["count"].toString());
    for (const auto& row : *rows) {
        const auto path = row["path"].toString();
        lines.add((row["code"].toString() + "   " + (path.isEmpty() ? juce::String{} : path + "  ") + row["pointer"].toString()).trimEnd());
    }
    const auto omitted = int(report["count"]) - rows->size();
    if (omitted > 0) lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
    return lines.joinIntoString("\n");
}

static juce::String formatScoreChecks(const juce::var& data) {
    auto text = formatSdkFindings(TRANS("MIDI take and clip choice diagnostics"), data["midiTakes"]);
    if (data.hasProperty("preflight")) {
        const auto& check = data["preflight"];
        text += "\n" + formatSdkFindings(TRANS("OSTFP 2.0 preflight findings"), check);
        for (auto name : {"read", "preserve", "edit", "preview", "offlineRender", "realTime"}) {
            const auto& op = check["operations"][name];
            if (op.hasProperty("status"))
                text += "\n" + juce::String(name) + "   " + op["status"].toString() + "   " + op["reason"].toString();
        }
    }
    if (data.hasProperty("baseline")) {
        const auto& report = data["baseline"];
        const auto stage = report["stage"].toString();
        text += "\n" + formatSdkFindings(stage.isEmpty() ? TRANS("Score reference findings")
                                                         : TRANS("Package findings through stage") + "  " + stage, report);
        if (const auto* unbound = report["unbound"].getArray(); unbound && !unbound->isEmpty()) {
            text += "\n" + TRANS("Unbound evidence resources");
            for (const auto& row : *unbound) text += "\n    " + row.toString();
            if (bool(report["truncated"])) text += "\n    …";
        }
    }
    if (data.hasProperty("migration"))
        text += "\n" + formatSdkFindings(TRANS("Candidate migration blockers"), data["migration"]);
    const auto& map = data["tempoMeter"];
    if (map.hasProperty("error")) text += "\n" + TRANS("Tempo and meter") + "   " + map["error"].toString();
    else if (map.hasProperty("ppq")) {
        text += "\n" + TRANS("Source ticks") + "   PPQ " + map["ppq"].toString();
        const auto append = [&](const juce::String& label, const char* count, const char* key) {
            text += "\n" + label + "   " + map[count].toString();
            if (const auto* rows = map[key].getArray()) {
                for (const auto& row : *rows) text += "\n    " + row.toString();
                if (int(map[count]) > rows->size()) text += "\n    …";
            }
        };
        append(TRANS("Tempo"), "tempos", "bpm");
        append(TRANS("Meter"), "meters", "signatures");
    }
    return text;
}

static juce::Result stageSdkReadinessRequest(const SdkScoreInspection& inspected,
    const SdkReadinessFiles& supplied, juce::DynamicObject& request, juce::Array<juce::File>& files) {
    request.setProperty("archiveSha256", juce::String(inspected.package->original.identify().sha256));
    juce::StringArray ids;
    juce::Array<juce::var> external;
    for (const auto& [id, file] : supplied) {
        if (ids.contains(id)) return juce::Result::fail("SDK.INVALID_ARGUMENT");
        if (std::none_of(inspected.externalAssets.begin(), inspected.externalAssets.end(),
                        [&](const auto& asset) { return asset.id == id; }))
            return juce::Result::fail("SDK.UNRESOLVED_RESOURCE");
        ids.add(id);
        files.add(file);
        external.add(id);
    }
    request.setProperty("externalAssetIds", external);
    return juce::Result::ok();
}

juce::Result saveSdkReviewedFallbackWave(const SdkScoreInspection& inspected, const juce::File& python,
                                        const juce::String& id, const juce::File& source, const juce::File& destination,
                                        const SdkReadinessFiles& supplied) {
    if (!inspected.package || !isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (!destination.hasFileExtension("wav")) return juce::Result::fail(TRANS("Choose a .") + juce::String("wav") + TRANS(" filename"));
    if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "extract-reviewed-fallback");
    request->setProperty("id", id);
    juce::Array<juce::File> inputs;
    if (auto status = stageSdkReadinessRequest(inspected, supplied, *request, inputs); status.failed()) return status;
    for (const auto& input : inputs)
        if (auto status = checkSdkCopyDestination(destination, input); status.failed()) return status;
    return saveSdkVerifiedMember(destination, inspected, python, std::move(request), nullptr, nullptr, inputs);
}

juce::Result inspectSdkPackageReadiness(const SdkScoreInspection& inspected, const juce::File& python, juce::var& report,
                                       const SdkReadinessFiles& supplied) {
    if (!inspected.package || !isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "package-readiness");
    juce::Array<juce::File> files;
    if (auto status = stageSdkReadinessRequest(inspected, supplied, *request, files); status.failed()) return status;
    const auto expectedSha = request->getProperty("archiveSha256").toString();
    if (auto status = readSdkReport(inspected, python, std::move(request), report, true, files); status.failed()) return status;
    const auto reported = report["originalIdentity"];
    if (juce::int64(reported["byteLength"]) != static_cast<juce::int64>(inspected.package->original.byteLength())
        || reported["sha256"].toString() != expectedSha)
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    if (!report["operations"].isObject() || !report["findings"].isArray()
        || !report["findingCount"].isInt() || int(report["findingCount"]) < report["findings"].size()
        || !report["nativeDevices"].isArray() || !report["retainedWaves"].isArray()
        || !report["retainedAudioCandidates"].isArray() || !report["retainedAudioCount"].isInt()
        || int(report["retainedAudioCount"]) < report["retainedAudioCandidates"].size())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (report["operations"]["readScore"]["status"].toString() == "ready") {
        const auto score = report["scoreOverview"]["identity"];
        if (juce::int64(score["byteLength"]) != static_cast<juce::int64>(inspected.scoreBytes.size())
            || score["sha256"].toString() != juce::SHA256(inspected.scoreBytes.data(), inspected.scoreBytes.size()).toHexString())
            return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    }
    return juce::Result::ok();
}

juce::Result assessSdkNativeRestore(const SdkScoreInspection& inspected, const juce::File& python,
                                   const SdkReadinessFiles& supplied, const juce::var& assessment, juce::var& report) {
    if (!inspected.package || !isSdkCandidateScore(inspected)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "assess-native-restore");
    request->setProperty("assessment", assessment);
    juce::Array<juce::File> files;
    if (auto status = stageSdkReadinessRequest(inspected, supplied, *request, files); status.failed()) return status;
    const auto expected = request->getProperty("archiveSha256").toString();
    if (auto status = readSdkReport(inspected, python, std::move(request), report, true, files); status.failed()) return status;
    if (report["channelId"] != assessment["channelId"] || report["deviceId"] != assessment["deviceId"]
        || report["archiveIdentity"]["sha256"].toString() != expected
        || juce::int64(report["archiveIdentity"]["byteLength"]) != static_cast<juce::int64>(inspected.package->original.byteLength()))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    return juce::Result::ok();
}

juce::Result inspectRejectedSdkPackage(const SdkScoreInspection& inspection, const juce::File& python, juce::var& report) {
    if (!inspection.rejectedPackage) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    const auto& original = inspection.rejectedPackage->original;
    const auto identity = original.identify();
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("package", true);
    request->setProperty("version", "6.0.0");
    request->setProperty("operation", "package-readiness");
    request->setProperty("archiveSha256", juce::String(identity.sha256));
    request->setProperty("externalAssetIds", juce::Array<juce::var>{});
    AnalysisWorkspace workspace;
    if (auto status = runSdkWorker(original.copyBytes(), python, juce::var(request.release()), workspace); status.failed())
        return status;
    if (auto status = readSdkReportFile(workspace, report); status.failed()) return status;
    const auto reported = report["originalIdentity"];
    if (juce::int64(reported["byteLength"]) != static_cast<juce::int64>(identity.byteLength)
        || reported["sha256"].toString() != juce::String(identity.sha256))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    return juce::Result::ok();
}

juce::String formatSdkPackageReadiness(const juce::var& report) {
    const std::pair<const char*, juce::String> operations[]{
        {"read", TRANS("Read with SDK")}, {"readScore", TRANS("Read score overview")},
        {"preserve", TRANS("Preserve original bytes")},
        {"edit", TRANS("Edit package")}, {"preview", TRANS("Preview retained audio")},
        {"offlineRender", TRANS("Render offline")}, {"realTime", TRANS("Real-time processing")},
    };
    const std::pair<const char*, juce::String> reasons[]{
        {"bounded-edition-read", TRANS("Passed bounded SDK reading checks")},
        {"bounded-score-overview", TRANS("The score member passed SDK verification")},
        {"archive-review-required", TRANS("Review the changed archive")},
        {"required-companion-semantics-required", TRANS("Check support for required companion documents")},
        {"edition-unreadable", TRANS("The SDK could not open the package")},
        {"exact-original-bytes", TRANS("The original bytes are available")},
        {"input-not-captured", TRANS("The SDK could not capture the input")},
        {"edit-scope-and-dependencies-required", TRANS("Check edit scope and dependencies")},
        {"retained-audio-subjects-and-decoder-required", TRANS("Check retained audio and decoder")},
        {"no-bound-retained-audio-candidate", TRANS("No bound retained audio candidate")},
        {"render-invocation-and-resources-required", TRANS("Check render settings and resources")},
        {"runtime-abi-and-host-evidence-required", TRANS("Check the runtime ABI and host evidence")},
    };
    juce::StringArray lines;
    for (const auto& [key, label] : operations) {
        const auto operation = report["operations"][key];
        const auto state = operation["status"].toString();
        const auto status = state == "ready" ? TRANS("Ready") : state == "blocked" ? TRANS("Blocked")
            : state == "requires-check" ? TRANS("Further checks required") : TRANS("Unavailable");
        const auto reason = operation["reason"].toString();
        const auto labelForReason = std::find_if(std::begin(reasons), std::end(reasons),
            [&](const auto& entry) { return reason == entry.first; });
        lines.add(label + "  /  " + status + "   " + (labelForReason == std::end(reasons) ? reason : labelForReason->second));
    }
    if (const auto map = report["tempoMeter"]; map.isObject()) {
        lines.add({});
        lines.add(TRANS("Authored tempo and meter") + "  /  PPQ " + map["ppq"].toString());
        const std::pair<const char*, bool> lanes[]{{"tempos", true}, {"meters", false}};
        for (const auto& [key, tempo] : lanes) {
            const auto points = map[key];
            if (const auto* rows = points.getArray()) for (const auto& row : *rows) {
                auto value = tempo ? row["bpm_numerator"].toString() : row["numerator"].toString();
                const auto denominator = row[tempo ? "bpm_denominator" : "denominator"].toString();
                if (!tempo || denominator != "1") value += "/" + denominator;
                if (tempo) value += " BPM";
                if (const auto groups = row["beat_groups"]; groups.isArray()) {
                    juce::StringArray beats;
                    for (const auto& group : *groups.getArray()) beats.add(group.toString());
                    value += " (" + beats.joinIntoString("+") + ")";
                }
                lines.add("  " + TRANS("Source tick") + " " + row["source_tick"].toString() + "  /  " + value);
            }
            if (juce::int64(map[tempo ? "tempoCount" : "meterCount"]) > points.size())
                lines.add("  " + TRANS("Additional changes omitted"));
        }
    }
    if (const auto verified = report["verifiedExternalAssets"]; verified.size() > 0) {
        lines.add({});
        lines.add(TRANS("Verified external assets"));
        for (const auto& asset : *verified.getArray()) lines.add("  " + asset["id"].toString());
    }
    if (const auto candidates = report["retainedAudioCandidates"]; candidates.size() > 0) {
        lines.add({});
        lines.add(TRANS("Retained audio candidates") + "   " + report["retainedAudioCount"].toString());
        for (const auto& candidate : *candidates.getArray()) {
            const auto state = candidate["assetStatus"].toString();
            const auto status = state == "bound" ? TRANS("Asset bound")
                : state == "unbound" ? TRANS("Asset unbound")
                : state == "undeclared" ? TRANS("Asset undeclared")
                : state == "wrong-kind" ? TRANS("Unexpected asset kind") : state;
            lines.add(candidate["id"].toString() + "  /  " + TRANS("Audio asset") + "  "
                      + candidate["assetId"].toString() + "  /  " + status);
            lines.add("  " + TRANS("Device") + "  " + candidate["deviceId"].toString()
                      + "  /  " + TRANS("DSP graph") + "  " + candidate["graphId"].toString());
            if (const auto* regions = candidate["savedRegionIds"].getArray(); regions && !regions->isEmpty()) {
                juce::StringArray ids;
                for (const auto& region : *regions) ids.add(region.toString());
                lines.add("  " + TRANS("Saved playback regions") + "  " + ids.joinIntoString(", ").substring(0, 800));
            }
            if (const auto* issues = candidate["issues"].getArray()) {
                for (const auto& issue : *issues) lines.add("  " + issue.toString().substring(0, 800));
            }
        }
        if (const auto omitted = int(report["retainedAudioCount"]) - candidates.size(); omitted > 0)
            lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
    }
    lines.add({});
    lines.add(TRANS("Package validation diagnostics") + "   " + report["findingCount"].toString());
    if (const auto* findings = report["findings"].getArray()) {
        for (const auto& finding : *findings) {
            lines.add((finding["code"].toString() + "   " + finding["targetId"].toString() + "   "
                + finding["memberPath"].toString() + finding["pointer"].toString()).trimEnd());
            if (const auto pointer = finding["manifestPointer"].toString(); pointer.isNotEmpty())
                lines.add("  " + juce::String("manifest.json") + pointer);
            if (const auto cause = finding["cause"].toString(); cause.isNotEmpty())
                lines.add("  " + cause.substring(0, 800));
        }
        if (const int omitted = int(report["findingCount"]) - findings->size(); omitted > 0)
            lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
    }
    return lines.joinIntoString("\n");
}

juce::Result inspectSdkMidiTakes(const SdkScoreInspection& inspected, const juce::File& python, juce::String& report) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "inspect-midi-takes");
    juce::var data;
    const auto status = readSdkReport(inspected, python, std::move(request), data, false);
    if (status.wasOk()) report = formatScoreChecks(data);
    return status;
}

juce::Result inspectSdkAudioComp(const SdkScoreInspection& inspected, const juce::File& python,
                                const juce::String& group, const juce::var& comp, juce::var& review) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "inspect-audio-comp");
    request->setProperty("group", group);
    request->setProperty("comp", comp);
    auto status = readSdkReport(inspected, python, std::move(request), review);
    if (status.failed()) return status;
    if (!review["references"].isArray() || !review["requiresReview"].isBool() || !review["canRetire"].isBool()
        || review["digest"].toString().length() != 64)
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    return juce::Result::ok();
}

juce::Result inspectSdkAudioVisit(const SdkScoreInspection& inspected, const juce::File& python,
                                 const juce::String& plan, const juce::String& visit, juce::var& result, const juce::String& tick) {
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "inspect-audio-visit");
    request->setProperty("plan", plan);
    request->setProperty("visit", visit);
    request->setProperty("tick", tick);
    auto status = readSdkReport(inspected, python, std::move(request), result);
    if (status.failed()) return status;
    if (!result["groups"].isArray() || !result["segments"].isInt() || !result["slices"].isInt())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (tick.isNotEmpty() && (!result["tracks"].isArray() || !result["gates"].isArray() || !result.hasProperty("sourceTick")))
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    if (tick.isNotEmpty()) {
        const auto* buses = result["midiEntry"]["buses"].getArray();
        if (!buses || !result["midiEntry"]["earlier"].isArray() || !result["automation"].isArray()
            || !result["routes"].isArray() || !result["automationCount"].isInt() || !result["routeCount"].isInt())
            return juce::Result::fail("SDK.INVALID_STRUCTURE");
        for (const auto& bus : *buses)
            if (!bus["ready"].isBool() || !bus["messages"].isArray() || bus["messages"].size() == 0)
                return juce::Result::fail("SDK.INVALID_STRUCTURE");
    }
    return juce::Result::ok();
}

juce::Result inspectSdkAudioModel(const SdkScoreInspection& inspected, const juce::File& python, juce::String& report,
                                 juce::Array<juce::var>* groups, juce::Array<juce::var>* regions) {
    report.clear();
    if (groups) groups->clear();
    if (regions) regions->clear();
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "inspect-audio-model");
    request->setProperty("includeGroups", groups != nullptr);
    juce::var data;
    if (auto status = readSdkReport(inspected, python, std::move(request), data); status.failed()) return status;
    if (groups && data["groups"].isArray()) *groups = *data["groups"].getArray();
    if (regions && data["regions"].isArray()) *regions = *data["regions"].getArray();
    if (!data["scope"].isString() || !data["messages"].isArray() || !data["diagnostics"].isInt()
        || !data["deferred"].isInt() || !data["takeIssues"].isInt() || !data["production"].isBool())
        return juce::Result::fail("SDK.INVALID_STRUCTURE");
    juce::StringArray lines;
    lines.add(data["scope"].toString());
    lines.add(TRANS("Diagnostics") + "  " + data["diagnostics"].toString() + "    "
        + TRANS("Deferred renders") + "  " + data["deferred"].toString());
    lines.add(bool(data["production"]) ? TRANS("Audio take and comp diagnostics") + "  " + data["takeIssues"].toString()
                                       : TRANS("No production document in this package."));
    for (const auto& message : *data["messages"].getArray()) lines.add(message.toString());
    const auto omitted = int(data["diagnostics"]) + int(data["deferred"]) + int(data["takeIssues"]) - data["messages"].getArray()->size();
    if (omitted > 0) lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
    const auto chains = data["deviceChains"];
    if (const auto* slots = chains["rows"].getArray(); slots && !slots->isEmpty()) {
        lines.add(TRANS("Saved device chains") + "  " + chains["count"].toString());
        for (const auto& slot : *slots)
            lines.add(slot["channel"].toString() + "   #" + slot["slot"].toString() + "   " + slot["device"].toString()
                + "   " + slot["role"].toString() + "   " + (bool(slot["enabled"]) ? TRANS("Enabled") : TRANS("Disabled"))
                + (bool(slot["bypass"]) ? " / " + TRANS("Bypass") : juce::String{}));
        if (int(chains["count"]) > slots->size())
            lines.add(TRANS("Additional rows") + "  " + juce::String(int(chains["count"]) - slots->size()));
    }
    const auto alternatives = data["renderAlternatives"];
    if (const auto* rows = alternatives["rows"].getArray(); rows && !rows->isEmpty()) {
        lines.add(TRANS("Portable DSP render alternatives") + "  " + alternatives["count"].toString());
        for (const auto& row : *rows)
            lines.add(row["id"].toString() + "   " + row["graph"].toString() + " -> " + row["asset"].toString()
                + "   " + juce::translate(row["relationship"].toString()) + " / " + juce::translate(row["basis"].toString())
                + "   " + TRANS("Saved regions") + "  " + row["savedRegions"].toString());
        if (int(alternatives["count"]) > rows->size())
            lines.add(TRANS("Additional rows") + "  " + juce::String(int(alternatives["count"]) - rows->size()));
    }
    lines.add(formatSdkFindings(TRANS("Package validation diagnostics"), data["packageChecks"]));
    lines.add(formatScoreChecks(data));
    const auto scope = data["toolEditScope"];
    const auto editScopeLabel = TRANS("OSTF Tools edit scope");
    if (scope.hasProperty("error")) lines.add(editScopeLabel + "  " + scope["error"].toString());
    else if (const auto* reviews = scope["reviews"].getArray()) {
        lines.add(editScopeLabel + "  " + (bool(scope["packageReview"]) ? TRANS("Package review required")
            : reviews->isEmpty() ? TRANS("No companion review required") : TRANS("Companion review required")));
        for (const auto& review : *reviews) lines.add(review.toString());
    }
    report = lines.joinIntoString("\n");
    return juce::Result::ok();
}

bool supportsSdkMusicXmlCopy(const SdkScoreInspection& inspection, bool repeat) {
    return isSdkCandidateScore(inspection) && (inspection.package ? repeat : inspection.scoreHasNoResources);
}

bool supportsSdkPhraseCopy(const SdkScoreInspection& inspection) {
    return isSdkCandidateScore(inspection) && (inspection.package != nullptr || inspection.scoreHasNoResources);
}

static juce::Result stageSdkCandidateScore(const SdkScoreInspection& inspection, const juce::File& python,
        std::unique_ptr<juce::DynamicObject> request, const juce::Array<juce::File>& inputs,
        juce::var& report, juce::MemoryBlock& candidate) {
    AnalysisWorkspace workspace;
    const bool packaged = inspection.package != nullptr;
    const auto bytes = packaged ? inspection.package->original.copyBytes() : std::vector<std::uint8_t>{};
    const auto status = runSdkWorker(packaged ? bytes : inspection.scoreBytes, python, juce::var(request.release()), workspace, inputs);
    if (status.failed()) return status;
    report = juce::JSON::parse(workspace.dir.getChildFile("report.json"));
    const auto identity = report["output"];
    const auto output = workspace.dir.getChildFile("output");
    const auto size = output.getSize();
    if (size <= 0 || size > static_cast<juce::int64>(packaged ? limits.archiveBytes : 4 * mib)
        || size != juce::int64(identity["byteLength"]))
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    if (!output.loadFileAsData(candidate) || candidate.getSize() != size_t(size))
        return juce::Result::fail("SDK.INPUT_READ_FAILED");
    if (juce::SHA256(candidate).toHexString() != identity["sha256"].toString())
        return juce::Result::fail("SDK.IDENTITY_MISMATCH");
    try {
        juce::MemoryInputStream stream(candidate, false);
        const auto reopened = packaged ? inspectSdkPackage(stream) : inspectSdkScore(candidate);
        if (!isSdkCandidateScore(reopened)) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    } catch (const std::exception& error) {
        return juce::Result::fail(juce::String::fromUTF8(error.what()));
    }
    return juce::Result::ok();
}

juce::Result prepareSdkPhraseCopy(const SdkScoreInspection& inspection, const juce::File& python, const juce::File& input,
                                SdkStagedScoreCopy& result) {
    result = {};
    if (!supportsSdkPhraseCopy(inspection) || !input.hasFileExtension("json"))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "offline-phrase-copy");
    const bool packaged = inspection.package != nullptr;
    request->setProperty("package", packaged);
    request->setProperty("version", "6.0.0");
    juce::var report;
    juce::MemoryBlock candidate;
    const auto status = stageSdkCandidateScore(inspection, python, std::move(request), {input}, report, candidate);
    if (status.failed()) return status;
    const auto* parts = report["parts"].getArray();
    if (!parts || parts->size() != 3) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    juce::StringArray summary{TRANS("Source ticks") + "  " + report["startTick"].toString()};
    const juce::StringArray roles{TRANS("Lead"), TRANS("Bass"), TRANS("Drums")};
    for (int i = 0; i < parts->size(); ++i) {
        const auto& part = parts->getReference(i);
        summary.add(roles[i] + "   " + part["track"].toString() + " / " + part["clip"].toString()
                    + "   " + TRANS("Notes") + "  " + part["notes"].toString());
    }
    result = {std::move(candidate), summary.joinIntoString("\n"), packaged, {}};
    return juce::Result::ok();
}

juce::Result prepareSdkAudioNoteCopy(const SdkScoreInspection& inspection, const juce::File& python,
        const juce::File& analysis, const SdkAudioNotePlacement& placement, SdkStagedScoreCopy& result) {
    result = {};
    if (inspection.package || !isSdkCandidateScore(inspection) || !analysis.hasFileExtension("json"))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (std::none_of(inspection.audioNoteTargets.begin(), inspection.audioNoteTargets.end(), [&](const auto& target) {
        return target.track == placement.track && target.clip == placement.clip;
    })) return juce::Result::fail(TRANS("Choose an enabled, empty melodic clip without take groups."));
    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("operation", "audio-note-copy");
    request->setProperty("package", false);
    request->setProperty("version", "6.0.0");
    request->setProperty("track", placement.track);
    request->setProperty("clip", placement.clip);
    request->setProperty("origin", placement.origin.trim());
    request->setProperty("grid", placement.grid.trim());
    juce::var report;
    juce::MemoryBlock candidate;
    const auto status = stageSdkCandidateScore(inspection, python, std::move(request), {analysis}, report, candidate);
    if (status.failed()) return status;
    const auto* notes = report["alignment"]["noteCandidates"].getArray();
    if (notes == nullptr || notes->isEmpty() || notes->size() > 64) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    const auto tick = [](const juce::var& value) {
        const auto denominator = value["denominator"].toString();
        return value["numerator"].toString() + (denominator == "1" ? juce::String{} : "/" + denominator);
    };
    juce::StringArray lines;
    for (const auto& note : *notes) {
        const auto grid = note["gridPreview"];
        lines.add(TRANS("MIDI pitch") + " " + note["midiPitch"].toString()
            + "   /   " + TRANS("Audio frames") + " [" + note["startFrame"].toString() + ", "
            + note["endFrameExclusive"].toString() + ")   /   " + TRANS("Source ticks") + " ["
            + tick(note["startSourceTick"]) + ", " + tick(note["endSourceTickExclusive"]) + ")"
            + "   ->   [" + grid["startTick"].toString() + ", " + grid["endTickExclusive"].toString() + ")");
    }
    result = {std::move(candidate), placement.track + " / " + placement.clip + "   /   "
        + TRANS("Notes") + " " + juce::String(notes->size()), false, lines.joinIntoString("\n")};
    return juce::Result::ok();
}

juce::Result prepareSdkMusicXmlCopy(const SdkScoreInspection& inspection, const juce::File& python,
                                  const juce::File& musicXml, const juce::File& mapping, SdkStagedScoreCopy& result) {
    result = {};
    const bool repeat = mapping != juce::File{};
    if (!supportsSdkMusicXmlCopy(inspection, repeat)
        || !musicXml.hasFileExtension("musicxml;xml") || (repeat && !mapping.hasFileExtension("json")))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    juce::Array<juce::File> inputs{musicXml};
    if (repeat) inputs.add(mapping);
    auto request = std::make_unique<juce::DynamicObject>();
    const bool packaged = inspection.package != nullptr;
    request->setProperty("operation", "musicxml-playback-copy");
    request->setProperty("package", packaged);
    request->setProperty("version", "6.0.0");
    request->setProperty("repeat", repeat);
    juce::var report;
    juce::MemoryBlock candidate;
    const auto status = stageSdkCandidateScore(inspection, python, std::move(request), inputs, report, candidate);
    if (status.failed()) return status;
    juce::StringArray summary;
    const auto action = [](const juce::var& value) {
        return value.toString() == "reuse" ? TRANS("Already matches")
            : value.toString() == "insert" ? TRANS("Add") : TRANS("None");
    };
    if (repeat) {
        summary.add(TRANS("Playback visits") + "  " + report["visits"].toString()
                    + "   /   " + TRANS("Ticks") + "  " + report["ticks"].toString());
        summary.add(action(report["action"]));
        juce::StringArray starts;
        if (const auto* visits = report["firstVisits"].getArray())
            for (const auto& start : *visits) starts.add(start.toString());
        if (int(report["visits"]) > starts.size()) starts.add("...");
        summary.add(TRANS("Visit start ticks") + "  " + starts.joinIntoString(", "));
        if (const auto* members = report["members"].getArray(); members && !members->isEmpty()) {
            summary.add(TRANS("Updated project members"));
            for (const auto& member : *members) summary.add(member.toString());
        }
    } else {
        summary.add(TRANS("First tempo") + "  " + report["bpm"].toString() + " BPM   /   " + action(report["action"]));
        summary.add(TRANS("Printed tempo mark") + "   " + action(report["notation"]));
    }
    const auto recording = report["recordingReview"];
    juce::String details;
    if (const auto* rows = recording["recordings"].getArray(); rows && !rows->isEmpty()) {
        summary.add(TRANS("Recorded audio regions verified") + "  " + juce::String(rows->size()));
        const auto interval = [](const juce::var& value) { return value[0].toString() + " - " + value[1].toString(); };
        juce::StringArray lines;
        for (const auto& row : *rows) {
            lines.add(row["regionId"].toString() + " / " + row["sampleRateHz"].toString() + " Hz");
            lines.add(TRANS("Source ticks") + "  " + interval(row["sourceTicks"]) + "   /   "
                      + TRANS("Source frames") + "  " + interval(row["sourceWindow"]));
            lines.add("SHA-256  " + row["wavSha256"].toString());
        }
        if (const auto* visits = recording["visits"].getArray()) {
            for (const auto& visit : *visits) {
                lines.add({});
                lines.add(TRANS("Visit") + "  " + visit["visitId"].toString());
                if (const auto* slices = visit["slices"].getArray()) {
                    for (const auto& row : *slices)
                        lines.add(row["regionId"].toString() + "   /   " + TRANS("Performance ticks") + "  "
                                  + interval(row["performanceTicks"]) + "   /   " + TRANS("Source frames") + "  "
                                  + interval(row["idealSourceFrames"]) + "   /   " + juce::translate(row["exhaustion"].toString()));
                    if (slices->isEmpty()) lines.add(TRANS("No recorded audio in this visit"));
                }
            }
        }
        details = lines.joinIntoString("\n");
    }
    result = {std::move(candidate), summary.joinIntoString("\n"), packaged, std::move(details)};
    return juce::Result::ok();
}

juce::Result saveSdkStagedScoreCopy(const juce::File& destination, const juce::Array<juce::File>& originals,
                               const SdkStagedScoreCopy& copy) {
    for (const auto& source : originals)
        if (auto status = checkSdkCopyDestination(destination, source); status.failed()) return status;
    if (!destination.hasFileExtension(copy.packaged ? "ostfp" : "ostf") || copy.bytes.isEmpty())
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    return writeExtractedFile(destination, {static_cast<const std::uint8_t*>(copy.bytes.getData()), copy.bytes.getSize()});
}

bool supportsSdkCore60Copy(const SdkScoreInspection& inspected) {
    return inspected.score && inspected.score->version == "5.4.0" && !inspected.package
        && inspected.originalLite.isEmpty();
}

juce::Result saveSdkEditedCopy(const juce::File& destination, const juce::File& original,
        const SdkScoreInspection& inspected, const juce::String& title, const std::vector<SdkVelocityEdit>& velocities,
        bool savePackage, const juce::File& python, const std::vector<SdkCopyProposal>& proposals,
        const juce::Array<juce::var>& audioComps, SdkScoreCopyFormat format, const std::optional<juce::String>& subtitleEdit) {
    const bool convert = format != SdkScoreCopyFormat::original;
    if (convert && savePackage) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (format == SdkScoreCopyFormat::core60 && !supportsSdkCore60Copy(inspected))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    if (convert && inspected.scoreUsesPackageAssets)
        return juce::Result::fail(TRANS("This score uses assets bound inside the project. Save a project copy to keep them."));
    if (!audioComps.isEmpty() && (!savePackage || !inspected.score
        || (inspected.score->version != "6.0.0" && inspected.score->version != "5.4.0")))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    const bool changeSubtitle = subtitleEdit && *subtitleEdit != inspected.subtitle;
    const bool hasEdits = !velocities.empty() || !proposals.empty() || !audioComps.isEmpty() || changeSubtitle;
    if (!savePackage && !hasEdits && !convert) return saveRetitledScore(destination, original, inspected, title);
    if (auto status = checkSdkCopyDestination(destination, original); status.failed()) return status;
    const auto extension = savePackage ? "ostfp" : "ostf";
    if (!destination.hasFileExtension(extension))
        return juce::Result::fail(TRANS("Choose a .") + juce::String(extension) + TRANS(" filename"));
    if (!inspected.score) return juce::Result::fail("SDK.INVALID_STRUCTURE");
    const bool newPackage = savePackage && !inspected.package;
    if (newPackage && (!canCreateSdkProject(inspected) || !audioComps.isEmpty()))
        return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
    const auto sameTitle = title == sdkScoreTitle(inspected);
    if (savePackage && !newPackage && sameTitle && !hasEdits)
        return writeExtractedFile(destination, inspected.package->original.copyBytes());

    auto request = std::make_unique<juce::DynamicObject>();
    request->setProperty("package", savePackage && !newPackage);
    if (newPackage) request->setProperty("newProjectTitle", title.trim().isEmpty() ? destination.getFileNameWithoutExtension() : title);
    request->setProperty("version", juce::String(inspected.score->version));
    request->setProperty("title", sameTitle ? juce::var{} : juce::var(title));
    if (changeSubtitle) request->setProperty("subtitle", subtitleEdit->isEmpty() ? juce::var{} : juce::var(*subtitleEdit));
    if (convert) {
        request->setProperty("copyVersion", format == SdkScoreCopyFormat::editable52 ? "5.2.0"
            : format == SdkScoreCopyFormat::core60 ? "6.0.0" : "5.4.0");
        const bool relocating = inspected.package != nullptr || original.getParentDirectory() != destination.getParentDirectory();
        request->setProperty("relocating", relocating);
        if (format == SdkScoreCopyFormat::core60 && !relocating) {
            request->setProperty("resourceDirectory", original.getParentDirectory().getFullPathName());
            request->setProperty("destinationName", destination.getFileName());
        }
    }
    juce::Array<juce::var> changes;
    for (const auto& edit : velocities) {
        // These IDs come from the immutable projection. Never truncate an identifier at an embedded NUL.
        if (edit.trackId.find('\0') != std::string::npos || edit.clipId.find('\0') != std::string::npos
            || edit.noteId.find('\0') != std::string::npos) return juce::Result::fail("SDK.UNSUPPORTED_FORMAT");
        auto row = std::make_unique<juce::DynamicObject>();
        row->setProperty("track", juce::String(edit.trackId));
        row->setProperty("clip", juce::String(edit.clipId));
        row->setProperty("note", juce::String(edit.noteId));
        row->setProperty("before", edit.before ? juce::var(*edit.before) : juce::var{});
        row->setProperty("after", edit.after);
        row->setProperty("group", edit.group);
        row->setProperty("take", edit.take);
        row->setProperty("comp", edit.comp);
        if (edit.rangeKind.isNotEmpty()) {
            row->setProperty("rangeKind", edit.rangeKind);
            row->setProperty("rangeId", edit.rangeId);
        }
        changes.add(juce::var(row.release()));
    }
    request->setProperty("velocities", changes);
    juce::Array<juce::var> tools;
    for (const auto& proposal : proposals) {
        auto row = std::make_unique<juce::DynamicObject>();
        row->setProperty("operation", proposal.kind == SdkCopyProposal::split ? "split-notes" : "edit-scale");
        row->setProperty("track", proposal.track);
        row->setProperty("clip", proposal.clip);
        row->setProperty("note", proposal.note);
        row->setProperty("start", proposal.start);
        row->setProperty("end", proposal.end);
        row->setProperty("wire", proposal.wire);
        row->setProperty("newIds", proposal.newNoteIds);
        tools.add(juce::var(row.release()));
    }
    request->setProperty("proposals", tools);
    request->setProperty("audioComps", audioComps);
    AnalysisWorkspace workspace;
    const auto run = runSdkWorker(inspected, python, savePackage && !newPackage, juce::var(request.release()), workspace);
    if (run.failed()) return run;
    const auto output = workspace.dir.getChildFile("output");
    const auto size = output.getSize();
    if (size <= 0 || size > static_cast<juce::int64>(savePackage ? limits.archiveBytes : 4 * mib))
        return juce::Result::fail("SDK.RESOURCE_LIMIT");
    juce::MemoryBlock data;
    if (!output.loadFileAsData(data) || data.getSize() != size_t(size)) return juce::Result::fail("SDK.INPUT_READ_FAILED");
    try {
        juce::MemoryInputStream stream(data, false);
        if (format == SdkScoreCopyFormat::editable52) {
            std::unique_ptr<OstfpPreview> editable;
            if (auto read = readOstfPreview(stream, editable); read.failed()) return read;
            if (editable->sourceVersion != "5.2.0" || editable->title != title
                || (changeSubtitle && editable->songInformation().subtitle != *subtitleEdit))
                return juce::Result::fail("SDK.INVALID_STRUCTURE");
        } else {
            const auto reopened = savePackage ? inspectSdkPackage(stream) : inspectSdkScore(data);
            const auto expected = format == SdkScoreCopyFormat::baseline54 ? "5.4.0"
                : format == SdkScoreCopyFormat::core60 ? "6.0.0" : inspected.score->version;
            if (reopened.score->version != expected || sdkScoreTitle(reopened) != title || (changeSubtitle && reopened.subtitle != *subtitleEdit))
                return juce::Result::fail("SDK.INVALID_STRUCTURE");
            if (newPackage && sameTitle && !hasEdits && reopened.scoreBytes != inspected.scoreBytes)
                return juce::Result::fail("SDK.IDENTITY_MISMATCH");
        }
    } catch (const std::exception& e) { return juce::Result::fail(juce::String::fromUTF8(e.what())); }
    const auto* bytes = static_cast<const std::uint8_t*>(data.getData());
    return writeExtractedFile(destination, {bytes, data.getSize()});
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
