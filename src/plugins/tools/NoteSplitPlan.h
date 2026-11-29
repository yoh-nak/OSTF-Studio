#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ostfstudio::tools {
struct SplitSettings {
    enum Field { mode, first, last, curve, cycle, bias, speed, speedCurve, lock, gate,
                 velocityStart, velocityEnd, velocityCurve, human, chance, count };
    static constexpr int low[count] ={0,1,1,0,1,-100,-100,0,0,5,1,1,0,0,0};
    static constexpr int high[count]={2,64,64,100,128,100,100,100,3,100,127,127,100,20,100};
    std::array<int,count> v{1,4,32,50,4,0,0,50,1,75,100,100,50,0,100};
    juce::var encode() const {juce::Array<juce::var> a; for (int n:v) a.add(n); return a;}
    bool decode(const juce::var& a) {
        if (!a.isArray() || a.size()!=count) return false;
        for (int i=0;i<count;++i) if (!a[i].isInt() || int(a[i])<low[i] || int(a[i])>high[i]) return false;
        for (int i=0;i<count;++i) v[i]=int(a[i]);
        return true;
    }
};
struct SplitStroke {juce::int64 at,end;int velocity;};
struct SplitGroup {juce::String id;juce::int64 at,end;std::vector<SplitStroke> strokes;};
struct SplitPlan {std::vector<SplitGroup> groups;size_t total=0;bool overflow=false;};
inline constexpr int splitProposalByteLimit = 65536;
inline double splitEase(double t,int curve,int bias) {
    t=std::clamp(t,0.,1.);
    if (bias>0) t=std::pow(t,1.+.025*bias);
    if (bias<0) t=1.-std::pow(1.-t,1.-.025*bias);
    const auto exponent=.45+.0355*curve;
    return t<.5?.5*std::pow(2*t,exponent):1.-.5*std::pow(2*(1.-t),exponent);
}
// Meter segments come from the source timeline. All rounding uses its PPQ.
inline SplitPlan splitPlan(const juce::var& snapshot,const SplitSettings& settings) {
    using S=SplitSettings;
    SplitPlan plan;
    auto* notes=snapshot["notes"].getArray();
    const int ppq=snapshot["ppq"];
    if (!notes || (settings.v[S::mode]!=0 && ppq<=0)) return plan;
    const auto& v=settings.v;
    size_t attempts=0;
    for (const auto& note:*notes) {
        SplitGroup g{note["id"].toString(),note["start"],note["end"],{}};
        if (g.end<=g.at) continue;
        juce::Random rng(g.id.hashCode64());
        auto speed=[&](double t) {
            if (!v[S::speed]) return 1.;
            return 1.-std::abs(v[S::speed])*.0088*std::pow(v[S::speed]>0?t:1.-t,.4+.036*v[S::speedCurve]);
        };
        auto emit=[&](double pos,double step,double edge,double t,bool jitter) {
            if (++attempts>65536) {plan.overflow=true;return;}
            if (v[S::chance]<100 && rng.nextDouble()*100>=v[S::chance]) return;
            if (jitter && v[S::human]) pos+=(rng.nextDouble()*2.-1.)*.01*v[S::human]*step;
            auto at=std::clamp(juce::int64(std::llround(pos)),g.at,g.end-1);
            if (!g.strokes.empty()) at=std::max(at,g.strokes.back().at+1);
            const auto limit=std::min(g.end,juce::int64(std::llround(edge)));
            if (at>=limit) return;
            const auto end=std::clamp(juce::int64(std::llround(pos+step*v[S::gate]*.01)),at+1,limit);
            if (!g.strokes.empty()) g.strokes.back().end=std::min(g.strokes.back().end,at);
            const auto vel=juce::roundToInt(std::lerp(double(v[S::velocityStart]),double(v[S::velocityEnd]),splitEase(t,v[S::velocityCurve],0)));
            g.strokes.push_back({at,end,vel});
        };
        if (!v[S::mode]) {
            const auto n=int(std::min<juce::int64>(g.end-g.at,v[S::first]));
            const double step=double(g.end-g.at)/n;
            for(int i=0;i<n;++i) emit(g.at+i*step,step,double(g.end),(i+.5)/n,i!=0);
        } else {
            double pos=double(g.at);
            auto* meters=snapshot["meters"].getArray();
            int mi=-1;
            while (pos<g.end-.00001 && !plan.overflow) {
                while (meters && mi+1<meters->size() && double((*meters)[mi+1]["at"])<=pos+.00001) ++mi;
                const auto m=mi<0?juce::var{}:(*meters)[mi];
                const double origin=double(m["at"]),beat=4.*ppq/std::max(1,int(m.getProperty("d",4)));
                const double bar=beat*std::max(1,int(m.getProperty("n",4)));
                const double limit=meters && mi+1<meters->size()?std::min(double(g.end),double((*meters)[mi+1]["at"])):double(g.end);
                const auto density=[&](double t){return std::lerp(double(v[S::first]),double(v[S::last]),splitEase(t,v[S::curve],v[S::bias]));};
                if (v[S::mode]==2 && !v[S::lock]) {
                    const double t=(pos-g.at)/(g.end-g.at);
                    const auto step=std::max(1.,bar/density(t)*speed(t));
                    emit(pos,step,limit,t,pos>g.at);pos=std::min(pos+step,limit);continue;
                }
                const double cell=v[S::mode]==1 || v[S::lock]==1?bar:v[S::lock]==2?bar/2.:beat;
                const auto ordinal=std::floor((pos-origin)/cell+.0000001);
                const double end=std::min(limit,origin+(ordinal+1)*cell);
                if (end<=pos) {plan.overflow=true;break;}
                const auto barIndex=juce::int64(m.getProperty("bar",1))-1+juce::int64(std::floor((pos-origin)/bar+.0000001));
                const double t=v[S::mode]==2?((pos+end)*.5-g.at)/(g.end-g.at):
                    v[S::cycle]==1?1.:double(barIndex%v[S::cycle])/(v[S::cycle]-1);
                const int n=std::clamp(juce::roundToInt(density(t)*(end-pos)/bar),1,64);
                auto weight=[&](int i){return v[S::mode]==1?speed(n==1?.5:double(i)/(n-1)):1.;};
                double sum=0;for(int i=0;i<n;++i) sum+=weight(i);
                double at=pos;
                for (int i=0;i<n && !plan.overflow;++i) {
                    const double step=(end-pos)*weight(i)/sum;
                    emit(at,step,end,(at-g.at)/(g.end-g.at),i!=0);at+=step;
                }
                pos=end;
            }
        }
        if (plan.overflow) {plan.groups.clear();plan.total=0;return plan;}
        plan.total+=g.strokes.size();
        plan.groups.push_back(std::move(g));
    }
    return plan;
}
}
