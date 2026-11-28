#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>
#include <optional>
#include <span>

namespace ostfstudio::tools {
using StringPitches = std::array<int, 6>;
inline constexpr StringPitches guitarTuning{40,45,50,55,59,64};

// Standard tuning, ordered from low E to high E. Each input pitch class must survive.
inline std::optional<StringPitches> guitarVoicing(std::span<const int> input, int low, int high,
                                                 const StringPitches* previous=nullptr) {
    if (input.size()<3 || input.size()>6 || low<0 || high>24 || low>=high) return {};
    unsigned classes=0;
    for (int pitch:input) {
        if (pitch<0 || pitch>127) return {};
        classes |= 1u << (pitch%12);
    }
    if (std::popcount(classes)<3) return {};
    const auto [bottom,top]=std::minmax_element(input.begin(),input.end());
    std::optional<StringPitches> best;
    double bestScore=std::numeric_limits<double>::infinity();
    StringPitches pitches{};
    auto search=[&](auto&& recurse,int string,unsigned used,int minFret,int maxFret,double cost)->void {
        if (string==6) {
            if (used!=classes) return;
            cost += (pitches.back()%12!=*top%12 ? 35 : 0);
            if (cost<bestScore) { bestScore=cost; best=pitches; }
            return;
        }
        for (int fret=low; fret<=high; ++fret) {
            const int pitch=guitarTuning[string]+fret;
            const auto bit=1u<<(pitch%12);
            if (!(classes&bit) || (string && pitch<=pitches[string-1])) continue;
            const int lo=string?std::min(minFret,fret):fret, hi=string?std::max(maxFret,fret):fret;
            double next=cost+1.5*std::abs(fret-(low+high)*.5);
            if (previous) next+=24*std::abs(pitch-(*previous)[string]);
            if (string) {
                next+=170*((hi-lo)-(maxFret-minFret));
                next+=6*std::abs(fret-(pitches[string-1]-guitarTuning[string-1]));
                const int gap=pitch-pitches[string-1];
                next+=gap==1?700:gap==2?420:gap==3?120:gap>=8?(gap-7)*55:-25;
            } else if (pitch%12!=*bottom%12) next+=55;
            if (string>=2) {
                const int span=pitch-pitches[string-2];
                next+=span<=4 ? 420 : span<=6 ? 160 : 0;
            }
            // The remaining intervals can improve the score by at most 25 each.
            if (next-25*(5-string)>=bestScore || std::popcount(classes & ~(used|bit))>5-string) continue;
            pitches[string]=pitch;
            recurse(recurse,string+1,used|bit,lo,hi,next);
        }
    };
    search(search,0,0,0,0,0);
    return best;
}
}
