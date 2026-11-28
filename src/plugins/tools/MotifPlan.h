#pragma once
#include "SectionPlan.h"
#include <set>

namespace ostfstudio::tools {
// Relative ticks keep the preview, the AI payload and the destination independent of timeline origin.
inline bool validMotif(const juce::var& notes,int expected,juce::int64 span) {
    if (!notes.isArray() || expected<1 || expected>96 || notes.size()!=expected || span<1) return false;
    for (const auto& n:*notes.getArray()) {
        for (const auto* key:{"at","length","pitch","velocity"})
            if (!n[key].isInt() && !n[key].isInt64()) return false;
        const juce::int64 at=n["at"],len=n["length"],pitch=n["pitch"],v=n["velocity"];
        if (at<0 || at>=span || len<1 || len>span-at || pitch<0 || pitch>127 || v<1 || v>127) return false;
    }
    return true;
}
inline juce::var varyMotif(const juce::var& source,juce::int64 span,int ppq,int mode,int similarity,juce::Random& random) {
    if (!validMotif(source,source.size(),span)) return {};
    auto result=source.clone();
    const int count=source.size();
    std::vector<int> order;
    std::set<int> tones;
    for (int i=0;i<count;++i) { order.push_back(i);tones.insert(int(source[i]["pitch"])%12); }
    for (int i=count-1;i>0;--i) std::swap(order[size_t(i)],order[size_t(random.nextInt(i+1))]);
    if (mode==0) mode=1+random.nextInt(5);
    const int changes=std::clamp(int(std::lround(count*(1.-std::clamp(similarity,20,95)/100.))),1,count);
    if (mode==1) std::stable_sort(order.begin(),order.end(),[&](int a,int b){return juce::int64(source[a]["at"])>juce::int64(source[b]["at"]);});
    const int direction=random.nextBool()?1:-1;
    for (int j=0;j<changes;++j) {
        const int i=order[size_t(j)];
        auto* n=result[i].getDynamicObject();
        const int pitch=n->getProperty("pitch");
        const juce::int64 at=n->getProperty("at"),len=n->getProperty("length");
        if (mode==2) {
            const auto step=std::max(1,ppq/4);
            const auto moved=std::clamp<juce::int64>(at+direction*step,0,span-len);
            n->setProperty("at",moved);
            if (moved==at) n->setProperty("length",std::max<juce::int64>(1,len*3/4));
        } else if (mode==3) {
            n->setProperty("length",std::clamp<juce::int64>(len+(random.nextBool()?1:-1)*std::max<juce::int64>(1,len/3),1,span-at));
        } else if (mode==5) {
            // Move the repeated figure by the same interval to preserve its internal steps.
            const int interval=direction*(similarity>=70?2:5);
            n->setProperty("pitch",std::clamp(pitch+interval,0,127));
        } else {
            int sign=mode==4 && i<count/2?-direction:direction;
            int next=pitch;
            for (int pass=0;pass<2 && next==pitch;++pass,sign=-sign)
                for (int d=1;d<=12;++d) {
                    const int p=pitch+sign*d;
                    if (p>=0 && p<=127 && (tones.size()==1?(d==2 || d==12):tones.count(p%12)!=0)) {next=p;break;}
                }
            n->setProperty("pitch",next);
        }
    }
    return result;
}
inline constexpr auto motifSchema=R"({"type":"object","properties":{"notes":{"type":"array","items":{"type":"object","properties":{"at":{"type":"integer"},"length":{"type":"integer"},"pitch":{"type":"integer"},"velocity":{"type":"integer"}},"required":["at","length","pitch","velocity"],"additionalProperties":false}}},"required":["notes"],"additionalProperties":false})";
}
