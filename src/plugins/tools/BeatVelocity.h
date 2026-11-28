#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace ostfstudio::tools {
struct BeatVelocity {
    enum Position { primary, secondary, weakBeat, offbeat, firstSixteenth, lastSixteenth, triplet, other };
    std::array<int,8> accents{120,105,85,75,66,62,72,70};
    int base=64, contrast=100, minimum=1, maximum=127, tolerance=10;
    bool beatsOnly=false;

    Position classify(double time, int n, int d) const {
        if (n < 1 || d < 1 || !std::isfinite(time)) return other;
        const double unit=4.0/d, length=n*unit;
        double position=std::fmod(time,length);
        if (position<0) position+=length;
        const double beat=position/unit, toleranceFraction=tolerance*.01;
        const int nearest=int(std::round(beat));
        const bool compound=d==8 && n>=6 && n%3==0;
        if (std::abs(position-nearest*unit)<=std::max(.0005,unit*toleranceFraction)) {
            const int index=nearest%n;
            if (index==0) return primary;
            if (compound) return index%3==0 ? secondary : weakBeat;
            const bool accent=(n==4 && index==2) || (n==5 && index==3)
                || (n==7 && d==8 && (index==2 || index==4)) || (n>4 && n%2==0 && index==n/2);
            return accent ? secondary : weakBeat;
        }
        if (compound) {
            const int half=int(std::round(beat*2));
            return half%2 && std::abs(position-half*unit*.5)<=std::max(.0005,unit*.5*toleranceFraction) ? offbeat : other;
        }
        constexpr double points[]{.25,1./3,.5,2./3,.75};
        constexpr Position positions[]{firstSixteenth,triplet,offbeat,triplet,lastSixteenth};
        const double fraction=beat-std::floor(beat);
        int best=0;
        for (int i=1;i<5;++i) if (std::abs(fraction-points[i])<std::abs(fraction-points[best])) best=i;
        return std::abs(fraction-points[best])<=toleranceFraction ? positions[best] : other;
    }
    int apply(double time,int n,int d,int current) const {
        const auto position=classify(time,n,d);
        if (beatsOnly && position>weakBeat) return current;
        const auto value=int(std::floor(base+(accents[position]-base)*contrast*.01+.5));
        return std::clamp(value,std::min(minimum,maximum),std::max(minimum,maximum));
    }
    static int offset(int current,int delta) { return std::clamp(current+delta,1,127); }
};
}
