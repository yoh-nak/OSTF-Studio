#pragma once
#include "core/ClipTiming.h"
#include "core/TempoMap.h"
#include <map>
#include <optional>

namespace ostfstudio {
struct NoteTimeBoundary { double source; bool move; };

// Move the selected source boundaries together. Fixed neighbouring boundaries
// keep distant phrases in place. Existing warp points follow the local stretch.
inline std::optional<ClipTiming> retimeAudioNotes(const ClipTiming& original, const TempoMap& clock,
        std::int64_t regionStart, std::int64_t availableTicks, double nativeSeconds,
        std::vector<NoteTimeBoundary> boundaries, double delta) {
    if (!original.valid() || !std::isfinite(delta) || delta==0 || nativeSeconds<=0 || availableTicks<1) return {};
    const auto onset=regionStart+original.leadingTicks;
    const double startSeconds=clock.secondsAt(onset);
    auto oldTick=[&](double phase) {
        return original.cycleTicks ? original.leadingTicks+original.timelinePhase(phase)*original.cycleTicks :
            original.leadingTicks+clock.tickAt(startSeconds+phase*nativeSeconds)-onset;
    };
    std::map<double,bool> pins{{0,false},{1,false}};
    for (auto p:boundaries) {
        if (!(p.source>=0 && p.source<=1)) return {};
        pins[p.source]|=p.move;
    }
    const bool fixedEnds=original.loop || original.phaseOffset!=0 || original.sourceLimitTicks!=0;
    if (fixedEnds && (pins.at(0) || pins.at(1))) return {};
    double lower=pins.at(0) ? -oldTick(0) : -1.e15;
    double upper=pins.at(1) ? availableTicks-oldTick(1) : 1.e15;
    for (auto it=std::next(pins.begin());it!=pins.end();++it) {
        const auto prev=std::prev(it);
        const double width=oldTick(it->first)-oldTick(prev->first);
        const double limit=std::max(0.,width-1.);
        if (it->second && !prev->second) lower=std::max(lower,-limit);
        if (prev->second && !it->second) upper=std::min(upper,limit);
    }
    if (lower>upper) return {};
    delta=std::clamp(delta,lower,upper);
    if (std::abs(delta)<.5) return {};
    std::map<double,double> knots;
    for (auto [src,move]:pins) knots[src]=oldTick(src)+(move?delta:0.);
    auto retain=[&](double src) {
        if (knots.contains(src) || src<=0 || src>=1) return;
        const auto right=pins.upper_bound(src), left=std::prev(right);
        const double a=oldTick(left->first), b=oldTick(right->first);
        knots[src]=oldTick(src)+delta*std::lerp(double(left->second),double(right->second),(oldTick(src)-a)/(b-a));
    };
    for (auto p:original.markers) retain(p.source);
    // Native playback is linear in seconds. Keep native tempo changes outside
    // the edited phrase when first converting to a musical-time warp.
    if (!original.cycleTicks)
        for (auto t=clock.nextChangeAfter(onset); t && clock.secondsAt(*t)<startSeconds+nativeSeconds; t=clock.nextChangeAfter(*t))
            retain((clock.secondsAt(*t)-startSeconds)/nativeSeconds);
    auto result=original;
    result.leadingTicks=std::llround(knots.at(0));
    result.cycleTicks=std::llround(knots.at(1))-result.leadingTicks;
    if (result.leadingTicks<0 || result.cycleTicks<1) return {};
    result.preservePitch=true;
    result.markers.clear();
    std::vector<WarpPoint> points;
    for (auto [src,tick]:knots) {
        WarpPoint point{src==0?0.:src==1?1.:(tick-result.leadingTicks)/result.cycleTicks,src};
        while (points.size()>=2) {
            const auto a=points[points.size()-2], b=points.back();
            const auto predicted=a.position+(point.position-a.position)*(b.source-a.source)/(src-a.source);
            if (std::abs(predicted-b.position)*result.cycleTicks>1.e-6) break;
            points.pop_back();
        }
        points.push_back(point);
    }
    result.markers.assign(points.begin()+1,points.end()-1);
    if (!result.valid() || result==original) return {};
    return result;
}
}
