#pragma once
#include "SectionPlan.h"

namespace ostfstudio::tools {
struct PhraseDynamics {
    int entry=0, exit=0, accent=0, level=0;
    static constexpr const char* layeredSchema=R"({"type":"object","properties":{"level":{"type":"integer"},"entry":{"type":"integer"},"exit":{"type":"integer"},"accent":{"type":"integer"}},"required":["level","entry","exit","accent"],"additionalProperties":false})";
    static constexpr const char* schema=R"({"type":"object","properties":{"entry":{"type":"integer"},"exit":{"type":"integer"},"accent":{"type":"integer"}},"required":["entry","exit","accent"],"additionalProperties":false})";
    bool decode(const juce::var& v) {
        for (const auto* key:{"entry","exit","accent"})
            if (!v[key].isInt() || int(v[key]) < -32 || int(v[key]) > 32) return false;
        if (v.hasProperty("level") && (!v["level"].isInt() || std::abs(double(v["level"]))>32)) return false;
        entry=v["entry"]; exit=v["exit"]; accent=v["accent"]; level=int(v["level"]); return true;
    }
    // Keep each scope's contribution so a revised section can retain a bar or chord edit.
    NotePlan layered(const juce::Array<juce::var>& notes, const juce::var& baseline,
                     const juce::String& scope, juce::int64 from, juce::int64 until,
                     const juce::String& legacySelection={}) const {
        NotePlan plan;
        for (const auto& note : notes) {
            const auto id=note["id"].toString();
            const int current=note["velocity"];
            const auto prior=baseline.getProperty(id,{});
            int original=current;
            auto layers=toolObject({});
            if (prior.isObject() && int(prior["after"])==current && prior["layers"].isObject()) {
                original=prior["original"];
                layers=prior["layers"].clone();
            } else if (prior.isArray() && prior.size()==3 && int(prior[1])==current) {
                // Reopen a phrase saved by the three-control editor.
                original=prior[0];
                layers.getDynamicObject()->setProperty(prior[2].toString(),current-original);
            }
            const double position=until>from ? std::clamp(double(juce::int64(note["start"])-from)/double(until-from),0.,1.) : 0.;
            const auto beat=BeatVelocity{}.classify(note["quarters"],note["n"],note["d"]);
            const int pulse=beat==BeatVelocity::primary ? accent : beat==BeatVelocity::secondary ? accent/2 : 0;
            const int delta=level+juce::roundToInt(entry+(exit-entry)*position)+pulse;
            auto& contributions=*layers.getDynamicObject();
            if (legacySelection.isNotEmpty() && legacySelection!=scope)
                contributions.removeProperty(legacySelection);
            if (delta) contributions.setProperty(scope,delta);
            else contributions.removeProperty(scope);
            int value=original;
            for (const auto& item : contributions.getProperties()) value+=int(item.value);
            value=std::clamp(value,1,127);
            if (value!=current) plan.change(note,value);
            if (contributions.getProperties().size())
                plan.originals.getDynamicObject()->setProperty(id,toolObject({{"original",original},{"after",value},{"layers",layers}}));
        }
        return plan;
    }
    NotePlan shape(const juce::Array<juce::var>& notes,const juce::var& baseline,const juce::String& scope={}) const {
        NotePlan plan;
        if (notes.isEmpty()) return plan;
        const juce::int64 start=notes.getFirst()["start"],end=notes.getLast()["start"];
        for (const auto& n:notes) {
            const double t=end>start?double(juce::int64(n["start"])-start)/double(end-start):0.;
            const auto beat=BeatVelocity{}.classify(n["quarters"],n["n"],n["d"]);
            const int emphasis=beat==BeatVelocity::primary?accent:beat==BeatVelocity::secondary?accent/2:0;
            const auto id=n["id"].toString();
            const auto prior=baseline.getProperty(id,{});
            const int current=n["velocity"];
            const int original=prior.isArray() && prior.size()==3 && prior[2].toString()==scope && int(prior[1])==current
                ? int(prior[0]):current;
            const int value=BeatVelocity::offset(original,juce::roundToInt(entry+(exit-entry)*t)+emphasis);
            if (value!=current) plan.change(n,value);
            if (value!=original) plan.originals.getDynamicObject()->setProperty(id,juce::Array<juce::var>{original,value,scope});
        }
        return plan;
    }
};
}
