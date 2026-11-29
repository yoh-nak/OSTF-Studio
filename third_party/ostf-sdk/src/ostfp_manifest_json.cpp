#include "ostf/ostfp_manifest_json.hpp"

#include <jsoncons/json.hpp>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <numeric>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace ostf {
namespace {
using Json = jsoncons::json;

[[noreturn]] void invalid() { throw ByteError("SDK.INVALID_MANIFEST"); }

const Json& required(const Json& object, const char* name) {
    if (!object.is_object() || !object.contains(name)) invalid();
    return object.at(name);
}

std::string text(const Json& object, const char* name) {
    const auto& value = required(object, name);
    if (!value.is_string()) invalid();
    return value.as<std::string>();
}

std::string optionalText(const Json& object, const char* name) {
    return object.contains(name) ? text(object, name) : std::string{};
}

OstfpMemberDeclaration member(const Json& object, const char* sizeField) {
    OstfpMemberDeclaration result{text(object, "path"), text(object, "sha256"), std::nullopt};
    if (sizeField) {
        const auto& length = required(object, sizeField);
        if (!length.is_uint64() || length.as<std::uint64_t>() > 9'007'199'254'740'991ULL) invalid();
        result.byteLength = length.as<std::uint64_t>();
    }
    return result;
}

std::vector<OstfpMemberDeclaration> members(const Json& manifest, const char* field, const char* sizeField,
                                           bool optional = false, bool withAssetIds = false) {
    if (optional && !manifest.contains(field)) return {};
    const auto& entries = required(manifest, field);
    if (!entries.is_array()) invalid();
    std::vector<OstfpMemberDeclaration> result;
    result.reserve(entries.size());
    std::unordered_set<std::string> ids;
    for (const auto& row : entries.array_range()) {
        auto declaration = member(row, sizeField);
        if (withAssetIds) {
            declaration.assetId = text(row, "id");
            if (declaration.assetId.empty() || !ids.insert(declaration.assetId).second) invalid();
            declaration.purpose = optionalText(row, "purpose");
            declaration.mediaType = optionalText(row, "mediaType");
        }
        if (std::string_view(field) == "documents") {
            declaration.role = optionalText(row, "role");
            declaration.family = optionalText(row, "family");
            declaration.version = optionalText(row, "version");
        }
        result.push_back(std::move(declaration));
    }
    return result;
}

void rejectDuplicateKeys(const std::string& source, const jsoncons::json_options& options) {
    using Event = jsoncons::staj_event_type;
    std::vector<std::unordered_set<std::string>> objects;
    for (jsoncons::json_string_cursor cursor(source, options); !cursor.done(); cursor.next()) {
        const auto& event = cursor.current();
        switch (event.event_type()) {
        case Event::begin_object:
            objects.emplace_back();
            break;
        case Event::end_object:
            objects.pop_back();
            break;
        case Event::key:
            if (!objects.back().insert(event.get<std::string>()).second) invalid();
            break;
        default:
            break;
        }
    }
}

void decodeBindings(const Json& root, OstfpManifestProjection& manifest) {
    const auto& rows = required(root, "bindings");
    if (!rows.is_array()) invalid();
    std::unordered_set<std::string_view> documents{manifest.score.path};
    for (const auto& document : manifest.documents) documents.insert(document.path);
    std::unordered_set<std::string_view> assets;
    for (const auto& asset : manifest.assets) assets.insert(asset.assetId);
    std::set<std::tuple<std::string, std::string, std::string>> keys;
    for (const auto& row : rows.array_range()) {
        OstfpResourceBinding binding{text(row, "documentPath"), text(row, "resourceKind"),
            text(row, "resourceId"), text(row, "assetId")};
        if (!documents.count(binding.documentPath) || !assets.count(binding.assetId) ||
            binding.resourceKind.empty() || binding.resourceId.empty() ||
            !keys.emplace(binding.documentPath, binding.resourceKind, binding.resourceId).second) invalid();
        manifest.bindings.push_back(std::move(binding));
    }
}

Json parseDocument(const ByteSequence& document) {
    const auto bytes = document.copyBytes();
    const std::string source(bytes.begin(), bytes.end());
    const auto options = jsoncons::json_options{}.allow_comments(false).max_nesting_depth(64);
    rejectDuplicateKeys(source, options);
    return Json::parse(source, options);
}

template<class Read>
auto readManifestJson(const ByteSequence& bytes, Read read) {
    try {
        return read(parseDocument(bytes));
    } catch (const jsoncons::ser_error& error) {
        if (error.code() == jsoncons::json_errc::max_nesting_depth_exceeded) throw ByteError("SDK.RESOURCE_LIMIT");
        invalid();
    }
}

const OstfpResourceBinding* findBinding(const OstfpManifestProjection& manifest, std::string_view documentPath,
    std::string_view resourceKind, std::string_view resourceId) {
    for (const auto& binding : manifest.bindings) {
        if (binding.documentPath == documentPath && binding.resourceKind == resourceKind &&
            binding.resourceId == resourceId) return &binding;
    }
    return nullptr;
}

void checkDependencies(const Json& rows, const std::unordered_set<std::string>& ids) {
    struct Node {
        std::size_t remaining = 0;
        std::vector<Node*> dependants;
    };
    std::unordered_map<std::string, Node> graph;
    for (const auto& id : ids) graph.try_emplace(id);
    std::vector<Node*> ready;
    for (const auto& row : rows.array_range()) {
        auto& node = graph.at(text(row, "id"));
        if (row.contains("dependencies")) {
            const auto& dependencies = row.at("dependencies");
            if (!dependencies.is_array()) invalid();
            std::unordered_set<std::string> seen;
            for (const auto& dependency : dependencies.array_range()) {
                if (!dependency.is_string()) invalid();
                auto id = dependency.as<std::string>();
                const auto target = graph.find(id);
                if (target == graph.end() || !seen.insert(std::move(id)).second) invalid();
                target->second.dependants.push_back(&node);
                ++node.remaining;
            }
        }
        if (node.remaining == 0) ready.push_back(&node);
    }
    for (std::size_t cursor = 0; cursor < ready.size(); ++cursor) {
        for (auto* dependant : ready[cursor]->dependants) {
            if (--dependant->remaining == 0) ready.push_back(dependant);
        }
    }
    if (ready.size() != graph.size()) invalid();
}

void checkDeclaration(const Json& root, const char* field, std::string_view id,
    std::string_view kind, const OstfpMemberDeclaration& asset) {
    const bool core = kind == "coreResource";
    const bool production = kind == "productionAsset";
    const bool companion = !core && !production;
    const auto& rows = required(root, field);
    if (!rows.is_array()) invalid();
    std::unordered_set<std::string> ids;
    bool found = false;
    for (const auto& row : rows.array_range()) {
        const auto rowId = text(row, "id");
        if (rowId.empty() || !ids.insert(rowId).second) invalid();
        if (rowId != id) continue;
        found = true;
        if (text(row, "uri").empty()) invalid();
        if (!core && !row.contains("sha256")) invalid();
        if (companion && (text(row, "mediaType").empty() || !row.contains("byteLength"))) invalid();
        const auto type = text(row, production ? "purpose" : "kind");
        const auto is = [&](std::initializer_list<std::string_view> allowed) {
            return std::find(allowed.begin(), allowed.end(), type) != allowed.end();
        };
        if (!(core ? is({"audio", "midi", "text", "other"}) :
            production ? is({"pluginState", "renderedAudio", "other", "audioSource"}) :
            kind == "dspResource" ? is({"coefficients", "state", "evidence", "other"}) :
            kind == "expressionResource" ? is({"vocabulary", "calibration", "mapping", "evidence", "other"}) :
            kind == "generationResource" ? is({"snapshot-project", "engine-state", "parameters", "evidence", "other"}) :
            is({"source", "reference", "output", "recipe", "state", "environment", "evidence", "document", "other"}))) invalid();
        if ((row.contains("sha256") && text(row, "sha256") != asset.sha256) ||
            (row.contains("mediaType") && text(row, "mediaType") != asset.mediaType) ||
            (row.contains("purpose") && text(row, "purpose") != asset.purpose)) invalid();
        if (row.contains("byteLength")) {
            const auto& length = row.at("byteLength");
            if (!length.is_uint64() || length.as<std::uint64_t>() != asset.byteLength) invalid();
        }
    }
    if (!found) invalid();
    if (kind == "reproducibilityResource") checkDependencies(rows, ids);
}

struct RegistryProfile {
    std::string_view role, family, resourceKind, baseline, candidate;
    const char* field;
};

constexpr RegistryProfile profiles[] = {
    {"productionSession", "OSTF-Production-Session", "productionAsset", "0.7.0", "0.8.0", "assets"},
    {"dsp", "OSTF-Portable-DSP", "dspResource", "1.0.0", "1.1.0", "resources"},
    {"expression", "OSTF-Musical-Expression", "expressionResource", "1.0.0", "1.1.0", "resources"},
    {"generation", "OSTF-Generative-Music", "generationResource", "1.1.0", "", "resources"},
    {"reproducibility", "OSTF-Reproducibility", "reproducibilityResource", "1.0.0", "", "resources"},
};

template<class SelectAsset>
ByteSequence readAsset(const OstfpStoredZipInspection& archive, SelectAsset selectAsset,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    std::optional<std::string> path;
    verifyOstfpManifestMembers(archive, [&](const ByteSequence& bytes) {
        auto manifest = decodeOstfpManifestJson(bytes);
        const auto id = selectAsset(manifest);
        for (const auto& asset : manifest.assets) {
            if (asset.assetId == id) path = asset.path;
        }
        return manifest;
    }, maxManifestBytes, maxMemberBytes);
    if (!path) throw ByteError("SDK.ASSET_NOT_FOUND");
    return archive.readMember(*path, maxMemberBytes);
}
}

namespace {
OstfpManifestProjection projectManifest(const Json& root) {
    const auto& score = required(root, "score");
    OstfpManifestProjection manifest{text(root, "packageFormat"), text(root, "packageVersion"), text(score, "format"),
        text(score, "version"), member(score, nullptr), members(root, "documents", nullptr),
        members(root, "assets", "sizeBytes", false, true), members(root, "history", "byteLength", true)};
    decodeBindings(root, manifest);
    return manifest;
}

OstfpDeclaredVersions declaredVersions(const Json& root) {
    const auto& score = required(root, "score");
    if (text(root, "packageFormat") != "OSTFP" || text(score, "format") != "OSTF") invalid();
    OstfpDeclaredVersions versions{text(root, "packageVersion"), text(score, "version")};
    if (versions.packageVersion.empty() || versions.scoreVersion.empty()) invalid();
    return versions;
}
}

OstfpManifestProjection decodeOstfpManifestJson(const ByteSequence& manifest) {
    return readManifestJson(manifest, projectManifest);
}

OstfpDeclaredVersions identifyOstfpDeclaredVersions(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes) {
    return readManifestJson(archive.readMember("manifest.json", maxManifestBytes), declaredVersions);
}

std::string identifyOstfScoreVersion(const ByteSequence& score) {
    return readManifestJson(score, [](const Json& root) {
        if (text(root, "format") != "OSTF") invalid();
        auto version = text(root, "version");
        if (version.empty()) invalid();
        return version;
    });
}

namespace {
constexpr std::int64_t maxScoreTick = 9'007'199'254'740'991LL;

std::int64_t integerField(const Json& object, const char* name, std::int64_t minimum, std::int64_t maximum) {
    const auto& field = required(object, name);
    if (!field.is_number()) invalid();
    const auto number = field.as<double>();
    if (!(number >= minimum && number <= maximum) || std::floor(number) != number) invalid();
    return static_cast<std::int64_t>(number);
}

bool enabledField(const Json& object) {
    if (!object.contains("enabled")) return true;
    const auto& enabled = object.at("enabled");
    if (!enabled.is_bool()) invalid();
    return enabled.as<bool>();
}

std::optional<std::string> optionalString(const Json& object, const char* name) {
    if (!object.contains(name)) return std::nullopt;
    return text(object, name);
}

OstfKeyOverview keyOverview(const Json& key) {
    OstfKeyOverview result{text(key, "state"), {}, {}, optionalString(key, "label")};
    if (result.state == "tonal") {
        const auto& tonic = required(key, "tonic");
        const auto step = text(tonic, "step");
        if (step.size() != 1 || step.front() < 'A' || step.front() > 'G') invalid();
        result.tonic = OstfSpelledPitchClass{step.front(), static_cast<std::int8_t>(integerField(tonic, "alter", -2, 2))};
        result.mode = text(key, "mode");
        if (result.mode->empty()) invalid();
    } else if ((result.state != "atonal" && result.state != "unspecified") ||
               key.contains("tonic") || key.contains("mode")) invalid();
    return result;
}

OstfTimelineOverview timelineOverview(const Json& timeline, const Json& song) {
    OstfTimelineOverview result;
    const auto& tempos = required(timeline, "tempoChanges");
    const auto& meters = required(timeline, "meterChanges");
    if (!tempos.is_array() || tempos.empty() || !meters.is_array() || meters.empty()) invalid();
    for (const auto& tempo : tempos.array_range()) {
        const auto& bpmField = required(tempo, "bpm");
        if (!bpmField.is_number()) invalid();
        const auto bpm = bpmField.as<double>();
        if (!(bpm > 0 && bpm <= 1000)) invalid();
        result.tempos.push_back({static_cast<std::uint64_t>(integerField(tempo, "at", 0, maxScoreTick)), bpm});
    }
    for (const auto& meter : meters.array_range()) {
        const auto numerator = integerField(meter, "numerator", 1, 64);
        const auto denominator = integerField(meter, "denominator", 1, 64);
        if ((denominator & (denominator - 1)) != 0) invalid();
        OstfMeterOverview entry{static_cast<std::uint64_t>(integerField(meter, "at", 0, maxScoreTick)),
            static_cast<std::uint8_t>(numerator), static_cast<std::uint8_t>(denominator), {}};
        if (meter.contains("beatGroups")) {
            const auto& groups = meter.at("beatGroups");
            if (!groups.is_array() || groups.empty() || groups.size() > 64) invalid();
            unsigned sum = 0;
            for (const auto& group : groups.array_range()) {
                if (!group.is_number()) invalid();
                const auto size = group.as<double>();
                if (!(size >= 1 && size <= 64) || std::floor(size) != size) invalid();
                entry.beatGroups.push_back(static_cast<std::uint8_t>(size));
                sum += entry.beatGroups.back();
            }
            if (sum != numerator) invalid();
        }
        result.meters.push_back(std::move(entry));
    }
    if (timeline.contains("duration")) result.durationTicks = integerField(timeline, "duration", 0, maxScoreTick);
    if (timeline.contains("barOrigin")) result.barOriginTick = integerField(timeline, "barOrigin", 0, maxScoreTick);
    const auto& sections = required(timeline, "sections");
    if (!sections.is_array()) invalid();
    for (const auto& section : sections.array_range()) {
        auto id = text(section, "id"), name = text(section, "name");
        if (id.empty() || name.empty()) invalid();
        const auto start = integerField(section, "start", 0, maxScoreTick);
        const auto duration = integerField(section, "duration", 1, maxScoreTick - start);
        result.sections.push_back({std::move(id), std::move(name), static_cast<std::uint64_t>(start),
            static_cast<std::uint64_t>(duration), optionalString(section, "role")});
    }
    if (song.contains("key")) result.initialKey = keyOverview(song.at("key"));
    if (timeline.contains("keyChanges")) {
        const auto& changes = timeline.at("keyChanges");
        if (!changes.is_array()) invalid();
        for (const auto& change : changes.array_range()) {
            auto id = text(change, "id");
            if (id.empty()) invalid();
            result.keyChanges.push_back({std::move(id), static_cast<std::uint64_t>(integerField(change, "at", 1, maxScoreTick)),
                keyOverview(required(change, "key")), optionalString(change, "label")});
        }
    }
    return result;
}

OstfNoteOverview noteOverview(const Json& note, std::int64_t clipStart,
    const std::unordered_set<std::string>& slots) {
    auto id = text(note, "id");
    if (id.empty() || note.contains("pitch") == note.contains("soundSlotId")) invalid();
    const auto relative = integerField(note, "start", -clipStart, maxScoreTick - clipStart);
    const auto duration = integerField(note, "duration", 1, maxScoreTick);
    OstfNoteOverview result{std::move(id), relative, static_cast<std::uint64_t>(clipStart + relative),
        static_cast<std::uint64_t>(duration), {}, {}, {}, enabledField(note)};
    if (note.contains("pitch")) {
        result.pitch = static_cast<std::uint8_t>(integerField(note, "pitch", 0, 127));
    } else {
        auto slotId = text(note, "soundSlotId");
        if (!slots.count(slotId)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
        result.soundSlotId = std::move(slotId);
    }
    if (note.contains("velocity")) result.velocity = static_cast<std::uint8_t>(integerField(note, "velocity", 1, 127));
    return result;
}
}

OstfScoreOverview inspectOstfScoreOverview(const ByteSequence& score) {
    try {
        return readManifestJson(score, [](const Json& root) {
            auto version = text(root, "version");
            if (text(root, "format") != "OSTF" || (version != "5.4.0" && version != "6.0.0"))
                throw ByteError("SDK.UNSUPPORTED_FORMAT");
            const auto ticks = integerField(root, "ppq", 1, 960000);
            const auto& song = required(root, "song");
            OstfScoreOverview overview{std::move(version), text(song, "title"),
                static_cast<std::uint32_t>(ticks), {}};
            overview.timeline = timelineOverview(required(root, "timeline"), song);
            const auto& tracks = required(root, "tracks");
            if (!tracks.is_array()) invalid();
            const auto& soundSlots = required(root, "soundSlots");
            if (!soundSlots.is_array()) invalid();
            std::unordered_set<std::string> slots;
            for (const auto& slot : soundSlots.array_range()) {
                auto id = text(slot, "id");
                if (id.empty() || !slots.insert(std::move(id)).second) invalid();
            }
            std::unordered_set<std::string> ids;
            overview.tracks.reserve(tracks.size());
            for (const auto& track : tracks.array_range()) {
                auto id = text(track, "id");
                const auto& clips = required(track, "clips");
                if (id.empty() || !ids.insert(id).second || !clips.is_array()) invalid();
                OstfTrackOverview entry{std::move(id), text(track, "name"), clips.size()};
                entry.clips.reserve(clips.size());
                std::unordered_set<std::string> clipIds;
                for (const auto& clip : clips.array_range()) {
                    auto clipId = text(clip, "id");
                    const auto& notes = required(clip, "notes");
                    if (clipId.empty() || !clipIds.insert(clipId).second || !notes.is_array()) invalid();
                    std::optional<std::string> name;
                    if (clip.contains("name")) name = text(clip, "name");
                    const auto start = integerField(clip, "start", 0, maxScoreTick);
                    OstfClipOverview clipEntry{std::move(clipId), std::move(name), static_cast<std::uint64_t>(start),
                        static_cast<std::uint64_t>(integerField(clip, "duration", 1, maxScoreTick)),
                        enabledField(clip), notes.size()};
                    clipEntry.notes.reserve(notes.size());
                    for (const auto& note : notes.array_range()) clipEntry.notes.push_back(noteOverview(note, start, slots));
                    entry.clips.push_back(std::move(clipEntry));
                }
                overview.tracks.push_back(std::move(entry));
            }
            return overview;
        });
    } catch (const ByteError& error) {
        if (std::string_view(error.code()) == "SDK.INVALID_MANIFEST") throw ByteError("SDK.INVALID_STRUCTURE");
        throw;
    }
}

namespace {
template<class Visit>
void forEachTempoSegment(const OstfScoreOverview& score, std::uint64_t startTick, std::uint64_t endTick, Visit visit) {
    if (startTick > endTick || endTick > static_cast<std::uint64_t>(maxScoreTick))
        throw ByteError("SDK.INVALID_ARGUMENT");
    if (score.ppq == 0 || score.ppq > 960000) throw ByteError("SDK.INVALID_STRUCTURE");
    const auto& tempos = score.timeline.tempos;
    std::uint64_t previous = 0;
    for (std::size_t index = 0; index < tempos.size(); ++index) {
        const auto& tempo = tempos[index];
        if (tempo.atTick > static_cast<std::uint64_t>(maxScoreTick) || (index != 0 && tempo.atTick <= previous) ||
            !(tempo.bpm > 0 && tempo.bpm <= 1000)) throw ByteError("SDK.INVALID_STRUCTURE");
        previous = tempo.atTick;
    }
    if (startTick == endTick) return;
    const auto firstLater = std::upper_bound(tempos.begin(), tempos.end(), startTick,
        [](auto tick, const auto& tempo) { return tick < tempo.atTick; });
    if (firstLater == tempos.begin()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
    auto active = std::prev(firstLater);
    auto tick = startTick;
    for (auto next = firstLater; tick < endTick; ++next) {
        const auto boundary = next == tempos.end() ? endTick : std::min(endTick, next->atTick);
        visit(boundary - tick, active->bpm);
        tick = boundary;
        if (tick == endTick) break;
        active = next;
    }
}

std::uint64_t multiply(std::uint64_t left, std::uint64_t right) {
    if (right != 0 && left > std::numeric_limits<std::uint64_t>::max() / right)
        throw ByteError("SDK.RESOURCE_LIMIT");
    return left * right;
}

void reduce(std::uint64_t& left, std::uint64_t& right) {
    const auto divisor = std::gcd(left, right);
    left /= divisor;
    right /= divisor;
}

OstfSampleFrameFraction frameSegment(std::uint64_t ticks, double bpm, std::uint32_t ppq, std::uint32_t rate) {
    static_assert(std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53);
    int exponent = 0;
    const auto significand = std::frexp(bpm, &exponent);
    auto bpmInteger = static_cast<std::uint64_t>(std::ldexp(significand, 53));
    auto power = exponent - 53;
    while ((bpmInteger & 1) == 0) {
        bpmInteger >>= 1;
        ++power;
    }
    std::uint64_t factors[] = {60, rate, ticks};
    auto quarter = static_cast<std::uint64_t>(ppq);
    for (auto& factor : factors) {
        reduce(factor, quarter);
        reduce(factor, bpmInteger);
        while (power > 0 && (factor & 1) == 0) {
            factor >>= 1;
            --power;
        }
    }
    while (power < 0 && (quarter & 1) == 0) {
        quarter >>= 1;
        ++power;
    }
    if (power <= -64 || power >= 64) throw ByteError("SDK.RESOURCE_LIMIT");
    auto numerator = multiply(multiply(factors[0], factors[1]), factors[2]);
    auto denominator = multiply(quarter, bpmInteger);
    if (power < 0) numerator = multiply(numerator, std::uint64_t{1} << -power);
    else denominator = multiply(denominator, std::uint64_t{1} << power);
    return {numerator, denominator};
}
}

double ostfElapsedScoreSeconds(const OstfScoreOverview& score, std::uint64_t startTick, std::uint64_t endTick) {
    long double seconds = 0;
    forEachTempoSegment(score, startTick, endTick, [&](std::uint64_t ticks, double bpm) {
        seconds += (60.0L * ticks / score.ppq) / bpm;
    });
    const auto result = static_cast<double>(seconds);
    if (!std::isfinite(result)) throw ByteError("SDK.RESOURCE_LIMIT");
    return result;
}

OstfSampleFrameFraction ostfElapsedSampleFrames(const OstfScoreOverview& score,
    std::uint64_t startTick, std::uint64_t endTick, std::uint32_t sampleRateHz) {
    if (sampleRateHz == 0 || sampleRateHz > 768000) throw ByteError("SDK.INVALID_ARGUMENT");
    OstfSampleFrameFraction result{0, 1};
    forEachTempoSegment(score, startTick, endTick, [&](std::uint64_t ticks, double bpm) {
        const auto segment = frameSegment(ticks, bpm, score.ppq, sampleRateHz);
        const auto shared = std::gcd(result.denominator, segment.denominator);
        const auto left = multiply(result.numerator, segment.denominator / shared);
        const auto right = multiply(segment.numerator, result.denominator / shared);
        if (right > std::numeric_limits<std::uint64_t>::max() - left) throw ByteError("SDK.RESOURCE_LIMIT");
        auto numerator = left + right;
        auto cancel = shared;
        reduce(numerator, cancel);
        result = {numerator, multiply(result.denominator / shared, multiply(segment.denominator / shared, cancel))};
    });
    return result;
}

OstfpReadOnlyScore prepareOstfpReadOnlyScore(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    OstfpDeclaredVersions versions;
    auto score = verifyOstfpManifestMembers(archive, [&](const ByteSequence& manifest) {
        return readManifestJson(manifest, [&](const Json& root) {
            versions = declaredVersions(root);
            if (classifyOstfpVersions(versions.packageVersion, versions.scoreVersion) == OstfpVersionFamily::unsupported)
                throw ByteError("SDK.UNSUPPORTED_FORMAT");
            return projectManifest(root);
        });
    }, maxManifestBytes, maxMemberBytes);
    if (identifyOstfScoreVersion(score) != versions.scoreVersion) invalid();
    return {classifyOstfpVersions(versions.packageVersion, versions.scoreVersion), std::move(score)};
}

ByteSequence readOstfpEmbeddedAsset(const OstfpStoredZipInspection& archive, std::string_view assetId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    return readAsset(archive, [assetId](const auto&) { return assetId; }, maxManifestBytes, maxMemberBytes);
}

ByteSequence readOstfpBoundResource(const OstfpStoredZipInspection& archive, std::string_view documentPath,
    std::string_view resourceKind, std::string_view resourceId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    return readAsset(archive, [&](const auto& manifest) -> std::string_view {
        const auto* binding = findBinding(manifest, documentPath, resourceKind, resourceId);
        return binding ? std::string_view(binding->assetId) : std::string_view{};
    }, maxManifestBytes, maxMemberBytes);
}

ByteSequence readOstfpDeclaredResource(const OstfpStoredZipInspection& archive, std::string_view documentPath,
    std::string_view resourceKind, std::string_view resourceId,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    return readAsset(archive, [&](const auto& manifest) -> std::string_view {
        const auto* binding = findBinding(manifest, documentPath, resourceKind, resourceId);
        if (!binding) return {};
        const char* field = "resources";
        try {
            const auto root = parseDocument(archive.readMember(documentPath, maxMemberBytes));
            if (documentPath == manifest.score.path) {
                if (resourceKind != "coreResource" || text(root, "format") != manifest.scoreFormat ||
                    text(root, "version") != manifest.scoreVersion) invalid();
            } else {
                const auto document = std::find_if(manifest.documents.begin(), manifest.documents.end(),
                    [&](const auto& entry) { return entry.path == documentPath; });
                const RegistryProfile* profile = nullptr;
                for (const auto& entry : profiles) {
                    if (entry.role == document->role && entry.family == document->family) profile = &entry;
                }
                if (!profile) throw ByteError("SDK.UNSUPPORTED_FORMAT");
                const auto version = manifest.packageVersion == "1.4.0" ? profile->baseline : profile->candidate;
                if (version.empty() || version != document->version) throw ByteError("SDK.UNSUPPORTED_FORMAT");
                if (resourceKind != profile->resourceKind) invalid();
                field = profile->field;
                if (text(root, "profile") != document->family || text(root, "profileVersion") != document->version) invalid();
            }
            for (const auto& asset : manifest.assets) {
                if (asset.assetId == binding->assetId) checkDeclaration(root, field, resourceId, resourceKind, asset);
            }
        } catch (const jsoncons::ser_error& error) {
            if (error.code() == jsoncons::json_errc::max_nesting_depth_exceeded) throw ByteError("SDK.RESOURCE_LIMIT");
            invalid();
        }
        return binding->assetId;
    }, maxManifestBytes, maxMemberBytes);
}

} // namespace ostf
