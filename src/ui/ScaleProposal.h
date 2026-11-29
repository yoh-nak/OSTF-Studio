#pragma once

#include "SdkToolContract.h"
#include <juce_core/juce_core.h>
#include <set>

namespace ostfstudio::scaleproposal {
using TickRange = juce::Range<juce::int64>;
inline constexpr juce::int64 maxTick = 9007199254740991LL;

inline bool placement(const juce::var& row, TickRange& range) {
    if (!sdktool::integerIn(row["start"], 0, maxTick)) return false;
    const auto start = static_cast<juce::int64>(row["start"]);
    if (!sdktool::integerIn(row["duration"], 1, maxTick - start)) return false;
    range = TickRange::withStartAndLength(start, static_cast<juce::int64>(row["duration"]));
    return true;
}

inline juce::Result makeContext(const juce::var& score, TickRange range, juce::var& context) {
    if (range.isEmpty() || range.getStart() < 0 || range.getEnd() > maxTick || !sdktool::integerIn(score["ppq"], 1, maxTick))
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

// Check decoded SDK additions against IDs and spans in the current project.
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
        if (!placement(row, span) || !range.contains(span) || !ids.insert(row["id"].toString()).second ||
            std::any_of(occupied.begin(), occupied.end(), [span](auto other) { return span.intersects(other); })) return false;
        occupied.push_back(span);
    }
    return true;
}

inline juce::Result read(Steinberg::FUnknown& component, const juce::var& score, TickRange range, juce::Array<juce::var>& additions) {
    namespace sdk = ostf::tools::vst3_draft;
    std::string bytes;
    if (!sdktool::supports(component, "edit-scale", "harmony-range"))
        return juce::Result::fail(TRANS("Unsupported OSTF tool contract."));
    juce::var context;
    if (const auto result = makeContext(score, range, context); result.failed()) return result;
    const auto status = sdk::readScaleProposal(component, juce::JSON::toString(context, true).toStdString(), bytes);
    if (status == Steinberg::kResultFalse) return juce::Result::fail(TRANS("No unassigned chord range in this bar."));
    if (status != Steinberg::kResultOk) return juce::Result::fail(TRANS("The scale tool could not read this harmony range."));
    const auto rows = sdktool::readScaleAdditions(bytes, range);
    if (!canStage(rows, score["harmony"]["scales"], range)) return juce::Result::fail(TRANS("Invalid or conflicting scale proposal."));
    additions = *rows.getArray();
    return juce::Result::ok();
}
}
