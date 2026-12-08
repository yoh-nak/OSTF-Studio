#pragma once
#include "SequencePlan.h"
#include "SectionPlan.h"

namespace ostfstudio::tools::sequence {
inline Settings genreDefaults(juce::String genre) {
    genre=genre.toLowerCase();
    Settings s;
    if (genre.contains("reggae") || genre.contains("dub") || genre.contains("レゲエ")) {
        s.mode=Mode::pulse; s.pitchPattern=5; s.rhythmPattern=1; s.gate=44; s.octave=4;
        s.retrigger=Retrigger::bar; s.ending=Ending::loop;
    } else if (genre.contains("bossa") || genre.contains("samba") || genre.contains("ボサノバ")) {
        s.mode=Mode::hybrid; s.pitchPattern=5; s.rhythmPattern=6; s.gate=76; s.voicing=Voicing::open;
        s.retrigger=Retrigger::bar; s.passing=14;
    } else if (genre.contains("drum and bass") || genre.contains("drum & bass") || genre.contains("jungle")) {
        s.mode=Mode::step; s.pitchPattern=6; s.rhythmPattern=2; s.ratchet=3; s.gate=52;
        s.pitchCycle=7; s.retrigger=Retrigger::song; s.density=113;
    } else if (genre.contains("r&b") || genre.contains("rnb") || genre.contains("neo soul")) {
        s.mode=Mode::hybrid; s.pitchPattern=12; s.rhythmPattern=2; s.voicing=Voicing::smooth;
        s.swing=17; s.passing=11; s.ending=Ending::open;
    } else if (genre.contains("folk") || genre.contains("acoustic") || genre.contains("country")) {
        s.pitchPattern=5; s.rhythmPattern=3; s.gate=80; s.voicing=Voicing::open;
        s.shape=Shape::arch; s.retrigger=Retrigger::bar;
    } else if (genre.contains("blues") || genre.contains("ブルース")) {
        s.mode=Mode::hybrid; s.pitchPattern=12; s.rhythmPattern=9; s.swing=29;
        s.passing=17; s.voicing=Voicing::smooth;
    } else if (genre.contains("trance") || genre.contains("dance") || genre.contains("disco")) {
        s.pitchPattern=2; s.rhythmPattern=genre.contains("trance")?0:1;
        s.density=95; s.gate=52; s.shape=Shape::rise;
    } else if (genre.contains("house") || genre.contains("techno")) {
        s.pitchPattern=genre.contains("techno")?4:5; s.rhythmPattern=genre.contains("techno")?7:1;
        s.gate=58; s.motifBeats=2;
    } else if (genre.contains("ambient") || genre.contains("cinematic") || genre.contains("classical")) {
        s.mode=Mode::motif; s.pitchPattern=1; s.rhythmPattern=5; s.subdivision=2;
        s.gate=95; s.shape=Shape::arch;
    } else if (genre.contains("jazz") || genre.contains("funk") || genre.contains("soul") || genre.contains("latin")) {
        s.mode=Mode::hybrid; s.pitchPattern=12; s.rhythmPattern=genre.contains("latin")?6:2;
        s.swing=genre.contains("jazz")?25:0; s.gate=63;
    } else if (genre.contains("hip") || genre.contains("trap") || genre.contains("lo-fi")) {
        s.mode=Mode::motif; s.pitchPattern=1; s.rhythmPattern=5;
        s.swing=16; s.subdivision=4; s.gate=72; s.ratchet=2;
    } else if (genre.contains("rock") || genre.contains("metal")) {
        s.pitchPattern=4; s.rhythmPattern=4; s.gate=72; s.octave=3;
    } else if (genre.contains("pop")) {
        s.pitchPattern=5; s.rhythmPattern=4; s.shape=Shape::arch;
    }
    return s;
}

inline SectionRole sectionRole(const juce::String& label) {
    const auto name=label.toLowerCase();
    if (name.contains("intro") || name.contains("イントロ")) return SectionRole::opening;
    if (name.contains("outro") || name.contains("ending") || name.contains("アウトロ")) return SectionRole::closing;
    if (name.contains("pre-chorus") || name.contains("build") || name.contains("ビルド") || name.contains("bメロ")) return SectionRole::build;
    if (name.contains("chorus") || name.contains("drop") || name.contains("サビ")) return SectionRole::peak;
    if (name.contains("bridge") || name.contains("break") || name.contains("ブリッジ") || name.contains("間奏")) return SectionRole::contrast;
    return SectionRole::groove;
}

inline Settings fromOptions(const juce::var& v) {
    Settings s;
    s.mode=Mode(int(v.getProperty("mode",int(s.mode))));
    s.shape=Shape(int(v.getProperty("shape",int(s.shape))));
    s.pitchPattern=int(v.getProperty("pitch",s.pitchPattern));
    s.rhythmPattern=int(v.getProperty("rhythm",s.rhythmPattern));
    s.subdivision=int(v.getProperty("rate",s.subdivision));
    s.density=int(v.getProperty("density",s.density)); s.gate=int(v.getProperty("gate",s.gate));
    s.swing=int(v.getProperty("swing",s.swing)); s.complexity=int(v.getProperty("complexity",s.complexity));
    s.ratchet=int(v.getProperty("ratchet",s.ratchet)); s.octave=int(v.getProperty("octave",s.octave));
    s.humanize=int(v.getProperty("humanize",s.humanize)); s.chance=int(v.getProperty("chance",s.chance));
    s.inversion=int(v.getProperty("inversion",s.inversion)); s.motifBeats=int(v.getProperty("motif",s.motifBeats));
    s.resolve=bool(v.getProperty("resolve",s.resolve));
    s.role=SectionRole(int(v.getProperty("role",0)));
    s.retrigger=Retrigger(int(v.getProperty("retrigger",int(s.retrigger))));
    s.ending=Ending(int(v.getProperty("ending",0)));
    s.voicing=Voicing(int(v.getProperty("voicing",0)));
    s.pitchCycle=int(v.getProperty("pitchCycle",0)); s.rhythmCycle=int(v.getProperty("rhythmCycle",0));
    s.lowPitch=int(v.getProperty("lowPitch",0)); s.highPitch=int(v.getProperty("highPitch",127));
    s.passing=int(v.getProperty("passing",0)); s.shapeStrength=int(v.getProperty("shapeStrength",100));
    if (const auto* points=v["shapePoints"].getArray(); points && points->size()==int(s.shapePoints.size())) {
        s.customShape=true;
        for (size_t i=0;i<s.shapePoints.size();++i) s.shapePoints[i]=int(points->getReference(int(i)));
    }
    return bounded(s);
}
}
