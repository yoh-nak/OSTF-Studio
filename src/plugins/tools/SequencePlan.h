#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <span>
#include <vector>

namespace ostfstudio::tools::sequence {
using Tick = std::int64_t;
struct Chord {
    Tick start{}, end{};
    int root{};
    std::vector<int> intervals;
    int bass=-1;
};
struct Note {
    Tick start{}, end{};
    int pitch{}, velocity{};
    bool operator==(const Note&) const = default;
};
enum class PhraseEdit { variation, revoice, ending };
enum class Mode { arpeggio, step, pulse, motif, hybrid };
enum class Shape { level, rise, fall, arch, wave };
enum class SectionRole { automatic, opening, groove, build, peak, contrast, closing };
enum class Retrigger { chord, bar, section, song };
enum class Ending { automatic, resolve, lift, loop, open, off };
enum class Voicing { close, open, wide, smooth };
struct Timeline {
    Tick sourceStart=0;
    std::span<const Tick> barStarts;
};
struct Settings {
    Mode mode=Mode::arpeggio;
    Shape shape=Shape::level;
    int pitchPattern=0, rhythmPattern=0, subdivision=4;
    int density=86, gate=68, swing=0, complexity=35, ratchet=1, octave=4;
    int humanize=8, chance=100, inversion=0, motifBeats=4;
    SectionRole role=SectionRole::automatic;
    Retrigger retrigger=Retrigger::section;
    Ending ending=Ending::automatic;
    Voicing voicing=Voicing::close;
    int pitchCycle=0,rhythmCycle=0,lowPitch=0,highPitch=127,passing=0,shapeStrength=100;
    bool resolve=true, customShape=false;
    std::array<int,5> shapePoints{};
};
inline constexpr int maxNotes=8192;
inline constexpr std::array<const char*,13> pitchNames{"Motion","Relative motif","Chord up","Chord down",
    "Pedal / anchor","Broken chord","Octave lift","Wide leaps","Stair up","Stair down","Zigzag",
    "Topline bias","Tension / resolve"};
inline constexpr std::array<std::array<int,8>,13> pitchSteps{{
    {{0,1,2,1,2,3,2,1}}, {{0,2,1,0,2,1,3,2}}, {{0,1,2,3,1,2,3,2}},
    {{3,2,1,0,2,1,0,1}}, {{0,1,0,2,0,1,0,3}}, {{0,2,1,3,2,1,0,2}},
    {{0,1,2,1,0,2,3,2}}, {{0,3,1,2,0,2,3,1}}, {{0,0,1,1,2,2,3,3}},
    {{3,3,2,2,1,1,0,0}}, {{0,2,1,3,2,0,3,1}}, {{2,3,2,1,3,2,3,1}},
    {{0,1,2,3,2,1,3,0}}
}};
inline constexpr std::array<std::array<int,8>,4> octaves{{
    {{0,0,0,12,0,12,12,0}}, {{0,12,0,12,-12,12,0,12}},
    {{0,0,0,0,0,0,12,12}}, {{12,12,0,0,0,0,0,0}}
}};
struct Rhythm {
    const char* name;
    std::uint16_t mask;
    int cycle;
    double gate;
    bool chordAnchor;
    std::array<double,16> accents;
};
inline constexpr std::array<Rhythm,10> rhythms{{
    {"Straight",0xff,8,1.,true, {1,.72,.84,.72,1,.72,.84,.72}},
    {"Offbeat",0xaa,8,.82,false, {.7,1,.7,.92,.7,1,.7,.94}},
    {"Syncopated",0x69ad,16,.78,false, {1,.7,.86,1,.7,.92,.7,.84,.96,.7,.7,1,.7,.88,.96,.7}},
    {"Rolling 3+1",0x77,8,.72,true, {1,.77,.86,.7,.96,.76,.84,.7}},
    {"Pulse",0x55,8,.7,true, {1,.7,.88,.7,.96,.7,.86,.7}},
    {"Sparse",0x11,8,1.28,true, {1,.7,.7,.7,.9,.7,.7,.7}},
    {"Tresillo",0x49,8,.9,false, {1,.7,.7,.92,.7,.7,.86,.7}},
    {"Euclid 5/8",0x6d,8,.8,false, {1,.7,.86,.92,.7,.84,.9,.7}},
    {"Stutter",0xcb,8,.58,false, {1,.82,.7,.94,.7,.7,.9,.78}},
    {"Long / Short",0x4d,8,1.05,true, {1,.7,.86,.78,.7,.7,.92,.7}}
}};

inline Settings bounded(Settings s) {
    s.mode=Mode(std::clamp(int(s.mode),0,4)); s.shape=Shape(std::clamp(int(s.shape),0,4));
    s.pitchPattern=std::clamp(s.pitchPattern,0,int(pitchNames.size())-1);
    s.rhythmPattern=std::clamp(s.rhythmPattern,0,int(rhythms.size())-1);
    s.subdivision=std::clamp(s.subdivision,1,12);
    s.density=std::clamp(s.density,0,200); s.chance=std::clamp(s.chance,0,100);
    s.gate=std::clamp(s.gate,5,100); s.swing=std::clamp(s.swing,0,50);
    s.complexity=std::clamp(s.complexity,0,100); s.ratchet=std::clamp(s.ratchet,1,4);
    s.octave=std::clamp(s.octave,1,7); s.humanize=std::clamp(s.humanize,0,30);
    s.inversion=std::clamp(s.inversion,0,3); s.motifBeats=std::clamp(s.motifBeats,1,8);
    s.role=SectionRole(std::clamp(int(s.role),0,6));
    s.retrigger=Retrigger(std::clamp(int(s.retrigger),0,3));
    s.ending=Ending(std::clamp(int(s.ending),0,5));
    s.voicing=Voicing(std::clamp(int(s.voicing),0,3));
    s.pitchCycle=std::clamp(s.pitchCycle,0,16); s.rhythmCycle=std::clamp(s.rhythmCycle,0,16);
    s.lowPitch=std::clamp(s.lowPitch,0,127); s.highPitch=std::clamp(s.highPitch,s.lowPitch,127);
    s.passing=std::clamp(s.passing,0,60); s.shapeStrength=std::clamp(s.shapeStrength,0,100);
    for (auto& point:s.shapePoints) point=std::clamp(point,-100,100);
    return s;
}

inline void editPhrase(std::vector<Note>& notes,const std::vector<Chord>& chords,Settings settings,
                       PhraseEdit edit,std::uint32_t seed) {
    if (notes.empty()) return;
    const auto config=bounded(settings);
    if (edit==PhraseEdit::variation) {
        std::mt19937 rng(seed);
        const int depth=std::max(1,config.complexity);
        for (auto& note:notes) {
            const int deviation=int(rng()%unsigned(depth*2+1))-depth;
            note.velocity=std::clamp(note.velocity+deviation/4,1,127);
            const auto gate=100-int(rng()%unsigned(depth/2+1));
            const auto length=note.end-note.start;
            note.end=note.start+std::max<Tick>(1,length/100*gate+length%100*gate/100);
        }
        return;
    }
    if (edit==PhraseEdit::revoice) {
        const auto [low,high]=std::minmax_element(notes.begin(),notes.end(),[](auto a,auto b){return a.pitch<b.pitch;});
        const int mid=(low->pitch+high->pitch)/2;
        const int target=12*(config.octave+1)+6;
        const int octaves=std::clamp(int(std::lround((target-mid)/12.0)),-low->pitch/12,(127-high->pitch)/12);
        for (auto& note:notes) note.pitch+=12*octaves;
        return;
    }

    // Resolve only the highest note of the final attack. Parallel notes keep their voicing.
    auto tail=std::max_element(notes.begin(),notes.end(),[](const auto& a,const auto& b) {
        return a.start==b.start?a.pitch<b.pitch:a.start<b.start;
    });
    const auto chord=std::find_if(chords.begin(),chords.end(),[&](const auto& c) {
        return c.start<=tail->start && tail->start<c.end;
    });
    if (chord==chords.end()) return;
    const int root=chord->root;
    int target=-1;
    for (int midi=root;midi<=127;midi+=12) {
        if (target>=0 && std::abs(tail->pitch-target)<=std::abs(tail->pitch-midi)) continue;
        const auto overlap=std::any_of(notes.begin(),notes.end(),[&](const auto& other) {
            return &other!=&*tail && other.pitch==midi && other.start<tail->end && tail->start<other.end;
        });
        if (!overlap) target=midi;
    }
    if (target>=0) tail->pitch=target;
}

inline void scatterTiming(std::vector<Note>& notes,const std::vector<Chord>& chords,Tick duration,
                          Tick grid,int amount,std::uint32_t seed) {
    const auto shiftLimit=std::max<Tick>(1,grid)*std::clamp(amount,0,100)/200;
    if (notes.empty() || shiftLimit<=0) return;
    std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.start<b.start;});
    std::vector<Tick> nextAttack(notes.size(),duration);
    std::array<Tick,128> next{};
    next.fill(duration);
    for (size_t i=notes.size();i-- > 0;) {
        const auto pitch=std::clamp(notes[i].pitch,0,127);
        nextAttack[i]=next[size_t(pitch)];
        next[size_t(pitch)]=notes[i].start;
    }

    std::mt19937 rng(seed);
    std::array<Tick,128> previousEnd{};
    Tick previousAttack=-1;
    for (size_t first=0;first<notes.size();) {
        const auto attack=notes[first].start;
        size_t last=first+1;
        while (last<notes.size() && notes[last].start==attack) ++last;
        auto low=std::max<Tick>(0,previousAttack+1);
        auto high=last<notes.size()?notes[last].start-1:duration-1;
        if (const auto chord=std::find_if(chords.begin(),chords.end(),[&](const auto& c) {
            return c.start<=attack && attack<c.end;
        });chord!=chords.end()) {
            low=std::max(low,chord->start);
            high=std::min(high,chord->end-1);
        }
        for (size_t i=first;i<last;++i) {
            const auto pitch=std::clamp(notes[i].pitch,0,127);
            low=std::max(low,previousEnd[size_t(pitch)]);
            high=std::min(high,nextAttack[i]-(notes[i].end-attack));
        }
        const auto jitter=Tick(rng()%std::uint64_t(2*shiftLimit+1))-shiftLimit;
        const auto shifted=low<=attack && attack<=high?std::clamp(attack+jitter,low,high):attack;
        for (size_t i=first;i<last;++i) {
            auto& note=notes[i];
            note.end+=shifted-attack;
            note.start=shifted;
            const auto pitch=std::clamp(note.pitch,0,127);
            previousEnd[size_t(pitch)]=std::max(previousEnd[size_t(pitch)],note.end);
        }
        previousAttack=shifted;
        first=last;
    }
}

inline double contour(Shape shape,double position) {
    switch (shape) {
        case Shape::rise: return 2*position-1;
        case Shape::fall: return 1-2*position;
        case Shape::arch: return 1-4*std::abs(position-.5);
        case Shape::wave: return std::sin(position*6.283185307179586);
        default: return 0.;
    }
}

inline double contour(const Settings& s,double position) {
    if (!s.customShape) return contour(s.shape,position);
    const auto x=std::clamp(position,0.,1.)*(s.shapePoints.size()-1);
    const auto left=std::min(s.shapePoints.size()-2,std::size_t(x));
    return std::lerp(s.shapePoints[left]/100.,s.shapePoints[left+1]/100.,x-left);
}

inline std::vector<Note> generate(const std::vector<Chord>& chords,Tick length,int ppq,Settings settings,
                                  std::uint32_t seed,Timeline timeline={}) {
    if (ppq<=0 || length<=0 || chords.empty()) return {};
    const auto s=bounded(settings);
    const double step=std::max(1.,double(ppq)/s.subdivision);
    const double steps=std::ceil(length/step);
    if (steps>maxNotes) return {};
    const auto& rhythm=rhythms[s.rhythmPattern];
    std::mt19937 random(seed);
    const auto unit=[&]{return double(random())/4294967296.;};
    std::vector<Note> notes;
    std::size_t chordIndex=0;
    std::vector<int> voices;
    int previousPitch=-1;
    const auto fit=[&](int pitch) {
        while (pitch<s.lowPitch) pitch+=12;
        while (pitch>s.highPitch) pitch-=12;
        return pitch>=s.lowPitch?pitch:-1;
    };
    for (int i=0;i<int(steps);++i) {
        const auto tick=Tick(std::llround(i*step));
        if (tick>=length) break;
        while (chordIndex<chords.size() && chords[chordIndex].end<=tick) {
            ++chordIndex;
            voices.clear();
        }
        if (chordIndex==chords.size()) break;
        const auto& chord=chords[chordIndex];
        if (tick<chord.start || chord.intervals.empty()) continue;
        if (voices.empty()) {
            for (const auto interval:chord.intervals)
                voices.push_back(12*(s.octave+1)+chord.root+interval);
            if (chord.bass>=0 && chord.bass!=chord.root)
                voices.insert(voices.begin(),12*s.octave+chord.bass);
            for (int n=0;n<s.inversion;++n) {
                const int low=voices.front();
                voices.erase(voices.begin());
                voices.push_back(low+12);
                std::sort(voices.begin(),voices.end());
            }
            if (s.voicing==Voicing::open || s.voicing==Voicing::wide)
                for (size_t n=1;n<voices.size();n+=2) voices[n]+=s.voicing==Voicing::open?12:24;
        }
        const auto position=double(tick)/length;
        const auto roleCurve=s.role==SectionRole::opening?-.35:s.role==SectionRole::build?(2*position-1):
            s.role==SectionRole::peak?.55:s.role==SectionRole::contrast?-.2:s.role==SectionRole::closing?-.65*position:0.;
        const auto shapeContour=contour(s,position)*s.shapeStrength/100.;
        const auto curve=std::clamp(shapeContour+roleCurve*.55,-1.,1.);
        Tick phase=tick;
        switch (s.retrigger) {
            case Retrigger::chord: phase-=chord.start; break;
            case Retrigger::bar: {
                const auto next=std::upper_bound(timeline.barStarts.begin(),timeline.barStarts.end(),tick);
                if (next!=timeline.barStarts.begin()) phase-=*std::prev(next);
                break;
            }
            case Retrigger::song: phase+=timeline.sourceStart; break;
            case Retrigger::section: break;
        }
        const auto phaseStep=Tick(std::llround(double(phase)/step));
        const int motifStep=int(phaseStep%(s.motifBeats*s.subdivision));
        const int beatStep=s.pitchCycle?int(phaseStep%s.pitchCycle):motifStep;
        const int rhythmStep=s.rhythmCycle?int(phaseStep%s.rhythmCycle)%rhythm.cycle:motifStep%rhythm.cycle;
        const bool atChord=tick>=chord.start && double(tick-chord.start)<step;
        const bool active=(rhythm.mask&(1u<<rhythmStep))!=0;
        if ((!active && !(rhythm.chordAnchor && atChord)) || s.density==0
            || unit()>=std::clamp(s.density/100.+shapeContour*.24,0.,1.) || unit()>=s.chance/100.) continue;
        const auto swing=(i%2)*step*s.swing/100.;
        const Tick onset=std::clamp(tick+Tick(std::llround(swing)),tick,std::min(length,chord.end)-1);
        const auto remain=std::min(length,chord.end)-onset;
        if (remain<=0) continue;
        const int phased=(beatStep+(s.mode==Mode::step?beatStep/3:0))%8;
        const int voice=pitchSteps[s.pitchPattern][phased]%int(voices.size());
        const int octaveOffset=s.pitchPattern>=6 && s.pitchPattern<=9?octaves[s.pitchPattern-6][phased]:0;
        const int velocity=std::clamp(int(std::lround(67+rhythm.accents[rhythmStep]*23+curve*11
                                    +(unit()-.5)*s.humanize)),1,127);
        int hits=1;
        if (s.ratchet>1 && beatStep%4==3 && unit()<s.complexity/100.) hits=s.ratchet;
        if (s.density>100 && unit()<(s.density-100)/100.) hits=std::min(4,hits+1);
        const int polyphony=s.mode==Mode::pulse?std::min<int>(2+s.complexity/34,int(voices.size())):1;
        for (int hit=0;hit<hits;++hit) {
            const auto at=onset+Tick(std::llround(hit*step/hits));
            if (at>=std::min(length,chord.end)) break;
            const auto duration=std::max<Tick>(1,Tick(std::llround(step*s.gate*rhythm.gate/(100*hits))));
            for (int n=0;n<polyphony;++n) {
                int degree=(voice+n)%int(voices.size());
                if (s.mode==Mode::motif) degree=pitchSteps[1][beatStep%8]%int(voices.size());
                if (s.mode==Mode::hybrid && unit()<s.complexity*.003) degree=(degree+1)%int(voices.size());
                auto pitch=fit(voices[size_t(degree)]+octaveOffset);
                if (s.voicing==Voicing::smooth && previousPitch>=0 && polyphony==1) {
                    for (const auto anchor:voices) for (const int registerShift:{-12,0,12}) {
                        const auto candidate=fit(anchor+registerShift);
                        if (candidate>=0 && (pitch<0 || std::abs(candidate-previousPitch)<std::abs(pitch-previousPitch))) pitch=candidate;
                    }
                }
                if (pitch<0) continue;
                if (s.passing>0 && polyphony==1 && i%2!=0 && at>chord.start && previousPitch>=0 && unit()<s.passing/100.) {
                    const auto passing=pitch+(previousPitch<pitch?-1:1);
                    if (passing>=s.lowPitch && passing<=s.highPitch) pitch=passing;
                }
                previousPitch=pitch;
                notes.push_back({at,std::min({length,chord.end,at+duration}),pitch,std::max(1,velocity-hit*4-n*3)});
                if (notes.size()>maxNotes) return {};
            }
        }
    }
    auto ending=s.ending;
    if (ending==Ending::automatic)
        ending=s.role==SectionRole::build?Ending::lift:s.role==SectionRole::contrast?Ending::open:
            s.resolve?Ending::resolve:Ending::off;
    if (ending!=Ending::off && s.mode!=Mode::pulse && !notes.empty()) {
        auto& last=notes.back();
        const auto chord=std::find_if(chords.rbegin(),chords.rend(),[&](const auto& c){return c.start<=last.start && c.end>last.start;});
        if (chord!=chords.rend()) {
            int target=-1;
            if (ending==Ending::resolve) target=fit(12*(s.octave+1)+chord->root);
            else {
                const int desired=ending==Ending::loop?notes.front().pitch:last.pitch+(ending==Ending::lift?5:0);
                for (const auto interval:chord->intervals) {
                    if (ending==Ending::open && interval%12==0) continue;
                    const int pc=(chord->root+interval)%12;
                    for (int candidate=pc;candidate<=s.highPitch;candidate+=12)
                        if (candidate>=s.lowPitch && (target<0 || std::abs(candidate-desired)<std::abs(target-desired)))
                            target=candidate;
                }
            }
            if (target>=0) last.pitch=target;
        }
    }
    std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.start<b.start;});
    // Trim repeated pitches before a new note-on so monophonic instruments do not lose a retrigger.
    std::array<int,128> previous;
    previous.fill(-1);
    for (std::size_t i=0;i<notes.size();++i) {
        auto& n=notes[i];
        auto& former=previous[size_t(n.pitch)];
        if (former>=0) notes[size_t(former)].end=std::min(notes[size_t(former)].end,n.start);
        former=int(i);
    }
    std::erase_if(notes,[](const auto& n){return n.end<=n.start;});
    return notes;
}
}
