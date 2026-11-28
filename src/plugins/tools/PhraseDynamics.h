#pragma once
#include "SectionPlan.h"

namespace ostfstudio::tools {
struct PhraseDynamics {
    int entry=0, exit=0, accent=0;
    static constexpr const char* schema=R"({"type":"object","properties":{"entry":{"type":"integer"},"exit":{"type":"integer"},"accent":{"type":"integer"}},"required":["entry","exit","accent"],"additionalProperties":false})";
    bool decode(const juce::var& v) {
        for (const auto* key:{"entry","exit","accent"})
            if (!v[key].isInt() || int(v[key]) < -32 || int(v[key]) > 32) return false;
        entry=v["entry"]; exit=v["exit"]; accent=v["accent"]; return true;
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
