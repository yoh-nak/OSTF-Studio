#pragma once
#include "SdkToolContract.h"
#include "plugins/tools/NoteSplitPlan.h"
#include "plugins/tools/SectionPlan.h"

namespace ostfstudio::sdktool {
template<class Request>
inline juce::Result prepareSplit(Request&& propose, const juce::var& snapshot,
                                     juce::var& applyRequest, juce::String& preview) {
    if (snapshot.hasProperty("error")) return juce::Result::fail(snapshot["error"].toString());
    const auto* notes = snapshot["notes"].getArray();
    if (!notes || notes->isEmpty()) return juce::Result::fail(TRANS("Select notes in the piano roll."));
    namespace draft = ostf::tools::vst3_draft;
    const auto compact = juce::JSON::FormatOptions{}.withSpacing(juce::JSON::Spacing::none);
    const auto input = juce::JSON::toString(sdkSplitIntervals(*notes), compact).toStdString();
    if (input.size() > draft::max_description_bytes)
        return juce::Result::fail(TRANS("Select fewer notes or reduce split density."));
    std::string bytes;
    if (auto result = propose(input, bytes); result.failed()) return result;
    tools::SplitPlan plan;
    if (auto r = readSdkNoteSplits(bytes, *notes, plan); r.failed())
        return juce::Result::fail(TRANS("Invalid note edit.") + " (" + r.getErrorMessage() + ")");

    juce::StringArray examples;
    int changed = 0;
    for (const auto& group : plan.groups) {
        if (group.strokes.empty()) continue;
        ++changed;
        if (examples.size() < 6) {
            juce::StringArray strokes;
            for (const auto& stroke : group.strokes) {
                if (strokes.size() == 4) { strokes.add("..."); break; }
                strokes.add(juce::String(stroke.at) + "-" + juce::String(stroke.end) + " (" + juce::String(stroke.velocity) + ")");
            }
            examples.add(group.id + "   " + strokes.joinIntoString(", "));
        }
    }
    if (!changed) return juce::Result::fail(TRANS("No splits proposed for the selected notes."));
    preview = TRANS("Notes") + " " + juce::String(changed) + "   /   " + TRANS("Strokes") + " " + juce::String(int(plan.total))
            + "\n" + TRANS("Start-end ticks (velocity)") + "\n" + examples.joinIntoString("\n");
    if (changed > examples.size()) preview += "\n+" + juce::String(changed - examples.size());
    applyRequest = tools::toolObject({{"action","split"},{"section","selected"},{"stamp",snapshot["stamp"]},
                                     {"editRevision",snapshot["editRevision"]},
                                     {"proposal",juce::String::fromUTF8(bytes.data(), int(bytes.size()))}});
    return juce::Result::ok();
}
inline juce::Result prepareNoteSplit(Steinberg::FUnknown& component, const juce::var& snapshot,
                                     juce::var& applyRequest, juce::String& preview) {
    return prepareSplit([&](const auto& input, auto& bytes) {
        namespace draft = ostf::tools::vst3_draft;
        return requestProposal(component, "split-notes", "note-selection", input, bytes, draft::readNoteSplitProposal) == Steinberg::kResultOk
            ? juce::Result::ok() : juce::Result::fail(TRANS("Could not read the note split proposal."));
    }, snapshot, applyRequest, preview);
}
}
