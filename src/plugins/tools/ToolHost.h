#pragma once
#include <cstdint>

namespace ostfstudio::tools {
enum Capability : unsigned { scaleAudition = 1, selectedVelocity = 2 };
inline constexpr unsigned guitarNotes=4;
inline constexpr unsigned splitNotes=8, globalScope=16, audioScope=32, motifNotes=64, voicingScope=128;
inline constexpr unsigned chordNotes=256, rhythmNotes=512, quantizeNotes=1024;
inline constexpr unsigned arpeggioNotes=2048, legatoNotes=4096;
inline constexpr unsigned practiceNotes=8192, transposeNotes=16384, learningGuideNotes=32768;
inline constexpr unsigned sequenceNotes=65536;
inline constexpr unsigned patternTools=transposeNotes|chordNotes|rhythmNotes|quantizeNotes|arpeggioNotes|legatoNotes;

using MapVelocity = int (*)(const void*, double, int, int, int);
struct Host {
    void* context{};
    int (*selection)(void*, std::uint64_t*){};
    bool (*apply)(void*, std::uint64_t, const void*, MapVelocity){};
};
using SectionReply = void (*)(void*, const char*);
struct SectionHost {
    void* context{};
    void (*request)(void*, const char*, void*, SectionReply){};
};
}
