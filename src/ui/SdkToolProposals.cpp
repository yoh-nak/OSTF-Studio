#include "ui/SdkToolProposals.h"
#include "ToolSdkData.h"
#include "plugins/tools/NoteSplitPlan.h"
#include <juce_javascript/juce_javascript.h>
#include <map>

namespace ostfstudio {
namespace {
// JUCE's embedded JS engine has typed arrays but no Web TextDecoder.
// decodeURIComponent performs strict UTF-8 decoding, including BOM preservation.
constexpr auto adapter = R"js(
// The SDK's JSON tokenizer uses the ES2022 Array.at method.
if (!Array.prototype.at) {
    Object.defineProperty(Array.prototype, "at", { value(index) {
        const offset = Math.trunc(Number(index)) || 0;
        return this[offset < 0 ? this.length + offset : offset];
    } });
}
class TextDecoder {
    decode(bytes) {
        let escaped = "";
        for (const byte of bytes) escaped += "%" + byte.toString(16).padStart(2, "0");
        return decodeURIComponent(escaped);
    }
}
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
        if (kind === "split") return JSON.stringify(parseDraftNoteSplits(bytes, context));
        if (kind === "velocity") return JSON.stringify(parseDraftVelocityChanges(bytes));
        if (kind === "scale") return JSON.stringify(parseDraftScaleAdditions(bytes, context[0], context[1]));
        const [operation, target, features] = context;
        const host = { revisions: [1], operations: [{ operation, target, requiredHostFeatures: [] }] };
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
    auto result = engine.execute(script + adapter);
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

juce::var readScaleAdditions(const std::string& bytes, juce::Range<juce::int64> range) {
    juce::var rows;
    readProposal("scale", bytes, juce::Array<juce::var>{range.getStart(), range.getEnd()}, rows);
    return rows;
}
}

juce::Result readSdkNoteSplits(const juce::String& proposal, const juce::Array<juce::var>& selectedNotes,
                               tools::SplitPlan& output) {
    const auto bytes = proposal.getNumBytesAsUTF8();
    if (bytes > tools::splitProposalByteLimit) return juce::Result::fail("SDK.RESOURCE_LIMIT");
    juce::Array<juce::var> selection;
    std::map<juce::String, juce::Range<juce::int64>> spans;
    for (const auto& note : selectedNotes) {
        auto* interval = new juce::DynamicObject;
        interval->setProperty("noteId", note["id"]);
        interval->setProperty("startTick", note["start"]);
        interval->setProperty("endTick", note["end"]);
        selection.add(juce::var(interval));
        spans.try_emplace(note["id"].toString(), static_cast<juce::int64>(note["start"]), static_cast<juce::int64>(note["end"]));
    }
    juce::var groups;
    if (auto r = readProposal("split", proposal.toStdString(), selection, groups); r.failed()) return r;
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
