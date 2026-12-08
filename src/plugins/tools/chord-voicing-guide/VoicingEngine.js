// Candidate generation and verification ported from the user's Max for Live device.
'use strict';
const VoicingGuide = (() => {
const catalogue = {
  "roots": [
    "C",
    "C# / Db",
    "D",
    "D# / Eb",
    "E",
    "F",
    "F# / Gb",
    "G",
    "G# / Ab",
    "A",
    "A# / Bb",
    "B"
  ],
  "instruments": [
    "Acoustic Piano",
    "Bright / Honky Piano",
    "Electric Piano / DX",
    "Clavinet",
    "Harpsichord",
    "Drawbar / Rock Organ",
    "Church / Reed Organ",
    "Guitar / Acoustic Layers",
    "Guitar / Clean Layers",
    "Guitar / Distorted Layers",
    "String Ensemble",
    "Divisi String Players",
    "Brass Section",
    "Choir / Vocal Ensemble",
    "Synth Poly / Analog",
    "Synth Pad / Layered",
    "Violin",
    "Viola",
    "Cello",
    "Double Bass",
    "Trumpet",
    "Trombone",
    "French Horn",
    "Tuba",
    "Soprano Sax",
    "Alto Sax",
    "Tenor Sax",
    "Baritone Sax",
    "Flute",
    "Oboe",
    "Clarinet",
    "Bassoon",
    "Wurlitzer Electric Piano",
    "Rhodes Electric Piano",
    "Celesta",
    "Glockenspiel",
    "Vibraphone",
    "Marimba",
    "Accordion",
    "Harmonica Section",
    "Nylon Guitar",
    "Steel String Guitar",
    "Jazz Electric Guitar",
    "12-string Guitar",
    "Banjo",
    "Mandolin",
    "Orchestral Harp",
    "Pizzicato Strings",
    "Synth Brass Ensemble",
    "Synth Strings",
    "Vocal Oohs Ensemble",
    "Recorder",
    "Piccolo",
    "English Horn",
    "Ukulele (High-G)",
    "Sitar (Melody / Drone)",
    "Xylophone",
    "Tubular Bells"
  ],
  "genres": [
    "Pop",
    "Rock",
    "Hard Rock / Metal",
    "Jazz",
    "Blues",
    "Funk",
    "R&B / Neo Soul",
    "Gospel",
    "Classical / Orchestral",
    "Electronic / House",
    "Techno / Trance",
    "Ballad / Ambient",
    "Latin / Bossa",
    "Reggae / Ska",
    "Country / Americana",
    "Bluegrass / Folk",
    "Acoustic / Singer Songwriter",
    "Soul / Motown",
    "Disco / Boogie",
    "Jazz Fusion",
    "Bebop / Swing",
    "Big Band / Brass",
    "Cinematic / Film Score",
    "Chamber / String Quartet",
    "Orchestral / Symphonic",
    "New Age / Meditation",
    "Synthwave / Retrowave",
    "Progressive Trance",
    "Deep House",
    "Drum & Bass / Liquid",
    "Lo-Fi Hip Hop",
    "Trap / Hip Hop",
    "Afrobeat / Amapiano",
    "Salsa / Afro Cuban",
    "Bossa Nova / Samba",
    "Flamenco / Spanish",
    "Worship / Contemporary Gospel",
    "Shoegaze / Dream Pop"
  ],
  "chords": [
    "Major",
    "Minor",
    "Dominant 7",
    "Major 7",
    "Minor 7",
    "Minor Major 7",
    "Diminished",
    "Half Diminished 7",
    "Diminished 7",
    "Augmented",
    "Sus2",
    "Sus4",
    "6",
    "Minor 6",
    "Add9",
    "9",
    "Major 9",
    "Minor 9",
    "11",
    "13",
    "7sus4",
    "7b9",
    "7#9",
    "7#11",
    "7b13",
    "Power 5",
    "Major add11",
    "Minor add9",
    "Minor add11",
    "Major add#11",
    "6/9",
    "Minor 6/9",
    "Major 7#5",
    "Major 7b5",
    "Dominant 7#5",
    "Dominant 7b5",
    "7sus2",
    "9sus4",
    "Major 7sus4",
    "7b9b13",
    "7#9b13",
    "7b9#11",
    "7#9#11",
    "7#5b9",
    "7#5#9",
    "7b5b9",
    "7b5#9",
    "Dominant 7alt",
    "Dominant 7#9#5",
    "Major 13",
    "Minor 11",
    "Minor 13",
    "Major 7#11",
    "Major 9#11",
    "Major 13#11",
    "9#11",
    "13#11",
    "13b9",
    "13#9",
    "Minor 7b5 add9",
    "Diminished add9",
    "Diminished 7 add9",
    "Augmented Major 7",
    "Augmented 7",
    "Minor Major 9",
    "Minor Major 11",
    "Minor Major 13",
    "7sus4b9",
    "13sus4",
    "Add2",
    "Minor add2",
    "5 add9",
    "5 add11",
    "Quartal (C-F-Bb)",
    "Quartal 4-note",
    "Quintal (C-G-D)",
    "Cluster add2",
    "Major 7 add6",
    "Minor 7 add11"
  ],
  "instrumentCategories": [
    "Piano / Keyboards",
    "Chromatic Percussion",
    "Guitars / Plucked",
    "Strings / Orchestra",
    "Brass",
    "Reeds / Woodwinds",
    "Synth / Pads",
    "Voice / Choir"
  ],
  "chordCategories": [
    "Triads / Basic",
    "Sixths / Added Notes",
    "Sevenths",
    "Ninths / Extensions",
    "Suspended / Power",
    "Altered Dominants",
    "Major / Minor Advanced",
    "Symmetric / Other"
  ],
  "instrumentGroups": [
    [
      0,
      1,
      2,
      3,
      4,
      5,
      6,
      32,
      33,
      34,
      38
    ],
    [
      35,
      36,
      37,
      56,
      57
    ],
    [
      7,
      8,
      9,
      40,
      41,
      42,
      43,
      44,
      45,
      54,
      55
    ],
    [
      10,
      11,
      16,
      17,
      18,
      19,
      46,
      47
    ],
    [
      12,
      20,
      21,
      22,
      23,
      48
    ],
    [
      24,
      25,
      26,
      27,
      28,
      29,
      30,
      31,
      39,
      51,
      52,
      53
    ],
    [
      14,
      15,
      49
    ],
    [
      13,
      50
    ]
  ],
  "chordGroups": [
    [
      0,
      1
    ],
    [
      12,
      13,
      14,
      26,
      27,
      28,
      30,
      31,
      59,
      69,
      70,
      77,
      78
    ],
    [
      2,
      3,
      4
    ],
    [
      15,
      16,
      17,
      18,
      19,
      50,
      51
    ],
    [
      10,
      11,
      20,
      25,
      36,
      37,
      38,
      67,
      68,
      71,
      72
    ],
    [
      21,
      22,
      23,
      24,
      34,
      35,
      39,
      40,
      41,
      42,
      43,
      44,
      45,
      46,
      47,
      48,
      55,
      56,
      57,
      58
    ],
    [
      5,
      29,
      32,
      33,
      49,
      52,
      53,
      54,
      64,
      65,
      66
    ],
    [
      6,
      7,
      8,
      9,
      60,
      61,
      62,
      63,
      73,
      74,
      75,
      76
    ]
  ],
  "players": [
    "1 performer (two hands)",
    "2 players / parts",
    "3 players / parts",
    "4 players / parts"
  ],
  "voices": [
    "Auto",
    "1 voice",
    "2 voices",
    "3 voices",
    "4 voices"
  ]
};
var currentSelection=[0,0,0,0,0];

// Check that each displayed string group admits a real, distinct-course assignment.
// This validates the grouping after later candidate/range transformations.
function pluckedPhysicalAudit(parts,inst){
 var pr=pluckedProfiles[inst];if(!pr)return true;
 if(parts[2].length||parts[3].length)return false;
 var mid=Math.floor(pr.open.length/2),notes=[];
 for(var k=0;k<2;k++)for(var z=0;z<parts[k].length;z++)notes.push({n:parts[k][z],group:k});
 if(notes.length>pr.open.length)return false;
 var chosen=[],assign=[];
 function walk(i,used){
  if(i===notes.length){
   var frets=assign.filter(function(x){return x.f>0;}).map(function(x){return x.f;});
   var freqs=[];for(var k=0;k<frets.length;k++)if(freqs.indexOf(frets[k])<0)freqs.push(frets[k]);
   if(freqs.length>4)return false;
   if(freqs.length&&Math.max.apply(null,freqs)-Math.min.apply(null,freqs)>pr.maxSpan)return false;
   return true;
  }
  var item=notes[i];
  for(var s=item.group===0?0:mid;s<(item.group===0?mid:pr.open.length);s++){
   if(used[s])continue;
   var fret=item.n-pr.open[s];
   if(fret<0||fret>pr.maxFret||(s===pr.shortString&&fret!==0))continue;
   used[s]=1;assign.push({s:s,f:fret});
   if(walk(i+1,used))return true;
   assign.pop();used[s]=0;
  }
  return false;
 }
 return walk(0,{});
}
var registerVariants=[0, 0, 3, 3, 7, 7, 9, 9, 1, 1, 6, 6];
var registerShifts=[-12, 12, -12, 12, -12, 12, -12, 12, -12, 12, -12, 12];
function expandRegisterVariant(root,inst,genre,q,variant,playersN){
 var b=registerVariants[variant-12];var output=generate(root,inst,genre,q,b,playersN);
 // Shifting a grip by an octave does not preserve the original string/fret assignment.
 if(profile(inst)==='guitar')return null;
 var rg=bounds[inst],shift=registerShifts[variant-12];
 var moved=output.map(function(a){return a.map(function(n){return n+shift;});});
 if(auditVoicing(moved,root,inst,q,playersN)&&assess(moved,root,inst,genre,q,b,playersN)>-1e8)return moved;
 return null;
}
var expandedGenreFamilies=["basic","rock","rock","jazz","jazz","funk","jazz","jazz","classical","ambient","ambient","ambient","jazz","funk","rock","rock","basic","jazz","funk","jazz","jazz","jazz","classical","classical","classical","ambient","ambient","ambient","funk","jazz","jazz","basic","funk","funk","jazz","rock","jazz","ambient"];
var expandedInstrumentProfiles=["piano","piano","piano","clav","harpsi","organ","organ","guitar","guitar","guitar","ensemble","ensemble","ensemble","ensemble","pad","pad","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","mono","piano","piano","piano","mallet","mallet","mallet","organ","ensemble","guitar","guitar","guitar","guitar","guitar","guitar","piano","ensemble","ensemble","pad","ensemble","mono","mono","mono","guitar","guitar","mallet","mallet"];

var instrumentRanges={"0":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"1":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"2":[0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0],"3":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"4":[0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"5":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"6":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"7":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"8":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"9":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"10":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0],"11":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0],"12":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"13":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"14":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"15":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"16":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0],"17":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"18":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"19":[0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"20":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"21":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"22":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"23":[0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"24":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"25":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"26":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"27":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"28":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"29":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"30":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0],"31":[0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"32":[0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"33":[0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0],"34":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"35":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"36":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"37":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"38":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"39":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"40":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"41":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"42":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"43":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"44":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"45":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0],"46":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0],"47":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0],"48":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0],"49":[0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0],"50":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"51":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0],"52":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],"53":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"54":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"55":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],"56":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0],"57":[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]};

// performers, never to the number of notes in a keyboard chord.
// Explicit performer/part/note contract.  A performer can own multiple hands,
// mallets or strings; those must never be mistaken for additional performers.
// v1.10: Multiple players are independent physical performers, not extra hands.
// One performer may own several sounding courses. Each player's full chord
// must be validated against a distinct-course assignment.
function fretPlayerPlayable(notes,inst){
 var pr=pluckedProfiles[inst];if(!pr)return false;
 if(!notes.length||notes.length>pr.open.length)return false;
 var candidates=[];
 for(var i=0;i<notes.length;i++){
  var opts=[];
  for(var s=0;s<pr.open.length;s++){
   var fret=notes[i]-pr.open[s];
   if(fret>=0&&fret<=pr.maxFret&&(s!==pr.shortString||fret===0))opts.push({s:s,f:fret});
  }
  if(!opts.length)return false;candidates.push(opts);
 }
 function search(i,used,fs){
  if(i===candidates.length){
   var active=fs.filter(function(x){return x>0;});
   if(!active.length)return true;
   var distinct=[];for(var k=0;k<active.length;k++)if(distinct.indexOf(active[k])<0)distinct.push(active[k]);
   return distinct.length<=4&&Math.max.apply(null,active)-Math.min.apply(null,active)<=pr.maxSpan;
  }
  for(var j=0;j<candidates[i].length;j++){
   var o=candidates[i][j];if(used[o.s])continue;
   used[o.s]=1;fs.push(o.f);
   if(search(i+1,used,fs))return true;
   fs.pop();used[o.s]=0;
  }return false;
 }
 return search(0,{},[]);
}
// Fallback searches a realizable partial voicing and reports it as partial elsewhere.
// This is not a claim that an extended chord can be played in full.
function recoverPluckedPart(root,inst,q,variant,preferred){
 var pr=pluckedProfiles[inst],deg=quality[q],pcs={};if(!pr)return [];
 for(var i=0;i<deg.length;i++)pcs[mod(root+deg[i],12)]=1;
 var lo=Math.max(bounds[inst][0],24),hi=Math.min(bounds[inst][1],107),choices=[];
 for(var string=0;string<pr.open.length;string++){
  var row=[];for(var f=0;f<=Math.min(pr.maxFret,12);f++){
   if(string===pr.shortString&&f!==0)continue;
   var n=pr.open[string]+f;if(n>=lo&&n<=hi&&pcs[mod(n,12)])row.push({n:n,f:f,s:string});
  }choices.push(row);
 }
 var best=[],bestScore=-1e10,visits=0;
 // Small bounded search, prioritizing distinct chord tones and chord identity.
 function walk(si,used,notes,frets){
  if(++visits>25000)return;
  if(si===choices.length){
   if(!notes.length)return;
   var uniq=unique(notes),pc={},minF=99,maxF=-1;
   for(var k=0;k<notes.length;k++)pc[mod(notes[k],12)]=1;
   for(var k=0;k<frets.length;k++)if(frets[k]>0){minF=Math.min(minF,frets[k]);maxF=Math.max(maxF,frets[k]);}
   if(maxF>=0&&maxF-minF>pr.maxSpan)return;
   if(!fretPlayerPlayable(uniq,inst))return;
   var count=Object.keys(pc).length,score=count*40+notes.length*5-Math.abs(notes.length-(pr.sitar?1:Math.min(4,pr.open.length)))*5;
   if(pc[mod(root,12)])score+=8;
   if(score>bestScore){bestScore=score;best=uniq.slice();}
   return;
  }
  walk(si+1,used,notes,frets);
  for(var k=0;k<choices[si].length;k++){
   var c=choices[si][k];if(used[c.n])continue;
   if(frets.length&&c.f>0){var positive=frets.filter(function(x){return x>0;}).concat([c.f]);if(Math.max.apply(null,positive)-Math.min.apply(null,positive)>pr.maxSpan)continue;}
   used[c.n]=true;notes.push(c.n);frets.push(c.f);
   walk(si+1,used,notes,frets);
   frets.pop();notes.pop();delete used[c.n];
  }
 }
 // Limit combinatorial work: only first four courses for dense extended chords,
 // plus all courses for ordinary major/minor triads.
 if(choices.length>6)choices=choices.slice(0,6);
 walk(0,{},[],[]);
 return best;
}
function multiPlayerGuitars(root,inst,genre,q,variant,players){
 var out=[[],[],[],[]],seen={};
 // Keep each full fretted grip independent; use different shape candidates.
 // Repeated tones between players are legitimate ensemble doubling.
 for(var player=0;player<players;player++){
  var assigned=false;
  for(var offset=0;offset<12;offset++){
   var v=(variant+player*3+offset)%12;
   var grip=pluckedGrip(root,quality[q],v,bounds[inst][0],bounds[inst][1],inst,genre);
   var notes=grip[0].concat(grip[1]).filter(function(n,i,a){return a.indexOf(n)===i;}).sort(function(a,b){return a-b;});
   if(!notes.length||!fretPlayerPlayable(notes,inst))continue;
   var sign=notes.join(',');if(seen[sign]&&offset<3)continue;
   seen[sign]=1;out[player]=notes;assigned=true;break;
  }
  if(!assigned){
   var recovery=recoverPluckedPart(root,inst,q,variant,player);
   if(recovery.length&&fretPlayerPlayable(recovery,inst)){out[player]=recovery;assigned=true;}
  }
  if(!assigned)return [[],[],[],[]];
 }return out;
}
function multiPlayerKeyboard(root,inst,genre,q,variant,players){
 var out=[[],[],[],[]],a=buildKeys(root,inst,genre,q,variant);
 if(players===2){
  // Player 1: LH/RH, Player 2: LH/RH. Each hand is separately bounded.
  out[0]=a[0].slice();out[1]=a[1].slice();
  var b=buildKeys(root,inst,genre,q,(variant+3)%12);
  out[2]=b[0].slice();out[3]=b[1].slice();
 }else{
  // 3 or 4 players: one reference keyboard register per performer.
  // Additional independent hands are retained in the conceptual hierarchy,
  // but color display is one color per performer within four display lanes.
  for(var k=0;k<players;k++){
   var b=buildKeys(root,inst,genre,q,(variant+k*2)%12);
   var notes=b[0].concat(b[1]).sort(function(x,y){return x-y;});
   var chosen=[];for(var t=0;t<notes.length;t++)if(chosen.indexOf(notes[t])<0)chosen.push(notes[t]);
   // Use a compact hand-agnostic allocation for the per-player display.
   out[k]=chosen.slice(0,Math.min(4,chosen.length));
  }
 }return out;
}
function performanceModel(inst,players){
 var style=profile(inst),count=clamp(Math.floor(Number(players)||1),1,4);
 if(style==='mono'||style==='ensemble')return {kind:'independent',players:count,parts:count,maxPerPart:1,independent:true};
 if(style==='mallet')return {kind:'mallet',players:count,parts:count===1?2:count,maxPerPart:count===1?Math.ceil(malletCount(inst)/2):malletCount(inst),independent:count>1};
 if(style==='guitar')return {kind:'fretboard',players:count,parts:count===1?2:count,maxPerPart:pluckedProfiles[inst]?pluckedProfiles[inst].open.length:6,independent:count>1};
 return {kind:'keyboard',players:count,parts:count===1?2:4,maxPerPart:5,independent:count>1};
}
function bowedNotesPerPlayer(inst){
 return isBowed(inst)&&techniqueMode>=2?(techniqueMode===2?2:4):1;
}
function performanceAudit(out,inst,players){
 var model=performanceModel(inst,players),seen={},total=0;
 if(!out||out.length!==4)return false;
 for(var i=0;i<4;i++){
  var a=out[i];if(!Array.isArray(a))return false;
  if(model.kind==='independent'&&a.length!==(i<players?bowedNotesPerPlayer(inst):0))return false;
  if((model.kind==='keyboard'||model.kind==='fretboard')&&i>=model.parts&&a.length)return false;
  if(model.kind==='fretboard'&&model.players>1&&a.length&&!fretPlayerPlayable(a,inst))return false;
  if(model.kind==='mallet'&&i>=model.parts&&a.length)return false;
  if(a.length>(model.kind==='independent'?bowedNotesPerPlayer(inst):model.maxPerPart))return false;
  if(model.kind==='keyboard'&&a.length>1&&model.players<=2&&Math.max.apply(null,a)-Math.min.apply(null,a)>12)return false;
  for(var j=0;j<a.length;j++){
   var v=a[j];if(!isFinite(v)||Math.floor(v)!==v||v<bounds[inst][0]||v>bounds[inst][1]||(seen[v]&&model.players===1))return false;
   seen[v]=true;total++;
  }
 }
 if(model.kind==='mallet')return total<=Math.min(4,malletCount(inst)*players)&&total>0;
 if(model.kind==='independent')return total===players*bowedNotesPerPlayer(inst);
 if(model.kind==='fretboard')return total>=1&&(model.players===1?total<=model.maxPerPart:out.slice(0,model.players).every(function(x){return x.length>0;}));
 return total>0;
}
// v1.26: shared physical-and-visible note domain. A MIDI pitch must satisfy
// both instrument constraints and the actual 84-key rendering mask.
function cvPhysicalNote(inst,n){
 var range=bounds[inst];
 return !!(range&&Number.isInteger(n)&&n>=0&&n<=127&&n>=range[0]&&n<=range[1]);
}
function cvPlayableNote(inst,n){
 if(inst===0)return cvPhysicalNote(inst,n); // Acoustic piano A0–C8
 var mask=instrumentRanges[inst];
 return cvPhysicalNote(inst,n)&&n>=24&&n<=107&&!!(mask&&mask[n-24]);
}
function cvCandidateVisibility(out,inst){
 var physical=true,visible=true;
 for(var p=0;p<4;p++)for(var j=0;j<out[p].length;j++){
  var n=out[p][j];if(!cvPhysicalNote(inst,n))physical=false;
  if(!cvPlayableNote(inst,n))visible=false;
 }
 return {physical:physical,visible:visible};
}
// Never allow a cached or transformed candidate to bypass final invariants.
function cvFinalCandidate(out,root,inst,q,playersN){
 if(!Array.isArray(out)||out.length!==4)return false;
 for(var part=0;part<4;part++){
  if(!Array.isArray(out[part]))return false;
  for(var k=0;k<out[part].length;k++)if(!cvPlayableNote(inst,out[part][k]))return false;
 }
 return auditVoicing(out,root,inst,q,playersN)&&!checkTechniqueResult(out,inst,playersN);
}
function auditVoicing(out,root,inst,q,playersN){
 var p=profile(inst);
 if(!performanceAudit(out,inst,playersN))return false;
 if(p==='guitar'&&playersN===1&&!pluckedPhysicalAudit(out,inst)&&!fretPlayerPlayable(out[0].concat(out[1]),inst))return false;
 var all=[],seen={};
 for(var k=0;k<4;k++){
  if(!out[k]||!Array.isArray(out[k]))return false;
  if(playersN===1&&p!=='mono'&&p!=='ensemble'&&p!=='guitar'&&k<2){
   if(out[k].length>5)return false;
   if(out[k].length>1&&Math.max.apply(null,out[k])-Math.min.apply(null,out[k])>12)return false;
  }
  for(var t=0;t<out[k].length;t++){
   var note=out[k][t];
   if(!cvPlayableNote(inst,note)||(seen[note]&&playersN===1)||out[k].indexOf(note)!==t)return false;
   seen[note]=1;all.push(note);
  }
 }
 if(!all.length)return false;
 var degrees=quality[q],allowed={};
 for(var i=0;i<degrees.length;i++)allowed[mod(root+degrees[i],12)]=1;
 for(var j=0;j<all.length;j++)if(!allowed[mod(all[j],12)])return false;
 return true;
}
function structureInfo(out,root,q,variant,inst){
 var all=[];for(var p=0;p<4;p++)for(var n=0;n<out[p].length;n++)all.push(out[p][n]);
 all.sort(function(a,b){return a-b;});
 var pcs={};for(var j=0;j<all.length;j++)pcs[mod(all[j]-root,12)]=true;
 var bass=all.length?mod(all[0]-root,12):-1;
 var degrees=quality[q],rootOmitted=!pcs[0],intentionalRootless=(variant===6&&degrees.length>=4&&rootOmitted);
 var missing=[],intentional=[],constrained=[];
 for(var k=0;k<degrees.length;k++){
  var d=mod(degrees[k],12);if(pcs[d])continue;
  if((d===0&&intentionalRootless)||(variant===9&&hasThirdAndSeventh(out,root,q)&&[0,3,4,10,11].indexOf(d)<0))intentional.push(d);else constrained.push(d);
  missing.push(d);
 }
 var spread=all.length>1?all[all.length-1]-all[0]:0;
 // Inversions are named by *actual* bass intervals, not by attempted preset operations.
 // Inversions refer to the ACTUAL global bass and the ORDERED chord members,
 // never to a generic semitone-to-inversion lookup (which mislabels sus/altered chords).
 var chordMembers=[];
 for(var ii=0;ii<degrees.length;ii++){
  var member=mod(degrees[ii],12);
  if(chordMembers.indexOf(member)<0)chordMembers.push(member);
 }
 var bassPosition=chordMembers.indexOf(bass);
 // Inversions apply only to chord members. Non-chord bass is a slash-bass,
 // not a numbered inversion; describe the actual sounding bass separately.
 var suffix=bass===0?'Root position':bassPosition>=1?(bassPosition===1?'1st inversion':bassPosition===2?'2nd inversion':bassPosition===3?'3rd inversion':(bassPosition+1)+'th chord member in bass'):'Slash bass / non-chord tone';
 if(intentionalRootless)suffix='Rootless';
 if(profile(inst)==='mono'||profile(inst)==='ensemble')suffix='Individual voices';
 return {missing:missing,intentional:intentional,constrained:constrained,span:spread,bass:bass,bassMidi:all.length?all[0]:-1,bassIsChordTone:bassPosition>=0,description:suffix,rootOmitted:rootOmitted,intentionalRootless:intentionalRootless,full:constrained.length===0};
}
function hasThirdAndSeventh(out,root,q){
 var degrees=quality[q],third=-1,seventh=-1,pcs={};
 for(var d=0;d<degrees.length;d++){
  var x=mod(degrees[d],12);if(x===3||x===4)third=x;
  if(x===10||x===11)seventh=x;
 }
 for(var p=0;p<4;p++)for(var j=0;j<out[p].length;j++)pcs[mod(out[p][j]-root,12)]=1;
 return third>=0&&seventh>=0&&!!pcs[third]&&!!pcs[seventh];
}
function shellCandidate(root,inst,q){
 var degrees=quality[q],third=-1,seventh=-1;
 for(var d=0;d<degrees.length;d++){
  var pc=mod(degrees[d],12);
  if(pc===3||pc===4)third=degrees[d];
  if(pc===10||pc===11)seventh=degrees[d];
 }
 if(third<0||seventh<0)return null;
 var rg=bounds[inst],lo=rg[0],hi=rg[1],used=[],left=[],right=[];
 // A shell is deliberately a three-note root/third/seventh skeleton; all
 // degrees not included in this skeleton remain labelled as intentionally omitted.
 var desired=[{d:0,t:47},{d:third,t:54},{d:seventh,t:59}];
 for(var i=0;i<desired.length;i++){
  var n=candidate(root,desired[i].d,lo,hi,desired[i].t,used,i===0).note;
  if(n<0)return null;
  used.push(n);if(i===0)left.push(n);else right.push(n);
 }
 var out=[left,right,[],[]];
 if(!auditVoicing(out,root,inst,q,1))return null;
 return out;
}
function exactDropVariant(root,inst,q,variant){
 if(variant!==3&&variant!==5)return null;
 var degrees=quality[q];if(degrees.length<4)return null;
 var rg=bounds[inst],lo=rg[0],hi=rg[1],ordered=[],used=[];
 // Build a genuine four-note close position from consecutive chord degrees.
 // For extended chords this uses the seventh-chord skeleton, not extensions.
 for(var i=0;i<4;i++){
  var degree=degrees[i],note=-1,target=60;
  for(var n=Math.max(lo,48);n<=Math.min(hi,90);n++){
   if(mod(n-root,12)!==mod(degree,12))continue;
   if(i>0&&n<=ordered[i-1])continue;
   if(i===0&&n>66)continue;
   note=n;break;
  }
  if(note<0)return null;
  ordered.push(note);
 }
 if(ordered[3]-ordered[0]>=12)return null;
 var dropIndex=variant===3?2:1;
 var drop=ordered[dropIndex]-12;
 if(drop<lo||drop>hi)return null;
 var out=[[],[],[],[]],all=ordered.slice();all[dropIndex]=drop;
 // Allocate the dropped bass to the left hand; remaining tones right.
 all.sort(function(a,b){return a-b;});out[0]=[all[0]];out[1]=all.slice(1);
 if(!auditVoicing(out,root,inst,q,1))return null;
 out._dropSource=ordered.slice();
 return out;
}
function exactDropAudit(out,root,inst,q,variant){
 var expected=exactDropVariant(root,inst,q,variant);
 return !!expected&&signature(out)===signature(expected);
}
// v1.12: Musical explanation is derived from the actually generated notes.
// A partial allocation is never silently presented as a complete chord.
function chordExplanation(out,root,q,variant,inst,players){
 var degree=quality[q],present={},all=[],voices={};
 for(var p=0;p<4;p++)for(var k=0;k<out[p].length;k++){
  var n=out[p][k];all.push(n);present[mod(n-root,12)]=1;
  if(!voices[n])voices[n]=[];voices[n].push(p+1);
 }
 var intentional=[],limited=[];
 var rootless=(variant===6&&degree.length>=4&&!present[0]);
 var shell=(variant===9&&hasThirdAndSeventh(out,root,q));
 for(var d=0;d<degree.length;d++){
  var degreePc=mod(degree[d],12);if(present[degreePc])continue;
  var deliberately=rootless&&degreePc===0 || shell&&[0,3,4,10,11].indexOf(degreePc)<0;
  var destination=deliberately?intentional:limited;
  if(destination.indexOf(degreePc)<0)destination.push(degreePc);
 }
 var collisions=[];
 for(var key in voices)if(voices[key].length>1)collisions.push(noteFull(+key)+' (parts '+voices[key].join('+')+')');
 var kind=profile(inst),voiceCount=Object.keys(present).length;
 var status=!all.length?'NO VALID VOICING':limited.length?'PARTIAL VOICING':intentional.length?'INTENTIONAL OMISSIONS':'COMPLETE VOICING';
 return {status:status,intentional:intentional,limited:limited,notes:all.length,voices:voiceCount,unisons:collisions,players:players,kind:kind};
}
// Score the full ensemble, not just isolated grips. This is a soft preference:
// physical validity and the actual pitch allocation remain authoritative.
function ensembleBalance(out,root,q,inst,players){
 if(players<2)return 0;
 var f=profile(inst);if(['guitar','piano','organ','clav','harpsi','pad','mallet','mono','ensemble'].indexOf(f)<0)return 0;
 var notes=[],different={},occupied=0,overlap=0;
 for(var p=0;p<4;p++){
  if(out[p].length)occupied++;
  for(var j=0;j<out[p].length;j++){
   var n=out[p][j],pc=mod(n-root,12);different[pc]=true;notes.push({pitch:n,player:p});
   for(var a=0;a<p;a++)if(out[a].indexOf(n)>=0)overlap++;
  }
 }
 var bonus=Object.keys(different).length*2;
 // Unisons may be musical, but redundant full-form overlap should not win every time.
 bonus-=Math.max(0,overlap-1)*3;
 if(occupied<players)bonus-=(players-occupied)*7;
 if(notes.length>1){
  notes.sort(function(a,b){return a.pitch-b.pitch;});
  for(var i=1;i<notes.length;i++)if(notes[i].pitch-notes[i-1].pitch>24)bonus-=3;
 }
 return bonus;
}
function candidateLabel(item){
 var base=voicingLabels[item.variant]||'Voicing',info=item.info||{};
 if(item.exactDrop)return (item.variant===3?'Drop 2':'Drop 3')+' / verified';
 if(item.exactShell)return 'Shell / Root-3rd-7th';
 if(item.variant===6)return info.intentionalRootless?'Rootless / Color':info.rootOmitted?'Color / Partial':'Color / Root present';
 if(item.variant===3||item.variant===5)return 'Open / Spread (not verified Drop)';
 if(item.variant===9)return 'Sparse / Essential';
 if(item.variant===7)return 'Color / Alternative';
 // Inversion labels are derived from the resulting global bass, not the recipe.
 if([1,2,4].indexOf(item.variant)>=0)return (info.description||'Voicing')+' / '+(item.variant===4?'Open':'Basic');
 // Register changes do not by themselves prove a named voicing structure.
 if(item.variant>=12)return base.replace('Rootless','Color');
 return base;
}
// v4.7: genre-aware ranking of an already VALIDATED, de-duplicated catalogue.
// Every item retains its own notes, semantic label and source variant.
function styleGroup(item){
 if(item.exactDrop)return 'drop';
 if(item.exactShell)return 'shell';
 if(item.variant===6)return item.info.intentionalRootless?'rootless':'color';
 if(item.variant===9||item.variant>=10)return 'sparse';
 if(item.variant===3||item.variant===5||item.variant===4)return 'open';
 if(item.variant===7||item.variant===8)return 'color';
 return 'basic';
}
// v4.9: All fourteen menu genres use bounded preferences, not preset duplication.
// Hard constraints are enforced before these optional stylistic scores.
var genreWeights=[
 {basic:7,open:2,drop:1,shell:0,rootless:0,sparse:3,color:2}, // Pop
 {basic:9,open:8,drop:1,shell:-2,rootless:-3,sparse:-4,color:0}, // Rock
 {basic:10,open:5,drop:-2,shell:-3,rootless:-4,sparse:-4,color:-2}, // Metal
 {basic:0,open:3,drop:9,shell:10,rootless:11,sparse:3,color:7}, // Jazz
 {basic:5,open:3,drop:4,shell:9,rootless:5,sparse:6,color:5}, // Blues
 {basic:6,open:-3,drop:2,shell:5,rootless:5,sparse:10,color:7}, // Funk
 {basic:2,open:5,drop:4,shell:5,rootless:9,sparse:3,color:10}, // Neo Soul
 {basic:3,open:10,drop:6,shell:4,rootless:8,sparse:1,color:10}, // Gospel
 {basic:9,open:7,drop:5,shell:2,rootless:-5,sparse:0,color:0}, // Classical
 {basic:6,open:7,drop:1,shell:0,rootless:1,sparse:8,color:6}, // House
 {basic:6,open:10,drop:0,shell:-2,rootless:0,sparse:8,color:8}, // Techno
 {basic:3,open:12,drop:1,shell:1,rootless:2,sparse:5,color:8}, // Ballad Ambient
 {basic:5,open:5,drop:5,shell:5,rootless:5,sparse:6,color:4}, // Latin Bossa
 {basic:8,open:-3,drop:3,shell:5,rootless:0,sparse:9,color:2} // Reggae Ska

,
 {basic:9,open:7,drop:0,shell:-2,rootless:-3,sparse:-3,color:1},
 {basic:9,open:7,drop:0,shell:-2,rootless:-3,sparse:-3,color:1},
 {basic:8,open:5,drop:2,shell:1,rootless:1,sparse:5,color:4},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:6,open:1,drop:2,shell:5,rootless:4,sparse:9,color:7},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:9,open:8,drop:6,shell:1,rootless:-4,sparse:0,color:1},
 {basic:9,open:8,drop:6,shell:1,rootless:-4,sparse:0,color:1},
 {basic:9,open:8,drop:6,shell:1,rootless:-4,sparse:0,color:1},
 {basic:4,open:11,drop:2,shell:1,rootless:5,sparse:8,color:9},
 {basic:4,open:11,drop:2,shell:1,rootless:5,sparse:8,color:9},
 {basic:4,open:11,drop:2,shell:1,rootless:5,sparse:8,color:9},
 {basic:6,open:1,drop:2,shell:5,rootless:4,sparse:9,color:7},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:8,open:5,drop:2,shell:1,rootless:1,sparse:5,color:4},
 {basic:6,open:1,drop:2,shell:5,rootless:4,sparse:9,color:7},
 {basic:6,open:1,drop:2,shell:5,rootless:4,sparse:9,color:7},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:9,open:7,drop:0,shell:-2,rootless:-3,sparse:-3,color:1},
 {basic:2,open:6,drop:8,shell:8,rootless:9,sparse:3,color:9},
 {basic:4,open:11,drop:2,shell:1,rootless:5,sparse:8,color:9}];
function genrePreference(item,genre,inst){
 var w=genreWeights[genre]||genreWeights[0],g=styleGroup(item),style=profile(inst),out=item.out,ns=[];
 for(var p=0;p<4;p++)for(var j=0;j<out[p].length;j++)ns.push(out[p][j]);
 ns.sort(function(a,b){return a-b;});if(!ns.length)return -1e7;
 var span=ns.length>1?ns[ns.length-1]-ns[0]:0,score=w[g]||0;
 // Different keyboard genres reward different, playable two-hand distributions.
 if(style!=='mono'&&style!=='ensemble'&&style!=='guitar'){
  var lh=out[0],rh=out[1];
  if(lh.length&&rh.length){score+=2;
   if((genre===1||genre===2||genre===7)&&ns.length>=5)score+=5;
   if((genre===3||genre===4||genre===6)&&lh.length<=3)score+=3;
   if(genre===11&&span>=20)score+=4;
  }
  if((genre===5||genre===13)&&span>30)score-=6;
  if((genre===5||genre===13)&&ns.length>5)score-=4;
  if(genre===7&&ns.length>=6)score+=4;
  if((genre===9||genre===10)&&span>=19)score+=4;
  if((genre===1||genre===2)&&ns.length>=5)score+=4;
 }
 // For any instrument, prefer meaningful chord coverage; distinguish forced
 // omissions from intentional rootless/shell forms.
 var inf=item.info;
 if(inf){
  for(var m=0;m<inf.constrained.length;m++){
   var d=inf.constrained[m];
   score-=(d===3||d===4||d===10||d===11)?13:(d===0?7:(d===7?2:5));
  }
  if(inf.intentional.length&&genre!==3&&genre!==6&&genre!==7)score-=2;
 }
 return score;
}
function distanceBetween(a,b){
 var na=[],nb=[];for(var i=0;i<4;i++){na=na.concat(a.out[i]);nb=nb.concat(b.out[i]);}
 if(!na.length||!nb.length)return 0;
 var delta=0;for(var j=0;j<na.length;j++){
  var best=128;for(var k=0;k<nb.length;k++)best=Math.min(best,Math.abs(na[j]-nb[k]));
  delta+=best;
 }
 return delta/na.length;
}
function rankCatalogue(items,genre,inst){
 var pool=items.slice(),selected=[],usedGroups={};
 while(pool.length){
  var bestIdx=0,bestValue=-1e100;
  for(var i=0;i<pool.length;i++){
   var item=pool[i],group=styleGroup(item),score=item.score+genrePreference(item,genre,inst);
   if(!usedGroups[group])score+=selected.length?9:3;
   if(selected.length){var closest=1e10;
    for(var k=0;k<selected.length;k++)closest=Math.min(closest,distanceBetween(item,selected[k]));
    score+=Math.min(closest,18)*0.45;
   }
   if(score>bestValue+1e-7||(Math.abs(score-bestValue)<1e-7&&item.variant<pool[bestIdx].variant)){
    bestValue=score;bestIdx=i;
   }
  }
  var chosen=pool.splice(bestIdx,1)[0];usedGroups[styleGroup(chosen)]=1;selected.push(chosen);
 }
 return selected;
}
// v1.33: A cache entry is a complete catalogue snapshot, not a mutable UI model.
// Copies retain performer allocation and physical string/course fingerprints.
function cv133CopyOutput(src){
 var out=src.map(function(part){return part.slice();});
 if(src._fretSignature)out._fretSignature=src._fretSignature;
 return out;
}
// Every catalogue read returns an independent snapshot, including future metadata.
// The array-only fret fingerprint is explicitly restored (JSON drops array properties).
function cv134CopyValue(value){
 if(value===null||typeof value!=="object")return value;
 if(Array.isArray(value)){
  var arr=value.map(cv134CopyValue);
  // Max JS arrays may carry extra candidate metadata. Preserve ALL named
  // properties, not only the fret fingerprint (the latter was a legacy fix).
  Object.keys(value).forEach(function(k){
   if(!/^(0|[1-9][0-9]*)$/.test(k))arr[k]=cv134CopyValue(value[k]);
  });
  return arr;
 }
 var obj={};
 Object.keys(value).forEach(function(k){obj[k]=cv134CopyValue(value[k]);});
 return obj;
}
function cv133CopyCatalogue(src){return cv134CopyValue(src);}
// Catalogue identity is separate from its menu index. Include all generation parameters.
var cvEngineRulesVersion="studio-1";
function cv134Key(root,inst,genre,q,playersN){
 // Category is only a browser filter, never part of the musical identity.
 return JSON.stringify([cvEngineRulesVersion,root,inst,genre,q,playersN,performanceRole,voiceTarget,techniqueMode]);
}
function cv134CandidateId(item){
 return JSON.stringify([cvEngineRulesVersion,item.variant,signature(item.out),item.out._fretSignature||'',item.out._performanceType||'']);
}
var cvCatalogueCache={},cvCatalogueQueue=[],cvCatalogueCapacity=16;
// Cached catalogues are snapshots. Reject incomplete or corrupted entries
// before returning them to the menu and renderer. Empty results are valid.
function cv136ValidCatalogue(cat){
 if(!cat||!Array.isArray(cat.items)||cat.items.length>24)return false;
 var seen={};
 for(var i=0;i<cat.items.length;i++){
  var x=cat.items[i];
  if(!x||typeof x.id!=='string'||!x.id||!Array.isArray(x.out)||x.out.length!==4)return false;
  for(var p=0;p<4;p++){
   if(!Array.isArray(x.out[p]))return false;
   for(var j=0;j<x.out[p].length;j++){
    var n=x.out[p][j];
    if(typeof n!=='number'||!isFinite(n)||Math.floor(n)!==n||n<0||n>127)return false;
   }
  }
  if(seen[x.id])return false;
  seen[x.id]=true;
  if(x.id!==cv134CandidateId(x))return false;
 }
 return true;
}
function makeCatalogue(root,inst,genre,q,playersN){
 var cacheKey=cv134Key(root,inst,genre,q,playersN);
 if(Object.prototype.hasOwnProperty.call(cvCatalogueCache,cacheKey)){
  var saved=cvCatalogueCache[cacheKey];
  if(cv136ValidCatalogue(saved)){
   var ix=cvCatalogueQueue.indexOf(cacheKey);
   if(ix>=0)cvCatalogueQueue.splice(ix,1);
   cvCatalogueQueue.push(cacheKey);
   return cv133CopyCatalogue(saved);
  }
  delete cvCatalogueCache[cacheKey];
  var damaged=cvCatalogueQueue.indexOf(cacheKey);
  if(damaged>=0)cvCatalogueQueue.splice(damaged,1);
 }
 var result=buildCatalogueUncached(root,inst,genre,q,playersN);
 // Generation must not persist a partially built catalogue.
 if(!cv136ValidCatalogue(result))return {items:[],duplicates:0,invalid:24,
  reason:'VALIDATION ERROR: candidate catalogue inconsistent',fail:{}};
 if(cvCatalogueQueue.length>=cvCatalogueCapacity){delete cvCatalogueCache[cvCatalogueQueue.shift()];}
 cvCatalogueCache[cacheKey]=cv133CopyCatalogue(result);cvCatalogueQueue.push(cacheKey);
 return cv133CopyCatalogue(result);
}
function buildCatalogueUncached(root,inst,genre,q,playersN){
 var uniqueList=[],duplicates=0,invalid=0,signs={},fail={generator:0,technique:0,physical:0,display:0,voicing:0};
 var impossible=requestedVoicesFeasible(inst,playersN);
 if(impossible)return {items:[],duplicates:0,invalid:24,reason:"INVALID CONFIGURATION: "+impossible,fail:fail};
 for(var variant=0;variant<24;variant++){
  var result=variant<12?generate(root,inst,genre,q,variant,playersN):expandRegisterVariant(root,inst,genre,q,variant,playersN);
  // Apply each bowed performer's physical technique independently, not just player 1.
  if(isBowed(inst)&&techniqueMode>=2){result=bowEnsembleCandidate(root,inst,q,variant,techniqueMode,playersN);}
  if(result)result=distributeIndependentVoices(result,inst,playersN);
  if(result)result=applyTechnique(result,inst,playersN);
  if(!result){invalid++;fail.generator++;continue;}
  var keyboard=['piano','organ','clav','harpsi','pad'].indexOf(profile(inst))>=0;
  var exactDrop=false,exactShell=false;
  if(keyboard&&techniqueMode===0&&(variant===3||variant===5)){
   var transformed=exactDropVariant(root,inst,q,variant);
   if(transformed&&auditVoicing(transformed,root,inst,q,playersN)&&assess(transformed,root,inst,genre,q,variant,playersN)>-1e8){result=transformed;exactDrop=true;}
  }
  if(keyboard&&techniqueMode===0&&variant===9){
   var shell=shellCandidate(root,inst,q);
   if(shell&&auditVoicing(shell,root,inst,q,playersN)&&assess(shell,root,inst,genre,q,variant,playersN)>-1e8){result=shell;exactShell=true;}
  }
  if(!cvFinalCandidate(result,root,inst,q,playersN)){
   invalid++;
   var visibility=cvCandidateVisibility(result,inst);
   if(!visibility.physical)fail.physical++;
   else if(!visibility.visible)fail.display++;
   else if(checkTechniqueResult(result,inst,playersN))fail.technique++;
   else fail.voicing++;
   continue;
  }
  if(exactDrop&&!exactDropAudit(result,root,inst,q,variant)){invalid++;fail.voicing++;continue;}
  if(exactShell&&!hasThirdAndSeventh(result,root,q)){exactShell=false;}
  // Keep playable Color alternatives; candidateLabel() only claims Rootless
  // when structureInfo() verifies that the root is absent.
  var sign=signature(result);
  // Keep an independently verified fret/course assignment when available.
  // A pitch-only duplicate is NOT proof of the same fingering. When the
  // string assignment was lost in later transformations, do not invent one.
  if(result._fretSignature)sign+='@'+result._fretSignature;
  if(signs[sign]){duplicates++;continue;}
  signs[sign]=1;
  uniqueList.push({variant:variant,out:result,score:assess(result,root,inst,genre,q,variant,playersN)+ensembleBalance(result,root,q,inst,playersN)+intentScore({out:result},root,inst,genre,q,playersN),info:structureInfo(result,root,q,variant,inst),exactDrop:exactDrop,exactShell:exactShell});
 }
 // Candidate IDs survive changes in menu position and include distinct fret assignments.
 uniqueList.forEach(function(item){item.id=cv134CandidateId(item);});
 // Preserve source-variant order for continuity with existing selections.
 // Each item carries its real notes and semantic metadata together.
 // Absence of a found candidate is not proof that the instrument cannot play it.
 var failureReason="";
 if(!uniqueList.length){
  if(fail.display>0)failureReason="DISPLAY LIMIT: searched candidates fall outside visible keys (not necessarily unplayable)";
  else if(fail.physical>0)failureReason="RANGE LIMIT: searched candidates exceed the configured instrument range";
  else if(fail.technique>0)failureReason="TECHNIQUE LIMIT: no matching form found in current search";
  else if(fail.voicing>0)failureReason="VOICING CHECK: no validated candidate in searched forms";
  else failureReason="SEARCH INCOMPLETE: no candidate found in current bounded search";
 }
 return {items:rankCatalogue(uniqueList,genre,inst),duplicates:duplicates,invalid:invalid,reason:failureReason,fail:fail};
}

var voicingLabels=["Basic / Close", "Basic / 1st inversion", "Basic / 2nd inversion", "Open / Spread", "Open / Upper inversion", "Open / Lower inversion", "Color / Rootless", "Color / Alternative", "Color / Alternative", "Sparse / Essential", "Sparse / Upper", "Sparse / Lower", "Register / Low Close", "Register / High Close", "Register / Low Open", "Register / High Open", "Register / Low Color", "Register / High Color", "Register / Low Sparse", "Register / High Sparse", "Register / Low Inversion", "Register / High Inversion", "Register / Low Rootless", "Register / High Rootless"];

var performanceRole=0,voiceTarget=0,techniqueMode=0;
var roleNames=['Auto','Solo','Comping','Ensemble','Upper Harmony','Bass Support'];
var techniqueChoices={
 keyboard:['Auto','Left only','Right only','Both hands'],
 mallet:['Auto','2 mallets','4 mallets'],
 fret:['Auto','Compact','Full strum'],
 bow:['Auto','Single note','Double stop','Broken / rolled chord'],
 single:['Auto','Single note'],
 other:['Auto']};

// Bowed string instrument profiles (concert pitch, MIDI note numbers).
// Strings low-to-high; stopped notes are approximate and conservative.
var bowStrings={16:[55,62,69,76],17:[48,55,62,69],18:[36,43,50,57],19:[28,33,40,45]};
function isBowed(inst){return Object.prototype.hasOwnProperty.call(bowStrings,inst);}
function bowCandidate(root,inst,q,variant,mode){
 var open=bowStrings[inst],degrees=quality[q],lo=Math.max(24,bounds[inst][0]),hi=Math.min(107,bounds[inst][1]);
 var registerOffsets=[0,-3,3,0,6,-6,2,5,-5,-8,8,0];
 var shift=variant<12?registerOffsets[variant]:registerShifts[variant-12];
 var target=clamp((lo+hi)/2+shift,lo,hi);
 var expectedBass=mod(root+degrees[(variant===1||variant===2)?variant%degrees.length:0],12);
 var maxNotes=mode===2?2:mode===3?4:1, choices=[];
 // Each note belongs to one physical string, with conservative stopped positions.
 for(var string=0;string<4;string++){
  var positions=[];
  for(var pitch=Math.max(open[string],lo);pitch<=Math.min(hi,open[string]+19);pitch++){
   for(var d=0;d<degrees.length;d++)if(mod(pitch-root,12)===mod(degrees[d],12)){
    positions.push({pitch:pitch,string:string,finger:pitch-open[string]});break;
   }
  }
  choices.push(positions);
 }
 var best=null,bestScore=-1e20;
 function consider(a){
  if(a.length<maxNotes)return;
  var pitchUsed={};for(var u=0;u<a.length;u++){if(pitchUsed[a[u].pitch])return;pitchUsed[a[u].pitch]=1;}
  var tones={},n=a.map(function(x){return x.pitch;}).sort(function(x,y){return x-y;});
  for(var k=0;k<a.length;k++)tones[mod(a[k].pitch-root,12)]=1;
  var diversity=Object.keys(tones).length,spread=n[n.length-1]-n[0],span=0;
  for(var j=0;j<a.length;j++)span=Math.max(span,a[j].finger);
  var center=(n[0]+n[n.length-1])/2;
  var score=diversity*30-Math.abs(center-target)*.65-spread*.3-span*.4
    +(mod(n[0],12)===expectedBass?4:0);
  if(mode===2){
   if(a[1].string!==a[0].string+1)return;
   if(Math.abs(a[0].finger-a[1].finger)>7)return;
  }
  if(mode===3){
   // Broken / rolled chord: these notes are sequential, NOT four sustained tones.
   // Keep to a short section of the instrument's strings.
   var highest=a[a.length-1].string,lowest=a[0].string;
   if(highest-lowest>3)return;
  }
  if(score>bestScore){bestScore=score;best=n;}
 }
 function walk(string,selected){
  if(selected.length===maxNotes){consider(selected);return;}
  if(string===4||selected.length+4-string<maxNotes)return;
  walk(string+1,selected);
  for(var k=0;k<choices[string].length;k++){
   selected.push(choices[string][k]);walk(string+1,selected);selected.pop();
  }
 }
 // Bounded candidate search to keep UI responsive (favor near-middle positions).
 for(var x=0;x<4;x++)choices[x].sort(function(a,b){return Math.abs(a.pitch-target)-Math.abs(b.pitch-target);});
 for(var x=0;x<4;x++)choices[x]=choices[x].slice(0,8);
 walk(0,[]);
 return best?[best,[],[],[]]:null;
}
// Each performer independently receives a two-string grip or a sequential rolled figure.
// Results remain one display group per performer; do not count rolled notes as simultaneous voices.
function bowEnsembleCandidate(root,inst,q,variant,mode,playersN){
 var count=clamp(playersN||1,1,4),out=[[],[],[],[]],seen={},any=false;
 for(var player=0;player<count;player++){
  var attempts=[];
  for(var attempt=0;attempt<4;attempt++){
   var candidate=bowCandidate(root,inst,q,(variant+player*3+attempt*5)%24,mode);
   if(!candidate||!candidate[0]||!candidate[0].length)continue;
   var notes=candidate[0].slice().sort(function(a,b){return a-b;});
   var signature=notes.join(',');
   var reused=seen[signature]?1:0;
   var avg=notes.reduce(function(a,b){return a+b;},0)/notes.length;
   var target=(bounds[inst][0]+bounds[inst][1])/2+(player-(count-1)/2)*7;
   attempts.push({notes:notes,key:signature,score:Math.abs(avg-target)+reused*40});
  }
  if(!attempts.length)return null;
  attempts.sort(function(a,b){return a.score-b.score;});
  out[player]=attempts[0].notes;seen[attempts[0].key]=1;any=true;
 }
 return any?out:null;
}
function techniqueGroup(inst){if(isBowed(inst))return 'bow';var t=profile(inst);if(t==='mallet')return 'mallet';if(t==='guitar')return 'fret';
 if(t==='mono'||t==='ensemble')return 'single';if(['piano','organ','clav','harpsi','pad'].indexOf(t)>=0)return 'keyboard';return 'other';}
function applicableTech(inst){return techniqueChoices[techniqueGroup(inst)];}

function distributeIndependentVoices(result,inst,players){
 var kind=profile(inst);if((isBowed(inst)&&techniqueMode>=2)||voiceTarget===0||players<=1||(kind!=='mono'&&kind!=='ensemble'))return result;
 var uniqueNotes=[];for(var p=0;p<4;p++)for(var i=0;i<result[p].length;i++)if(uniqueNotes.indexOf(result[p][i])<0)uniqueNotes.push(result[p][i]);
 uniqueNotes.sort(function(a,b){return a-b;});
 if(!uniqueNotes.length)return result;
 var distinct=Math.min(players,voiceTarget,uniqueNotes.length),out=[[],[],[],[]],pool=[];
 // Choose spaced pitches where possible, retaining a stable ordering.
 for(var i=0;i<distinct;i++)pool.push(uniqueNotes[Math.min(uniqueNotes.length-1,Math.floor(i*uniqueNotes.length/distinct))]);
 for(var i=0;i<players;i++)out[i]=[pool[i%pool.length]];
 return out;
}


// v1.14: constraint engine - no ranking bonus can make a physically invalid option valid.

function maxTechniqueNotes(inst,players){
 var group=techniqueGroup(inst), opts=applicableTech(inst),tech=opts[techniqueMode]||'Auto';
 if(group==='bow')return players*(tech==='Double stop'?2:tech==='Broken / rolled chord'?4:1); // rolled = sequential note slots, not simultaneous sustained voices
 if(group==='single')return players;
 if(group==='mallet')return players*(tech==='2 mallets'?2:tech==='4 mallets'?4:malletCount(inst));
 if(group==='fret')return players*(tech==='Compact'?4:6);
 return players*10;
}
function requestedVoicesFeasible(inst,players){
 if(!voiceTarget)return '';
 var group=techniqueGroup(inst),cap=maxTechniqueNotes(inst,players);
 if(voiceTarget>cap)return 'Requested voices exceed simultaneous technique capacity';
 if((group==='single'||group==='bow')&&voiceTarget>players)return 'More independent simultaneous voices than performers';
 return '';
}
function checkTechniqueResult(out,inst,players){
 var g=techniqueGroup(inst),tech=applicableTech(inst)[techniqueMode]||'Auto';
 var total=0,uniq={};
 for(var i=0;i<4;i++)for(var j=0;j<out[i].length;j++){total++;uniq[out[i][j]]=1;}
 if(total>maxTechniqueNotes(inst,players))return 'Technique note limit';
 if(g==='keyboard'&&players===1){
  if(tech==='Left only'&&(out[1].length||out[2].length||out[3].length))return 'Right hand must be empty';
  if(tech==='Right only'&&(out[0].length||out[2].length||out[3].length))return 'Left hand must be empty';
 }
 if(g==='mallet'&&players>1){var limit=(tech==='2 mallets'?2:tech==='4 mallets'?4:malletCount(inst));for(var mp=0;mp<Math.min(players,4);mp++)if(out[mp].length>limit)return 'Mallet limit per performer';
  // A performer cannot play beyond the selected mallet capacity, even if parts share a pitch.
 }
 if(g==='mallet'&&players===1){var per=(tech==='2 mallets'?1:tech==='4 mallets'?2:Math.max(1,Math.ceil(malletCount(inst)/2)));
  if(out[0].length>per||out[1].length>per)return 'Mallets per hand exceeded';
  if(per===2){for(var hand=0;hand<2;hand++){var group=out[hand];if(group.length===2&&Math.abs(group[0]-group[1])>19)return 'Two-mallet grip exceeds practical hand interval';}}}
 if(g==='fret'){
  var pr=pluckedProfiles[inst];
  for(var p=0;p<Math.min(players,4);p++){
   if(out[p].length>(tech==='Compact'?4:(pr?pr.open.length:6)))return 'String/course limit exceeded';
  }
 }
 if(voiceTarget>0){
  // A voice is an independent assigned performance line: same-pitch unison
  // and octave doubling do not collapse the performer/line count.
  var lines=0;
  if(g==='single'||g==='bow'){for(var lp=0;lp<Math.min(players,4);lp++)if(out[lp].length)lines++;}
  else if(g==='keyboard'&&players===1){lines=total;}
  else if(g==='mallet'&&players===1){lines=total;}
  else {lines=total;}
  if(lines<voiceTarget)return 'Fewer independent assigned lines than requested';
 }
 return '';
}
function applyTechnique(out,inst,players){
 var g=techniqueGroup(inst), t=applicableTech(inst)[techniqueMode]||'Auto';
 if(!out)return null;
 var a=out.map(function(x){return x.slice();});
 if(g==='keyboard'&&players===1){
  if(t==='Left only'){a[0]=a[0].concat(a[1]);a[1]=[];}
  if(t==='Right only'){a[1]=a[0].concat(a[1]);a[0]=[];}
  if(t==='Left only'||t==='Right only'){
   var idx=t==='Left only'?0:1;
   a[idx]=a[idx].filter(function(x,i,z){return z.indexOf(x)===i;}).sort(function(x,y){return x-y;});
   // Do not silently omit chord tones simply to satisfy single-hand technique.
   if(a[idx].length>5||(a[idx].length>1&&a[idx][a[idx].length-1]-a[idx][0]>12))return null;
  }
 }
 if(g==='mallet'&&players===1&&t!=='Auto'){
  var per=t==='2 mallets'?1:2;
  var notes=a[0].concat(a[1]);notes=notes.filter(function(x,i,z){return z.indexOf(x)===i;}).sort(function(x,y){return x-y;});
  if(notes.length>per*2)return null;
  a=[notes.slice(0,per),notes.slice(per),[],[]];
 }
 if(g==='fret'&&t==='Compact'){
  if(players===1&&a.flat().length>4)return null;
  for(var j=0;j<players;j++)if(a[j].length>4)return null;
 }
 // Do not convert a valid compact grip into a fictitious full-strum by adding notes.
 // Full strum is only a ranking preference; actual sounding string count is reported.
 return a;
}

function intentScore(item,root,inst,genre,q,players){
 var a=item.out,pcs={},all=[];for(var k=0;k<4;k++)for(var j=0;j<a[k].length;j++){
 var n=a[k][j];pcs[mod(n-root,12)]=1;all.push(n);}
 var distinct=Object.keys(pcs).length,lo=all.length?Math.min.apply(null,all):60;
 var score=0;
 if(performanceRole===1)score+=(pcs[0]?12:-12)+distinct*2;
 if(performanceRole===2)score+=(pcs[0]?-5:8)+((pcs[3]||pcs[4])?5:0);
 if(performanceRole===3)score+=distinct*4;
 if(performanceRole===4)score+=lo>=55?12:-Math.max(0,55-lo);
 if(performanceRole===5)score+=pcs[0]?9:-5,score+=lo<55?5:0;
 if(voiceTarget>0){var lineCount=(techniqueGroup(inst)==='single'?a.filter(function(x){return x.length>0;}).length:all.length);score-=Math.abs(lineCount-voiceTarget)*12;}
 if(techniqueMode>0){
  var g=techniqueGroup(inst);
  if(g==='fret')score+=techniqueMode===2?all.length*5:-all.length*3;
  if(g==='mallet')score-=Math.max(0,all.length-(techniqueMode===1?2:4)*players)*50;
  if(g==='keyboard'&&players===1){
   if(techniqueMode===1)score-=a[1].length*20;
   if(techniqueMode===2)score-=a[0].length*20;
  }
 }
 return score;
}

function displayKind(inst,people){
 var t=profile(inst);
 if(t==='piano'||t==='organ'||t==='clav'||t==='harpsi'||t==='pad')return people===1?'hands':people===2?'fourhands':'players';
 if(t==='mallet'&&people===1)return malletCount(inst)===1?'single':'mallets';
 if(t==='mono'||t==='ensemble'||t==='mallet')return 'players';
 return people>1?'players':'single';
}
function displayCount(inst,people){var k=displayKind(inst,people);return k==='hands'||k==='mallets'?2:k==='fourhands'?4:k==='players'?Math.max(1,Math.min(4,people)):1;}
// Concert pitch always owns MIDI and piano-key positions. Written pitch is a display-only transposition.
// Indexes follow the unchanged 58-name instrument menu (not the GM category indexes).
// Concert-to-written intervals, in semitones. These names MUST follow the actual instrument menu.
// Positive values mean the written note is higher than the sounding MIDI note.
// For ensemble/synthetic instruments and instruments without a single established
// notation convention, use concert pitch rather than inventing a transposition.
var instrumentWrittenSemitones={
 'Guitar / Acoustic Layers':12,'Guitar / Clean Layers':12,'Guitar / Distorted Layers':12,
 'Double Bass':12,'Trumpet':2,'French Horn':7,
 'Soprano Sax':2,'Alto Sax':9,'Tenor Sax':14,'Baritone Sax':21,
 'Clarinet':2,'Nylon Guitar':12,'Steel String Guitar':12,
 'Jazz Electric Guitar':12,'12-string Guitar':12,'Glockenspiel':-24,
 'Piccolo':-12,'English Horn':7,'Xylophone':-12
};
// A single authoritative index-to-name map avoids silent mistakes when categories
// filter the menu or additional instruments are introduced.
var writtenInstrumentNames=catalogue.instruments;
var writtenOffsets={};
for(var wi=0;wi<writtenInstrumentNames.length;wi++){
 var wname=writtenInstrumentNames[wi];
 if(Object.prototype.hasOwnProperty.call(instrumentWrittenSemitones,wname))
  writtenOffsets[wi]=instrumentWrittenSemitones[wname];
}
function writtenOffset(inst){return Object.prototype.hasOwnProperty.call(writtenOffsets,inst)?writtenOffsets[inst]:0;}
var pitchNamesSharp=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
var pitchNamesFlat=['C','Db','D','Eb','E','F','Gb','G','Ab','A','Bb','B'];
var flatKeyNames={1:1,3:1,5:1,6:1,8:1,10:1};
function formatPitch(midi,offset){
 var n=Math.round(midi)+offset, pc=((n%12)+12)%12;
 var names=flatKeyNames[((currentSelection[0]||0)%12+12)%12]?pitchNamesFlat:pitchNamesSharp;
 return names[pc]+(Math.floor(n/12)-1);
}
var rootSpellings=['C','Db','D','Eb','E','F','Gb','G','Ab','A','Bb','B'];
var letterNames=['C','D','E','F','G','A','B'];
var letterPC=[0,2,4,5,7,9,11];
var chordSpellLabels=catalogue.chords;
// Spell chord tones by harmonic degree, independently from MIDI pitch-class display.
// Ambiguous collections (clusters/quartal) retain chromatic names rather than a false analysis.
// Harmonic pitch spelling is a presentation concern. MIDI remains concert pitch.
// Chord-specific harmonic intervals supersede enharmonic pitch-class guesses.
// This makes diminished sevenths (Bbb in Cdim7), altered ninths and fifths explicit.
// Chord spellings use harmonic degrees, not merely pitch-class names.
// MIDI and keyboard highlights always remain in concert pitch.
// Spell chord tones from their musical interval labels rather than a global sharp/flat table.
// This layer changes presentation ONLY. Sounding MIDI notes and keyboard colors stay untouched.
function degreeForTone(interval,label){
 var pc=((interval%12)+12)%12;
 if(pc===0)return 0;
 if(pc===1)return 1; // b2 or b9
 if(pc===2)return 1;
 if(pc===3)return /#9/.test(label)?1:2;
 if(pc===4)return 2;
 if(pc===5)return 3;
 if(pc===6)return /#11|add#11/.test(label)?3:4;
 if(pc===7)return 4;
 if(pc===8)return /b13/.test(label)?5:4;
 if(pc===9)return /Diminished 7/.test(label)?6:5;
 if(pc===10||pc===11)return 6;
 return null;
}
// A chord interval may carry a compound degree. A #9 is NOT a minor third,
// and a diminished seventh is NOT a major sixth even when they share a key.
function spellToneDegree(q,interval){
 var label=chordSpellLabels[q]||'';
 if(/Quartal|Quintal|Cluster|7alt/.test(label))return null;
 var semitone=((interval%12)+12)%12;
 if(/Diminished 7/.test(label)&&semitone===9)return 6;
 if(/#9/.test(label)&&semitone===3)return 1;
 if(/b9/.test(label)&&semitone===1)return 1;
 if(/#11/.test(label)&&semitone===6)return 3;
 if(/b13/.test(label)&&semitone===8)return 5;
 return degreeForTone(interval,label);
}

function spellChordPitch(midi){
 var root=((currentSelection[0]||0)%12+12)%12;
 var qi=Math.max(0,Math.min(chordSpellLabels.length-1,currentSelection[3]||0));
 var label=chordSpellLabels[qi]||'';
 // Non-tertian or ambiguous chords need a dedicated analytical context.
 if(/Quartal|Quintal|Cluster|7alt/.test(label))return null;
 var rootStr=rootSpellings[root],li=letterNames.indexOf(rootStr.charAt(0));
 if(li<0)return null;
 var rootAlter=rootStr.length>1?(rootStr.charAt(1)==='b'?-1:1):0;
 var rootPc=(letterPC[li]+rootAlter+12)%12;
 var diff=((Math.round(midi)-rootPc)%12+12)%12;
 var tones=quality[qi]||[],matching=[];
 for(var t=0;t<tones.length;t++)if(((tones[t]%12)+12)%12===diff)matching.push(tones[t]);
 if(!matching.length)return null;
 // An ambiguous pitch may be a chordal minor third or an altered ninth.
 // Explicit altered tones take priority only when the chord label demands it.
 var interval=matching[0];
 if(/#9/.test(label)&&diff===3)interval=15;
 if(/b13/.test(label)&&diff===8)interval=20;
 var degree=spellToneDegree(qi,interval);if(degree===null)return null;
 var idx=(li+degree)%7,natural=letterPC[idx],target=((Math.round(midi)%12)+12)%12;
 var alter=((target-natural+18)%12)-6;
 if(Math.abs(alter)>2)return null;
 var baseOct=Math.floor(Math.round(midi)/12)-1,spelledOct=null;
 for(var shift=-2;shift<=2;shift++){
  var o=baseOct+shift;
  if(12*(o+1)+natural+alter===Math.round(midi)){spelledOct=o;break;}
 }
 if(spelledOct===null)return null;
 var sign=alter===-2?'bb':alter===-1?'b':alter===1?'#':alter===2?'x':'';
 return letterNames[idx]+sign+spelledOct;
}

function noteFull(midi){var v=spellChordPitch(Math.round(midi));return v===null?formatPitch(midi,0):v;}
function rangeBounds(inst){
 if(inst===0)return {lo:21,hi:108};
 var lo=-1,hi=-1;
 for(var pitch=24;pitch<=107;pitch++)if(cvPlayableNote(inst,pitch)){if(lo<0)lo=pitch;hi=pitch;}
 return {lo:lo,hi:hi};
}
function practicalBounds(inst){
 var b=rangeBounds(inst);if(b.lo<0)return b;
 var width=b.hi-b.lo;
 // Approximate center derived from the display mask; not a verified physical or MIDI instrument limit.
 // Wide universal or synth ranges are left unpartitioned rather than making up physical limits.
 if(width>65||width<18)return b;
 var pad=Math.min(9,Math.max(3,Math.round(width*.14))); // estimated central register; not certified playability
 return {lo:b.lo+pad,hi:b.hi-pad};
}

var quality=[[0,4,7],[0,3,7],[0,4,7,10],[0,4,7,11],[0,3,7,10],[0,3,7,11],[0,3,6],[0,3,6,10],[0,3,6,9],[0,4,8],[0,2,7],[0,5,7],[0,4,7,9],[0,3,7,9],[0,4,7,14],[0,4,7,10,14],[0,4,7,11,14],[0,3,7,10,14],[0,4,7,10,14,17],[0,4,7,10,14,21],[0,5,7,10],[0,4,7,10,13],[0,4,7,10,15],[0,4,7,10,18],[0,4,7,10,20],[0,7],[0,4,7,17],[0,3,7,14],[0,3,7,17],[0,4,7,18],[0,4,7,9,14],[0,3,7,9,14],[0,4,8,11],[0,4,6,11],[0,4,8,10],[0,4,6,10],[0,2,7,10],[0,5,7,10,14],[0,5,7,11],[0,4,7,10,13,20],[0,4,7,10,15,20],[0,4,7,10,13,18],[0,4,7,10,15,18],[0,4,8,10,13],[0,4,8,10,15],[0,4,6,10,13],[0,4,6,10,15],[0,4,8,10,13,15],[0,4,8,10,15],[0,4,7,11,14,21],[0,3,7,10,14,17],[0,3,7,10,14,21],[0,4,7,11,18],[0,4,7,11,14,18],[0,4,7,11,14,18,21],[0,4,7,10,14,18],[0,4,7,10,14,18,21],[0,4,7,10,13,21],[0,4,7,10,15,21],[0,3,6,10,14],[0,3,6,14],[0,3,6,9,14],[0,4,8,11],[0,4,8,10],[0,3,7,11,14],[0,3,7,11,14,17],[0,3,7,11,14,21],[0,5,7,10,13],[0,5,7,10,14,21],[0,2,4,7],[0,2,3,7],[0,7,14],[0,7,17],[0,5,10],[0,5,10,15],[0,7,14],[0,2,4,7],[0,4,7,9,11],[0,3,7,10,17]];
// Pure validation helper for offline audits; not run during device loading.
function auditChordDefinitions(){
 var defects=[];
 if(quality.length!==chordSpellLabels.length)defects.push('quality/label count mismatch');
 if(quality.length!==79)defects.push('unexpected chord count');
 for(var q=0;q<Math.min(quality.length,chordSpellLabels.length);q++){
  var tones=quality[q];if(!tones||!tones.length){defects.push('empty '+q);continue;}
  var pcSeen={};
  for(var k=0;k<tones.length;k++){
   if(!Number.isInteger(tones[k])||tones[k]<0||tones[k]>36)defects.push('invalid interval '+q);
   var pc=mod(tones[k],12);if(pcSeen[pc])defects.push('duplicate pitch class '+q);pcSeen[pc]=true;
  }
 }
 return defects;
}

var bounds=[[21,108],[21,104],[25,100],[33,93],[26,86],[33,93],[33,93],[37,85],[37,85],[37,85],[33,100],[52,100],[37,85],[40,85],[21,104],[21,104],[52,100],[45,85],[33,73],[25,64],[51,81],[37,74],[38,74],[25,62],[53,85],[46,77],[41,72],[33,65],[57,93],[55,86],[47,91],[31,69],[33,91],[28,100],[60,96],[72,107],[53,89],[48,96],[48,89],[48,88],[40,88],[40,88],[40,88],[40,88],[50,88],[55,95],[24,103],[43,95],[36,100],[36,104],[48,88],[60,96],[74,107],[52,88],[60,93],[48,91],[60,105],[48,88]];

function clamp(a,l,h){return Math.max(l,Math.min(h,a));}
function mod(a,b){return ((a%b)+b)%b;}
function copy(a){return a.slice();}
function unique(a){var b=[];for(var i=0;i<a.length;i++)if(b.indexOf(a[i])<0)b.push(a[i]);return b.sort(function(x,y){return x-y;});}

function profile(i){return expandedInstrumentProfiles[i]||'piano';}
function family(g){var s=expandedGenreFamilies[g]||'basic';return {rock:s==='rock',jazz:s==='jazz',funk:s==='funk',classical:s==='classical',ambient:s==='ambient'};}
function tonePriority(deg,degrees){if(deg==0)return 30;var a=degrees[deg];if(a===3||a===4||a===5)return 85;if(a===10||a===11)return 80;if(a>=13)return 67;if(a==6||a==7||a==8)return 32;return 42;}
// A pitch is valid only when equal to a genuine chord-tone pitch class.
function candidate(root,degree,lo,hi,target,used,lowRegister){var n0=mod(root+degree,12),best=-1,bestCost=1e9;
 for(var n=lo;n<=hi;n++){if(mod(n,12)!==n0||used.indexOf(n)>=0)continue;
  var cost=Math.abs(n-target);if(lowRegister&&n<48&&(degree==3||degree==4||degree==5||degree>=13))cost+=(48-n)*2.5;
  if(cost<bestCost){bestCost=cost;best=n;}}
 return {note:best,cost:bestCost};}
function choose(root,degrees,lo,hi,target,used,preferred,lowRegister,strict){var best=-1,bestCost=1e9;
 for(var d=0;d<degrees.length;d++){
  if(strict&&preferred>=0&&d!=preferred)continue;
  var r=candidate(root,degrees[d],lo,hi,target,used,lowRegister);
  if(r.note<0)continue;
  var cost=r.cost+(preferred>=0&&d!=preferred?16:0);
  if(cost<bestCost){bestCost=cost;best=r.note;}}
 return best;}
function put(root,degrees,lo,hi,target,used,preferred,lowRegister){var n=choose(root,degrees,lo,hi,target,used,preferred,lowRegister,true);
 if(n<0||Math.abs(n-target)>15)n=choose(root,degrees,lo,hi,target,used,preferred,lowRegister,false);
 if(n>=0)used.push(n);return n;}
function orderDegrees(degrees,mode,rootless){var ids=[];for(var i=0;i<degrees.length;i++)ids.push(i);
 // Preserve the chord's identity: 3rd/7th and specified alterations are prioritized over the 5th.
 var omitted=rootless&&degrees.length>=4?0:-1;
 ids.sort(function(a,b){var aa=(a===omitted?-1000:tonePriority(a,degrees)),bb=(b===omitted?-1000:tonePriority(b,degrees));return bb-aa||a-b;});
 if(mode===9)ids=ids.slice(0,Math.min(3,ids.length));return ids;}
function spread(sorted,mode){var a=copy(sorted).sort(function(x,y){return x-y;});if(a.length<3)return a;
 // True octave-drop transformations; validate and retry against instrument range elsewhere.
 if(mode===3||mode===4){a[a.length-2]-=12;} // drop-2
 if(mode===5){a[a.length-3]-=12;} // drop-3
 return a.sort(function(x,y){return x-y;});}
// Evaluate all octave-equivalent assignments for up to eight notes; no precomputed presets.
function rebalanceHands(left,right,lo,hi,style,genre){
 var src=unique(left.concat(right));if(!src.length)return [[],[]];
 var naturalLow=left.length?left.reduce(function(a,b){return a+b;},0)/left.length:48;
 var naturalHigh=right.length?right.reduce(function(a,b){return a+b;},0)/right.length:65;
 var handSpan=(style==='organ'?12:style==='harpsi'?12:12);
 // Candidate octave shifts permitted, but never outside actual instrument range.
 var options=[];for(var i=0;i<src.length;i++){var row=[];for(var shift=-12;shift<=12;shift+=12){var n=src[i]+shift;
 if(n>=lo&&n<=hi&&row.indexOf(n)<0)row.push(n);}options.push(row);}
 var best=null,bestScore=1e12,limit=200000,steps=0;
 function inspect(a,b){if(!a.length&&!b.length)return;
  var aa=unique(a),bb=unique(b);if(aa.length!==a.length||bb.length!==b.length)return;
  if(aa.length>5||bb.length>5)return;
  if(aa.length>1&&aa[aa.length-1]-aa[0]>handSpan)return;
  if(bb.length>1&&bb[bb.length-1]-bb[0]>handSpan)return;
  var used=aa.concat(bb);if(unique(used).length!==used.length)return;
  var cost=0;for(var j=0;j<aa.length;j++)cost+=Math.abs(aa[j]-naturalLow)*.42;
  for(var k=0;k<bb.length;k++)cost+=Math.abs(bb[k]-naturalHigh)*.42;
  // Prefer two hands for chords whose extent exceeds one hand and avoid hand crossing.
  if(aa.length&&bb.length&&aa[aa.length-1]>bb[0])cost+=26;
  if(!aa.length&&src.length>3&&style!=='clav')cost+=30;
  if(!bb.length&&src.length>2)cost+=30;
  if(cost<bestScore){bestScore=cost;best=[aa,bb];}
 }
 function search(i,a,b){
  if(++steps>limit)return;
  if(a.length>5||b.length>5)return;
  if(a.length>1&&Math.max.apply(null,a)-Math.min.apply(null,a)>handSpan)return;
  if(b.length>1&&Math.max.apply(null,b)-Math.min.apply(null,b)>handSpan)return;
  if(i===options.length){inspect(a,b);return;}
  var row=options[i];for(var j=0;j<row.length;j++){var n=row[j];
   if(a.indexOf(n)<0&&b.indexOf(n)<0){a.push(n);search(i+1,a,b);a.pop();b.push(n);search(i+1,a,b);b.pop();}}
 }
 search(0,[],[]);
 if(best)return best;
 // Never present an unreachable hand span. Graceful fallback retains the largest feasible subset.
 var pool=src.slice(),fallback=[[],[]];for(var t=0;t<pool.length;t++){
  var v=pool[t],part=(fallback[0].length<2?0:1),a=fallback[part];
  if(a.length&&Math.abs(v-a[0])>handSpan)part=1-part;
  a=fallback[part];if(!a.length||(Math.max(v,a[a.length-1])-Math.min(v,a[0])<=handSpan))a.push(v);
 }
 return [unique(fallback[0]),unique(fallback[1])];
}
// Standard EADGBE tuning; one sounding note per string, no impossible two-note string.
// This is a fretboard feasibility approximation, not a full ergonomic fingering solver.
// Independent physical models: sounding notes per course, never one note per wire.
// 12-string guitar and mandolin have paired courses, not 12/8 fretting positions.
var pluckedProfiles={
 7:{name:'Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 8:{name:'Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 9:{name:'Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 40:{name:'Nylon Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 41:{name:'Steel Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 42:{name:'Jazz Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
 43:{name:'12-string Guitar',open:[40,45,50,55,59,64],maxFret:17,maxSpan:4},
  // Open-G banjo: lower-pitched short fifth string is reentrant G4 (67) and fixed at fret 0 here.
 44:{name:'5-string Banjo',open:[50,55,59,62,67],maxFret:17,maxSpan:4,shortString:4},
  // The four paired courses are G3 D4 A4 E5.
 45:{name:'Mandolin',open:[55,62,69,76],maxFret:17,maxSpan:5},
  // High-G reentrant tuning G4 C4 E4 A4, string order kept physical.
 54:{name:'Ukulele high-G',open:[67,60,64,69],maxFret:15,maxSpan:4},
  // Sitar is not a Western six-course chord instrument: two melody strings with optional fixed drones.
 55:{name:'Sitar melodic/drone reference',open:[48,55],maxFret:18,maxSpan:5,sitar:true}
};
function pluckedTarget(variant,genre,profile){
 var f=family(genre),sparse=variant>=9&&variant<12;
 if(profile.sitar)return 1;
 var max=profile.open.length-(profile.shortString!==undefined?1:0);
 if(sparse)return Math.min(max,2+(variant===10?1:0));
 if(variant===3||variant===4||variant===5||variant===7)return Math.min(max,4);
 if(f.funk||f.jazz)return Math.min(max,4);
 if(f.rock&&max>=6)return variant===8?6:5;
 if(profile.name==='5-string Banjo')return 3;
 if(profile.name==='Mandolin')return 3;
 return variant===8?max:Math.min(max,5);
}
// A bounded beam search tracks muted strings, open strings and fretted notes.
// Hard constraints: one sounding pitch per course, common 4/5-fret window,
// no more than four independent fretting positions after a potential straight barre.
function pluckedGrip(root,degrees,variant,lo,hi,inst,genre){
 var pr=pluckedProfiles[inst]||pluckedProfiles[7],pcs=[];
 for(var d=0;d<degrees.length;d++){var pc=mod(root+degrees[d],12);if(pcs.indexOf(pc)<0)pcs.push(pc);}
 var goal=pluckedTarget(variant,genre,pr),best=null,bestCost=1e15;
 for(var base=0;base<=Math.min(10,pr.maxFret);base+=2){
  var choices=[];
  for(var s=0;s<pr.open.length;s++){
   var one=[{n:-1,f:-1,s:s}],isShort=s===pr.shortString;
   for(var f=0;f<=pr.maxFret;f++){
    if(isShort&&f!==0)continue;
    if(f!==0&&(f<base||f>base+pr.maxSpan))continue;
    var note=pr.open[s]+f;
    if(note<lo||note>hi||pcs.indexOf(mod(note,12))<0)continue;
    one.push({n:note,f:f,s:s});
   }
   choices.push(one);
  }
  var states=[{p:[],mask:0,cnt:0,cost:0}];
  for(var si=0;si<choices.length;si++){
   var next=[];
   for(var st=0;st<states.length;st++)for(var ci=0;ci<choices[si].length;ci++){
    var opt=choices[si][ci],v=states[st],cnt=v.cnt+(opt.n>=0?1:0);
    if(cnt>6)continue;
    var p=v.p.concat([opt]),mask=v.mask;
    if(opt.n>=0)mask|=1<<pcs.indexOf(mod(opt.n,12));
    next.push({p:p,mask:mask,cnt:cnt,cost:v.cost+(opt.f>0?0.4:0)});
   }
   // Retain diverse counts and coverage to avoid the historical four-note bias.
   next.sort(function(a,b){return (bitCount(b.mask)*24-Math.abs(b.cnt-goal)*8-b.cost)-(bitCount(a.mask)*24-Math.abs(a.cnt-goal)*8-a.cost);});
   var keep={},reduced=[];
   for(var ni=0;ni<next.length;ni++){
    var v=next[ni],key=v.cnt+':'+v.mask;
    keep[key]=(keep[key]||0)+1;
    if(keep[key]<=9)reduced.push(v);
    if(reduced.length>=100)break;
   }
   states=reduced;
  }
  for(var k=0;k<states.length;k++){
   var state=states[k];if(state.cnt<(pr.sitar?1:2))continue;
   var active=state.p.filter(function(x){return x.f>=0;});
   var fretted=active.filter(function(x){return x.f>0;}),fingers={},positive=[];
   for(var x=0;x<fretted.length;x++){
    var fret=fretted[x].f;if(positive.indexOf(fret)<0)positive.push(fret);
    fingers[fret]=(fingers[fret]||0)+1;
   }
   if(positive.length>4)continue;
   var minF=positive.length?Math.min.apply(null,positive):0,maxF=positive.length?Math.max.apply(null,positive):0;
   if(maxF-minF>pr.maxSpan)continue;
   // More than one pressed string at the same fret is plausible with a barre,
   // but this is still an ergonomic estimate, not an exact left-hand fingering.
   var covered=bitCount(state.mask),missing=pcs.length-covered;
   var countPenalty=Math.abs(state.cnt-goal)*14;
   var score=missing*120+countPenalty+(maxF-minF)*2+positive.length*2;
   score+=active.filter(function(x){return x.f===0;}).length*-3;
   if(state.cnt===6&&goal===6)score-=12;
   if(variant===6&&active.some(function(x){return mod(x.n-root,12)===0;}))score+=80;
   if(pr.sitar)score+=Math.max(0,state.cnt-1)*35;
   if(score<bestCost){best=active;bestCost=score;}
  }
 }
 if(!best)return [[],[],[],[]];
 var mid=Math.floor(pr.open.length/2),lower=[],upper=[];
 for(var z=0;z<best.length;z++)(best[z].s<mid?lower:upper).push(best[z].n);
 var usedPitches={};lower=lower.filter(function(n){if(usedPitches[n])return false;usedPitches[n]=1;return true;});upper=upper.filter(function(n){if(usedPitches[n])return false;usedPitches[n]=1;return true;});
 var gripOut=[lower,upper,[],[]];
 // Physical order, not pitch sorting: muted courses and fret numbers are
 // meaningful even when two grips produce identical MIDI notes.
 gripOut._fretSignature=best.map(function(x){return x.s+':'+x.f;}).join(',');
 return gripOut;
}
function bitCount(v){var count=0;while(v){count+=v&1;v>>=1;}return count;}
function buildKeys(root,inst,genre,q,variant){var degrees=quality[q],style=profile(inst),rg=bounds[inst],lo=rg[0],hi=rg[1],f=family(genre),rootless=(variant===6),sparse=variant>=9;
 if(rootless&&degrees.length>=4)degrees=degrees.slice(1);
 var lowCount=style==='guitar'||style==='clav'?0:style==='organ'?3:style==='pad'?1:f.jazz?2:f.rock?3:2;
 var highCount=style==='guitar'?4:style==='clav'?3:style==='organ'?4:style==='pad'?4:f.rock?4:f.jazz?4:3;
 if(sparse){lowCount=Math.min(lowCount,1);highCount=Math.min(highCount,variant===9?2:3);}
 if(rootless)lowCount=Math.min(lowCount,2);
 var low=[],high=[],all=[],offset=(variant===8?5:variant===10?7:variant===11?-7:0),prior=orderDegrees(degrees,variant,rootless);
 var bassTarget=style==='pad'?48:style==='organ'?45:style==='piano'?43:52;
 var topTarget=style==='guitar'?56:style==='clav'?63:style==='pad'?63:61;
 // First inversions are enforced by preferred lowest degree, not just shifting a target pitch.
 var bassDegree=variant===1?1:variant===2?2:variant===4?1:variant===5?2:0;
 if(rootless&&degrees.length>=4)bassDegree=degrees.length>3?3:1;
 for(var a=0;a<lowCount;a++){
  var pref=a===0?bassDegree:(rootless?prior[a%prior.length]:(a===1&&f.rock?0:prior[a%prior.length]));
  var v=put(root,degrees,lo,hi,bassTarget+a*6+offset,all,pref,true);if(v>=0)low.push(v);}
 for(var b=0;b<highCount;b++){
  var pref=prior[(b+(rootless?0:1))%prior.length];
  if(f.rock&&b===highCount-1)pref=0;
  var x=put(root,degrees,lo,hi,topTarget+b*5+offset,all,pref,false);if(x>=0)high.push(x);}
 // Apply true drop transformations across the upper voicing while preserving chord pitch classes.
 if((variant===3||variant===4||variant===5)&&high.length>=3){
  var changed=spread(high,variant),taken=copy(low);var ok=true;
  for(var z=0;z<changed.length;z++)if(changed[z]<lo||changed[z]>hi||taken.indexOf(changed[z])>=0){ok=false;break;}else taken.push(changed[z]);
  if(ok)high=changed;
 }
 // Rebalance before dropping notes. On a two-manual keyboard hands may share
 // nearby pitches, but each hand has a finite reachable span.
 var balanced=rebalanceHands(low,high,lo,hi,style,genre);
 low=balanced[0];high=balanced[1];
 // Distorted/clean/acoustic guitar is not a left-hand/right-hand keyboard split.
 // A guitarist frets with one hand while the other plucks: enforce string+fret geometry.
 if(style==='guitar')return pluckedGrip(root,degrees,variant,lo,hi,inst,genre);

 return [unique(low),unique(high),[],[]];}
// Select independent monophonic players by harmonic coverage, not by index cycling.
// Distinct pitches are mandatory; duplicated pitch classes are allowed for extra
// players when a chord has fewer unique tones than performers.
// v4.8: bounded harmonic search for 1-4 independent single-note performers.
// States are generated only for the currently selected chord, not as presets.
function refinedEnsemble(root,inst,genre,q,variant,count){
 var num=clamp(Math.floor(Number(count)||1),1,4),r=bounds[inst],lo=Math.max(r[0],24),hi=Math.min(r[1],107),rangeMask=instrumentRanges[inst]||instrumentRanges[0];
 var degrees=quality[q],f=family(genre),pcs=[],weights={};
 for(var d=0;d<degrees.length;d++){
  var degree=degrees[d],pc=mod(root+degree,12);
  if(pcs.indexOf(pc)<0)pcs.push(pc);
  var w=degree===3||degree===4?26:degree===10||degree===11?25:degree===0?22:degree===7?12:degree>=13?18:19;
  if(f.rock&&degree===0)w+=8;
  if(f.jazz&&(degree===10||degree===11))w+=5;
  weights[pc]=Math.max(weights[pc]||0,w);
 }
 var center=clamp(Math.round((lo+hi)/2),lo,hi),spacing=(variant===3||variant===4||variant===5)?9:(variant>=9?4:6);
 var candidatePitches=[];
 for(var i=0;i<num;i++){
  var target=center+(i-(num-1)/2)*spacing+(variant===10?5:variant===11?-5:0),options=[];
  for(var j=0;j<pcs.length;j++){
   var pitches=[];
   for(var n=lo;n<=hi;n++)if(mod(n,12)===pcs[j]&&rangeMask[n-24])pitches.push(n);
   pitches.sort(function(a,b){return Math.abs(a-target)-Math.abs(b-target)||a-b;});
   for(var z=0;z<Math.min(3,pitches.length);z++)options.push({note:pitches[z],pc:pcs[j],target:target});
  }
  candidatePitches.push(options);
 }
 var states=[{notes:[],used:{},score:0}];
 for(var player=0;player<num;player++){
  var next=[];
  for(var st=0;st<states.length;st++)for(var k=0;k<candidatePitches[player].length;k++){
   var old=states[st],item=candidatePitches[player][k],note=item.note,pc=item.pc;
   if(old.notes.indexOf(note)>=0)continue;
   var prev=old.notes.length?old.notes[old.notes.length-1]:null;
   if(prev!==null&&note<=prev)continue; // preserve voice order
   var gap=prev===null?0:note-prev,distinct=!old.used[pc];
   var value=old.score+(distinct?weights[pc]:-9)-Math.abs(note-item.target)*0.6;
   if(gap){if(gap<3)value-=9;if(gap>16)value-=(gap-16)*1.6;}
   if(variant===6&&pc===mod(root,12)&&pcs.length>num)value-=24;
   var used={};for(var key in old.used)used[key]=1;used[pc]=1;
   next.push({notes:old.notes.concat([note]),used:used,score:value});
  }
  next.sort(function(a,b){return b.score-a.score||a.notes.join(',').localeCompare(b.notes.join(','));});
  states=next.slice(0,40);
  if(!states.length)return null;
 }
 var chosen=states[0].notes,out=[[],[],[],[]];
 for(var t=0;t<num;t++)out[t]=[chosen[t]];
 if(num===1&&profile(inst)==='mono'){out[1]=out[0];out[0]=[];}
 return out;
}
function buildEnsemble(root,inst,genre,q,variant,count){
 var degrees=quality[q],r=bounds[inst],lo=r[0],hi=r[1];
 var n=clamp(count,1,4),out=[[],[],[],[]],notes=[],pcUsed={},familyGenre=family(genre);
 var rootPc=mod(root,12),targetMid=clamp(Math.round((lo+hi)/2),lo,hi);
 var usable=[];
 for(var j=0;j<degrees.length;j++){
  var pc=mod(root+degrees[j],12);
  if(usable.indexOf(pc)<0)usable.push(pc);
 }
 // Start by covering the identity-defining chord tones before duplicating tones.
 var pref=degrees.map(function(d,i){var pc=mod(root+d,12),weight=35;
  if(d===3||d===4||d===5)weight=100;
  else if(d===10||d===11)weight=96;
  else if(d>=13)weight=88;
  else if(d===0)weight=76;
  else if(d===2)weight=77;
  else if(d===6||d===8)weight=75;
  else if(d===7)weight=48;
  if(familyGenre.rock&&d===0)weight+=18;
  if(familyGenre.jazz&&(d===10||d===11))weight+=9;
  return {pc:pc,d:d,weight:weight,index:i};
 });
 pref.sort(function(a,b){return b.weight-a.weight||a.index-b.index;});
 var pcChosen=[];
 // A literal single instrumental player plays one note; multi-player harmony
 // intentionally starts with the third when present, but always uses chord notes.
 for(var k=0;k<n;k++){
  var ordered=pref.slice();
  ordered.sort(function(a,b){var ac=(pcChosen.indexOf(a.pc)<0?70:0)+a.weight,bc=(pcChosen.indexOf(b.pc)<0?70:0)+b.weight;
   if(k===0&&variant===1){if(a.index===1)ac+=45;if(b.index===1)bc+=45;}
   if(k===0&&variant===2){if(a.index===2)ac+=45;if(b.index===2)bc+=45;}
   if(k===0&&variant===6){if(a.pc===rootPc)ac-=90;if(b.pc===rootPc)bc-=90;}
   return bc-ac||a.index-b.index;
  });
  var want=ordered[0].pc,selected=-1,best=1e9;
  // Voice centers spread by player and register, independent of note names.
  var spacing=variant===3||variant===4?10:variant===9?4:7;
  var center=targetMid+(k-(n-1)/2)*spacing+(variant===10?6:variant===11?-6:0);
  for(var pitch=lo;pitch<=hi;pitch++){
   if(mod(pitch,12)!==want||notes.indexOf(pitch)>=0)continue;
   var cost=Math.abs(pitch-center);
   if(k>0&&pitch<=notes[k-1])cost+=50+(notes[k-1]-pitch)*3;
   if(k>0&&pitch-notes[k-1]>19)cost+=pitch-notes[k-1];
   if(cost<best){best=cost;selected=pitch;}
  }
  if(selected<0){ // only if preferred chord tone has no unused playable pitch
   for(var jj=0;jj<ordered.length&&selected<0;jj++)for(var p=lo;p<=hi;p++){
    if(mod(p,12)===ordered[jj].pc&&notes.indexOf(p)<0){selected=p;break;}
   }
  }
  if(selected>=0){notes.push(selected);pcChosen.push(mod(selected,12));}
 }
 notes.sort(function(a,b){return a-b;});
 for(var t=0;t<notes.length&&t<4;t++)out[t]=[notes[t]];
 // Display lone players in the upper lane for backward UI compatibility.
 if(n===1&&profile(inst)==='mono'){out[1]=out[0];out[0]=[];}
 return out;
}
function valid(a,inst,players){var lo=bounds[inst][0],hi=bounds[inst][1],used=[];
 for(var i=0;i<4;i++)for(var j=0;j<a[i].length;j++){var v=a[i][j];if(v<lo||v>hi||(players===1&&used.indexOf(v)>=0))return false;used.push(v);}return used.length>0;}
// v3.5 candidate fitness: hard constraints first, harmony coverage and playable register second.
function signature(a){return a.map(function(v){return v.slice().sort(function(x,y){return x-y;}).join(',');}).join('|');}
function assess(out,root,inst,genre,q,variant,playersN){
 if(!valid(out,inst,playersN))return -1e9;
 if(!auditVoicing(out,root,inst,q,playersN))return -1e9;
 var deg=quality[q],pcs=[],notes=[],score=0,f=family(genre),style=profile(inst);
 for(var d=0;d<deg.length;d++){var pc=mod(root+deg[d],12);if(pcs.indexOf(pc)<0)pcs.push(pc);}
 for(var k=0;k<4;k++)for(var t=0;t<out[k].length;t++)notes.push(out[k][t]);
 for(var j=0;j<notes.length;j++)if(pcs.indexOf(mod(notes[j],12))<0)return -1e9;
 var sounded=[];for(var n=0;n<notes.length;n++){var pitch=mod(notes[n],12);if(sounded.indexOf(pitch)<0)sounded.push(pitch);}
 // Full coverage is ideal when feasible. Two monophonic players cannot play four tones.
 var cap=(style==='mono'||style==='ensemble')?playersN:10;
 for(var h=0;h<deg.length;h++){
  var pch=mod(root+deg[h],12);if(sounded.indexOf(pch)>=0)continue;
  var priority=tonePriority(h,deg);
  var weight=(priority>=80?25:priority>=65?17:8);
  if(cap<pcs.length)weight*=.35;
  score-=weight;
 }
 // Discourage muddy close low-register clusters (but not classical block chords in mids).
 notes.sort(function(a,b){return a-b;});
 for(var s=1;s<notes.length;s++){
  var interval=notes[s]-notes[s-1];
  if(notes[s]<49&&interval<5)score-= (5-interval)*4;
  if(interval>22)score-=(interval-22)*.9;
 }
 var rg=bounds[inst],middle=(rg[0]+rg[1])*.5;
 for(var v=0;v<notes.length;v++)if(Math.abs(notes[v]-middle)>(rg[1]-rg[0])*.39)score-=1.5;
 if(style==='mono'||style==='ensemble'){
  if(notes.length!==playersN*bowedNotesPerPlayer(inst))return -1e9;
 }else if(style!=='guitar'){
  for(var a2=0;a2<2;a2++){var hand=out[a2];if(hand.length>5)return -1e9;
   if(hand.length>1&&Math.max.apply(null,hand)-Math.min.apply(null,hand)>12)return -1e9;}
  if(out[0].length&&out[1].length&&Math.max.apply(null,out[0])>Math.min.apply(null,out[1]))score-=16;
  if(f.rock&&style==='piano'&&notes.length>=5)score+=8;
  if(f.funk&&style==='clav'&&notes.length<=4)score+=8;
 }
 if(f.jazz&&deg.length>=4&&sounded.indexOf(mod(root+deg[deg.length-1],12))>=0)score+=5;
 return score;
}
function shiftPart(out,part,delta,inst){var a=out.map(function(x){return x.slice();});var b=bounds[inst];
 a[part]=a[part].map(function(x){return x+delta;});
 for(var i=0;i<a[part].length;i++)if(a[part][i]<b[0]||a[part][i]>b[1])return null;
 return a;
}
function improveCandidate(original,root,inst,genre,q,variant,playersN){
 var style=profile(inst),best=original,bestScore=assess(original,root,inst,genre,q,variant,playersN);
 // Only shift whole playable parts, never individual finger positions or guitar strings.
 if(style==='guitar')return best;
 for(var p=0;p<4;p++)if(original[p].length){
  for(var k=-1;k<=1;k+=2){var changed=shiftPart(original,p,k*12,inst);if(!changed)continue;
   var value=assess(changed,root,inst,genre,q,variant,playersN);
   if(value>bestScore+0.01){bestScore=value;best=changed;}
  }
 }
 return best;
}

// Chromatic percussion: hand allocation refers to mallets for one performer; mult-player mode uses player colors.
// Typical 2-mallet glock/xylophone; 4-mallet vibraphone/marimba; tubular bells 1.
function malletCount(inst){return inst===36||inst===37?4:inst===57?1:2;}
function malletVoice(root,inst,genre,q,variant,playersN){
 var lo=Math.max(24,bounds[inst][0]),hi=Math.min(107,bounds[inst][1]),notes=[],deg=quality[q],players=clamp(playersN||1,1,4),per=malletCount(inst);
 if(techniqueGroup(inst)==='mallet'&&techniqueMode===1)per=2;
 if(techniqueGroup(inst)==='mallet'&&techniqueMode===2)per=4;
 // UI can distinguish a maximum of four simultaneous voice/hand groups.
 var desired=players===1?per:Math.min(4,players*per);
 var anchor=inst===35||inst===56?84:inst===57?66:inst===36?65:60;
 var ordered=orderDegrees(deg,variant,variant===6),chosen=[];
 for(var i=0;i<desired;i++){
  var prefer=ordered[i%ordered.length],target=anchor+(i-(desired-1)/2)*5+(variant===3?4:0);
  var note=put(root,deg,lo,hi,target,chosen,prefer,false);
  if(note>=0&&notes.indexOf(note)<0)notes.push(note);
 }
 notes=unique(notes).sort(function(a,b){return a-b;});
 if(players===1){var split=per===4?2:per===2?1:1;return [notes.slice(0,split),notes.slice(split),[],[]];}
 var parts=[[],[],[],[]];
 // Each display group belongs to ONE player, not to a mallet or a hand.
 // Round-robin note assignment across performers, bounded by mallets per person.
 for(var j=0;j<notes.length;j++)if(parts[j%players].length<per)parts[j%players].push(notes[j]);
 return parts;
}

function generate(root,inst,genre,q,variant,playersN){var p=profile(inst),out;
 if(p==='mallet')out=malletVoice(root,inst,genre,q,variant,playersN);
 else if(p==='mono'||p==='ensemble')out=refinedEnsemble(root,inst,genre,q,variant,playersN)||buildEnsemble(root,inst,genre,q,variant,playersN);
 else if(p==='guitar'&&playersN>1)out=multiPlayerGuitars(root,inst,genre,q,variant,playersN);
 else if(['piano','organ','clav','harpsi','pad'].indexOf(p)>=0&&playersN>1)out=multiPlayerKeyboard(root,inst,genre,q,variant,playersN);
 else if(p==='guitar'){out=pluckedGrip(root,quality[q],variant,bounds[inst][0],bounds[inst][1],inst,genre);if(!out[0].length&&!out[1].length){var rec=recoverPluckedPart(root,inst,q,variant,0);if(rec.length)out=[rec,[],[],[]];}}
 else out=buildKeys(root,inst,genre,q,variant);
 if((p==='guitar'||p==='piano'||p==='organ'||p==='clav'||p==='harpsi'||p==='pad')&&playersN>1){
  if(auditVoicing(out,root,inst,q,playersN))return out;
  // Keep a physically valid partial role allocation; never invent notes.
  if(p!=='guitar'){
   var seed=buildKeys(root,inst,genre,q,variant),filtered=[[],[],[],[]];
   for(var ii=0;ii<Math.min(playersN,4);ii++){
    var source=seed[ii%2];filtered[ii]=source.slice(0,Math.min(source.length,4));
   }
   if(auditVoicing(filtered,root,inst,q,playersN))return filtered;
  }
  return [[],[],[],[]];
 }
 if(assess(out,root,inst,genre,q,variant,playersN)<-1e8)return [[],[],[],[]];
 var improved=improveCandidate(out,root,inst,genre,q,variant,playersN);
 if(auditVoicing(improved,root,inst,q,playersN)){
  if(out&&out._fretSignature&&signature(improved)===signature(out))improved._fretSignature=out._fretSignature;
  return improved;
 }
 if(auditVoicing(out,root,inst,q,playersN))return out;
 return [[],[],[],[]];
}


function study(settings) {
  const {root, instrument, genre, chord, players, role, voices, technique} = settings;
  currentSelection = [root, instrument, genre, chord];
  performanceRole = role;
  voiceTarget = voices;
  techniqueMode = technique;
  return makeCatalogue(root,instrument,genre,chord,players);
}

function describe(settings,item) {
  const {root,instrument,chord,players,technique} = settings;
  currentSelection = [root,instrument,settings.genre,chord];
  const keyboard = displayKind(instrument,players);
  const parts = profile(instrument)==='guitar'&&players===1
    ? [item.out.flat().sort((a,b)=>a-b)] : item.out.slice(0,displayCount(instrument,players));
  const details = chordExplanation(item.out,root,chord,item.variant,instrument,players);
  return {parts, keyboard, details, range:rangeBounds(instrument), offset:writtenOffset(instrument),
    rolled:isBowed(instrument)&&technique===3, label:candidateLabel(item), info:item.info};
}

function note(settings,midi) {
  currentSelection = [settings.root,settings.instrument,settings.genre,settings.chord];
  return noteFull(midi);
}

function toneForPitch(settings,pc) {
  return note(settings,60+mod(pc,12)).replace(/-?[0-9]+$/,'');
}

function audition(parts,bpm,mode,rolled) {
  const beat=Math.round(60000/bpm);
  const sequence=(rolled||mode==='up'||mode==='down');
  const length=Math.min(1500,Math.round(beat*(sequence?.34:1.35)));
  const step=Math.round(beat/2);
  if(!sequence)return [...new Set(parts.flat())].sort((a,b)=>a-b).map(pitch=>[pitch,0,length]);
  const phrase=rolled?parts:[[...new Set(parts.flat())].sort((a,b)=>mode==='down'?b-a:a-b)];
  const events=new Map();
  phrase.forEach(part=>part.forEach((pitch,i)=>{
    const onset=step*i;
    events.set(onset+':'+pitch,[pitch,onset,length]);
  }));
  return [...events.values()].sort((a,b)=>a[1]-b[1]||a[0]-b[0]);
}

return {catalogue,quality,bounds,study,describe,candidateLabel,applicableTech,roleNames,
  note,toneForPitch,formatPitch,cvPlayableNote,rangeBounds,practicalBounds,auditChordDefinitions,audition};
})();
if(typeof module==='object')module.exports=VoicingGuide;
