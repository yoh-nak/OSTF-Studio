#pragma once
#include "BeatVelocity.h"
#include "GuitarVoicing.h"
#include <juce_core/juce_core.h>
#include <map>

namespace ostfstudio::tools {
inline juce::var toolObject(std::initializer_list<std::pair<juce::Identifier,juce::var>> fields) {
    juce::var result(new juce::DynamicObject);
    for (const auto& [key,value]:fields) result.getDynamicObject()->setProperty(key,value);
    return result;
}

// The editor publishes a completed copy; a DAW can request state on another thread.
class SectionSettings {
public:
    juce::var read() const { const juce::ScopedLock lock(mutex); return value; }
    void replace(juce::var updated) { const juce::ScopedLock lock(mutex); value=std::move(updated); }
private:
    mutable juce::CriticalSection mutex;
    juce::var value;
};
struct NotePlan {
    juce::Array<juce::var> changes;
    juce::var originals{new juce::DynamicObject};
    int groups=0,skipped=0;
    juce::String detail;
    std::optional<StringPitches> firstVoicing;
    void change(const juce::var& note,int value,bool extra=false) {
        changes.add(toolObject({{"id",note["id"]},{"value",value},{"extra",extra}}));
    }
};

inline NotePlan voiceChords(const juce::var& notes,int low,int high,bool connected=false,const juce::var& preceding={}) {
    using Group=std::vector<juce::var>;
    std::map<std::pair<juce::int64,juce::String>,Group> groups;
    if (auto* list=notes.getArray()) for (auto n:*list)
        groups[{juce::int64(n["start"]),n["clip"].toString()}].push_back(n);
    NotePlan plan;
    std::optional<StringPitches> previous;
    if (connected && preceding.isArray()) {
        std::vector<int> pitches;
        for (auto p:*preceding.getArray()) pitches.push_back(int(p));
        if (pitches.size()==6) {
            StringPitches voiced;
            std::sort(pitches.begin(),pitches.end());
            std::copy(pitches.begin(),pitches.end(),voiced.begin()); previous=voiced;
        } else previous=guitarVoicing(pitches,0,12);
    }
    std::map<std::pair<std::vector<int>,std::optional<StringPitches>>,std::optional<StringPitches>> cache;
    for (auto& [position,group]:groups) {
        std::stable_sort(group.begin(),group.end(),[](const auto& a,const auto& b){return int(a["pitch"])<int(b["pitch"]);});
        std::vector<int> pitches;
        for (const auto& note:group) pitches.push_back(int(note["pitch"]));
        auto [it,fresh]=cache.try_emplace(std::make_pair(pitches,previous));
        if (fresh) it->second=guitarVoicing(pitches,low,high,previous?&*previous:nullptr);
        if (!it->second) {++plan.skipped;continue;}
        const auto& voicing=*it->second;
        if (!plan.groups) {
            plan.firstVoicing=voicing;
            juce::StringArray frets;
            for (size_t i=0;i<6;++i) frets.add(juce::String(voicing[i]-guitarTuning[i]));
            plan.detail=frets.joinIntoString(" · ");
        }
        ++plan.groups;
        if (connected) previous=voicing;
        for (size_t i=0;i<6;++i) {
            const bool extra=i>=pitches.size();
            if (extra || pitches[i]!=voicing[i]) plan.change(group[std::min(i,group.size()-1)],voicing[i],extra);
        }
    }
    return plan;
}

// Offsets preserve played dynamics. The previous and next shapes are evaluated
// on the same note, so a downbeat is never interpolated with an unrelated offbeat.
inline int shapeOffset(int shape,BeatVelocity::Position beat) {
    constexpr int profiles[][8]={{0,0,0,0,0,0,0,0},{-5,-7,-9,-12,-12,-12,-10,-10},
                                 {12,8,0,-4,-5,-5,-3,0},{8,8,8,8,8,8,8,8}};
    return profiles[std::clamp(shape,1,4)-1][beat];
}
inline NotePlan shapeSection(const juce::var& notes,int shape,int previous,int beats,const juce::var& baseline) {
    BeatVelocity metric;
    NotePlan plan;
    if (auto* list=notes.getArray()) for (const auto& n:*list) {
        const auto id=n["id"].toString();
        const int current=n["velocity"];
        const auto remembered=baseline.getProperty(id,{});
        const int original=remembered.isArray() && remembered.size()==2 && int(remembered[1])==current
            ? int(remembered[0]) : current;
        const auto beat=metric.classify(double(n["quarters"]),int(n["n"]),int(n["d"]));
        const double mix=beats ? std::clamp(double(n["beatsIn"])/beats,0.0,1.0) : 1.;
        const int delta=int(std::lround(std::lerp(double(shapeOffset(previous,beat)),double(shapeOffset(shape,beat)),mix)));
        const int result=BeatVelocity::offset(original,delta);
        if (result!=current) plan.change(n,result);
        if (result!=original) plan.originals.getDynamicObject()->setProperty(id,juce::Array<juce::var>{original,result});
    }
    return plan;
}
}
