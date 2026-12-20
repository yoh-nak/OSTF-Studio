#include "ostfp_external_asset_assessment.hpp"

#include <jsoncons/json.hpp>
#include "score_decimal_clock.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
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

void decodeBindings(const Json& root, OstfpManifestProjection& manifest, detail::OpeningAssetContext* opening) {
    const auto& rows = required(root, "bindings");
    if (!rows.is_array()) invalid();
    std::unordered_map<std::string_view, std::string_view> documentRoles{{manifest.score.path, {}}};
    for (const auto& document : manifest.documents) documentRoles.emplace(document.path, document.role);
    std::unordered_set<std::string_view> assets;
    for (const auto& asset : manifest.assets) assets.insert(asset.assetId);
    std::set<std::tuple<std::string, std::string, std::string>> keys;
    for (const auto& row : rows.array_range()) {
        OstfpResourceBinding binding{text(row, "documentPath"), text(row, "resourceKind"),
            text(row, "resourceId"), text(row, "assetId")};
        if (binding.resourceKind.empty() || binding.resourceId.empty()) invalid();
        const char* cause = nullptr;
        const auto document = documentRoles.find(binding.documentPath);
        // Opaque supplements and metadata may be carried intact, but provide no standard registry.
        if (!assets.count(binding.assetId)) cause = "Binding asset ID is not declared.";
        else if (document == documentRoles.end() ||
                 (opening && (document->second == "supplement" || document->second == "metadata")))
            cause = "Binding document has no declared resource registry.";
        else if (!keys.emplace(binding.documentPath, binding.resourceKind, binding.resourceId).second)
            cause = "Binding resource is declared more than once for this document and kind.";
        if (cause) {
            if (!opening) invalid();
            opening->invalidBinding.emplace(manifest.bindings.size(), cause);
        }
        manifest.bindings.push_back(std::move(binding));
        if (cause) break;
    }
}

Json parseDocument(const ByteSequence& document, bool losslessNumbers = false) {
    const auto bytes = document.copyBytes();
    const std::string source(bytes.begin(), bytes.end());
    const auto options = jsoncons::json_options{}.allow_comments(false).max_nesting_depth(64).lossless_number(losslessNumbers);
    rejectDuplicateKeys(source, options);
    return Json::parse(source, options);
}

template<class Read>
auto readManifestJson(const ByteSequence& bytes, Read read, bool losslessNumbers = false) {
    try {
        return read(parseDocument(bytes, losslessNumbers));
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

bool matchesBindingMetadata(const Json& row, const OstfpMemberDeclaration& asset) {
    const auto matches = [&](const char* field, const std::string& value) {
        return !row.contains(field) || (row.at(field).is_string() && row.at(field).as<std::string>() == value);
    };
    return matches("sha256", asset.sha256) && matches("mediaType", asset.mediaType) && matches("purpose", asset.purpose) &&
        (!row.contains("byteLength") ||
            (row.at("byteLength").is_uint64() && row.at("byteLength").as<std::uint64_t>() == asset.byteLength));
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
        if (!matchesBindingMetadata(row, asset)) invalid();
    }
    if (!found) invalid();
    if (kind == "reproducibilityResource") checkDependencies(rows, ids);
}

struct RegistryProfile {
    std::string_view role, family, resourceKind, baseline, candidate;
    const char* field;
};

constexpr RegistryProfile productionProfile{
    "productionSession", "OSTF-Production-Session", "productionAsset", "0.7.0", "0.8.0", "assets"};
constexpr RegistryProfile dspProfile{
    "dsp", "OSTF-Portable-DSP", "dspResource", "1.0.0", "1.1.0", "resources"};
constexpr RegistryProfile expressionProfile{
    "expression", "OSTF-Musical-Expression", "expressionResource", "1.0.0", "1.1.0", "resources"};
constexpr RegistryProfile profiles[] = {
    productionProfile,
    dspProfile,
    expressionProfile,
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
OstfpManifestProjection projectManifest(const Json& root, detail::OpeningAssetContext* opening = nullptr) {
    const auto& score = required(root, "score");
    OstfpManifestProjection manifest{text(root, "packageFormat"), text(root, "packageVersion"), text(score, "format"),
        text(score, "version"), member(score, nullptr), members(root, "documents", nullptr),
        members(root, "assets", "sizeBytes", false, true), members(root, "history", "byteLength", true)};
    decodeBindings(root, manifest, opening);
    return manifest;
}

detail::OpeningVersionAssessment assessDeclaredVersions(const Json& root) {
    const auto stringField = [](const Json& object, const char* field) {
        return object.contains(field) && object.at(field).is_string()
            ? object.at(field).as<std::string>() : std::string{};
    };
    if (!root.is_object()) return {std::nullopt, "", "Expected a Manifest JSON object."};
    if (stringField(root, "packageFormat") != "OSTFP")
        return {std::nullopt, "/packageFormat", "Expected the OSTFP package format."};
    auto package = stringField(root, "packageVersion");
    if (package.empty()) return {std::nullopt, "/packageVersion", "Expected a nonempty package version."};
    if (!root.contains("score") || !root.at("score").is_object())
        return {std::nullopt, "/score", "Expected a Score declaration."};
    const auto& score = root.at("score");
    if (stringField(score, "format") != "OSTF")
        return {std::nullopt, "/score/format", "Expected the OSTF Score format."};
    auto version = stringField(score, "version");
    if (version.empty()) return {std::nullopt, "/score/version", "Expected a nonempty Score version."};
    return {OstfpDeclaredVersions{std::move(package), std::move(version)}, "", ""};
}

OstfpDeclaredVersions declaredVersions(const Json& root) {
    auto assessment = assessDeclaredVersions(root);
    if (!assessment.versions) invalid();
    return std::move(*assessment.versions);
}
}

OstfpManifestProjection decodeOstfpManifestJson(const ByteSequence& manifest) {
    return readManifestJson(manifest, [](const Json& root) { return projectManifest(root); });
}

OstfpExternalAssetAssessment preflightOstfpExternalAssets(const OstfpStoredZipInspection& archive,
    const std::vector<OstfpSuppliedExternalAsset>& supplied, std::uint64_t maxManifestBytes,
    std::uint64_t maxMemberBytes, std::uint64_t maxSuppliedBytes) {
    return detail::assessExternalAssets(archive, supplied, maxManifestBytes, maxMemberBytes, maxSuppliedBytes, nullptr);
}

OstfpExternalAssetAssessment detail::assessExternalAssets(const OstfpStoredZipInspection& archive,
    const std::vector<OstfpSuppliedExternalAsset>& supplied, std::uint64_t maxManifestBytes,
    std::uint64_t maxMemberBytes, std::uint64_t maxSuppliedBytes,
    OpeningAssetContext* opening) {
    if (maxSuppliedBytes > 9'007'199'254'740'991ULL) throw ByteError("SDK.INVALID_ARGUMENT");
    std::unordered_map<std::string_view, const ByteSequence*> suppliedById;
    auto remainingBytes = maxSuppliedBytes;
    for (const auto& asset : supplied) {
        if (!suppliedById.emplace(asset.id, &asset.bytes).second) throw ByteError("SDK.INVALID_ARGUMENT");
        if (asset.bytes.byteLength() > remainingBytes) throw ByteError("SDK.RESOURCE_LIMIT");
        remainingBytes -= asset.bytes.byteLength();
    }

    struct Declaration {
        std::string id;
        std::string sha256;
        bool required;
        const char* invalidField;
        const char* invalidCause;
    };
    std::vector<Declaration> declarations;
    std::vector<std::string> documentIds;
    std::unordered_set<std::string> declaredIds;
    auto score = detail::verifyManifestMembers(archive, [&](const ByteSequence& manifest) {
        return readManifestJson(manifest, [&](const Json& root) {
            auto local = projectManifest(root, opening);
            if (opening) {
                opening->scorePath = local.score.path;
                opening->scoreSha256 = local.score.sha256;
                opening->bindings = local.bindings;
                for (const auto& asset : local.assets) opening->localAssets.emplace(asset.assetId, asset);
                opening->hasProductionAssetBindings = std::any_of(local.bindings.begin(), local.bindings.end(),
                    [](const auto& binding) { return binding.resourceKind == productionProfile.resourceKind; });
                const auto& descriptors = root.at("documents");
                documentIds.reserve(descriptors.size());
                for (const auto& descriptor : descriptors.array_range()) {
                    documentIds.push_back(descriptor.contains("id") && descriptor.at("id").is_string()
                        ? text(descriptor, "id") : std::string{});
                }
                if (local.packageVersion != "2.0.0") {
                    opening->mayHaveRetainedRender = std::any_of(local.documents.begin(), local.documents.end(),
                        [](const auto& document) { return document.role == dspProfile.role; });
                } else {
                    for (std::size_t index = 0; index < local.documents.size(); ++index) {
                        const auto& document = local.documents[index];
                        const auto& descriptor = descriptors.at(index);
                        if ((document.role == "supplement" || document.role == "metadata") &&
                            descriptor.contains("required") && descriptor.at("required").is_bool() &&
                            descriptor.at("required").as<bool>()) {
                            opening->requiredOpaqueCompanions.push_back({document.path, documentIds[index], index});
                        }
                        if (document.role == productionProfile.role && !opening->productionSha256)
                            opening->productionSha256 = document.sha256;
                        const auto known = [&](const RegistryProfile& profile) {
                            return document.role == profile.role && document.family == profile.family &&
                                document.version == profile.candidate;
                        };
                        if (document.role == dspProfile.role && !known(dspProfile))
                            opening->mayHaveRetainedRender = true;
                        if (!known(productionProfile) && !known(dspProfile) && !known(expressionProfile)) continue;
                        opening->companionDocuments.push_back({document, documentIds[index]});
                    }
                }
            }
            if (!root.contains("externalAssets")) return local;
            const auto& rows = required(root, "externalAssets");
            if (!rows.is_array()) invalid();
            std::unordered_set<std::string_view> localIds;
            for (const auto& asset : local.assets) localIds.insert(asset.assetId);
            constexpr std::string_view alnum = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
            for (const auto& row : rows.array_range()) {
                auto id = text(row, "id");
                const auto uri = text(row, "uri");
                const auto onMissing = text(row, "onMissing");
                const bool hasAuthorization = row.contains("authorizationRequired");
                const bool authorizedDeclaration = hasAuthorization && row.at("authorizationRequired").is_bool() &&
                    row.at("authorizationRequired").as<bool>();
                if (!opening && !authorizedDeclaration) invalid();
                const bool hasDigest = row.contains("sha256");
                auto digest = hasDigest && row.at("sha256").is_string()
                    ? row.at("sha256").as<std::string>() : std::string{};
                const bool invalidDigest = hasDigest && (digest.size() != 64 ||
                    digest.find_first_not_of("0123456789abcdef") != std::string::npos);
                if ((!opening && invalidDigest) || row.size() != 4u + hasDigest + hasAuthorization ||
                    id.empty() || id.size() > 128 || alnum.find(id.front()) == std::string_view::npos ||
                    id.find_first_not_of("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz._:-") !=
                        std::string::npos ||
                    uri.compare(0, 8, "https://") != 0 ||
                    text(row, "purpose").empty() || (onMissing != "warn" && onMissing != "fail")) invalid();
                const bool duplicate = !declaredIds.insert(id).second;
                const char* invalidField = nullptr;
                const char* invalidCause = nullptr;
                if (localIds.count(id)) {
                    invalidField = "/id";
                    invalidCause = "External asset ID conflicts with an embedded asset ID.";
                } else if (duplicate) {
                    invalidField = "/id";
                    invalidCause = "External asset ID is declared more than once.";
                } else if (!authorizedDeclaration) {
                    invalidField = "/authorizationRequired";
                    invalidCause = "External asset must require explicit host authorization.";
                } else if (invalidDigest) {
                    invalidField = "/sha256";
                    invalidCause = "External asset SHA-256 must be 64 lowercase hexadecimal characters.";
                }
                if (!opening && invalidField) invalid();
                declarations.push_back({std::move(id), std::move(digest), onMissing == "fail", invalidField, invalidCause});
            }
            return local;
        });
    }, maxManifestBytes, maxMemberBytes, opening ? &opening->memberFailure : nullptr, documentIds);

    if (opening) opening->score.emplace(std::move(score));
    OstfpExternalAssetAssessment result{archive.original.identify(), {}, {}};
    for (std::size_t index = 0; index < declarations.size(); ++index) {
        const auto& asset = declarations[index];
        const auto pointer = "/externalAssets/" + std::to_string(index);
        if (asset.invalidField) {
            result.findings.push_back({"SDK.INVALID_MANIFEST", asset.id, pointer + asset.invalidField, asset.invalidCause});
            continue;
        }
        const auto selected = suppliedById.find(asset.id);
        if (selected == suppliedById.end()) {
            if (asset.required) {
                result.findings.push_back({"SDK.UNRESOLVED_RESOURCE", asset.id, pointer,
                    "Required external asset was not supplied."});
            } else {
                result.unresolvedOptionalAssetIds.push_back(asset.id);
                if (opening) {
                    opening->optionalFindings.push_back({"unresolved-external-asset", asset.id, pointer,
                        "The external asset was not supplied."});
                }
            }
        } else if (asset.sha256.empty()) {
            result.findings.push_back({"SDK.UNRESOLVED_RESOURCE", asset.id, pointer + "/sha256",
                "External asset lacks a declared SHA-256."});
        } else {
            auto identity = selected->second->identify();
            if (identity.sha256 != asset.sha256) {
                result.findings.push_back({"SDK.STALE_ARTIFACT", asset.id, pointer + "/sha256",
                    "Supplied external asset does not match its declared SHA-256."});
            } else if (opening) {
                opening->verifiedExternalAssets.push_back({asset.id, pointer, std::move(identity)});
            }
        }
    }
    for (const auto& asset : supplied) {
        if (!declaredIds.count(asset.id)) {
            result.findings.push_back({"SDK.UNRESOLVED_RESOURCE", asset.id, "/externalAssets",
                "Expected a declared external asset ID."});
        }
    }
    return result;
}

namespace {
using OpeningBindingIndices = std::unordered_map<std::string, std::size_t>;

void recordInvalidOpeningBinding(detail::OpeningAssetContext& opening, std::size_t index, const char* cause) {
    if (!opening.invalidBinding || index < opening.invalidBinding->first)
        opening.invalidBinding.emplace(index, cause);
}

OpeningBindingIndices openingBindingIndices(detail::OpeningAssetContext& opening,
    std::string_view path, std::string_view kind) {
    OpeningBindingIndices indices;
    for (std::size_t index = 0; index < opening.bindings.size(); ++index) {
        const auto& binding = opening.bindings[index];
        if (binding.documentPath != path) continue;
        if (binding.resourceKind == kind) indices.emplace(binding.resourceId, index);
        else recordInvalidOpeningBinding(opening, index, "Binding resource kind disagrees with the document registry.");
    }
    return indices;
}

void inspectOpeningBindings(detail::OpeningAssetContext& opening, const Json& root,
    const std::string& path, const char* field, const OpeningBindingIndices& bindings) {
    if (root.contains(field) && !root.at(field).is_array()) return;
    std::unordered_map<std::string, const Json*> resources;
    std::vector<std::string> unbound;
    if (root.contains(field)) {
        for (const auto& row : root.at(field).array_range()) {
            if (!row.is_object() || !row.contains("id") || !row.at("id").is_string()) return;
            auto id = row.at("id").as<std::string>();
            if (id.empty() || !resources.emplace(id, &row).second) return;
            if (!bindings.count(id)) unbound.push_back(std::move(id));
        }
    }
    for (const auto& [id, index] : bindings) {
        if (opening.invalidBinding && index >= opening.invalidBinding->first) continue;
        const auto resource = resources.find(id);
        const auto asset = opening.localAssets.find(opening.bindings[index].assetId);
        if (resource == resources.end() ||
            (asset != opening.localAssets.end() && !matchesBindingMetadata(*resource->second, asset->second))) {
            recordInvalidOpeningBinding(opening, index, "Binding resource disagrees with the packaged asset.");
        }
    }
    for (auto& id : unbound) {
        opening.unboundResources.push_back({path, {}, "The document resource has no local package binding.",
            std::move(id), "unbound-resource"});
    }
}
} // namespace

std::optional<detail::OpeningCompanionFinding> detail::inspectOpeningCompanions(
    const OstfpStoredZipInspection& archive, OpeningAssetContext& opening,
    const std::string& scoreVersion, std::uint64_t maxMemberBytes) {
    const auto bindingFinding = [&]() {
        const auto [index, cause] = *opening.invalidBinding;
        return OpeningCompanionFinding{"manifest.json", "/bindings/" + std::to_string(index),
            cause, opening.bindings[index].resourceId};
    };
    if (opening.invalidBinding) return bindingFinding();
    struct RetainedRegionReference {
        std::string documentPath;
        std::string pointer;
        std::string alternativeId;
        std::string regionId;
        std::string assetId;
        bool repeated;
    };
    struct RetainedRenderReference {
        std::string documentPath;
        std::string pointer;
        std::string alternativeId;
        std::string assetId;
        std::string deviceId;
        std::string graphId;
        std::string sourceChannelId;
        bool completeCandidate;
        bool missingGraph;
        bool invalidCoverage;
        bool authorDeclared;
        bool approximation;
    };
    std::vector<RetainedRegionReference> renderRegions;
    std::vector<RetainedRenderReference> renderReferences;
    std::unordered_map<std::string, std::string> productionRegionAssets;
    std::unordered_set<std::string> mutedProductionRegions;
    std::unordered_map<std::string, OpeningCompanionFinding> invalidRegionMutes;
    std::unordered_map<std::string, std::string> productionAssets;
    std::optional<std::unordered_set<std::string>> productionDevices;
    std::optional<std::unordered_set<std::string>> productionChannels;
    std::unordered_set<std::string_view> boundProductionAssets;
    bool regionsKnown = false;
    bool assetsKnown = false;
    bool candidateListKnown = !opening.mayHaveRetainedRender;
    std::size_t productionCount = 0;
    std::size_t dspCount = 0;
    const auto matches = [](const Json& object, const char* field, const std::string& expected) {
        return object.contains(field) && object.at(field).is_string() &&
            object.at(field).as<std::string>() == expected;
    };
    const auto stringField = [](const Json& object, const char* field) {
        return object.is_object() && object.contains(field) && object.at(field).is_string()
            ? object.at(field).as<std::string>() : std::string{};
    };
    const auto declaredIds = [&](const Json& object, const char* field)
        -> std::optional<std::unordered_set<std::string>> {
        std::unordered_set<std::string> ids;
        if (!object.contains(field)) return ids;
        const auto& rows = object.at(field);
        if (!rows.is_array()) return std::nullopt;
        for (const auto& row : rows.array_range()) {
            const auto id = stringField(row, "id");
            if (id.empty() || !ids.insert(id).second) return std::nullopt;
        }
        return ids;
    };
    const auto hasInvalidCoverage = [](const Json& coverage) {
        if (!coverage.contains("startTick") || !coverage.contains("durationTicks") ||
            !coverage.at("startTick").is_number() || !coverage.at("durationTicks").is_number()) return true;
        constexpr double maxSafeTick = 9007199254740991.0;
        const auto start = coverage.at("startTick").as<double>();
        const auto duration = coverage.at("durationTicks").as<double>();
        return !std::isfinite(start) || !std::isfinite(duration) || start < 0 || duration < 1 ||
            std::floor(start) != start || std::floor(duration) != duration || duration > maxSafeTick - start;
    };
    std::optional<Json> scoreDocument;
    for (const auto& companion : opening.companionDocuments) {
        const auto& document = companion.declaration;
        const auto source = archive.readMember(document.path, maxMemberBytes);
        try {
            const auto finding = readManifestJson(source, [&](const Json& root)
                -> std::optional<OpeningCompanionFinding> {
                if (!matches(root, "profile", document.family))
                    return OpeningCompanionFinding{document.path, "/profile", "Companion profile disagrees with Manifest.", companion.id};
                if (!matches(root, "profileVersion", document.version))
                    return OpeningCompanionFinding{document.path, "/profileVersion", "Companion version disagrees with Manifest.", companion.id};
                if (document.role == dspProfile.role) ++dspCount;
                if (document.role == dspProfile.role && root.contains("renderAlternatives")) {
                    const auto& alternatives = root.at("renderAlternatives");
                    if (!alternatives.is_array())
                        return OpeningCompanionFinding{document.path, "/renderAlternatives",
                            "Expected a retained render alternatives array.", companion.id};
                    for (std::size_t index = 0; index < alternatives.size(); ++index) {
                        if (!alternatives.at(index).is_object())
                            return OpeningCompanionFinding{document.path, "/renderAlternatives/" + std::to_string(index),
                                "Expected a retained render alternative object.", companion.id};
                    }
                    if (!alternatives.empty() && !root.contains("productionSha256"))
                        return OpeningCompanionFinding{document.path, "/productionSha256",
                            "Draft retained-render association requires separate review.", companion.id,
                            "SDK.UNRESOLVED_RESOURCE"};
                    if (!alternatives.empty()) {
                        const auto graphs = declaredIds(root, "graphs");
                        for (std::size_t index = 0; index < alternatives.size(); ++index) {
                            const auto& alternative = alternatives.at(index);
                            const auto* regions = alternative.contains("regionIds") &&
                                alternative.at("regionIds").is_array() ? &alternative.at("regionIds") : nullptr;
                            const auto assetId = stringField(alternative, "audioAssetId");
                            const auto id = stringField(alternative, "id");
                            if (!regions || ((id.empty() || assetId.empty()) && !regions->empty()))
                                opening.mayHaveRetainedRender = true;
                            if (id.empty() || assetId.empty()) {
                                candidateListKnown = false;
                                continue;
                            }
                            const auto pointer = "/renderAlternatives/" + std::to_string(index);
                            const auto graph = stringField(alternative, "graphId");
                            if (!alternative.contains("coverage") || !alternative.at("coverage").is_object())
                                return OpeningCompanionFinding{document.path, pointer + "/coverage",
                                    "Expected a retained render coverage object.", id};
                            const auto& coverage = alternative.at("coverage");
                            renderReferences.push_back({document.path, pointer, id, assetId,
                                stringField(alternative, "deviceId"), graph,
                                stringField(coverage, "sourceChannelId"),
                                regions && graphs &&
                                    coverage.contains("startTick") && coverage.at("startTick").is_number() &&
                                    coverage.contains("durationTicks") && coverage.at("durationTicks").is_number() &&
                                    stringField(alternative, "relationship") == "unassessed" &&
                                    stringField(alternative, "basis") == "authored-fixture",
                                graphs && !graph.empty() && graphs->find(graph) == graphs->end(),
                                hasInvalidCoverage(coverage),
                                stringField(alternative, "basis") == "author-declaration",
                                stringField(alternative, "relationship") == "approximation"});
                            if (!regions) continue;
                            const auto prefix = pointer + "/regionIds/";
                            std::unordered_set<std::string> seenRegions;
                            for (std::size_t regionIndex = 0; regionIndex < regions->size(); ++regionIndex) {
                                const auto& region = regions->at(regionIndex);
                                auto regionId = region.is_string() ? region.as<std::string>() : std::string{};
                                if (regionId.empty()) {
                                    opening.mayHaveRetainedRender = true;
                                    candidateListKnown = false;
                                    continue;
                                }
                                const bool repeated = !seenRegions.insert(regionId).second;
                                renderRegions.push_back({document.path, prefix + std::to_string(regionIndex),
                                    id, std::move(regionId), assetId, repeated});
                            }
                        }
                    }
                }
                if (document.role == productionProfile.role) {
                    ++productionCount;
                    const auto documentBindings = openingBindingIndices(opening, document.path, productionProfile.resourceKind);
                    for (const auto& [id, index] : documentBindings)
                        boundProductionAssets.insert(opening.bindings[index].resourceId);
                    if (!root.contains("channels") || !root.at("channels").is_array())
                        return OpeningCompanionFinding{document.path, "/channels", "Expected an array of objects."};
                    const auto& channels = root.at("channels");
                    if (channels.empty())
                        return OpeningCompanionFinding{document.path, "/channels", "Draft Production requires at least one channel."};
                    for (std::size_t index = 0; index < channels.size(); ++index) {
                        if (!channels.at(index).is_object())
                            return OpeningCompanionFinding{document.path, "/channels/" + std::to_string(index),
                                "Expected a channel object."};
                    }
                    productionDevices = declaredIds(root, "devices");
                    productionChannels = declaredIds(root, "channels");
                    assetsKnown = !root.contains("assets") || root.at("assets").is_array();
                    if (assetsKnown && root.contains("assets")) {
                        for (const auto& asset : root.at("assets").array_range()) {
                            const auto id = stringField(asset, "id");
                            if (id.empty() || !productionAssets.emplace(id, stringField(asset, "purpose")).second) {
                                assetsKnown = false;
                                break;
                            }
                        }
                    }
                    if (assetsKnown)
                        inspectOpeningBindings(opening, root, document.path, productionProfile.field, documentBindings);
                    regionsKnown = !root.contains("audioRegions") || root.at("audioRegions").is_array();
                    if (regionsKnown && root.contains("audioRegions")) {
                        const auto& regions = root.at("audioRegions");
                        for (std::size_t index = 0; index < regions.size(); ++index) {
                            const auto& region = regions.at(index);
                            const auto id = stringField(region, "id");
                            const auto assetId = stringField(region, "sourceAssetId");
                            if (id.empty() || assetId.empty() || !productionRegionAssets.emplace(id, assetId).second) {
                                regionsKnown = false;
                                break;
                            }
                            if (!region.contains("mute") || !region.at("mute").is_bool()) {
                                candidateListKnown = false;
                                invalidRegionMutes.emplace(id, OpeningCompanionFinding{
                                    document.path, "/audioRegions/" + std::to_string(index) + "/mute",
                                    "Saved audio Region requires a boolean mute flag.", id});
                            } else if (region.at("mute").as<bool>()) {
                                mutedProductionRegions.insert(id);
                            }
                        }
                    }
                    if (candidateListKnown && regionsKnown && root.contains("audioTakeGroups")) {
                        const auto& groups = root.at("audioTakeGroups");
                        const auto checkSavedMembership = [&]() {
                            if (!groups.is_array()) return false;
                            if (groups.empty()) return true;
                            if (!root.contains("audioRegions")) return false;
                            const auto& regions = root.at("audioRegions");
                            std::unordered_map<std::string, std::size_t> regionIndices;
                            for (std::size_t index = 0; index < regions.size(); ++index)
                                regionIndices.emplace(stringField(regions.at(index), "id"), index);
                            std::unordered_set<std::string> trackChannels;
                            for (const auto& channel : channels.array_range()) {
                                const auto kind = stringField(channel, "kind");
                                if (kind == "track" || kind == "audioTrack")
                                    trackChannels.insert(stringField(channel, "id"));
                            }
                            std::unordered_set<std::string> groupIds;
                            std::unordered_set<std::string> members;
                            const auto reportMembershipFinding = [&](std::string pointer, const std::string& target,
                                                                      const char* code, const char* cause) {
                                opening.retainedMembershipFinding = OpeningCompanionFinding{
                                    document.path, std::move(pointer), cause, target, code};
                                return false;
                            };
                            const auto checkMembers = [&](const Json& item, const char* field,
                                                          const std::string& channel, bool muted,
                                                          const std::string& itemPointer) {
                                if (!item.contains(field) || !item.at(field).is_array()) return false;
                                const auto& rows = item.at(field);
                                for (std::size_t index = 0; index < rows.size(); ++index) {
                                    const auto& itemId = rows.at(index);
                                    if (!itemId.is_string()) return false;
                                    const auto id = itemId.as<std::string>();
                                    const auto region = regionIndices.find(id);
                                    if (region == regionIndices.end())
                                        return reportMembershipFinding(itemPointer + "/" + field + "/" + std::to_string(index),
                                            id, "missing-region", "Saved Take or Comp refers to a missing Production audio Region.");
                                    if (stringField(regions.at(region->second), "channelId") != channel)
                                        return reportMembershipFinding(itemPointer + "/" + field + "/" + std::to_string(index),
                                            id, "conflicting-region", "Saved Take or Comp Region belongs to a different channel.");
                                    if (!members.insert(id).second)
                                        return reportMembershipFinding(itemPointer + "/" + field + "/" + std::to_string(index),
                                            id, "conflicting-region",
                                            "Production audio Region belongs to more than one saved Take or Comp entry.");
                                    if ((mutedProductionRegions.count(id) != 0) != muted)
                                        return reportMembershipFinding("/audioRegions/" + std::to_string(region->second) + "/mute",
                                            id, "conflicting-region", "Saved Region mute flag disagrees with Take or Comp selection.");
                                }
                                return true;
                            };
                            for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
                                const auto& group = groups.at(groupIndex);
                                const auto id = stringField(group, "id");
                                const auto channel = stringField(group, "channelId");
                                if (id.empty() || !groupIds.insert(id).second || channel.empty() ||
                                    !group.contains("takes") || !group.at("takes").is_array() ||
                                    !group.contains("comps") || !group.at("comps").is_array() ||
                                    !group.contains("activeCompId"))
                                    return false;
                                const auto groupPointer = "/audioTakeGroups/" + std::to_string(groupIndex);
                                if (!trackChannels.count(channel))
                                    return reportMembershipFinding(groupPointer + "/channelId", id,
                                        "invalid-take-group-channel", "Saved audio Take Group requires a Track or Audio Track channel.");
                                if (!group.at("activeCompId").is_null() && stringField(group, "activeCompId").empty())
                                    return false;
                                const auto active = stringField(group, "activeCompId");
                                const auto takeIds = declaredIds(group, "takes");
                                const auto compIds = declaredIds(group, "comps");
                                if (!takeIds || !compIds) return false;
                                if (!active.empty() && !compIds->count(active))
                                    return reportMembershipFinding(groupPointer + "/activeCompId", id,
                                        "missing-active-comp", "Saved active Comp is missing from the audio Take Group.");
                                const auto& takes = group.at("takes");
                                const auto& comps = group.at("comps");
                                for (std::size_t index = 0; index < takes.size(); ++index) {
                                    if (!checkMembers(takes.at(index), "audioRegionIds", channel, true,
                                                      groupPointer + "/takes/" + std::to_string(index))) return false;
                                }
                                for (std::size_t index = 0; index < comps.size(); ++index) {
                                    const auto& comp = comps.at(index);
                                    if (!checkMembers(comp, "outputAudioRegionIds", channel,
                                                      stringField(comp, "id") != active,
                                                      groupPointer + "/comps/" + std::to_string(index))) return false;
                                }
                            }
                            return true;
                        };
                        // Saved membership is enough to report identities. Timed Comp maps and
                        // Visit overrides still require the edition reader before rendering.
                        candidateListKnown = checkSavedMembership();
                    }
                }
                if (document.role == dspProfile.role || document.role == expressionProfile.role) {
                    const auto& profile = document.role == dspProfile.role ? dspProfile : expressionProfile;
                    inspectOpeningBindings(opening, root, document.path, profile.field,
                        openingBindingIndices(opening, document.path, profile.resourceKind));
                }
                if (!root.contains("score") || !root.at("score").is_object())
                    return OpeningCompanionFinding{document.path, "/score", "Expected an object.", companion.id};
                const auto& pin = root.at("score");
                if (!matches(pin, "formatVersion", scoreVersion))
                    return OpeningCompanionFinding{document.path, "/score/formatVersion",
                        "Companion Score pin version disagrees with actual Score.", companion.id};
                if (!matches(pin, "sha256", opening.scoreSha256))
                    return OpeningCompanionFinding{document.path, "/score/sha256",
                        "Companion version or Score pin disagrees with actual Score.", companion.id};
                if (pin.contains("documentId") || pin.contains("revisionId")) {
                    if (!scoreDocument) {
                        scoreDocument = readManifestJson(opening.score.value(), [](const Json& score) {
                            return score.contains("document") && score.at("document").is_object()
                                ? score.at("document") : Json(jsoncons::json_object_arg);
                        });
                    }
                    for (const auto& [field, scoreField, pointer] : {
                            std::tuple{"documentId", "id", "/score/documentId"},
                            std::tuple{"revisionId", "revisionId", "/score/revisionId"}}) {
                        if (!pin.contains(field)) continue;
                        const auto& value = pin.at(field);
                        if (!value.is_string() || value.as<std::string>().empty())
                            return OpeningCompanionFinding{document.path, pointer, "Expected a nonempty string.", companion.id};
                        if (!matches(*scoreDocument, scoreField, value.as<std::string>()))
                            return OpeningCompanionFinding{document.path, pointer,
                                "Companion Score identity disagrees with actual Score.", companion.id};
                    }
                }
                if (document.role != productionProfile.role && root.contains("productionSha256") &&
                    (!opening.productionSha256 || !matches(root, "productionSha256", *opening.productionSha256)))
                    return OpeningCompanionFinding{document.path, "/productionSha256",
                        "Companion Production pin disagrees with actual Production bytes.", companion.id};
                return std::nullopt;
            });
            if (finding) return finding;
        } catch (const ByteError& error) {
            if (std::string_view(error.code()) != "SDK.INVALID_MANIFEST") throw;
            return OpeningCompanionFinding{document.path, {}, "Expected a companion JSON object."};
        }
    }
    if (opening.invalidBinding) return bindingFinding();
    for (const auto& binding : renderRegions) {
        const auto unresolved = [&](const char* cause) {
            return OpeningCompanionFinding{binding.documentPath, binding.pointer,
                cause, binding.alternativeId, "SDK.UNRESOLVED_RESOURCE"};
        };
        if (binding.repeated)
            return unresolved("Retained render lists the same Production audio Region more than once.");
        if (!regionsKnown) {
            opening.mayHaveRetainedRender = true;
            continue;
        }
        const auto region = productionRegionAssets.find(binding.regionId);
        if (region == productionRegionAssets.end())
            return unresolved("Retained render references a missing Production audio Region.");
        if (region->second != binding.assetId)
            return unresolved("Retained render Region refers to a different audio asset.");
        if (const auto mute = invalidRegionMutes.find(binding.regionId); mute != invalidRegionMutes.end())
            return mute->second;
        // A muted Region cannot be an active Comp output. Unmuted Regions
        // can still require the edition reader's Take Group selection checks.
        if (mutedProductionRegions.find(binding.regionId) == mutedProductionRegions.end())
            opening.mayHaveRetainedRender = true;
    }
    for (const auto& reference : renderReferences) {
        const auto unresolved = [&](const char* field, const char* cause) {
            return OpeningCompanionFinding{reference.documentPath, reference.pointer + field,
                cause, reference.alternativeId, "SDK.UNRESOLVED_RESOURCE"};
        };
        if (productionDevices && !reference.deviceId.empty() &&
            productionDevices->find(reference.deviceId) == productionDevices->end())
            return unresolved("/deviceId", "Retained render references a missing Production device.");
        if (reference.missingGraph)
            return unresolved("/graphId", "Retained render references a missing Portable DSP graph.");
        if (productionChannels && !reference.sourceChannelId.empty() &&
            productionChannels->find(reference.sourceChannelId) == productionChannels->end())
            return unresolved("/coverage/sourceChannelId", "Retained render references a missing Production source channel.");
        if (reference.invalidCoverage)
            return unresolved("/coverage", "Retained render coverage exceeds the supported Tick range.");
        if (!assetsKnown) continue;
        const auto asset = productionAssets.find(reference.assetId);
        if (asset == productionAssets.end())
            return unresolved("/audioAssetId", "Retained render audio asset is not declared in Production.");
        if (!asset->second.empty() && asset->second != "audioSource")
            return unresolved("/audioAssetId", "Retained render asset is not declared as an audio source.");
        if (boundProductionAssets.find(reference.assetId) == boundProductionAssets.end())
            return unresolved("/audioAssetId", "Retained render audio asset has no Manifest binding.");
    }
    for (const auto& reference : renderReferences) {
        if (reference.approximation)
            return OpeningCompanionFinding{reference.documentPath, reference.pointer + "/relationship",
                "Retained render approximation requires separate review.", reference.alternativeId,
                "SDK.UNRESOLVED_RESOURCE"};
        if (reference.authorDeclared)
            return OpeningCompanionFinding{reference.documentPath, reference.pointer + "/basis",
                "Retained render author declaration requires separate review.", reference.alternativeId,
                "SDK.UNRESOLVED_RESOURCE"};
    }
    if (renderReferences.empty()) opening.retainedMembershipFinding.reset();
    if (candidateListKnown && productionCount == 1 && dspCount == 1 && regionsKnown && assetsKnown &&
        productionDevices && productionChannels) {
        std::unordered_map<std::string, std::vector<std::string>> savedRegions;
        for (const auto& region : renderRegions) {
            if (mutedProductionRegions.find(region.regionId) == mutedProductionRegions.end())
                savedRegions[region.alternativeId].push_back(region.regionId);
        }
        std::unordered_set<std::string> ids;
        std::vector<OpeningRetainedAudioCandidate> candidates;
        for (const auto& reference : renderReferences) {
            if (!reference.completeCandidate || reference.deviceId.empty() || reference.graphId.empty() ||
                reference.sourceChannelId.empty() || productionAssets.at(reference.assetId) != "audioSource" ||
                !ids.insert(reference.alternativeId).second)
                return std::nullopt;
            candidates.push_back({reference.alternativeId, reference.deviceId, reference.graphId, reference.assetId,
                std::move(savedRegions[reference.alternativeId])});
        }
        opening.retainedAudioCandidates = std::move(candidates);
    }
    return std::nullopt;
}

detail::OpeningVersionAssessment detail::inspectOpeningVersions(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes) {
    const auto manifest = archive.readMember("manifest.json", maxManifestBytes);
    try {
        return readManifestJson(manifest, assessDeclaredVersions);
    } catch (const ByteError& error) {
        if (std::string_view(error.code()) != "SDK.INVALID_MANIFEST") throw;
        return {std::nullopt, "", "The Manifest could not be read as JSON."};
    }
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

std::int64_t integerValue(const Json& field, std::int64_t minimum, std::int64_t maximum) {
    if (!field.is_number()) invalid();
    const auto number = field.as<double>();
    if (!(number >= minimum && number <= maximum) || std::floor(number) != number) invalid();
    return static_cast<std::int64_t>(number);
}

std::int64_t integerField(const Json& object, const char* name, std::int64_t minimum, std::int64_t maximum) {
    return integerValue(required(object, name), minimum, maximum);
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

OstfSpelledPitchClass spelledPitchClass(const Json& pitch) {
    const auto step = text(pitch, "step");
    if (step.size() != 1 || step.front() < 'A' || step.front() > 'G') invalid();
    return {step.front(), static_cast<std::int8_t>(integerField(pitch, "alter", -2, 2))};
}

void checkIntervals(const Json& owner, unsigned maximum) {
    const auto& intervals = required(owner, "intervals");
    if (!intervals.is_array() || intervals.empty() || intervals.size() > maximum + 1) invalid();
    std::uint64_t seen = 0;
    for (const auto& interval : intervals.array_range()) {
        const auto bit = std::uint64_t{1} << integerValue(interval, 0, maximum);
        if ((seen & bit) != 0) invalid();
        seen |= bit;
    }
    if ((seen & 1) == 0) invalid();
}

void checkScalePitch(const Json& scale) {
    spelledPitchClass(required(scale, "tonic"));
    checkIntervals(scale, 11);
}

std::optional<OstfChordVoicing> chordVoicing(const Json& chord) {
    if (text(chord, "label").empty() || chord.contains("root") != chord.contains("intervals")) invalid();
    if (chord.contains("root")) {
        spelledPitchClass(required(chord, "root"));
        checkIntervals(chord, 35);
    }
    if (chord.contains("bass")) spelledPitchClass(required(chord, "bass"));
    if (chord.contains("voicing")) {
        OstfChordVoicing result;
        const auto& voicing = required(chord, "voicing");
        const auto& pitches = required(voicing, "pitches");
        if (!pitches.is_array() || pitches.empty()) invalid();
        for (const auto& pitch : pitches.array_range())
            result.pitches.push_back(static_cast<std::uint8_t>(integerValue(pitch, 0, 127)));
        if (voicing.contains("velocities")) {
            const auto& velocities = required(voicing, "velocities");
            if (!velocities.is_array() || velocities.size() != pitches.size()) invalid();
            auto& values = result.velocities.emplace();
            for (const auto& velocity : velocities.array_range()) {
                if (velocity.is_null()) values.push_back(std::nullopt);
                else values.push_back(static_cast<std::uint8_t>(integerValue(velocity, 1, 127)));
            }
        }
        return result;
    }
    return std::nullopt;
}

OstfKeyOverview keyOverview(const Json& key) {
    OstfKeyOverview result{text(key, "state"), {}, {}, optionalString(key, "label")};
    if (result.state == "tonal") {
        result.tonic = spelledPitchClass(required(key, "tonic"));
        result.mode = text(key, "mode");
        if (result.mode->empty()) invalid();
    } else if ((result.state != "atonal" && result.state != "unspecified") ||
               key.contains("tonic") || key.contains("mode")) invalid();
    return result;
}

std::optional<OstfEffectiveKeyScale> canonicalKeyScale(const OstfKeyOverview* key) {
    if (!key || key->state != "tonal" || !key->tonic || !key->mode) return std::nullopt;
    const auto& mode = *key->mode;
    if (mode == "major") return OstfEffectiveKeyScale{*key->tonic, {0, 2, 4, 5, 7, 9, 11}};
    if (mode == "minor") return OstfEffectiveKeyScale{*key->tonic, {0, 2, 3, 5, 7, 8, 10}};
    if (mode == "dorian") return OstfEffectiveKeyScale{*key->tonic, {0, 2, 3, 5, 7, 9, 10}};
    if (mode == "phrygian") return OstfEffectiveKeyScale{*key->tonic, {0, 1, 3, 5, 7, 8, 10}};
    if (mode == "lydian") return OstfEffectiveKeyScale{*key->tonic, {0, 2, 4, 6, 7, 9, 11}};
    if (mode == "mixolydian") return OstfEffectiveKeyScale{*key->tonic, {0, 2, 4, 5, 7, 9, 10}};
    if (mode == "locrian") return OstfEffectiveKeyScale{*key->tonic, {0, 1, 3, 5, 6, 8, 10}};
    return std::nullopt;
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
    if (note.contains("channel")) integerField(note, "channel", 1, 16);
    if (note.contains("velocity")) result.velocity = static_cast<std::uint8_t>(integerField(note, "velocity", 1, 127));
    return result;
}
}

namespace {
std::vector<std::string> orderedIds(const Json& row, const char* field, bool allowEmpty = false) {
    const auto& values = required(row, field);
    if (!values.is_array() || (!allowEmpty && values.empty())) invalid();
    std::vector<std::string> ids;
    std::unordered_set<std::string> seen;
    for (const auto& value : values.array_range()) {
        if (!value.is_string()) invalid();
        auto id = value.as<std::string>();
        if (id.empty() || !seen.insert(id).second) invalid();
        ids.push_back(std::move(id));
    }
    return ids;
}

void checkSpecialTrackIdCollisions(const Json& root, const std::unordered_set<std::string>& ids) {
    const auto check = [&ids](const Json& row) {
        if (row.is_object() && row.contains("id") && row.at("id").is_string() &&
            ids.count(row.at("id").as<std::string>())) invalid();
    };
    const auto checkArray = [&check](const Json& owner, const char* field) {
        if (!owner.contains(field)) return;
        const auto& rows = required(owner, field);
        if (!rows.is_array()) invalid();
        for (const auto& row : rows.array_range()) check(row);
    };
    for (const auto* field : {"soundSlots", "drumKits", "resources", "contributors", "takeGroups",
                             "ensembleInteractions", "performancePlans", "tracks"}) checkArray(root, field);
    const auto& song = required(root, "song");
    for (const auto* field : {"alternateTitles", "credits", "genres", "moods"}) checkArray(song, field);
    if (song.contains("scale")) check(song.at("scale"));
    const auto& lyrics = required(root, "lyrics");
    for (const auto* field : {"documents", "phrases", "units", "alignments", "voices"}) checkArray(lyrics, field);
    const auto& timeline = required(root, "timeline");
    for (const auto* field : {"tempoChanges", "meterChanges", "keyChanges", "sections"}) checkArray(timeline, field);
    if (root.contains("harmony")) {
        const auto& harmony = root.at("harmony");
        checkArray(harmony, "chords");
        checkArray(harmony, "scales");
    }
    if (root.contains("midi")) checkArray(root.at("midi"), "buses");
    if (root.contains("provenance")) checkArray(root.at("provenance"), "records");
    if (root.contains("presentation")) checkArray(root.at("presentation"), "roleDefinitions");
    if (root.contains("phraseLibrary")) {
        const auto& library = root.at("phraseLibrary");
        checkArray(library, "templates");
        checkArray(library, "instances");
    }
    if (root.contains("generation")) checkArray(root.at("generation"), "processes");
    if (root.contains("clipChoices")) {
        const auto& groups = required(root.at("clipChoices"), "groups");
        if (!groups.is_array()) invalid();
        for (const auto& group : groups.array_range()) {
            check(group);
            checkArray(group, "candidates");
        }
    }
    if (root.contains("performancePlans"))
        for (const auto& plan : root.at("performancePlans").array_range()) checkArray(plan, "visits");
    for (const auto& track : required(root, "tracks").array_range()) {
        checkArray(track, "directions");
        checkArray(track, "clips");
        for (const auto& clip : required(track, "clips").array_range()) {
            for (const auto* field : {"notes", "midiEvents", "vocalPerformances"}) checkArray(clip, field);
            if (!clip.contains("vocalPerformances")) continue;
            for (const auto& performance : clip.at("vocalPerformances").array_range())
                for (const auto* field : {"phonemeEvents", "pitchCurves", "expressionCurves", "techniques", "breathEvents"})
                    checkArray(performance, field);
        }
    }
}

OstfVendorDirectionOverview vendorDirectionOverview(const Json& direction) {
    const auto& parameters = required(direction, "parameters");
    OstfVendorDirectionOverview result{text(parameters, "namespace"), text(parameters, "name"),
        optionalString(parameters, "version")};
    const auto& name = result.namespaceId;
    if (name == "org.ostf" || name.rfind("org.ostf.", 0) == 0 || result.name.empty() ||
        (result.version && result.version->empty()) || !required(parameters, "data").is_object()) invalid();
    unsigned segments = 0;
    bool first = true;
    for (const auto ch : name) {
        const bool letter = ch >= 'a' && ch <= 'z';
        if (first) {
            if (!letter) invalid();
            ++segments;
            first = false;
        } else if (ch == '.') first = true;
        else if (!letter && !(ch >= '0' && ch <= '9') && ch != '-') invalid();
    }
    if (first || segments < 3) invalid();
    return result;
}

void checkMidiEventValues(const Json& event) {
    if (event.contains("order")) integerField(event, "order", -maxScoreTick, maxScoreTick);
    const auto type = text(event, "type");
    if ((type == "programChange" || type == "channelMode") && event.contains("targetNoteId")) invalid();
    if (type == "programChange") {
        integerField(event, "program", 0, 127);
    } else if (type == "pitchBend") {
        integerField(event, "value14", 0, 16383);
    } else if (type == "controlChange" || type == "channelMode") {
        if (type == "controlChange") integerField(event, "controller", 0, 119);
        else integerField(event, "controller", 120, 127);
        integerField(event, "value", 0, 127);
    } else if (type == "channelPressure" || type == "polyPressure") {
        if (type == "polyPressure") integerField(event, "pitch", 0, 127);
        integerField(event, "value", 0, 127);
    } else invalid();
}

void checkVocalCurvePoints(const Json& event, std::int64_t clipStart, std::int64_t clipDuration,
                           const std::pair<std::int64_t, std::int64_t>* pitchGate) {
    const bool pitch = pitchGate != nullptr;
    const auto interpolation = text(event, "interpolation");
    if (interpolation != "linear" && interpolation != "step") invalid();
    if (pitch) {
        if (text(event, "unit") != "cents") invalid();
    } else {
        const auto parameter = text(event, "parameter");
        if (parameter != "dynamics" && parameter != "breathiness" &&
            parameter != "tension" && parameter != "brightness" && parameter != "voicing") invalid();
    }
    const auto& points = required(event, "points");
    if (!points.is_array() || points.empty()) invalid();
    std::optional<std::int64_t> previous;
    for (const auto& point : points.array_range()) {
        const auto at = integerField(point, "at", -clipStart, clipDuration);
        const auto& valueField = required(point, "value");
        if (!valueField.is_number()) invalid();
        const auto value = valueField.as<double>();
        if (!std::isfinite(value) || (!pitch && (value < 0 || value > 1))) invalid();
        if ((previous && at <= *previous) ||
            (pitch && (at < pitchGate->first || at >= pitchGate->second))) invalid();
        previous = at;
    }
}

std::vector<OstfSpecialTrackOverview> lyricAndSpecialTrackOverview(const Json& root, const Json& lyrics,
    const std::unordered_set<std::string>& documents, const std::unordered_set<std::string>& tracks,
    std::unordered_set<std::string>& entityIds, std::vector<OstfTrackOverview>& trackOverview) {
    std::unordered_map<std::string, std::string> phraseDocuments;
    std::unordered_map<std::string, std::string> unitDocuments;
    for (const auto* field : {"phrases", "units"}) {
        if (!lyrics.contains(field)) continue;
        const auto& rows = required(lyrics, field);
        if (!rows.is_array()) invalid();
        for (const auto& row : rows.array_range()) {
            const auto id = text(row, "id");
            if (id.empty() || !entityIds.insert(id).second) invalid();
            if (std::string_view(field) == "phrases") {
                const auto document = text(row, "documentId");
                if (!documents.count(document)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                phraseDocuments.emplace(id, document);
            } else {
                const auto phrase = phraseDocuments.find(text(row, "phraseId"));
                if (phrase == phraseDocuments.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                unitDocuments.emplace(id, phrase->second);
            }
        }
    }
    std::unordered_map<std::string, std::pair<std::string, std::string>> voices;
    if (lyrics.contains("voices")) {
        const auto& voiceRows = required(lyrics, "voices");
        if (!voiceRows.is_array()) invalid();
        for (const auto& row : voiceRows.array_range()) {
            const auto id = text(row, "id");
            const auto document = text(row, "documentId");
            const auto track = text(row, "trackId");
            if (id.empty() || !entityIds.insert(id).second) invalid();
            voices.emplace(id, std::make_pair(document, track));
            if (!documents.count(document) || !tracks.count(track)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
        }
    }
    std::unordered_map<std::string, std::unordered_set<std::string>> alignedNotes;
    if (lyrics.contains("alignments")) {
        const auto& alignments = required(lyrics, "alignments");
        if (!alignments.is_array()) invalid();
        std::unordered_map<std::string_view, std::string_view> noteTracks;
        for (const auto& track : trackOverview)
            for (const auto& clip : track.clips)
                for (const auto& note : clip.notes) noteTracks.emplace(note.id, track.id);
        for (const auto& alignment : alignments.array_range()) {
            const auto id = text(alignment, "id");
            if (id.empty() || !entityIds.insert(id).second) invalid();
            auto voice = voices.end();
            if (alignment.contains("voiceId")) {
                voice = voices.find(text(alignment, "voiceId"));
                if (voice == voices.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
            }
            for (const auto& unitId : orderedIds(alignment, "unitIds")) {
                const auto unit = unitDocuments.find(unitId);
                if (unit == unitDocuments.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                if (voice != voices.end() && unit->second != voice->second.first) invalid();
            }
            for (const auto& noteId : orderedIds(alignment, "noteIds")) {
                const auto note = noteTracks.find(noteId);
                if (note == noteTracks.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                if (voice != voices.end()) {
                    if (note->second != voice->second.second) invalid();
                    alignedNotes[voice->first].insert(noteId);
                }
            }
        }
    }
    std::size_t vocalTrackIndex = 0;
    for (const auto& track : required(root, "tracks").array_range()) {
        auto& directions = trackOverview[vocalTrackIndex++].directions;
        if (track.contains("directions")) {
            std::size_t directionIndex = 0;
            for (const auto& direction : required(track, "directions").array_range()) {
                auto& projected = directions[directionIndex++];
                if (projected.type != "vocalFreedom") continue;
                const auto& parameters = required(direction, "parameters");
                const auto voice = voices.find(text(parameters, "voiceId"));
                if (voice == voices.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                if (voice->second.second != text(track, "id")) invalid();
                const auto textPolicy = text(parameters, "textPolicy");
                const auto melody = text(parameters, "melodyPolicy");
                const auto adherence = text(parameters, "adherence");
                if ((textPolicy != "fixed" && textPolicy != "alternatives" && textPolicy != "open") ||
                    (melody != "fixed" && melody != "ornamentable" && melody != "open") ||
                    (adherence != "strict" && adherence != "preferred")) invalid();
                const auto kind = optionalString(parameters, "vocalizationKind");
                if (kind)
                    if (*kind != "lexical" && *kind != "scat" && *kind != "humming" && *kind != "nonLexical") invalid();
                auto& freedom = projected.vocalFreedom.emplace(OstfVocalFreedomOverview{
                    voice->first, textPolicy, melody, adherence, kind, {}});
                if (textPolicy != "alternatives") {
                    if (parameters.contains("candidatePhraseSets")) invalid();
                    continue;
                }
                const auto& sets = required(parameters, "candidatePhraseSets");
                if (!sets.is_array() || sets.size() < 2) invalid();
                for (const auto& set : sets.array_range()) {
                    auto ids = orderedIds(set, "phraseIds");
                    for (const auto& id : ids) {
                        const auto phrase = phraseDocuments.find(id);
                        if (phrase == phraseDocuments.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        if (phrase->second != voice->second.first) invalid();
                    }
                    freedom.candidatePhraseSets.push_back(std::move(ids));
                }
            }
        }
        for (const auto& clip : required(track, "clips").array_range()) {
            if (!clip.contains("vocalPerformances")) continue;
            const auto& performances = required(clip, "vocalPerformances");
            if (!performances.is_array()) invalid();
            std::unordered_set<std::string> noteIds;
            const auto clipStart = integerField(clip, "start", 0, maxScoreTick);
            const auto clipDuration = integerField(clip, "duration", 1, maxScoreTick);
            const auto checkTiming = [clipStart, clipDuration](const Json& event) {
                const auto start = integerField(event, "start", -clipStart, clipDuration);
                integerField(event, "duration", 1, clipDuration - start);
                return start;
            };
            std::unordered_map<std::string, std::pair<std::int64_t, std::int64_t>> pitchGates;
            for (const auto& note : required(clip, "notes").array_range()) {
                const auto noteId = text(note, "id");
                noteIds.insert(noteId);
                if (note.contains("pitch")) {
                    const auto start = integerField(note, "start", -clipStart, maxScoreTick - clipStart);
                    const auto duration = integerField(note, "duration", 1, maxScoreTick);
                    pitchGates.emplace(noteId, std::make_pair(start, start + duration));
                }
            }
            std::unordered_set<std::string> clipVoices;
            for (const auto& performance : performances.array_range()) {
                const auto id = text(performance, "id");
                if (id.empty() || !entityIds.insert(id).second) invalid();
                const auto voiceId = text(performance, "voiceId");
                const auto voice = voices.find(voiceId);
                if (voice == voices.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                if (voice->second.second != text(track, "id") || !clipVoices.insert(voiceId).second) invalid();
                std::unordered_set<std::string> ownedNotes;
                const auto aligned = alignedNotes.find(voiceId);
                if (performance.contains("noteIds")) {
                    const auto explicitIds = orderedIds(performance, "noteIds");
                    for (const auto& noteId : explicitIds) {
                        if (!noteIds.count(noteId)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        ownedNotes.insert(noteId);
                    }
                    if (aligned != alignedNotes.end())
                        for (const auto& noteId : noteIds)
                            if (aligned->second.count(noteId) && !ownedNotes.count(noteId)) invalid();
                } else if (aligned != alignedNotes.end()) {
                    for (const auto& noteId : noteIds)
                        if (aligned->second.count(noteId)) ownedNotes.insert(noteId);
                }
                if (performance.contains("phonemeEvents")) {
                    std::unordered_map<std::int64_t, std::unordered_set<std::int64_t>> explicitOrders;
                    std::unordered_set<std::int64_t> omittedOrders;
                    const auto& events = required(performance, "phonemeEvents");
                    if (!events.is_array()) invalid();
                    for (const auto& event : events.array_range()) {
                        const auto eventId = text(event, "id");
                        if (eventId.empty() || !entityIds.insert(eventId).second) invalid();
                        const auto unit = unitDocuments.find(text(event, "unitId"));
                        if (unit == unitDocuments.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        if (unit->second != voice->second.first) invalid();
                        if (event.contains("noteId") && !ownedNotes.count(text(event, "noteId")))
                            throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        const auto start = checkTiming(event);
                        auto& orders = explicitOrders[start];
                        if (event.contains("order")) {
                            const auto order = integerField(event, "order", -maxScoreTick, maxScoreTick);
                            if (omittedOrders.count(start) || !orders.insert(order).second) invalid();
                        } else {
                            if (!orders.empty()) invalid();
                            omittedOrders.insert(start);
                        }
                    }
                }
                std::unordered_set<std::string> pitchTargets;
                for (const auto* field : {"pitchCurves", "expressionCurves", "techniques", "breathEvents"}) {
                    if (!performance.contains(field)) continue;
                    const auto& events = required(performance, field);
                    if (!events.is_array()) invalid();
                    const std::string_view kind(field);
                    for (const auto& event : events.array_range()) {
                        const auto eventId = text(event, "id");
                        if (eventId.empty() || !entityIds.insert(eventId).second) invalid();
                        if (kind == "techniques" || kind == "breathEvents") {
                            checkTiming(event);
                            if (event.contains("intensity")) {
                                const auto& fieldValue = required(event, "intensity");
                                if (!fieldValue.is_number()) invalid();
                                const auto intensity = fieldValue.as<double>();
                                if (!(intensity >= 0 && intensity <= 1)) invalid();
                            }
                        }
                        const bool pitch = kind == "pitchCurves";
                        auto gate = pitchGates.end();
                        if (pitch || (kind != "breathEvents" && event.contains("targetNoteId"))) {
                            const auto target = text(event, "targetNoteId");
                            if (!ownedNotes.count(target)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                            if (pitch) {
                                gate = pitchGates.find(target);
                                if (gate == pitchGates.end() || !pitchTargets.insert(target).second) invalid();
                            }
                        }
                        if (!pitch && kind != "expressionCurves") continue;
                        checkVocalCurvePoints(event, clipStart, clipDuration, pitch ? &gate->second : nullptr);
                    }
                }
            }
        }
    }
    if (!root.contains("specialTracks")) return {};
    const auto& profile = required(root, "specialTracks");
    const auto profileId = text(profile, "id");
    if (profileId.empty() || text(profile, "profileVersion") != "1.0.0") invalid();
    const auto& rows = required(profile, "tracks");
    if (!rows.is_array()) invalid();
    std::unordered_set<std::string> ids{profileId};
    std::unordered_set<std::string> vocalIds;
    std::unordered_set<std::string> declaredVoices;
    std::vector<OstfSpecialTrackOverview> result;
    for (const auto& row : rows.array_range()) {
        OstfSpecialTrackOverview entry{text(row, "id"), text(row, "name"), text(row, "kind")};
        if (entry.id.empty() || !ids.insert(entry.id).second) invalid();
        if (entry.kind == "lyrics") {
            entry.documentId = text(row, "documentId");
            if (!documents.count(*entry.documentId)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
            if (row.contains("voiceIds")) entry.voiceIds = orderedIds(row, "voiceIds");
            for (const auto& id : entry.voiceIds) {
                const auto voice = voices.find(id);
                if (voice == voices.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                if (voice->second.first != *entry.documentId) invalid();
            }
        } else if (entry.kind == "vocal") {
            entry.voiceId = text(row, "voiceId");
            const auto voice = voices.find(*entry.voiceId);
            if (voice == voices.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
            if (!declaredVoices.insert(*entry.voiceId).second) invalid();
            entry.documentId = voice->second.first;
            entry.trackId = voice->second.second;
            vocalIds.insert(entry.id);
        } else if (entry.kind == "chorus") {
            entry.memberTrackIds = orderedIds(row, "memberTrackIds");
        } else invalid();
        result.push_back(std::move(entry));
    }
    for (const auto& entry : result)
        for (const auto& id : entry.memberTrackIds)
            if (!vocalIds.count(id)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
    checkSpecialTrackIdCollisions(root, ids);
    return result;
}
}

OstfScoreOverview inspectOstfScoreOverview(const ByteSequence& score) {
    const char* unsupportedHeaderPointer = nullptr;
    return detail::inspectOpeningScoreOverview(score, {}, unsupportedHeaderPointer);
}

OstfScoreOverview detail::inspectOpeningScoreOverview(const ByteSequence& score, std::string_view expectedVersion,
    const char*& unsupportedHeaderPointer, OpeningAssetContext* opening) {
    unsupportedHeaderPointer = nullptr;
    try {
        return readManifestJson(score, [&](const Json& root) {
            auto version = text(root, "version");
            const bool wrongFormat = text(root, "format") != "OSTF";
            const bool wrongVersion = expectedVersion.empty()
                ? version != "5.4.0" && version != "6.0.0" : version != expectedVersion;
            if (wrongFormat || wrongVersion) {
                unsupportedHeaderPointer = wrongFormat ? "/format" : "/version";
                throw ByteError("SDK.UNSUPPORTED_FORMAT");
            }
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
            auto entityIds = slots;
            if (song.contains("scale")) {
                const auto& scale = required(song, "scale");
                const auto scaleId = text(scale, "id");
                if (scaleId.empty() || !entityIds.insert(scaleId).second) invalid();
                checkScalePitch(scale);
                OstfSongScaleOverview definition{scaleId, spelledPitchClass(scale.at("tonic")), {},
                    optionalString(scale, "label")};
                for (const auto& interval : scale.at("intervals").array_range())
                    definition.intervals.push_back(interval.as<std::uint8_t>());
                overview.songScale = std::move(definition);
            }
            std::unordered_map<std::string, std::unordered_set<std::string>> drumKits;
            if (root.contains("drumKits")) {
                const auto& kits = required(root, "drumKits");
                if (!kits.is_array()) invalid();
                for (const auto& kit : kits.array_range()) {
                    const auto id = text(kit, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                    const auto members = orderedIds(kit, "soundSlotIds", true);
                    for (const auto& member : members)
                        if (!slots.count(member)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                    drumKits.emplace(id, std::unordered_set<std::string>(members.begin(), members.end()));
                }
            }
            std::unordered_set<std::string> midiBuses;
            if (root.contains("midi")) {
                const auto& buses = required(root.at("midi"), "buses");
                if (!buses.is_array()) invalid();
                for (const auto& bus : buses.array_range()) {
                    auto id = text(bus, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                    midiBuses.insert(std::move(id));
                }
            }
            std::unordered_set<std::string> noteIds;
            std::vector<std::string> midiNoteTargets;
            overview.tracks.reserve(tracks.size());
            for (const auto& track : tracks.array_range()) {
                auto id = text(track, "id");
                const auto& clips = required(track, "clips");
                if (id.empty() || !entityIds.insert(id).second || !clips.is_array()) invalid();
                ids.insert(id);
                const auto trackType = optionalString(track, "trackType");
                auto kit = drumKits.end();
                if (const auto kitId = optionalString(track, "drumKitId")) {
                    kit = drumKits.find(*kitId);
                    if (kit == drumKits.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                    if (trackType == "melodic") invalid();
                }
                std::optional<std::pair<std::int64_t, std::int64_t>> mpeMembers;
                if (track.contains("midi")) {
                    const auto& routing = required(track, "midi");
                    if (!routing.is_object()) invalid();
                    const auto mode = text(routing, "mode");
                    if (mode == "singleChannel") {
                        if (routing.contains("mpe")) invalid();
                        integerField(routing, "channel", 1, 16);
                    } else if (mode == "multiChannel") {
                        if (routing.contains("channel") || routing.contains("mpe")) invalid();
                    } else if (mode == "mpe") {
                        if (routing.contains("channel")) invalid();
                        const auto& mpe = required(routing, "mpe");
                        const auto zone = text(mpe, "zone");
                        if (zone != "lower" && zone != "upper") invalid();
                        const auto count = integerField(mpe, "memberChannelCount", 1, 15);
                        mpeMembers = zone == "lower" ? std::make_pair(std::int64_t{2}, 1 + count)
                                                     : std::make_pair(16 - count, std::int64_t{15});
                    } else invalid();
                    const auto bus = optionalString(routing, "busId");
                    if (bus && !midiBuses.count(*bus)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                }
                OstfTrackOverview entry{std::move(id), text(track, "name"), clips.size()};
                entry.clips.reserve(clips.size());
                bool hasPitch = false, hasSlot = false;
                for (const auto& clip : clips.array_range()) {
                    auto clipId = text(clip, "id");
                    const auto& notes = required(clip, "notes");
                    if (clipId.empty() || !entityIds.insert(clipId).second || !notes.is_array()) invalid();
                    std::optional<std::string> name;
                    if (clip.contains("name")) name = text(clip, "name");
                    const auto start = integerField(clip, "start", 0, maxScoreTick);
                    OstfClipOverview clipEntry{std::move(clipId), std::move(name), static_cast<std::uint64_t>(start),
                        static_cast<std::uint64_t>(integerField(clip, "duration", 1, maxScoreTick - start)),
                        enabledField(clip), notes.size()};
                    clipEntry.notes.reserve(notes.size());
                    for (const auto& note : notes.array_range()) {
                        auto noteEntry = noteOverview(note, start, slots);
                        if (mpeMembers && note.contains("channel"))
                            integerField(note, "channel", mpeMembers->first, mpeMembers->second);
                        if (!entityIds.insert(noteEntry.id).second) invalid();
                        if (kit != drumKits.end() && noteEntry.soundSlotId &&
                            !kit->second.count(*noteEntry.soundSlotId)) invalid();
                        hasPitch |= noteEntry.pitch.has_value();
                        hasSlot |= noteEntry.soundSlotId.has_value();
                        noteIds.insert(noteEntry.id);
                        clipEntry.notes.push_back(std::move(noteEntry));
                    }
                    if (clip.contains("midiEvents")) {
                        const auto& events = required(clip, "midiEvents");
                        if (!events.is_array()) invalid();
                        for (const auto& event : events.array_range()) {
                            const auto id = text(event, "id");
                            if (id.empty() || !entityIds.insert(id).second) invalid();
                            integerField(event, "start", -start, maxScoreTick - start);
                            if (event.contains("channel")) integerField(event, "channel", 1, 16);
                            checkMidiEventValues(event);
                            if (event.contains("targetNoteId")) midiNoteTargets.push_back(text(event, "targetNoteId"));
                        }
                    }
                    entry.clips.push_back(std::move(clipEntry));
                }
                if (kit != drumKits.end() && !trackType && hasPitch && !hasSlot) invalid();
                overview.tracks.push_back(std::move(entry));
            }
            for (const auto& target : midiNoteTargets)
                if (!noteIds.count(target)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
            for (const auto& section : overview.timeline.sections)
                if (!entityIds.insert(section.id).second) invalid();
            for (const auto& change : overview.timeline.keyChanges)
                if (!entityIds.insert(change.id).second) invalid();
            if (root.contains("harmony")) {
                const auto& harmony = required(root, "harmony");
                std::unordered_map<std::string, std::string_view> targetKinds;
                for (const auto& section : overview.timeline.sections) targetKinds.emplace(section.id, "section");
                for (const auto& track : overview.tracks) {
                    targetKinds.emplace(track.id, "track");
                    for (const auto& clip : track.clips) {
                        targetKinds.emplace(clip.id, "clip");
                        for (const auto& note : clip.notes) targetKinds.emplace(note.id, "note");
                    }
                }
                for (const auto* field : {"chords", "scales"}) {
                    const auto& events = required(harmony, field);
                    if (!events.is_array()) invalid();
                    for (const auto& event : events.array_range()) {
                        const auto id = text(event, "id");
                        if (id.empty() || !entityIds.insert(id).second) invalid();
                        const auto start = integerField(event, "start", 0, maxScoreTick);
                        const auto duration = integerField(event, "duration", 1, maxScoreTick - start);
                        auto& spans = std::string_view(field) == "chords" ? overview.chords : overview.scales;
                        spans.push_back({id, static_cast<std::uint64_t>(start), static_cast<std::uint64_t>(duration),
                            optionalString(event, "label")});
                        if (std::string_view(field) == "scales") checkScalePitch(event);
                        if (std::string_view(field) == "chords") {
                            spans.back().voicing = chordVoicing(event);
                            targetKinds.emplace(id, "chord");
                        } else if (event.contains("targets")) {
                            const auto& targets = required(event, "targets");
                            if (!targets.is_array() || targets.empty()) invalid();
                            std::unordered_set<std::string> seen;
                            for (const auto& target : targets.array_range()) {
                                const auto targetId = text(target, "id");
                                const auto kind = text(target, "type");
                                const auto found = targetKinds.find(targetId);
                                if (found == targetKinds.end() || found->second != kind)
                                    throw ByteError("SDK.UNRESOLVED_RESOURCE");
                                if (!seen.insert(targetId).second) invalid();
                                spans.back().targets.push_back({kind, targetId});
                            }
                        }
                        auto& span = spans.back();
                        if (event.contains("tonic")) span.tonic = spelledPitchClass(event.at("tonic"));
                        if (event.contains("root")) span.root = spelledPitchClass(event.at("root"));
                        if (event.contains("bass")) span.bass = spelledPitchClass(event.at("bass"));
                        if (event.contains("intervals"))
                            for (const auto& interval : event.at("intervals").array_range())
                                span.intervals.push_back(interval.as<std::uint8_t>());
                    }
                }
            }
            std::unordered_set<std::string> phraseTemplates;
            if (root.contains("phraseLibrary")) {
                const auto& templates = required(root.at("phraseLibrary"), "templates");
                if (!templates.is_array()) invalid();
                for (const auto& item : templates.array_range()) {
                    const auto id = text(item, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                    phraseTemplates.insert(id);
                }
            }
            std::unordered_map<std::string_view, const OstfHarmonySpan*> scalesById;
            for (const auto& scale : overview.scales) scalesById.emplace(scale.id, &scale);
            std::size_t trackIndex = 0;
            for (const auto& track : tracks.array_range()) {
                auto& projected = overview.tracks[trackIndex++].directions;
                if (!track.contains("directions")) continue;
                const auto& directions = required(track, "directions");
                if (!directions.is_array()) invalid();
                for (const auto& direction : directions.array_range()) {
                    const auto id = text(direction, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                    const auto directionType = text(direction, "type");
                    if (direction.contains("at")) {
                        if (directionType != "vendor" || direction.contains("start") ||
                            direction.contains("duration")) invalid();
                        const auto at = integerField(direction, "at", 0, maxScoreTick);
                        projected.push_back({id, directionType, static_cast<std::uint64_t>(at), {},
                            optionalString(direction, "label")});
                        projected.back().vendor = vendorDirectionOverview(direction);
                        continue;
                    }
                    const auto start = static_cast<std::uint64_t>(integerField(direction, "start", 0, maxScoreTick));
                    const auto end = start + integerField(direction, "duration", 1, maxScoreTick - start);
                    projected.push_back({id, directionType, start, end - start, optionalString(direction, "label")});
                    if (directionType == "vendor") projected.back().vendor = vendorDirectionOverview(direction);
                    if (directionType == "pitchRange") {
                        const auto& range = required(direction, "parameters");
                        const auto low = integerField(range, "lowPitch", 0, 127);
                        const auto high = integerField(range, "highPitch", 0, 127);
                        const auto constraint = text(range, "constraint");
                        if (low > high || (constraint != "strict" && constraint != "preferred")) invalid();
                        projected.back().pitchRange = OstfPitchRangeDirectionOverview{
                            static_cast<std::uint8_t>(low), static_cast<std::uint8_t>(high), constraint};
                    } else if (directionType == "playingRole") {
                        auto role = text(required(direction, "parameters"), "role");
                        if (role.empty()) invalid();
                        projected.back().playingRole = std::move(role);
                    }
                    if (directionType == "phrasing") {
                        const auto& phrase = required(direction, "parameters");
                        const auto adherence = text(phrase, "adherence");
                        if (adherence != "strict" && adherence != "preferred") invalid();
                        auto& phrasing = projected.back().phrasing.emplace(OstfPhrasingOverview{adherence});
                        if (!phrase.contains("phraseLengthTicks") && !phrase.contains("onsetGroupsPerQuarter") &&
                            !phrase.contains("development") && !phrase.contains("contour") &&
                            !phrase.contains("energyShape") && !phrase.contains("motifRef")) invalid();
                        if (phrase.contains("phraseLengthTicks")) {
                            const auto& length = required(phrase, "phraseLengthTicks");
                            const auto minimum = integerField(length, "min", 1, maxScoreTick);
                            const auto maximum = integerField(length, "max", minimum, maxScoreTick);
                            phrasing.phraseLengthTicks.emplace(minimum, maximum);
                        }
                        if (phrase.contains("onsetGroupsPerQuarter")) {
                            const auto& range = required(phrase, "onsetGroupsPerQuarter");
                            const auto& low = required(range, "min");
                            const auto& high = required(range, "max");
                            if (!low.is_number() || !high.is_number()) invalid();
                            const auto minimum = low.as<double>(), maximum = high.as<double>();
                            if (!(minimum >= 0 && maximum <= 128 && minimum <= maximum)) invalid();
                            phrasing.onsetGroupsPerQuarter.emplace(minimum, maximum);
                        }
                        const auto checkOption = [&phrase](const char* name, std::initializer_list<std::string_view> values) {
                            const auto value = optionalString(phrase, name);
                            if (value && std::find(values.begin(), values.end(), *value) == values.end()) invalid();
                            return value;
                        };
                        phrasing.development = checkOption("development", {"repetition", "motivicVariation", "sequence", "contrast", "free"});
                        phrasing.contour = checkOption("contour", {"ascending", "descending", "arch", "valley", "stable", "free"});
                        phrasing.energyShape = checkOption("energyShape", {"rising", "falling", "arch", "valley", "stable", "free"});
                        phrasing.motifRef = optionalString(phrase, "motifRef");
                        if (phrasing.motifRef && !phraseTemplates.count(*phrasing.motifRef))
                            throw ByteError("SDK.UNRESOLVED_RESOURCE");
                    }
                    if (directionType != "improvisation") continue;
                    const auto& parameters = required(direction, "parameters");
                    const auto adherence = text(parameters, "adherence");
                    if (adherence != "strict" && adherence != "preferred") invalid();
                    const auto& source = required(parameters, "pitchSource");
                    const auto type = text(source, "type");
                    auto& improvisation = projected.back().improvisation.emplace(OstfImprovisationOverview{adherence, type, {}});
                    if (type == "effectiveKeyScale") {
                        if (!ostfEffectiveKeyScale(overview, start)) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        std::unordered_set<std::uint64_t> changes;
                        for (const auto& change : overview.timeline.keyChanges) {
                            if (change.atTick <= start || change.atTick >= end) continue;
                            if (!changes.insert(change.atTick).second || !canonicalKeyScale(&change.key))
                                throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        }
                        continue;
                    }
                    if (type == "songScale") {
                        if (!overview.songScale) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        continue;
                    }
                    if (type == "explicitScale") {
                        const auto& scale = required(source, "scale");
                        checkScalePitch(scale);
                        improvisation.explicitTonic = spelledPitchClass(scale.at("tonic"));
                        improvisation.explicitLabel = optionalString(scale, "label");
                        for (const auto& interval : scale.at("intervals").array_range())
                            improvisation.explicitIntervals.push_back(interval.as<std::uint8_t>());
                        continue;
                    }
                    if (type != "harmonyScales") invalid();
                    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
                    improvisation.scaleIds = orderedIds(source, "scaleIds");
                    for (const auto& id : improvisation.scaleIds) {
                        const auto found = scalesById.find(id);
                        if (found == scalesById.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                        const auto& scale = *found->second;
                        const auto lo = std::max(start, scale.startTick);
                        const auto hi = std::min(end, scale.startTick + scale.durationTicks);
                        if (lo < hi) ranges.emplace_back(lo, hi);
                    }
                    std::sort(ranges.begin(), ranges.end());
                    for (std::size_t i = 1; i < ranges.size(); ++i)
                        if (ranges[i].first < ranges[i - 1].second) invalid();
                }
            }
            if (root.contains("performancePlans")) {
                const auto& plans = required(root, "performancePlans");
                if (!plans.is_array()) invalid();
                std::unordered_map<std::string_view, const OstfSectionOverview*> sections;
                for (const auto& section : overview.timeline.sections) sections.emplace(section.id, &section);
                std::unordered_map<std::string_view, const OstfTrackOverview*> planTracks;
                for (const auto& track : overview.tracks) planTracks.emplace(track.id, &track);
                for (const auto& plan : plans.array_range()) {
                    const auto planId = text(plan, "id");
                    if (planId.empty() || !entityIds.insert(planId).second ||
                        text(plan, "mode") != "orderedFinite") invalid();
                    const auto policy = text(plan, "defaultRealization");
                    if (policy != "fixed" && policy != "silent" && policy != "unspecified") invalid();
                    const auto& visits = required(plan, "visits");
                    if (!visits.is_array() || visits.empty()) invalid();
                    std::unordered_set<std::int64_t> ordinals;
                    std::uint64_t performanceDuration = 0;
                    OstfPerformancePlanOverview planOverview{planId, policy, std::vector<OstfVisitOverview>(visits.size())};
                    for (const auto& visit : visits.array_range()) {
                        const auto id = text(visit, "id");
                        const auto ordinal = integerField(visit, "ordinal", 0, visits.size() - 1);
                        if (id.empty() || !entityIds.insert(id).second || !ordinals.insert(ordinal).second) invalid();
                        const auto& parts = required(visit, "parts");
                        if (!parts.is_array() ||
                            visit.contains("sourceRange") == visit.contains("sourceSectionIds")) invalid();
                        std::vector<std::pair<std::uint64_t, std::uint64_t>> sourceRanges;
                        if (visit.contains("sourceRange")) {
                            const auto& range = required(visit, "sourceRange");
                            const auto start = static_cast<std::uint64_t>(integerField(range, "start", 0, maxScoreTick));
                            sourceRanges.emplace_back(start, start + integerField(range, "duration", 1, maxScoreTick - start));
                        } else {
                            for (const auto& sectionId : orderedIds(visit, "sourceSectionIds")) {
                                const auto section = sections.find(sectionId);
                                if (section == sections.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                                const auto& span = *section->second;
                                sourceRanges.emplace_back(span.startTick, span.startTick + span.durationTicks);
                            }
                        }
                        auto& visitOverview = planOverview.visits[static_cast<std::size_t>(ordinal)];
                        visitOverview.id = id;
                        for (const auto& range : sourceRanges)
                            visitOverview.segments.push_back({range.first, 0, range.second - range.first});
                        std::sort(sourceRanges.begin(), sourceRanges.end());
                        std::uint64_t previousEnd = 0;
                        for (const auto& range : sourceRanges) {
                            if (range.first < previousEnd ||
                                (overview.timeline.durationTicks && range.second > *overview.timeline.durationTicks)) invalid();
                            const auto duration = range.second - range.first;
                            if (duration > static_cast<std::uint64_t>(maxScoreTick) - performanceDuration) invalid();
                            performanceDuration += duration;
                            previousEnd = range.second;
                        }
                        std::unordered_set<std::string> partTracks;
                        for (const auto& part : parts.array_range()) {
                            const auto trackId = text(part, "trackId");
                            const auto track = planTracks.find(trackId);
                            if (track == planTracks.end()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
                            const auto realization = text(part, "realization");
                            const auto role = optionalString(part, "role");
                            if (!partTracks.insert(trackId).second || (role && role->empty()) ||
                                (realization != "fixed" && realization != "open" && realization != "silent")) invalid();
                            auto& partOverview = visitOverview.parts.emplace_back(
                                OstfVisitPartOverview{trackId, realization, role, std::nullopt});
                            std::unordered_set<std::string> replacements;
                            if (part.contains("replacesDirectionIds")) {
                                partOverview.replacesDirectionIds = orderedIds(part, "replacesDirectionIds", true);
                                for (const auto& target : *partOverview.replacesDirectionIds)
                                    replacements.insert(target);
                            }
                            if (!role && !replacements.empty()) invalid();
                            if (!role) continue;
                            for (const auto& direction : track->second->directions) {
                                if (!direction.playingRole || !direction.durationTicks) continue;
                                const auto start = direction.startTick;
                                const auto end = start + *direction.durationTicks;
                                const auto intersects = std::any_of(sourceRanges.begin(), sourceRanges.end(),
                                    [start, end](const auto& range) { return start < range.second && range.first < end; });
                                if (!intersects) continue;
                                const bool replaced = replacements.erase(direction.id) != 0;
                                if (*direction.playingRole != *role && !replaced) invalid();
                            }
                            if (!replacements.empty()) invalid();
                        }
                    }
                    std::uint64_t performanceTick = 0;
                    for (auto& visit : planOverview.visits)
                        for (auto& segment : visit.segments) {
                            segment.performanceStartTick = performanceTick;
                            performanceTick += segment.durationTicks;
                        }
                    overview.performancePlans.push_back(std::move(planOverview));
                }
            }
            if (root.contains("resources")) {
                const auto& resources = required(root, "resources");
                if (!resources.is_array()) invalid();
                for (const auto& resource : resources.array_range()) {
                    const auto id = text(resource, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                }
            }
            overview.primaryMelodyTrackId = optionalString(song, "primaryMelodyTrackId");
            if (overview.primaryMelodyTrackId && ids.count(*overview.primaryMelodyTrackId) == 0)
                throw ByteError("SDK.UNRESOLVED_RESOURCE");
            overview.primaryLyricDocumentId = optionalString(song, "primaryLyricDocumentId");
            std::unordered_set<std::string> documentIds;
            const Json emptyLyrics(jsoncons::json_object_arg);
            const bool hasLyrics = root.contains("lyrics") || root.contains("specialTracks");
            const auto& lyrics = hasLyrics ? required(root, "lyrics") : emptyLyrics;
            if (hasLyrics) {
                const auto& documents = required(lyrics, "documents");
                if (!documents.is_array()) invalid();
                for (const auto& document : documents.array_range()) {
                    auto id = text(document, "id");
                    if (id.empty() || !entityIds.insert(id).second) invalid();
                    documentIds.insert(std::move(id));
                }
            }
            if (overview.primaryLyricDocumentId && !documentIds.count(*overview.primaryLyricDocumentId))
                throw ByteError("SDK.UNRESOLVED_RESOURCE");
            overview.specialTracks = lyricAndSpecialTrackOverview(root, lyrics, documentIds, ids, entityIds, overview.tracks);
            if (opening) {
                inspectOpeningBindings(*opening, root, opening->scorePath, "resources",
                    openingBindingIndices(*opening, opening->scorePath, "coreResource"));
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

std::optional<OstfEffectiveKeyScale> ostfEffectiveKeyScale(const OstfScoreOverview& score, std::uint64_t tick) {
    if (tick > static_cast<std::uint64_t>(maxScoreTick)) return std::nullopt;
    const OstfKeyOverview* key = score.timeline.initialKey ? &*score.timeline.initialKey : nullptr;
    std::optional<std::uint64_t> latest;
    bool ambiguous = false;
    for (const auto& change : score.timeline.keyChanges) {
        if (change.atTick > tick) continue;
        if (!latest || change.atTick > *latest) {
            latest = change.atTick;
            key = &change.key;
            ambiguous = false;
        } else if (change.atTick == *latest) ambiguous = true;
    }
    return ambiguous ? std::nullopt : canonicalKeyScale(key);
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

OstfSampleFrameFraction ostfElapsedSourceSampleFrames(const ByteSequence& score,
    std::uint64_t startTick, std::uint64_t endTick, std::uint32_t sampleRateHz) {
    if (startTick > endTick || endTick > static_cast<std::uint64_t>(maxScoreTick) ||
        sampleRateHz == 0 || sampleRateHz > 768000) throw ByteError("SDK.INVALID_ARGUMENT");
    try {
        return readManifestJson(score, [&](const Json& root) {
            const auto version = text(root, "version");
            if (text(root, "format") != "OSTF" || (version != "5.4.0" && version != "6.0.0"))
                throw ByteError("SDK.UNSUPPORTED_FORMAT");
            const auto ppq = clock_detail::count(required(root, "ppq"), 960000);
            const auto& changes = required(required(root, "timeline"), "tempoChanges");
            if (ppq == 0 || !changes.is_array() || changes.empty()) invalid();

            std::uint64_t at = 0;
            std::optional<clock_detail::Decimal> active;
            OstfSampleFrameFraction total{0, 1};
            const auto includeUntil = [&](std::uint64_t nextTick) {
                const auto first = std::max(at, startTick);
                const auto last = std::min(nextTick, endTick);
                if (first < last)
                    total = clock_detail::add(total, clock_detail::segment(last - first, ppq, sampleRateHz, *active));
            };
            for (const auto& row : changes.array_range()) {
                const auto next = clock_detail::count(required(row, "at"), maxScoreTick);
                if (active ? next <= at : next != 0) invalid();
                if (active) includeUntil(next);
                active = clock_detail::tempo(required(row, "bpm"));
                at = next;
            }
            includeUntil(endTick);
            return total;
        }, true);
    } catch (const ByteError& error) {
        if (std::string_view(error.code()) == "SDK.INVALID_MANIFEST") throw ByteError("SDK.INVALID_STRUCTURE");
        throw;
    }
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

namespace {
bool validPreparedSessionId(std::string_view id) {
    const auto alphanumeric = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    };
    return !id.empty() && id.size() <= 128 && alphanumeric(id.front()) &&
        std::all_of(id.begin(), id.end(), [&](char c) {
            return alphanumeric(c) || c == '.' || c == '_' || c == ':' || c == '-';
        });
}

void verifyPreparedSessionRoster(const Json& session, const OstfScoreOverview& overview) {
    const auto authority = text(session, "authorityParticipantId");
    if (!validPreparedSessionId(authority) || !validPreparedSessionId(text(session, "sessionId"))) invalid();
    if (!session.contains("participants")) return;
    const auto& participants = required(session, "participants");
    if (!participants.is_array()) invalid();
    std::unordered_set<std::string_view> tracks;
    for (const auto& track : overview.tracks) tracks.insert(track.id);
    std::unordered_set<std::string> participantsSeen;
    for (const auto& participant : participants.array_range()) {
        const auto id = text(participant, "participantId");
        const auto kind = text(participant, "kind");
        const auto& assigned = required(participant, "assignedTrackIds");
        if (participant.size() != 3 || !validPreparedSessionId(id) || !participantsSeen.insert(id).second ||
            (kind != "human" && kind != "softwareAgent" && kind != "physicalRobot") || !assigned.is_array()) invalid();
        std::unordered_set<std::string> assignedSeen;
        for (const auto& track : assigned.array_range()) {
            if (!track.is_string()) invalid();
            auto trackId = track.as<std::string>();
            if (!validPreparedSessionId(trackId) || !tracks.count(trackId) ||
                !assignedSeen.insert(std::move(trackId)).second) invalid();
        }
    }
    if (!participantsSeen.count(authority)) invalid();
}
} // namespace

std::optional<OstfpPreparedSessionRoute> inspectCandidatePreparedSessionRoute(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    OstfpManifestProjection manifest;
    const auto score = verifyOstfpManifestMembers(archive, [&](const ByteSequence& bytes) {
        manifest = decodeOstfpManifestJson(bytes);
        if (classifyOstfpVersions(manifest.packageVersion, manifest.scoreVersion) != OstfpVersionFamily::candidate60)
            throw ByteError("SDK.UNSUPPORTED_FORMAT");
        return manifest;
    }, maxManifestBytes, maxMemberBytes);

    const auto identity = readManifestJson(score, [&](const Json& root) {
        if (text(root, "format") != manifest.scoreFormat || text(root, "version") != manifest.scoreVersion)
            invalid();
        const auto& document = required(root, "document");
        if (!document.is_object()) invalid();
        return document;
    });
    const auto production = std::find_if(manifest.documents.begin(), manifest.documents.end(),
        [](const auto& document) { return document.role == "productionSession"; });
    std::optional<OstfpPreparedSessionRoute> route;
    std::unordered_set<std::string_view> roles;
    for (const auto& document : manifest.documents) {
        if (document.role == "distributedSession") {
            if (!roles.insert(document.role).second || document.family != "OSTF-Prepared-Distributed-Session" ||
                document.version != "0.1.0") invalid();
            route = readManifestJson(archive.readMember(document.path, maxMemberBytes), [&](const Json& session) {
                const auto& pin = required(session, "score");
                const auto& length = required(pin, "byteLength");
                const auto& revision = required(session, "stateRevision");
                if (text(session, "profile") != document.family || text(session, "profileVersion") != document.version ||
                    text(session, "recordType") != "snapshot" || text(session, "sessionStatus") != "prepared" ||
                    !revision.is_uint64() || revision.as<std::uint64_t>() != 0 ||
                    text(session, "documentId") != text(identity, "id") ||
                    text(session, "revisionId") != text(identity, "revisionId") ||
                    text(pin, "sha256") != manifest.score.sha256 ||
                    !length.is_uint64() || length.as<std::uint64_t>() != score.byteLength()) invalid();
                if (session.size() != (session.contains("participants") ? 13 : 12) || pin.size() != 2 ||
                    !validPreparedSessionId(text(session, "documentId")) ||
                    !validPreparedSessionId(text(session, "revisionId"))) invalid();
                const auto planId = text(session, "performancePlanId");
                const auto visitId = text(session, "visitId");
                if (!validPreparedSessionId(planId) || !validPreparedSessionId(visitId)) invalid();
                auto overview = inspectOstfScoreOverview(score);
                const auto plan = std::find_if(overview.performancePlans.begin(), overview.performancePlans.end(),
                    [&](const auto& entry) { return entry.id == planId; });
                if (plan == overview.performancePlans.end()) invalid();
                const auto anchor = std::find_if(plan->visits.begin(), plan->visits.end(),
                    [&](const auto& visit) { return visit.id == visitId; });
                if (anchor == plan->visits.end()) invalid();
                verifyPreparedSessionRoster(session, overview);
                const auto anchorIndex = static_cast<std::size_t>(anchor - plan->visits.begin());
                return OstfpPreparedSessionRoute{std::move(*plan), anchorIndex};
            });
            continue;
        }
        const auto profile = std::find_if(std::begin(profiles), std::end(profiles),
            [&](const auto& entry) { return entry.role == document.role && !entry.candidate.empty(); });
        if (profile == std::end(profiles)) continue;
        if (!roles.insert(document.role).second || document.family != profile->family ||
            document.version != profile->candidate) invalid();
        readManifestJson(archive.readMember(document.path, maxMemberBytes), [&](const Json& companion) {
            if (text(companion, "profile") != document.family ||
                text(companion, "profileVersion") != document.version) invalid();
            const auto& pin = required(companion, "score");
            if (text(pin, "formatVersion") != manifest.scoreVersion ||
                text(pin, "sha256") != manifest.score.sha256) invalid();
            if ((pin.contains("documentId") && text(pin, "documentId") != text(identity, "id")) ||
                (pin.contains("revisionId") && text(pin, "revisionId") != text(identity, "revisionId"))) invalid();
            if (companion.contains("productionSha256") &&
                (production == manifest.documents.end() ||
                    text(companion, "productionSha256") != production->sha256)) invalid();
            return true;
        });
    }
    return route;
}

void verifyCandidateCompanionScorePins(const OstfpStoredZipInspection& archive,
    std::uint64_t maxManifestBytes, std::uint64_t maxMemberBytes) {
    (void)inspectCandidatePreparedSessionRoute(archive, maxManifestBytes, maxMemberBytes);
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

namespace {
bool resourceIdCharacter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

void checkStandaloneScore(const Json& root) {
    if (!root.is_object()) invalid();
    if (!root.contains("version") || !root.at("version").is_string())
        throw ByteError("SDK.UNSUPPORTED_FORMAT");
    const auto version = text(root, "version");
    if ((version != "5.4.0" && version != "6.0.0") || text(root, "format") != "OSTF")
        throw ByteError("SDK.UNSUPPORTED_FORMAT");
    static const std::unordered_set<std::string> allowed{
        "format", "version", "ppq", "song", "timeline", "harmony", "tracks", "soundSlots", "lyrics",
        "resources", "extensions", "drumKits", "contributors", "document", "relativePhrases", "generation",
        "presentation", "phraseLibrary", "clipChoices", "localization", "provenance", "midi",
        "ensembleInteractions", "performancePlans", "takeGroups", "musicalModel", "notation",
        "interchange", "specialTracks",
    };
    for (const auto& field : root.object_range())
        if (!allowed.count(field.key())) invalid();
    integerField(root, "ppq", 1, 960000);
    text(required(root, "song"), "title");
    const auto arrays = [](const Json& owner, std::initializer_list<const char*> keys) {
        for (const auto key : keys) if (!required(owner, key).is_array()) invalid();
    };
    arrays(root, {"resources", "tracks", "soundSlots"});
    arrays(required(root, "timeline"), {"sections", "tempoChanges", "meterChanges"});
    arrays(required(root, "harmony"), {"chords", "scales"});
    arrays(required(root, "lyrics"), {"documents", "phrases", "units", "alignments"});
}
} // namespace

SuppliedCoreResource inspectSuppliedCoreResource(const ByteSequence& score, std::string_view resourceId,
    const ByteSequence& supplied) {
    try {
        auto result = readManifestJson(score, [&](const Json& root) {
            checkStandaloneScore(root);
            SuppliedCoreResource found{};
            std::unordered_set<std::string> ids;
            for (const auto& row : root.at("resources").array_range()) {
                const auto id = text(row, "id");
                const auto kind = text(row, "kind");
                const auto uri = text(row, "uri");
                const auto pin = optionalString(row, "sha256");
                if (row.contains("name")) text(row, "name");
                if (row.size() != 3u + row.contains("name") + pin.has_value() || id.empty() || id.size() > 128 ||
                    !resourceIdCharacter(id.front()) || !std::all_of(id.begin(), id.end(), [](char c) {
                        return resourceIdCharacter(c) || c == '.' || c == '_' || c == ':' || c == '-';
                    }) || !ids.insert(id).second || uri.empty() ||
                    (kind != "audio" && kind != "midi" && kind != "text" && kind != "other")) invalid();
                if (pin && (pin->size() != 64 || !std::all_of(pin->begin(), pin->end(), [](char c) {
                    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
                }))) invalid();
                if (id == resourceId) {
                    found.resourceId = id;
                    found.kind = kind;
                    found.uri = uri;
                    found.declaredSha256 = pin;
                }
            }
            if (found.resourceId.empty()) throw ByteError("SDK.UNRESOLVED_RESOURCE");
            return found;
        });
        result.identity = supplied.identify();
        if (result.declaredSha256 && *result.declaredSha256 != result.identity.sha256)
            throw ByteError("SDK.STALE_ARTIFACT");
        result.scoreIdentity = score.identify();
        return result;
    } catch (const ByteError& error) {
        if (std::string_view(error.code()) == "SDK.INVALID_MANIFEST") throw ByteError("SDK.INVALID_STRUCTURE");
        throw;
    }
}

} // namespace ostf
