#include "ui/SdkToolProposals.h"
#include "ui/SdkJavascriptText.h"
#include "ToolSdkData.h"
#include "plugins/tools/NoteSplitPlan.h"
#include <juce_javascript/juce_javascript.h>
#include <map>

namespace ostfstudio {
namespace {
constexpr auto adapter = R"js(
function checkHostStrings(value) {
    // JUCE strings cannot carry NUL or isolated UTF-16 surrogates. With the
    // Unicode flag the pair making up a supplementary character stays intact.
    const unsupported = /[\u0000\uD800-\uDFFF]/u;
    if (typeof value === "string" && unsupported.test(value)) throw new Error("Invalid text.");
    if (value && typeof value === "object") {
        for (const key of Object.keys(value)) {
            if (unsupported.test(key)) throw new Error("Invalid property name.");
            checkHostStrings(value[key]);
        }
    }
}
function validateProposal(kind, hex, contextJson) {
    const bytes = new Uint8Array(hex.length / 2);
    for (let i = 0; i < bytes.length; ++i) bytes[i] = parseInt(hex.slice(i * 2, i * 2 + 2), 16);
    const context = JSON.parse(contextJson);
    try {
        // Only an escaped string can encode these characters in valid UTF-8 JSON.
        // Check extension fields too, before the SDK projects the recognized keys.
        if (bytes.includes(92)) checkHostStrings(parseJson(bytes, "round-trip"));
        if (kind === "splitSelection") {
            const intervals = parseJson(bytes, "round-trip");
            if (!Array.isArray(intervals)) throw new Error("Invalid split selection.");
            // The official split reader checks every source ID and interval, even with no strokes.
            parseDraftNoteSplits(new Uint8Array([91, 93]), intervals);
            return JSON.stringify(intervals);
        }
        if (kind === "split") return JSON.stringify(parseDraftNoteSplits(bytes, context));
        if (kind === "stageSplit") return JSON.stringify(stageDraftNoteSplits(bytes, ...context));
        if (kind === "velocity") return JSON.stringify(parseDraftVelocityChanges(bytes));
        if (kind === "stageScale") return JSON.stringify(stageDraftScaleAdditions(bytes, ...context));
        if (kind === "request") {
            const r = parseDraftToolProposalRequest(bytes);
            return JSON.stringify([r.revision, r.operation, r.target, JSON.stringify(r.input)]);
        }
        const [operation, target, features, input] = context;
        const host = { revisions: [1], operations: [{ operation, target, requiredHostFeatures: [] }] };
        if (kind === "encode") {
            const wire = encodeDraftToolProposalRequest(host, parseDraftToolDescription(bytes), target,
                new Set(features), operation, new TextEncoder().encode(input));
            return JSON.stringify([new TextDecoder().decode(wire)]);
        }
        const match = negotiateDraftTool(host, parseDraftToolDescription(bytes), target, new Set(features));
        return JSON.stringify(match ? match.operations : []);
    } catch (error) {
        return error.diagnostic ? error.diagnostic.code : String(error);
    }
}
)js";

juce::Result readProposal(const char* kind, const std::string& bytes, const juce::var& context, juce::var& rows) {
    if (bytes.size() > tools::splitProposalByteLimit) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    juce::JavascriptEngine engine;
    auto script = juce::String::fromUTF8(ToolSdkData::toolproposals_js, ToolSdkData::toolproposals_jsSize);
    auto result = engine.execute(script + sdkJavascriptText + adapter);
    if (result.failed()) return result;
    const juce::var args[]{kind, juce::String::toHexString(bytes.data(), int(bytes.size()), 0),
                           juce::JSON::toString(context, true)};
    const auto reply = engine.callFunction("validateProposal", {juce::var{}, args, 3}, &result).toString();
    if (result.failed()) return result;
    rows = juce::JSON::parse(reply);
    return rows.isArray() ? juce::Result::ok() : juce::Result::fail(reply.isEmpty() ? "Invalid OSTF tool proposal." : reply);
}
}

namespace sdktool {
juce::Result encodeRequest(const std::string& description, const char* operation, const char* target,
                           const std::string& input, std::string& request) {
    if (input.size() > tools::splitProposalByteLimit) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    if (input.empty() || input.find('\0') != std::string::npos
        || !juce::CharPointer_UTF8::isValidString(input.data(), int(input.size()))) return juce::Result::fail("SDK.INVALID_JSON");
    const juce::Array<juce::var> features{"edit-transaction"};
    juce::var result;
    const juce::Array<juce::var> context{operation, target, features, juce::String::fromUTF8(input.data(), int(input.size()))};
    if (auto status = readProposal("encode", description, context, result); status.failed()) return status;
    request = result[0].toString().toStdString();
    return juce::Result::ok();
}

juce::var decodeRequest(const std::string& request) {
    juce::var fields;
    readProposal("request", request, {}, fields);
    return fields;
}

juce::Result stageSplitIds(const std::string& bytes, const juce::Array<juce::var>& selectedNotes,
                           juce::int64 expectedRevision, juce::int64 currentRevision,
                           const juce::Array<juce::var>& occupied, const juce::Array<juce::var>& fresh,
                           juce::StringArray& duplicateIds) {
    juce::var staged;
    const juce::Array<juce::var> context{sdkSplitIntervals(selectedNotes), expectedRevision, currentRevision, occupied, fresh};
    if (auto r = readProposal("stageSplit", bytes, context, staged); r.failed()) return r;
    juce::StringArray ids;
    for (const auto& group : *staged.getArray()) {
        const auto& strokes = group["notes"];
        // The first stroke reuses the source event. Subsequent strokes become duplicates in order.
        for (int i = 1; i < strokes.size(); ++i) ids.add(strokes[i]["noteId"].toString());
    }
    duplicateIds = std::move(ids);
    return juce::Result::ok();
}
juce::var readSplitSelection(const std::string& bytes) {
    juce::var intervals;
    readProposal("splitSelection", bytes, juce::Array<juce::var>{}, intervals);
    return intervals;
}
bool negotiate(const std::string& bytes, const juce::String& operation, const char* target,
               std::initializer_list<const char*> features) {
    juce::Array<juce::var> available;
    for (auto f : features) available.add(f);
    juce::var matches;
    return readProposal("discovery", bytes, juce::Array<juce::var>{operation, target, available}, matches).wasOk()
        && matches.getArray()->contains(operation);
}

juce::var readVelocityChanges(const std::string& bytes) {
    juce::var rows;
    readProposal("velocity", bytes, juce::Array<juce::var>{}, rows);
    return rows;
}

juce::var stageScaleAdditions(const std::string& bytes, juce::Range<juce::int64> range, const juce::var& existing,
                             juce::int64 expectedRevision, juce::int64 currentRevision) {
    juce::var rows;
    // Historical scores can omit the optional harmony.scales list.
    const auto scales = existing.isVoid() ? juce::var(juce::Array<juce::var>{}) : existing;
    readProposal("stageScale", bytes, juce::Array<juce::var>{range.getStart(), range.getEnd(), expectedRevision, currentRevision, scales}, rows);
    return rows;
}
}

juce::Array<juce::var> sdkSplitIntervals(const juce::Array<juce::var>& selectedNotes) {
    juce::Array<juce::var> selection;
    for (const auto& note : selectedNotes) {
        auto* interval = new juce::DynamicObject;
        interval->setProperty("noteId", note["id"]);
        interval->setProperty("startTick", note["start"]);
        interval->setProperty("endTick", note["end"]);
        selection.add(juce::var(interval));
    }
    return selection;
}

juce::Result readSdkNoteSplits(const std::string& proposal, const juce::Array<juce::var>& selectedNotes,
                               tools::SplitPlan& output) {
    juce::var groups;
    if (auto r = readProposal("split", proposal, sdkSplitIntervals(selectedNotes), groups); r.failed()) return r;
    std::map<juce::String, juce::Range<juce::int64>> spans;
    for (const auto& note : selectedNotes)
        spans.try_emplace(note["id"].toString(), static_cast<juce::int64>(note["start"]), static_cast<juce::int64>(note["end"]));
    tools::SplitPlan plan;
    for (const auto& row : *groups.getArray()) {
        const auto id = row["noteId"].toString();
        const auto span = spans.at(id);
        tools::SplitGroup group{id, span.getStart(), span.getEnd(), {}};
        for (const auto& stroke : *row["strokes"].getArray())
            group.strokes.push_back({stroke["startTick"], stroke["endTick"], stroke["velocity"]});
        plan.total += group.strokes.size();
        plan.groups.push_back(std::move(group));
    }
    output = std::move(plan);
    return juce::Result::ok();
}
}
