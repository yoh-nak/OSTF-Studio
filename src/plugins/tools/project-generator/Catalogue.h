#pragma once
#include "Draft.h"
#include <initializer_list>

namespace ostfstudio::projectgenerator {
struct Form {
    const char* name;
    std::array<Section, 12> sections{};
    int count = 0;
    int meter = -1;
};
constexpr Form plan(const char* name, std::initializer_list<Section> sections, int meter = -1) {
    Form result{name};
    result.meter = meter;
    for (auto section : sections) result.sections[size_t(result.count++)] = section;
    return result;
}
struct Genre {
    const char* name;
    int bpm, meter, key;
    bool minor;
    std::array<int, 7> tracks;
    std::array<Form, 7> forms;
};
inline constexpr std::array genres{
    Genre{"Pop",108,1,0,false,{0,1,3,4,5,-1,-1}, {
        plan("Short intro pop", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{chorus,8},{bridge,4},{finalChorus,8},{outro,4}}),
        plan("Short loop", {{loop,8}}),
        plan("Instrumental theme", {{intro,4},{theme,8},{development,8},{reprise,8},{outro,4}}),
        plan("Long intro and pre-chorus", {{intro,16},{verse1,8},{preChorus,4},{chorus,8},{verse2,8},{preChorus,4},{chorus,8},{bridge,8},{finalChorus,8},{outro,4}}),
        plan("Chorus first", {{chorus,8},{verse1,8},{preChorus,4},{chorus,8},{verse2,8},{bridge,4},{finalChorus,16},{outro,4}}),
        plan("Compact verse and chorus", {{intro,4},{verse1,8},{preChorus,4},{chorus,8},{verse2,4},{finalChorus,8},{outro,4}}),
        plan("Double chorus ending", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{bridge,8},{chorus,8},{finalChorus,8},{coda,4}})}},
    Genre{"Rock",124,1,4,false,{0,2,3,4,-1,-1,-1}, {
        plan("Riff-led rock", {{riff,8},{verse1,8},{chorus,8},{riff,4},{verse2,8},{chorus,8},{solo,16},{finalChorus,8},{outro,4}}),
        plan("Riff loop", {{riff,4},{response,4}}),
        plan("Instrumental guitar solo", {{riff,8},{theme,8},{solo,16},{theme,8},{outro,8}}),
        plan("Power ballad", {{intro,8},{verse1,8},{preChorus,4},{chorus,8},{verse2,8},{chorus,8},{solo,8},{finalChorus,16},{outro,8}}),
        plan("Progressive odd meter", {{riff,8},{theme,8},{development,16},{breakdown,8},{reprise,8},{coda,4}},5),
        plan("Garage rock run", {{intro,2},{riff,4},{verse1,8},{chorus,4},{verse2,8},{chorus,4},{solo,8},{outro,4}}),
        plan("Stadium chant", {{riff,8},{verse1,8},{preChorus,4},{chorus,16},{bridge,8},{chorus,8},{finalChorus,16},{outro,8}})}},
    Genre{"Electronic",126,1,9,true,{0,1,3,4,5,9,-1}, {
        plan("Festival build and drop", {{intro,8},{theme,16},{buildUp,8},{drop,16},{breakdown,16},{buildUp,8},{drop,16},{outro,8}}),
        plan("Short loop", {{loop,16}}),
        plan("Club extended mix", {{intro,32},{groove,16},{buildUp,16},{drop,32},{breakdown,16},{drop,32},{outro,32}}),
        plan("Synth-pop verse and hook", {{intro,8},{verse1,8},{preChorus,8},{hook,8},{verse2,8},{hook,8},{interlude,8},{finalChorus,16}}),
        plan("Breakbeat progression", {{intro,8},{groove,16},{breakdown,8},{groove,16},{buildUp,8},{drop,16},{outro,8}}),
        plan("Minimal pulse", {{intro,16},{groove,16},{theme,16},{breakdown,8},{reprise,16},{outro,16}}),
        plan("Downtempo arc", {{intro,8},{groove,8},{verse1,16},{hook,8},{breakdown,16},{hook,16},{outro,8}})}},
    Genre{"Jazz",106,0,5,false,{0,1,3,4,8,-1,-1}, {
        plan("Waltz head and solos", {{intro,4},{head,16},{solo,16},{solo,16},{head,16},{coda,4}}),
        plan("Jazz practice loop", {{theme,8}}),
        plan("Instrumental AABA standard", {{intro,4},{theme,8},{theme,8},{bridge,8},{theme,8},{solo,32},{head,32},{coda,4}},1),
        plan("Head, solos and trading fours", {{intro,4},{head,16},{solo,32},{solo,32},{trading,16},{head,16},{coda,4}},1),
        plan("Five-beat jazz", {{groove,8},{head,16},{solo,24},{head,16},{coda,4}},4),
        plan("Medium swing AABA", {{head,8},{head,8},{bridge,8},{head,8},{solo,32},{head,8},{turnaround,4}}),
        plan("Ballad with coda", {{intro,4},{head,8},{head,8},{bridge,8},{head,8},{solo,16},{reprise,8},{coda,6}})}},
    Genre{"Acoustic",92,1,7,false,{0,2,3,-1,-1,-1,-1}, {
        plan("Acoustic verse and refrain", {{intro,4},{verse1,8},{chorus,4},{verse2,8},{chorus,4},{bridge,8},{finalChorus,8},{outro,4}}),
        plan("Acoustic fingerpicking loop", {{intro,4},{theme,4}}),
        plan("Instrumental fingerstyle", {{intro,4},{theme,16},{development,8},{reprise,16},{coda,4}}),
        plan("Strophic folk song", {{intro,4},{verse1,8},{verse2,8},{interlude,4},{verse2,8},{verse2,8},{outro,4}}),
        plan("Six-eight acoustic ballad", {{intro,8},{verse1,8},{chorus,8},{verse2,8},{bridge,8},{finalChorus,16},{outro,4}},2),
        plan("Fingerstyle story", {{intro,4},{verse1,8},{verse2,12},{bridge,4},{chorus,8},{coda,4}}),
        plan("Acoustic duet", {{intro,4},{theme,8},{response,8},{verse1,8},{bridge,4},{reprise,8},{outro,4}})}},
    Genre{"J-Pop",128,1,2,false,{0,1,2,3,4,7,-1}, {
        plan("A-melody, B-melody and chorus", {{intro,8},{verse1,8},{preChorus,8},{chorus,8},{interlude,4},{verse2,8},{preChorus,8},{chorus,8},{cSection,8},{finalChorus,16},{outro,8}}),
        plan("Short hook loop", {{hook,8},{interlude,4}}),
        plan("Instrumental pickup", {{intro,8},{theme,8},{development,16},{reprise,16},{outro,8}}),
        plan("Opening chorus and final reprise", {{chorus,8},{intro,4},{verse1,8},{preChorus,8},{chorus,8},{verse2,8},{cSection,8},{finalChorus,16},{outro,8}}),
        plan("TV-size arrangement", {{intro,4},{verse1,8},{preChorus,8},{chorus,16},{outro,4}}),
        plan("Cold open and lift", {{hook,4},{verse1,8},{preChorus,8},{chorus,8},{verse2,8},{bridge,8},{finalChorus,16},{coda,4}}),
        plan("Instrumental interlude", {{intro,8},{verse1,8},{preChorus,4},{chorus,8},{interlude,8},{verse2,8},{preChorus,4},{solo,12},{finalChorus,16},{outro,4}})}},
    Genre{"Metal",148,1,4,true,{0,2,3,4,5,-1,-1}, {
        plan("Metal riff and breakdown", {{intro,8},{riff,8},{verse1,8},{chorus,8},{verse2,8},{chorus,8},{breakdown,16},{finalChorus,8},{outro,8}}),
        plan("Heavy riff loop", {{riff,8}}),
        plan("Instrumental metal with solo", {{riff,16},{theme,16},{breakdown,8},{solo,24},{reprise,16},{outro,8}}),
        plan("Progressive metal suite", {{intro,8},{riff,16},{development,16},{breakdown,16},{solo,24},{coda,8}},5),
        plan("Thrash attack", {{riff,4},{verse1,8},{chorus,4},{verse2,8},{solo,16},{riff,8},{finalChorus,8},{outro,4}}),
        plan("Half-time breakdown", {{riff,8},{verse1,12},{chorus,8},{breakdown,8},{riff,8},{bridge,8},{finalChorus,8},{outro,8}}),
        plan("Two-stage instrumental", {{riff,12},{theme,8},{solo,16},{development,16},{breakdown,12},{solo,12},{reprise,8},{coda,4}})}},
    Genre{"House",122,1,9,true,{0,1,3,4,5,6,9}, {
        plan("House club mix", {{intro,32},{groove,32},{breakdown,16},{buildUp,8},{drop,32},{groove,16},{outro,32}}),
        plan("House groove loop", {{groove,16}}),
        plan("Deep house journey", {{intro,16},{groove,32},{breakdown,16},{theme,16},{groove,32},{outro,16}}),
        plan("Radio house", {{intro,8},{verse1,8},{buildUp,8},{drop,16},{breakdown,8},{drop,16},{outro,8}}),
        plan("Progressive house", {{intro,32},{groove,32},{transition,16},{buildUp,16},{drop,32},{breakdown,16},{drop,32},{outro,16}}),
        plan("Deep house groove", {{intro,16},{groove,32},{hook,16},{breakdown,16},{groove,32},{outro,16}}),
        plan("Piano house uplift", {{intro,8},{theme,16},{groove,16},{breakdown,8},{buildUp,8},{drop,16},{reprise,16},{outro,8}})}},
    Genre{"Hip-hop",90,1,2,true,{0,1,3,4,6,9,-1}, {
        plan("Sixteen-bar verses and hook", {{intro,4},{verse1,16},{hook,8},{verse2,16},{hook,8},{bridge,8},{hook,8},{outro,4}}),
        plan("Beatmaking loop", {{groove,8}}),
        plan("Instrumental beat tape", {{intro,4},{groove,16},{breakdown,8},{groove,16},{outro,4}}),
        plan("Hook first", {{hook,8},{verse1,16},{hook,8},{verse2,16},{hook,8},{outro,8}}),
        plan("Half-time trap", {{intro,8},{hook,8},{verse1,16},{hook,8},{breakdown,8},{verse2,16},{hook,8},{outro,4}}),
        plan("Sparse beat tape", {{intro,8},{groove,16},{verse1,16},{breakdown,8},{groove,16},{coda,4}}),
        plan("Verse and recurring refrain", {{intro,4},{verse1,16},{hook,8},{verse2,16},{hook,8},{bridge,8},{finalChorus,8},{outro,4}})}},
    Genre{"R&B / Soul",86,1,3,false,{0,1,2,3,4,5,7}, {
        plan("Soul verse, pre-chorus and hook", {{intro,4},{verse1,8},{preChorus,4},{hook,8},{verse2,8},{hook,8},{bridge,8},{finalChorus,16},{outro,4}}),
        plan("Neo-soul vamp", {{groove,8},{response,4}}),
        plan("Instrumental soul groove", {{intro,8},{groove,16},{solo,16},{groove,16},{outro,8}}),
        plan("Gospel-inspired vamp ending", {{intro,8},{verse1,8},{chorus,8},{verse2,8},{chorus,8},{bridge,8},{finalChorus,16},{groove,16},{coda,4}}),
        plan("Slow soul in twelve-eight", {{intro,4},{verse1,8},{chorus,8},{bridge,8},{finalChorus,16},{outro,4}},3),
        plan("Slow soul vamp", {{intro,8},{verse1,12},{chorus,8},{verse2,12},{bridge,8},{chorus,8},{turnaround,8},{outro,8}}),
        plan("Call-and-response soul", {{intro,4},{theme,8},{response,8},{verse1,8},{chorus,8},{solo,8},{response,8},{finalChorus,12}})}},
    Genre{"Blues",96,1,4,false,{0,1,2,3,4,-1,-1}, {
        plan("Twelve-bar blues", {{head,12},{verse1,12},{verse2,12},{solo,12},{head,12},{turnaround,4}}),
        plan("Twelve-bar practice chorus", {{loop,12}}),
        plan("Instrumental shuffle", {{intro,4},{head,12},{solo,24},{solo,12},{head,12},{coda,4}}),
        plan("Eight-bar blues", {{intro,4},{verse1,8},{verse2,8},{solo,16},{reprise,8},{coda,4}}),
        plan("Slow twelve-eight blues", {{intro,4},{head,12},{verse1,12},{solo,12},{head,12},{turnaround,4}},3),
        plan("Shuffle with stop time", {{intro,4},{head,12},{solo,12},{breakdown,4},{head,12},{turnaround,2},{coda,2}}),
        plan("Slow twelve-bar chorus", {{intro,2},{verse1,12},{verse2,12},{solo,12},{reprise,12},{coda,6}})}},
    Genre{"Bossa Nova",116,1,2,false,{0,1,2,3,4,6,-1}, {
        plan("Bossa AABA", {{intro,4},{theme,8},{theme,8},{bridge,8},{reprise,8},{solo,32},{outro,4}}),
        plan("Bossa practice loop", {{groove,8}}),
        plan("Instrumental bossa with solos", {{intro,8},{head,16},{solo,16},{solo,16},{head,16},{coda,4}}),
        plan("Bossa ABAC", {{intro,4},{theme,8},{bridge,8},{reprise,8},{cSection,8},{outro,4}}),
        plan("Guitar-led bossa song", {{intro,8},{verse1,16},{response,8},{verse2,16},{interlude,8},{reprise,16},{outro,4}}),
        plan("Quiet vocal bossa", {{intro,4},{verse1,8},{verse2,8},{bridge,8},{verse1,8},{outro,4}}),
        plan("Bossa with piano solo", {{intro,6},{head,16},{solo,24},{bridge,8},{head,16},{coda,4}})}},
    Genre{"Reggae",82,1,7,false,{0,1,2,3,4,6,-1}, {
        plan("One-drop verse and chorus", {{intro,4},{verse1,16},{chorus,8},{verse2,16},{chorus,8},{breakdown,8},{finalChorus,8},{outro,8}}),
        plan("One-drop rhythm loop", {{groove,8}}),
        plan("Instrumental dub", {{intro,8},{groove,16},{breakdown,16},{groove,16},{breakdown,8},{outro,16}}),
        plan("Roots reggae with bridge", {{intro,8},{verse1,16},{chorus,8},{verse2,16},{chorus,8},{bridge,8},{finalChorus,16},{outro,8}}),
        plan("Ska-style offbeat", {{intro,4},{verse1,8},{chorus,8},{response,8},{verse2,8},{solo,8},{finalChorus,8},{outro,4}}),
        plan("Roots one-drop", {{intro,4},{groove,8},{verse1,12},{chorus,8},{verse2,12},{chorus,8},{outro,8}}),
        plan("Dub instrumental reprise", {{intro,8},{theme,12},{breakdown,16},{groove,12},{solo,12},{reprise,16},{outro,8}})}},
    Genre{"Funk",110,1,4,true,{0,1,2,3,4,6,8}, {
        plan("Funk pocket and horn hook", {{riff,4},{groove,8},{verse1,8},{hook,8},{verse2,8},{hook,8},{breakdown,8},{finalChorus,16},{outro,4}}),
        plan("Funk groove loop", {{groove,4},{response,4}}),
        plan("Instrumental funk jam", {{intro,8},{riff,8},{groove,16},{solo,16},{solo,16},{reprise,8},{coda,4}}),
        plan("Disco-funk dance form", {{intro,16},{groove,8},{verse1,8},{hook,8},{groove,16},{breakdown,8},{finalChorus,16},{outro,8}}),
        plan("Call and response", {{riff,4},{theme,8},{response,8},{theme,8},{response,8},{solo,16},{reprise,8},{coda,4}}),
        plan("Horn answers", {{riff,8},{theme,8},{response,4},{groove,16},{breakdown,4},{chorus,8},{riff,8},{coda,4}}),
        plan("Long pocket workout", {{groove,12},{verse1,8},{solo,20},{response,8},{breakdown,8},{groove,16},{coda,4}})}},
    Genre{"Ambient",68,1,2,true,{1,5,7,9,-1,-1,-1}, {
        plan("Slow texture evolution", {{intro,16},{theme,32},{transition,16},{development,32},{reprise,16},{outro,16}}),
        plan("Ambient texture loop", {{loop,16}}),
        plan("Ambient soundscape", {{intro,32},{theme,32},{development,32},{breakdown,16},{reprise,32},{outro,32}}),
        plan("Gentle cinematic build", {{intro,8},{theme,16},{development,16},{buildUp,16},{reprise,16},{outro,16}}),
        plan("Floating six-eight", {{intro,8},{theme,16},{interlude,8},{reprise,16},{coda,8}},2),
        plan("Piano and tape", {{intro,8},{theme,12},{development,20},{breakdown,12},{reprise,12},{outro,16}}),
        plan("Slow harmonic drift", {{intro,24},{theme,16},{development,32},{interlude,16},{reprise,24},{outro,16}})}},
    Genre{"Classical / Cinematic",96,1,2,true,{0,1,4,6,7,8,-1}, {
        plan("Cinematic cue", {{intro,4},{theme,8},{transition,4},{development,16},{reprise,8},{coda,4}}),
        plan("Underscore loop", {{groove,8}}),
        plan("Ternary ABA", {{intro,4},{theme,16},{development,16},{reprise,16},{coda,4}}),
        plan("Sonata outline", {{intro,8},{exposition,32},{development,32},{reprise,32},{coda,8}}),
        plan("Waltz and trio", {{intro,4},{theme,16},{development,16},{reprise,16},{coda,4}},0),
        plan("Lyrical chamber cue", {{intro,4},{exposition,12},{response,8},{development,16},{reprise,12},{coda,6}}),
        plan("Suspense to release", {{intro,8},{theme,8},{development,16},{transition,8},{buildUp,8},{reprise,12},{coda,8}})}},
    Genre{"Country",112,1,7,false,{0,2,3,4,7,-1,-1}, {
        plan("Storytelling country", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{chorus,8},{bridge,4},{finalChorus,8},{outro,4}}),
        plan("Two-step dance", {{intro,4},{groove,8},{verse1,8},{chorus,8},{solo,8},{chorus,12},{coda,4}}),
        plan("Country waltz", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{solo,8},{finalChorus,8},{outro,4}}, 0),
        plan("Train beat instrumental", {{riff,4},{theme,8},{response,8},{solo,16},{theme,8},{coda,4}}),
        plan("Nashville ballad", {{intro,4},{verse1,12},{chorus,8},{verse2,8},{bridge,8},{finalChorus,12},{coda,4}}),
        plan("Bluegrass breaks", {{head,8},{solo,8},{response,8},{solo,8},{chorus,8},{solo,16},{head,8}}),
        plan("Unplugged Americana", {{intro,4},{theme,8},{verse1,8},{verse2,12},{bridge,6},{reprise,8},{outro,4}})}},
    Genre{"Latin",112,1,2,true,{0,1,2,3,4,6,8}, {
        plan("Salsa montuno", {{intro,8},{verse1,16},{chorus,8},{groove,16},{response,8},{solo,16},{coda,4}}),
        plan("Bolero ballad", {{intro,4},{verse1,12},{verse2,8},{bridge,8},{chorus,8},{coda,4}}),
        plan("Latin jazz descarga", {{head,8},{groove,8},{solo,32},{response,8},{head,8},{coda,4}}),
        plan("Afro-Latin 6/8", {{intro,8},{groove,16},{theme,16},{breakdown,8},{solo,16},{reprise,8},{coda,4}}, 2),
        plan("Samba instrumental", {{intro,8},{theme,16},{response,8},{solo,24},{theme,16},{outro,8}}),
        plan("Tango miniature", {{intro,4},{theme,8},{bridge,8},{response,8},{reprise,8},{coda,6}}),
        plan("Dance refrain", {{intro,4},{verse1,12},{chorus,8},{verse2,12},{chorus,16},{breakdown,8},{finalChorus,16}})}},
    Genre{"Drum & Bass",172,1,9,true,{0,3,4,5,6,9,-1}, {
        plan("Liquid rolling form", {{intro,16},{theme,16},{buildUp,8},{drop,32},{breakdown,16},{drop,32},{outro,16}}),
        plan("Double drop", {{intro,8},{buildUp,8},{drop,16},{drop,16},{breakdown,16},{buildUp,8},{drop,32},{outro,8}}),
        plan("Jungle breakbeat", {{intro,8},{groove,16},{breakdown,8},{drop,16},{response,16},{drop,16},{coda,8}}),
        plan("Half-time switch", {{intro,16},{groove,16},{drop,24},{breakdown,16},{groove,12},{drop,24},{outro,12}}),
        plan("Atmospheric extended", {{intro,32},{theme,16},{buildUp,16},{drop,32},{interlude,16},{reprise,32},{outro,32}}),
        plan("Techstep pressure", {{intro,16},{riff,16},{buildUp,8},{drop,32},{breakdown,8},{riff,16},{drop,16},{outro,16}}),
        plan("Short kinetic edit", {{intro,8},{buildUp,8},{drop,16},{breakdown,8},{finalChorus,16},{outro,4}})}},
    Genre{"Lo-fi",78,1,5,false,{0,1,3,4,5,6,-1}, {
        plan("Warm beat sketch", {{intro,4},{groove,8},{theme,8},{breakdown,4},{reprise,8},{outro,4}}),
        plan("Late-night vignette", {{intro,6},{theme,12},{response,8},{interlude,8},{reprise,12},{coda,4}}),
        plan("Sample-flip form", {{intro,4},{riff,8},{groove,16},{hook,8},{breakdown,8},{groove,16},{coda,4}}),
        plan("Quiet study loop", {{intro,4},{loop,16},{response,8},{loop,16},{outro,4}}),
        plan("Rainy piano beat", {{intro,8},{theme,8},{groove,12},{bridge,6},{reprise,12},{coda,6}}),
        plan("Two contrasting scenes", {{intro,4},{theme,12},{groove,16},{interlude,4},{development,12},{reprise,16},{outro,8}}),
        plan("Jazz-hop interlude", {{intro,4},{head,8},{groove,12},{solo,8},{turnaround,4},{reprise,8},{coda,4}})}},
    Genre{"City Pop",112,1,4,false,{0,1,2,3,4,7,8}, {
        plan("Neon avenue", {{intro,4},{verse1,8},{preChorus,4},{chorus,8},{verse2,8},{bridge,8},{finalChorus,8},{outro,4}}),
        plan("Night drive", {{intro,8},{groove,8},{theme,16},{solo,16},{reprise,16},{outro,8}}),
        plan("Seaside refrain", {{chorus,8},{verse1,8},{preChorus,4},{chorus,8},{interlude,4},{verse2,8},{finalChorus,12},{coda,4}}),
        plan("Breezy guitar break", {{riff,4},{verse1,8},{hook,8},{solo,12},{verse2,8},{finalChorus,8},{outro,4}}),
        plan("After-hours reprise", {{intro,4},{theme,12},{groove,8},{solo,16},{bridge,8},{reprise,16},{coda,4}}),
        plan("Late summer bridge", {{intro,6},{verse1,12},{preChorus,6},{chorus,12},{bridge,8},{finalChorus,12},{outro,6}}),
        plan("Downtown instrumental", {{groove,8},{head,16},{solo,24},{response,8},{head,16},{coda,4}})}},
    Genre{"K-Pop",124,1,6,true,{0,1,3,4,6,8,9}, {
        plan("Hook and dance break", {{hook,8},{verse1,8},{preChorus,8},{chorus,8},{verse2,8},{breakdown,8},{finalChorus,16},{outro,4}}),
        plan("Rap verse and vocal lift", {{intro,4},{verse1,8},{preChorus,8},{hook,8},{verse2,12},{bridge,8},{finalChorus,16}}),
        plan("Cold-open hook", {{chorus,8},{verse1,8},{preChorus,4},{chorus,8},{verse2,8},{bridge,8},{finalChorus,12}}),
        plan("B-side R&B form", {{intro,4},{verse1,12},{chorus,8},{verse2,12},{hook,8},{coda,4}}),
        plan("Dance practice cut", {{intro,8},{groove,16},{hook,8},{breakdown,16},{hook,16},{outro,8}}),
        plan("Half-time final chorus", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{breakdown,8},{finalChorus,16},{coda,4}}),
        plan("Vocal bridge and drop", {{intro,4},{verse1,8},{preChorus,8},{chorus,8},{bridge,12},{buildUp,8},{drop,16}})}},
    Genre{"Neo Soul",84,1,3,false,{0,1,2,3,4,5,-1}, {
        plan("Laid-back pocket", {{intro,4},{groove,8},{verse1,12},{hook,8},{verse2,12},{bridge,8},{reprise,12},{outro,4}}),
        plan("Rhodes interlude", {{intro,6},{theme,12},{interlude,8},{theme,16},{solo,12},{coda,4}}),
        plan("Quiet-storm verse", {{intro,8},{verse1,16},{chorus,8},{verse2,16},{bridge,8},{finalChorus,12},{outro,8}}),
        plan("Outro vamp", {{verse1,8},{hook,8},{verse2,8},{hook,8},{groove,16},{coda,4}}),
        plan("Half-time bridge", {{intro,4},{verse1,12},{chorus,8},{verse2,12},{breakdown,8},{bridge,6},{reprise,8}}),
        plan("Bass-led vocal form", {{groove,8},{verse1,8},{response,4},{verse2,8},{hook,8},{solo,16},{coda,4}}),
        plan("Alternating keys and guitar", {{intro,4},{theme,8},{response,8},{theme,12},{response,12},{bridge,8},{reprise,8}})}},
    Genre{"Gospel",98,1,5,false,{0,1,3,4,7,8,-1}, {
        plan("Choir response", {{intro,4},{verse1,8},{response,8},{verse2,8},{response,12},{finalChorus,16},{coda,4}}),
        plan("Piano testimony", {{intro,6},{verse1,12},{chorus,8},{verse2,12},{bridge,8},{finalChorus,16},{outro,6}}),
        plan("Extended amen vamp", {{theme,8},{chorus,8},{response,8},{groove,16},{reprise,16},{coda,8}}),
        plan("Solo then choir", {{intro,4},{solo,8},{verse1,12},{response,12},{bridge,8},{finalChorus,16}}),
        plan("Shout bridge", {{intro,4},{chorus,8},{verse1,8},{chorus,8},{groove,16},{breakdown,8},{finalChorus,16}}),
        plan("Gospel waltz", {{intro,6},{verse1,12},{chorus,12},{bridge,6},{finalChorus,12},{coda,6}}, 0),
        plan("Sustained choir coda", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{finalChorus,12},{coda,16}})}},
    Genre{"Disco",120,1,9,false,{0,1,2,3,4,7,8}, {
        plan("String hook and break", {{intro,8},{verse1,8},{hook,8},{verse2,8},{hook,8},{breakdown,8},{finalChorus,16},{outro,8}}),
        plan("Extended club mix", {{intro,24},{groove,16},{verse1,16},{hook,16},{breakdown,16},{finalChorus,24},{outro,24}}),
        plan("Disco radio cut", {{hook,4},{verse1,8},{chorus,8},{verse2,8},{chorus,8},{finalChorus,8},{outro,4}}),
        plan("Bass and strings vamp", {{groove,8},{theme,8},{response,8},{solo,16},{reprise,16},{coda,4}}),
        plan("Orchestral disco build", {{intro,8},{theme,16},{buildUp,8},{chorus,16},{breakdown,8},{finalChorus,16}}),
        plan("Guitar-led floor mix", {{riff,8},{groove,8},{verse1,16},{hook,16},{solo,16},{reprise,16}}),
        plan("Late-night reprise", {{intro,16},{verse1,12},{chorus,12},{breakdown,12},{reprise,24},{outro,16}})}},
    Genre{"Techno",136,1,0,true,{3,4,5,6,9,-1,-1}, {
        plan("Warehouse long mix", {{intro,32},{groove,32},{buildUp,16},{drop,32},{breakdown,16},{drop,32},{outro,32}}),
        plan("Minimal percussion study", {{intro,16},{groove,24},{response,16},{groove,32},{outro,16}}),
        plan("Detroit chord loop", {{intro,8},{groove,16},{theme,16},{breakdown,16},{reprise,24},{coda,8}}),
        plan("Dub delay breaks", {{intro,16},{groove,16},{breakdown,24},{groove,24},{breakdown,16},{outro,24}}),
        plan("Peak-hour build", {{intro,16},{buildUp,16},{drop,32},{breakdown,16},{buildUp,16},{drop,32},{outro,16}}),
        plan("Hypnotic acid reprise", {{intro,16},{riff,16},{groove,32},{breakdown,8},{reprise,32},{outro,16}}),
        plan("Machine pulse edit", {{intro,8},{groove,16},{drop,16},{transition,8},{drop,16},{coda,8}})}},
    Genre{"Trance",138,1,2,true,{0,3,4,5,6,9,-1}, {
        plan("Breakdown and lift", {{intro,16},{groove,16},{breakdown,16},{buildUp,16},{drop,32},{outro,16}}),
        plan("Uplifting long form", {{intro,32},{theme,16},{buildUp,16},{drop,32},{breakdown,24},{buildUp,16},{drop,32},{outro,32}}),
        plan("Progressive build", {{intro,24},{groove,32},{theme,24},{breakdown,16},{drop,32},{outro,24}}),
        plan("Melodic radio version", {{intro,8},{theme,8},{buildUp,8},{drop,16},{breakdown,8},{finalChorus,16},{coda,4}}),
        plan("Vocal peak-time edit", {{intro,16},{verse1,16},{chorus,16},{breakdown,16},{buildUp,8},{drop,32},{outro,16}}),
        plan("Arpeggio-only break", {{intro,16},{theme,16},{drop,24},{breakdown,24},{buildUp,8},{reprise,24},{coda,8}}),
        plan("Late drop reprise", {{intro,24},{groove,16},{buildUp,12},{drop,24},{interlude,12},{reprise,32},{outro,16}})}},
    Genre{"Trap",144,1,1,true,{0,1,3,4,5,6,9}, {
        plan("808 half-time hook", {{intro,4},{hook,8},{verse1,16},{hook,8},{verse2,16},{hook,8},{outro,4}}),
        plan("Sparse vocal loop", {{loop,8},{verse1,16},{response,8},{verse2,16},{coda,8}}),
        plan("Dark halfway switch", {{intro,8},{verse1,8},{hook,8},{breakdown,8},{verse2,16},{finalChorus,8}}),
        plan("Bell motif sketch", {{theme,4},{groove,8},{hook,8},{verse1,16},{reprise,8},{coda,4}}),
        plan("Call-and-response hook", {{intro,4},{hook,8},{response,8},{verse1,12},{hook,8},{response,8},{outro,4}}),
        plan("Drumless bridge", {{intro,4},{verse1,16},{hook,8},{bridge,8},{verse2,16},{finalChorus,8}}),
        plan("Closing 808 variation", {{intro,4},{verse1,8},{chorus,8},{verse2,8},{breakdown,4},{finalChorus,12},{outro,8}})}}
};
}
