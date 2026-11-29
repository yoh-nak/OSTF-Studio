#pragma once

#include "../../third_party/ostf-tools-sdk/tools_vst3_draft.hpp"
#include <juce_core/juce_core.h>
#include <set>

namespace ostfstudio::scaleproposal {
using TickRange = juce::Range<juce::int64>;
inline constexpr juce::int64 maxTick = 9007199254740991LL;

inline bool integerIn(const juce::var& value, juce::int64 low, juce::int64 high) {
    if (!value.isInt() && !value.isInt64() && !value.isDouble()) return false;
    const auto n = static_cast<double>(value);
    return n >= static_cast<double>(low) && n <= static_cast<double>(high) && std::floor(n) == n;
}

inline bool placement(const juce::var& row, TickRange& range) {
    if (!integerIn(row["start"], 0, maxTick)) return false;
    const auto start = static_cast<juce::int64>(row["start"]);
    if (!integerIn(row["duration"], 1, maxTick - start)) return false;
    range = TickRange::withStartAndLength(start, static_cast<juce::int64>(row["duration"]));
    return true;
}

inline juce::Result makeContext(const juce::var& score, TickRange range, juce::var& context) {
    if (range.isEmpty() || range.getStart() < 0 || range.getEnd() > maxTick || !integerIn(score["ppq"], 1, maxTick))
        return juce::Result::fail(TRANS("Invalid harmony range."));
    auto data = std::make_unique<juce::DynamicObject>();
    data->setProperty("ppq", score["ppq"]);
    data->setProperty("startTick", range.getStart());
    data->setProperty("endTick", range.getEnd());
    for (const auto* key : {"chords", "scales"}) {
        juce::Array<juce::var> selected;
        const auto& rows = score["harmony"][key];
        if (!rows.isVoid() && !rows.isArray()) return juce::Result::fail(TRANS("Invalid harmony event."));
        std::set<juce::String> ids;
        if (const auto* list = rows.getArray()) for (const auto& row : *list) {
            TickRange span;
            const auto id = row["id"].toString();
            if (!row["id"].isString() || id.isEmpty() || !ids.insert(id).second || !placement(row, span))
                return juce::Result::fail(TRANS("Invalid harmony event."));
            if (span.intersects(range)) selected.add(row);
        }
        data->setProperty(key, selected);
    }
    context = juce::var(data.release());
    return juce::Result::ok();
}

inline bool advertised(const juce::var& description) {
    const auto* revisions = description["revisions"].getArray();
    const auto* operations = description["operations"].getArray();
    if (!revisions || !revisions->contains(1) || !operations) return false;
    for (const auto& op : *operations) {
        const auto* features = op["requiredHostFeatures"].getArray();
        if (op["operation"] == "edit-scale" && op["target"] == "harmony-range" && features &&
            std::all_of(features->begin(), features->end(), [](const auto& f) { return f == "edit-transaction"; })) return true;
    }
    return false;
}

inline bool validScale(const juce::var& row) {
    const auto id = row["id"].toString();
    const auto& tonic = row["tonic"];
    const auto step = tonic["step"].toString();
    const auto* intervals = row["intervals"].getArray();
    const juce::String alnum = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    if (!row.isObject() || row.getDynamicObject()->getProperties().size() != 5 || !row["id"].isString() ||
        id.isEmpty() || id.length() > 128 || !alnum.containsChar(id[0]) || !id.containsOnly(alnum + "._:-") ||
        !tonic.isObject() || tonic.getDynamicObject()->getProperties().size() != 2 || !tonic["step"].isString() ||
        step.length() != 1 || !step.containsOnly("ABCDEFG") || !integerIn(tonic["alter"], -2, 2) ||
        !intervals || intervals->size() > 12) return false;
    unsigned mask = 0;
    for (const auto& value : *intervals) {
        if (!integerIn(value, 0, 11)) return false;
        const auto bit = 1u << static_cast<int>(value);
        if (mask & bit) return false;
        mask |= bit;
    }
    return (mask & 1u) != 0;
}

// Check every addition before allowing the host to commit one edit.
inline bool canStage(const juce::var& rows, const juce::var& existing, TickRange range) {
    if (!rows.isArray() || rows.getArray()->isEmpty()) return false;
    std::set<juce::String> ids;
    std::vector<TickRange> occupied;
    if (const auto* list = existing.getArray()) for (const auto& row : *list) {
        TickRange span;
        if (!placement(row, span) || !ids.insert(row["id"].toString()).second) return false;
        if (span.intersects(range)) occupied.push_back(span);
    }
    for (const auto& row : *rows.getArray()) {
        TickRange span;
        if (!validScale(row) || !placement(row, span) || !range.contains(span) || !ids.insert(row["id"].toString()).second ||
            std::any_of(occupied.begin(), occupied.end(), [span](auto other) { return span.intersects(other); })) return false;
        occupied.push_back(span);
    }
    return true;
}

inline juce::var parsePayload(const std::string& bytes) {
    if (bytes.empty() || bytes.find('\0') != std::string::npos || !juce::CharPointer_UTF8::isValidString(bytes.data(), int(bytes.size()))) return {};
    return juce::JSON::parse(juce::String::fromUTF8(bytes.data(), int(bytes.size())));
}

inline juce::Result read(Steinberg::FUnknown& component, const juce::var& score, TickRange range, juce::Array<juce::var>& additions) {
    namespace sdk = ostf::tools::vst3_draft;
    std::string bytes;
    if (sdk::readToolDescription(component, bytes) != Steinberg::kResultOk || !advertised(parsePayload(bytes)))
        return juce::Result::fail(TRANS("Unsupported OSTF tool contract."));
    juce::var context;
    if (const auto result = makeContext(score, range, context); result.failed()) return result;
    const auto status = sdk::readScaleProposal(component, juce::JSON::toString(context, true).toStdString(), bytes);
    if (status == Steinberg::kResultFalse) return juce::Result::fail(TRANS("No unassigned chord range in this bar."));
    if (status != Steinberg::kResultOk) return juce::Result::fail(TRANS("The scale tool could not read this harmony range."));
    const auto rows = parsePayload(bytes);
    if (!canStage(rows, score["harmony"]["scales"], range)) return juce::Result::fail(TRANS("Invalid or conflicting scale proposal."));
    additions = *rows.getArray();
    return juce::Result::ok();
}
}
