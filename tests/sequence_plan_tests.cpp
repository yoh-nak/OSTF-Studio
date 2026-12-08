#include "plugins/tools/SequencePlan.h"
#include <iostream>

using namespace ostfstudio::tools::sequence;

int main() {
    const std::vector<Chord> chords{{0,2100,0,{0,4,7,11}}, {2400,3840,2,{0,3,7,10}}};
    Settings settings;
    settings.density=100;
    const auto basic=generate(chords,3840,480,settings,1);
    if (basic.empty() || basic!=generate(chords,3840,480,settings,1)) return 1;
    for (const auto& note:basic) {
        if (note.pitch<0 || note.pitch>127 || note.velocity<1 || note.velocity>127 || note.start>=note.end) return 2;
        const auto chord=std::find_if(chords.begin(),chords.end(),[&](const auto& c){return c.start<=note.start && note.end<=c.end;});
        if (chord==chords.end()) return 3;
        if (std::none_of(chord->intervals.begin(),chord->intervals.end(),[&](int n){return note.pitch%12==(chord->root+n)%12;})) return 4;
    }
    settings.rhythmPattern=6;
    settings.shape=Shape::arch;
    settings.pitchPattern=7;
    settings.swing=30;
    settings.ratchet=4;
    settings.complexity=100;
    settings.mode=Mode::pulse;
    const auto alternate=generate(chords,3840,480,settings,4);
    if (alternate.empty() || alternate==basic || alternate==generate(chords,3840,480,settings,8)) return 5;
    for (std::size_t i=0;i<alternate.size();++i) for (std::size_t j=i+1;j<alternate.size();++j)
        if (alternate[i].pitch==alternate[j].pitch && alternate[i].end>alternate[j].start) return 6;
    settings.chance=0;
    if (!generate(chords,3840,480,settings,1).empty() || !generate({},3840,480,settings,1).empty()) return 7;
    if (!generate(chords,5000000,480,Settings{},1).empty()) return 8;
    Settings shape;
    shape.density=100;
    shape.shapePoints={-100,0,100,0,-100};
    shape.customShape=true;
    if (contour(shape,0.)!=-1. || contour(shape,.375)!=.5 || contour(shape,1.)!=-1.) return 9;
    const auto custom=generate(chords,3840,480,shape,1);
    if (custom.empty() || custom==basic || custom!=generate(chords,3840,480,shape,1)) return 10;
    const std::vector<Note> phrase{{0,480,60,83},{480,720,64,79},{720,960,67,91}};
    auto variation=phrase;
    editPhrase(variation,chords,settings,PhraseEdit::variation,42);
    if (variation==phrase) return 11;
    for (size_t i=0;i<phrase.size();++i)
        if (variation[i].pitch!=phrase[i].pitch || variation[i].start!=phrase[i].start
            || variation[i].end>phrase[i].end || variation[i].end<=variation[i].start
            || variation[i].velocity<1 || variation[i].velocity>127) return 12;
    auto voiced=phrase;
    settings.octave=5;
    editPhrase(voiced,chords,settings,PhraseEdit::revoice,42);
    for (size_t i=0;i<phrase.size();++i)
        if (voiced[i].pitch!=phrase[i].pitch+12 || voiced[i].start!=phrase[i].start
            || voiced[i].end!=phrase[i].end || voiced[i].velocity!=phrase[i].velocity) return 13;
    auto ending=phrase;
    editPhrase(ending,chords,settings,PhraseEdit::ending,42);
    if (ending[0]!=phrase[0] || ending[1]!=phrase[1] || ending[2]!=Note{720,960,72,91}) return 14;
    const std::vector<Note> timing{{240,360,60,85},{240,368,64,79},{480,610,60,91},
                                    {2160,2280,65,80},{2640,2760,65,80}};
    auto scattered=timing;
    scatterTiming(scattered,chords,3840,120,60,17);
    auto repeat=timing;
    scatterTiming(repeat,chords,3840,120,60,17);
    if (scattered==timing || scattered!=repeat || scattered[0].start!=scattered[1].start) return 15;
    for (size_t i=0;i<timing.size();++i) {
        if (scattered[i].pitch!=timing[i].pitch || scattered[i].velocity!=timing[i].velocity
            || scattered[i].end-scattered[i].start!=timing[i].end-timing[i].start
            || std::abs(scattered[i].start-timing[i].start)>36) return 16;
    }
    if (scattered[0].end>scattered[2].start || scattered[3].end>scattered[4].start) return 17;
    Settings advanced;
    advanced.density=200;
    advanced.pitchCycle=5;
    advanced.rhythmCycle=7;
    advanced.retrigger=Retrigger::song;
    advanced.ending=Ending::off;
    advanced.lowPitch=58;
    advanced.highPitch=72;
    advanced.voicing=Voicing::smooth;
    advanced.passing=45;
    const auto freeRun=generate(chords,3840,480,advanced,41,{720,{}});
    if (freeRun.empty() || freeRun==generate(chords,3840,480,advanced,41)) return 18;
    for (const auto& note:freeRun) if (note.pitch<58 || note.pitch>72 || note.end>3840) return 19;
    advanced.retrigger=Retrigger::bar;
    const std::array<Tick,2> bars{0,2160};
    if (generate(chords,3840,480,advanced,41,{0,bars})==freeRun) return 20;
    advanced.ending=Ending::resolve;
    const auto resolved=generate(chords,3840,480,advanced,41,{0,bars});
    if (resolved.empty() || resolved.back().pitch%12!=2) return 21;
    std::cout << "Sequence patterns, harmony, gaps, timing, candidate seeds and edit bounds passed\n";
}
