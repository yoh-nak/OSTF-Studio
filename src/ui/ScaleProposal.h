#pragma once

#include "SdkToolContract.h"
#include "plugins/tools/NativeTool.h"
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

inline juce::Result read(ostfstudio::tools::NativeTool& tool, const juce::var& score, TickRange range,
                         juce::int64 revision, std::string& wire, juce::Array<juce::var>& additions) {
    juce::var context;
    if (const auto result = makeContext(score, range, context); result.failed()) return result;
    const auto compact = juce::JSON::FormatOptions{}.withSpacing(juce::JSON::Spacing::none);
    std::string envelope, bytes;
    if (auto result = sdktool::encodeRequest(tool.descriptor(), "edit-scale", "harmony-range",
        juce::JSON::toString(context, compact).toStdString(), envelope); result.failed())
        return result;
    if (auto result = tool.propose(envelope, bytes); result.failed()) return result;
    const auto rows = sdktool::stageScaleAdditions(bytes, range, score["harmony"]["scales"], revision, revision);
    if (!rows.isArray()) return juce::Result::fail(TRANS("Invalid or conflicting scale proposal."));
    wire = std::move(bytes);
    additions = *rows.getArray();
    return juce::Result::ok();
}

inline juce::Result read(Steinberg::FUnknown& component, const juce::var& score, TickRange range,
                         juce::int64 revision, std::string& wire, juce::Array<juce::var>& additions) {
    namespace sdk = ostf::tools::vst3_draft;
    std::string bytes;
    juce::var context;
    if (const auto result = makeContext(score, range, context); result.failed()) return result;
    const auto compact = juce::JSON::FormatOptions{}.withSpacing(juce::JSON::Spacing::none);
    const auto status = sdktool::requestProposal(component, "edit-scale", "harmony-range",
        juce::JSON::toString(context, compact).toStdString(), bytes, sdk::readScaleProposal);
    if (status == Steinberg::kResultFalse) return juce::Result::fail(TRANS("No unassigned chord range in this selection."));
    if (status != Steinberg::kResultOk) return juce::Result::fail(TRANS("The scale tool could not read this harmony range."));
    const auto rows = sdktool::stageScaleAdditions(bytes, range, score["harmony"]["scales"], revision, revision);
    if (!rows.isArray()) return juce::Result::fail(TRANS("Invalid or conflicting scale proposal."));
    wire = std::move(bytes);
    additions = *rows.getArray();
    return juce::Result::ok();
}
}
