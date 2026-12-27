(function (api) {
'use strict';
{
// Semitone offsets are derived from spelled degrees, retaining enharmonic intent.
const steps = "CDEFGAB";
const natural = [0, 2, 4, 5, 7, 9, 11];
const sharp = "C C# D D# E F F# G G# A A# B".split(" ");
const flat = "C Db D Eb E F Gb G Ab A Bb B".split(" ");
const mod = x => ((x % 12) + 12) % 12;
const patterns = {
  ionian: "1 2 3 4 5 6 7", dorian: "1 2 b3 4 5 6 b7", phrygian: "1 b2 b3 4 5 b6 b7",
  lydian: "1 2 3 #4 5 6 7", mixolydian: "1 2 3 4 5 6 b7", aeolian: "1 2 b3 4 5 b6 b7",
  locrian: "1 b2 b3 4 b5 b6 b7", melodic_minor: "1 2 b3 4 5 6 7",
  dorian_b2: "1 b2 b3 4 5 6 b7", lydian_augmented: "1 2 3 #4 #5 6 7",
  lydian_dominant: "1 2 3 #4 5 6 b7", mixolydian_b6: "1 2 3 4 5 b6 b7",
  locrian_2: "1 2 b3 4 b5 b6 b7", altered: "1 b9 #9 3 #11 b13 b7",
  harmonic_minor: "1 2 b3 4 5 b6 7", phrygian_dominant: "1 b2 3 4 5 b6 b7",
  half_whole: "1 b9 #9 3 #11 5 13 b7", whole_half: "1 2 b3 4 b5 b6 6 7",
  whole_tone: "1 2 3 #4 #5 b7", major_pent: "1 2 3 5 6", minor_pent: "1 b3 4 5 b7",
  blues: "1 b3 4 b5 5 b7", bebop_dominant: "1 2 3 4 5 6 b7 7", bebop_major: "1 2 3 4 5 #5 6 7",
};
const scaleIds = Object.freeze(Object.keys(patterns));

function pitch({step, alter = 0}) {
  if (typeof step !== "string" || step.length !== 1 || !steps.includes(step)
      || !Number.isInteger(alter) || Math.abs(alter) > 2) throw RangeError("Expected spelled pitch");
  return mod(natural[steps.indexOf(step)] + alter);
}

function degrees(id, tonic) {
  if (!scaleIds.includes(id)) throw RangeError("Unknown scale");
  const root = pitch(tonic);
  return patterns[id].split(" ").map(degree => {
    const offset = (Number(degree.replace(/[b#]/, "")) - 1) % 7;
    const interval = natural[offset] + (degree.startsWith("b") ? -1 : Number(degree.startsWith("#")));
    const pc = mod(root + interval);
    const letter = (steps.indexOf(tonic.step) + offset) % 7;
    const diff = mod(pc - natural[letter] + 6) - 6;
    const name = Math.abs(diff) > 2 ? sharp[pc] : steps[letter] + (diff < 0 ? "b" : "#").repeat(Math.abs(diff));
    return {degree, interval, pc, name};
  });
}

function chordProfile({root, intervals, colors}) {
  if (!Array.isArray(intervals) || !intervals.length || intervals.length > 128 ||
      !intervals.every(Number.isSafeInteger)) throw RangeError("Expected explicit chord intervals");
  const base = pitch(root);
  const offsets = Array.from(new Set(intervals.map(mod))).sort((a,b) => a-b);
  const has = x => offsets.includes(x);
  let family = "other";
  if (has(3) && has(6) && has(9) && !has(10)) family = "dim";
  else if (has(3) && has(6) && has(10)) family = "halfDim";
  else if (has(3) && has(6) && !has(4)) family = "dimTriad";
  else if (has(4) && has(10)) family = "dominant";
  else if (has(4) && has(11)) family = has(8) ? "majAug" : "major7";
  else if (has(3)) family = has(11) ? "minorMajor" : "minor";
  else if (has(4)) family = has(8) ? "aug" : "major";
  else if (has(5)) family = "sus";
  let essential = offsets.filter(x => [0,3,4,10,11].includes(x));
  if (["dim","dimTriad","halfDim"].includes(family))
    essential = offsets.filter(x => ![2,5,8,11].includes(x));
  if (family === "aug" || family === "majAug") essential.push(8);
  if (family === "sus") essential = has(10) ? [0,5,10] : [0,5];
  if (colors !== undefined && (!Array.isArray(colors) || !colors.every(has)))
    throw RangeError("Color must be a chord class relative to the root");
  return {base, family, essential, offsets, pcs: offsets.map(x => mod(base+x)),
          colors: colors ? [...colors] : offsets.filter(x => ![0,3,4,7,10,11].includes(x))};
}

function scaleNotes(id, tonic, chord) {
  const c = chordProfile(chord);
  return degrees(id, tonic).map(n => {
    const passing = (id === "bebop_major" && n.interval === 8) ||
                    (id === "bebop_dominant" && n.interval === 11);
    const distance = mod(n.pc - c.base);
    const caution = (distance === 5 && c.offsets.includes(4)) ||
                    (distance === 8 && c.offsets.includes(7));
    const member = c.pcs.includes(n.pc);
    return {...n, role: member ? "Chord tone" : passing ? "Passing tone" : caution ? "Sustain caution" : "Color tone",
            kind: member ? "chord" : passing || caution ? "caution" : "color"};
  });
}

function voiceLeading(chord, next) {
  if (next == null) return [];
  const c = chordProfile(chord), target = chordProfile(next);
  const guides = c.offsets.filter(i => [3,4,9,10,11].includes(i)).slice(0,3);
  return (guides.length ? guides : [0]).map(i => {
    const from = mod(c.base+i);
    const steps = target.pcs.map(p => mod(p-from+5)-5);
    const step = steps.reduce((a,b) => Math.abs(b) < Math.abs(a) ? b : a);
    return {from: flat[from], to: flat[mod(from+step)], step};
  });
}

const pools = {
  major: "ionian lydian mixolydian major_pent bebop_major",
  major7: "ionian lydian major_pent bebop_major", majAug: "lydian_augmented lydian",
  minor: "dorian aeolian phrygian minor_pent blues melodic_minor harmonic_minor dorian_b2",
  minorMajor: "melodic_minor harmonic_minor",
  dominant: "mixolydian lydian_dominant altered half_whole phrygian_dominant mixolydian_b6 whole_tone bebop_dominant blues",
  halfDim: "locrian locrian_2", dim: "whole_half", dimTriad: "whole_half locrian locrian_2",
  sus: "mixolydian dorian phrygian", aug: "whole_tone lydian_augmented",
  other: "ionian aeolian dorian mixolydian phrygian major_pent minor_pent blues",
};

// Hosts supply the effective key and only an immediately adjacent following chord.
function recommend(chord, {next, key, melody = [], estimate, bluesTonic} = {}) {
  if (!Array.isArray(melody) || melody.length > 128 ||
      !melody.every(p => Number.isInteger(p) && p >= 0 && p < 12)) throw RangeError("Expected melody classes");
  const c = chordProfile(chord);
  const target = next == null ? null : chordProfile(next);
  const motion = target && c.family === "dominant" ? mod(c.base-target.base) : null;
  const minor = motion === 7 && ["minor","minorMajor","halfDim"].includes(target.family);
  const choices = pools[c.family].split(" ").map(id => ({id, tonic:chord.root}));
  let keyClasses = [], degree = null;
  if (key) {
    const id = key.mode === "major" ? "ionian" : key.mode === "minor" ? "aeolian" : key.mode?.replace(" ","_");
    if (![...scaleIds.slice(0,8),"harmonic_minor"].includes(id)) throw RangeError("Unknown key mode");
    keyClasses = degrees(id,key.tonic).map(n => n.pc);
    degree = mod(c.base-pitch(key.tonic));
    if (degree) choices.push({id:"song_mode", mode:id, tonic:key.tonic});
  }
  const blues = bluesTonic != null && c.family === "dominant" && [0,5,7].includes(mod(c.base-pitch(bluesTonic)));
  if (blues && pitch(bluesTonic) !== c.base)
    choices.push({id:"blues_tonic",mode:"blues",tonic:bluesTonic});
  const hint = !key && estimate?.confidence === "moderate" ? estimate.pcs : null;
  return choices.map(({id, tonic, mode = id}, index) => {
    const root = pitch(tonic);
    const pcs = degrees(mode,tonic).map(n => n.pc);
    const absent = x => !pcs.includes(mod(c.base+x));
    const missing = c.essential.filter(absent), extra = c.colors.filter(absent);
    const keyOutside = key ? pcs.filter(x => !keyClasses.includes(x)) : [];
    const melOutside = [...new Set(melody)].filter(x => !pcs.includes(x));
    let score = 60 - index - 27*missing.length - 13*extra.length - 10*melOutside.length;
    if (id.endsWith("_pent")) score -= 8;
    if (key) score += 3*Math.max(0,7-keyOutside.length);
    if (hint) score += (7-pcs.filter(x => !hint.includes(x)).length)*1.7;
    if (blues && id === "mixolydian") score += 25;
    if (motion === 7 && !minor && id === "mixolydian") score += 14;
    if (motion === 7 && id === "altered") score += 10;
    if (minor && id === "phrygian_dominant") score += 25;
    if (id === "lydian_dominant" && (motion === 1 || (!key && !blues && motion !== 7))) score += 16;
    if (chord.altered && id === "altered") score += 45;
    if (id === "melodic_minor" && c.family === "minor" && c.offsets.includes(9) && !c.offsets.includes(10)) score += 18;
    if (id === "dorian" && c.family === "minor" && degree === 2 && key.mode === "major") score += 15;
    if (id === "lydian" && c.family === "major7" && degree === 5) score += 15;
    return {id, mode, root, tonic:{...tonic}, pcs, score, missing, extra, keyOutside, melOutside};
  }).sort((a,b) => b.score-a.score);
}

function spelled(pc) {
  const name = sharp[pc];
  return {step:name[0], alter:name.length-1};
}

// Compute separate hypotheses. Only a moderately separated local key affects ranking.
function chartContext(chords, onsets, sections = [], openingKey = null) {
  if (chords.length !== onsets.length || chords.length > 4096 ||
      onsets.some((t,i) => !Number.isSafeInteger(t) || t < 0 || (i && t <= onsets[i-1])))
    throw RangeError("Expected ordered chord onsets");
  const rows = chords.map(c=>c===null?{base:null,offsets:[]}:chordProfile(c));
  const dom = rows.filter(c => c.family === "dominant");
  let bluesTonic = null, best = 0;
  if (rows.length >= 8 && dom.length >= rows.length*0.72) {
    const authored = openingKey ? pitch(openingKey.tonic) : null;
    for (const root of new Set([authored, rows[0].base])) {
      if (root === null) continue;
      const hits = dom.filter(c => [0,5,7].includes(mod(c.base-root)));
      const count = new Set(hits.map(c => c.base)).size;
      const score = hits.length+2*count+Number(root === authored);
      if (count >= 2 && hits.length >= 0.85*dom.length && score > best) {
        best = score;
        bluesTonic = spelled(root);
      }
    }
  }
  const designs = [
    ["major","ionian",["M","m","m","M","M","m","d"]],
    ["minor","aeolian",["m","d","M","m","either","M","M"]],
  ].flatMap(([mode,id,quality]) => Array.from({length:12},(_,root) =>
    ({mode,quality,root,pcs:degrees(id,spelled(root)).map(n=>n.pc)})));
  const estimates = rows.map((_,i) => {
    const section = sections.filter(s => s.start <= onsets[i] && onsets[i] < s.start+s.duration)
      .sort((a,b) => b.start-a.start || a.duration-b.duration)[0];
    const local = [];
    for (let j=Math.max(0,i-4); j<=Math.min(rows.length-1,i+4); ++j) {
      if (section && (onsets[j]<section.start || onsets[j]>=section.start+section.duration)) continue;
      const c=rows[j], minor=c.offsets.includes(3), major=c.offsets.includes(4);
      if (minor || major) local.push({c,minor,major,here:i===j,w:Math.abs(i-j)<=2?1.3:1});
    }
    if (new Set(local.map(x=>x.c.base)).size < 3) return null;
    const options=designs.map(({mode,quality,root,pcs}) => {
      let score=0, considered=0;
      for (const {c,minor,major,here,w} of local) {
        const index=pcs.indexOf(c.base);
        if (index<0) { score-=2*w; continue; }
        ++considered;
        const fit={M:major&&!minor,m:minor&&!major,d:minor&&c.offsets.includes(6),either:true};
        const matches=fit[quality[index]];
        score+=(matches?3.2:-2.3)*w;
        if (!index && matches) { score+=1.1*w; if (here) score+=1.8; }
        if (index===4 && c.family==="dominant") score+=1.1*w;
      }
      return {mode,root,pcs:[...pcs],score,considered};
    }).sort((a,b)=>b.score-a.score);
    const winner=options[0], margin=winner.score-options[1].score;
    return winner.score<7 || winner.considered<3 ? null :
      {...winner,margin,confidence:margin>=2.8?"moderate":"low",
       alternatives:options.slice(1,3).map(({mode,root})=>({mode,root}))};
  });
  return {estimates,bluesTonic};
}

Object.assign(api,{scaleIds,chordProfile,scaleNotes,voiceLeading,recommend,chartContext});
}
{
const {recommend, voiceLeading, chartContext}=api;

// A slash bass does not change the harmonic root used for scale selection.
function parseSymbol(label) {
  if (typeof label !== "string" || label.length > 128) throw RangeError("Invalid chord label");
  const text = label.replace(/\s/g,"").replaceAll("♯","#").replaceAll("♭","b")
    .replace(/[△Δ]/g,"maj").replaceAll("−","-").replace(/\(([#b\d,]+)\)/g,"$1")
    .replaceAll(",","").replace(/\/[A-G][#b]{0,2}$/i,"");
  const m = /^([A-Ga-g])(bb|##|b|#)?(.*)$/.exec(text);
  if (!m) throw RangeError("Unsupported label");
  const root = {step:m[1].toUpperCase(),alter:(m[2]?.length??0)*(m[2]?.startsWith("b")?-1:1)};
  const suffix = m[3].replaceAll("Maj","maj").replace(/^mM/,"mmaj");
  const match = /^(mmaj|maj|min|dim|aug|sus4|sus2|sus|m|M|-|ø|o|°|\+)?(6\/9|69|13|11|9|7|6|5)?(.*)$/.exec(suffix);
  const [,quality="",number="",tail] = match;
  const dim = ["dim","o","°"].includes(quality), half = quality==="ø";
  const minor = ["m","min","-","mmaj"].includes(quality);
  const major7 = ["M","maj","mmaj"].includes(quality);
  const diminished = dim || half;
  const augmented = ["aug","+"].includes(quality);
  if (tail==="alt") return {root,intervals:[0,4,10],colors:[],altered:true};
  const tones = new Set([0,diminished||minor?3:4,diminished?6:augmented?8:7]);
  const colors = new Set();
  const color = n => { tones.add(n); colors.add(n); };
  if (number==="5") tones.delete(4);
  if (half || ["7","9","11","13"].includes(number)) tones.add(dim?9:major7?11:10);
  if (["6","69","6/9"].includes(number)) color(9);
  if (["69","6/9","9","11","13"].includes(number)) color(2);
  if (number==="11") color(5);
  if (number==="13") color(9);
  let rest = (quality.startsWith("sus")?quality:"")+tail;
  while (rest) {
    const token = /^(sus[24]?|(?:no|omit)[35]|(?:add[#b]?|[#b])(?:13|11|9|5))/.exec(rest)?.[0];
    if (!token) throw RangeError("Unsupported label");
    rest = rest.slice(token.length);
    if (token.startsWith("sus")) {
      tones.delete(3); tones.delete(4); tones.add(token==="sus2"?2:5);
    } else if (/^(no|omit)/.test(token)) {
      if (token.endsWith("5")) tones.delete(7);
      else { tones.delete(3); tones.delete(4); }
    } else {
      const basic = {5:7,9:2,11:5,13:9}[token.match(/\d+$/)[0]];
      const delta = token.includes("#")?1:token.includes("b")?-1:0;
      if (delta) { tones.delete(basic); colors.delete(basic); }
      color(basic+delta);
    }
  }
  return {root,intervals:[...tones].sort((a,b)=>a-b),colors:[...colors]};
}

function endOf(row, offset = 0) {
  const end = offset + row.start + row.duration;
  if (!Number.isSafeInteger(row.start) || !Number.isSafeInteger(row.duration) ||
      row.duration <= 0 || !Number.isSafeInteger(end) || !Number.isSafeInteger(row.start+offset))
    throw RangeError("Invalid source tick span");
  return end;
}

function melodyGates(score) {
  const ids = new Set(score.song.melodyTrackIds);
  if (score.song.primaryMelodyTrackId) ids.add(score.song.primaryMelodyTrackId);
  const voices = new Map((score.lyrics?.voices ?? []).map(v => [v.id,v.trackId]));
  for (const lane of score.specialTracks?.tracks ?? [])
    if (lane.kind === "vocal" && voices.has(lane.voiceId)) ids.add(voices.get(lane.voiceId));
  const gates = [];
  for (const t of score.tracks) {
    if (t.enabled === false || t.trackType === "drum" ||
        (!ids.has(t.id) && !["melody","vocal"].includes(t.role))) continue;
    for (const clip of t.clips ?? []) {
      if (clip.enabled === false) continue;
      if (!Number.isSafeInteger(clip.start)) throw RangeError("Invalid clip onset");
      for (const n of clip.notes ?? []) {
        if (n.enabled === false || n.probability === 0 || n.pitchRole === "fixedTrigger" ||
            n.pitch === undefined) continue;
        if (!Number.isInteger(n.pitch) || n.pitch < 0 || n.pitch > 127) throw RangeError("Invalid pitch");
        gates.push({start:clip.start+n.start, end:endOf(n,clip.start), pc:n.pitch%12});
      }
    }
  }
  return gates.sort((a,b) => a.start-b.start);
}

function analyzeChart(score, {includeContext = false, skipUnknown = false} = {}) {
  if (score.format !== "OSTF" || score.version !== "6.0.0" || "clipChoices" in score)
    throw RangeError("Expected a Core 6.0.0 Score without Clip Choices");
  return analyzeRows(score,includeContext,skipUnknown);
}

// A negotiated harmony context contains no Score edition or melody. Do not
// infer metadata or a master document from this bounded projection.
function analyzeHarmony(chords) {
  return analyzeRows({song:{},timeline:{},tracks:[],harmony:{chords}},false,true);
}

function analyzeRows(score,includeContext,skipUnknown) {
  const changes = [...(score.timeline.keyChanges ?? [])].sort((a,b) => a.at-b.at);
  if (changes.some((k,i) => !Number.isSafeInteger(k.at) || k.at < 0 ||
      (i > 0 && changes[i-1].at === k.at))) throw RangeError("Ambiguous key changes");
  const chart = [...score.harmony.chords].sort((a,b) => a.start-b.start);
  if (chart.length > 4096) throw RangeError("At most 4096 chords");
  const ids = new Set();
  const chords = chart.map((row,i) => {
    if (typeof row.id !== "string" || !row.id || ids.has(row.id) || row.start < 0 ||
        (i && row.start < endOf(chart[i-1]))) throw RangeError("Missing ID, duplicate or overlapping chord");
    ids.add(row.id);
    if (row.intervals === undefined && row.root === undefined) {
      try { return parseSymbol(row.label); }
      catch (error) {
        if (skipUnknown && error instanceof RangeError && typeof row.label==="string") return null;
        throw error;
      }
    }
    if (!row.root || !row.intervals) throw RangeError("Incomplete structured chord " + row.id);
    return {root:row.root,intervals:row.intervals};
  });
  const gates = melodyGates(score);
  let key = score.song.key, change = 0, gate = 0, active = [], budget = 2000000;
  let initial = key;
  for (const k of changes) if (k.at <= chart[0]?.start) initial = k.key;
  const {estimates,bluesTonic} = chartContext(chords,chart.map(x=>x.start),score.timeline.sections,
    initial?.state==="tonal" ? initial : null);
  return chart.map(({id,start},i) => {
    const end = endOf(chart[i]);
    while (change < changes.length && changes[change].at <= start) key = changes[change++].key;
    const boundaries = [];
    for (let j=change; j<changes.length && changes[j].at<end; j++) boundaries.push(changes[j].at);
    active = active.filter(n => n.end > start);
    while (gate < gates.length && gates[gate].start < end) {
      const n = gates[gate++];
      if (n.end > start) active.push(n);
    }
    budget -= active.length;
    if (budget < 0) throw RangeError("Too many melody intersections");
    const melody = [...new Set(active.map(n => n.pc))];
    const next = chart[i+1]?.start === end ? chords[i+1] : null;
    const tonal = key?.state === "tonal" ? key : null;
    const estimate = tonal ? null : estimates[i];
    const context = includeContext ? {
      chord: chords[i] && {root:{...chords[i].root}, intervals:[...chords[i].intervals]},
      key: tonal ? {tonic:{...tonal.tonic}, mode:tonal.mode} : null,
      keyEvent: change,
    } : undefined;
    return {id, ...(context && {context}), estimate, bluesTonic, startTick:start, endTick:end, keyChanges:boundaries, melody, noteCount:active.length,
            candidates:chords[i]?recommend(chords[i],{next,key:tonal,melody,estimate,bluesTonic}):[],
            motion:chords[i]?voiceLeading(chords[i],next):[]};
  });
}

Object.assign(api,{parseSymbol,analyzeChart,analyzeHarmony});
}
{
const {chordProfile,scaleNotes}=api;
const {analyzeChart,analyzeHarmony}=api;

const phrase = new Set(["major_pent","minor_pent","blues","blues_tonic","song_mode","bebop_major","bebop_dominant"]);
const inside = new Set(["ionian","dorian","mixolydian","aeolian","locrian","major_pent","minor_pent"]);
const tense = new Set(["altered","phrygian_dominant","half_whole","whole_half","whole_tone"]);
const chromatic = new Set([...tense,"lydian_dominant","lydian_augmented","mixolydian_b6","dorian_b2"]);
const mod = x => (x%12+12)%12;
const distance = (a,b) => Math.abs(mod(a-b+6)-6);
const conflicts = s => s.missing.length+s.extra.length+s.melOutside.length;

function rootOf({step,alter=0}) {
  if (typeof step !== "string" || step.length !== 1 || !"CDEFGAB".includes(step) ||
      !Number.isInteger(alter) || Math.abs(alter)>2) throw RangeError("Invalid tonic");
  return mod("C D EF G A B".indexOf(step)+alter);
}

function describe(row) {
  if (!row.context.chord) return {base:null,pcs:[],guides:[]};
  const {base,pcs,offsets,family} = chordProfile(row.context.chord);
  const guides = offsets.filter(n=>[3,4,10,11].includes(n)).map(n=>mod(base+n));
  return {base,pcs,guides,offsets,family,dominant:family==="dominant",
          third:offsets.includes(3)||offsets.includes(4),minor:["minor","minorMajor","halfDim"].includes(family)};
}

function styleContext(row) {
  const {chord,key}=row.context;
  const id=key?.mode==="major"?"ionian":key?.mode==="minor"?"aeolian":key?.mode.replace(" ","_");
  return {id:row.id,family:row.harmony.family,intervals:[...row.harmony.offsets],cadence:row.cadence,
    substitute:row.substitute,minorResolution:row.minorResolution,
    blues:row.harmony.dominant && !!row.bluesTonic && [0,5,7].includes(mod(row.harmony.base-rootOf(row.bluesTonic))),
    key:key?{mode:key.mode,root:rootOf(key.tonic),pcs:scaleNotes(id,key.tonic,chord).map(x=>x.pc)}:null,
    estimate:row.estimate?{confidence:row.estimate.confidence,pcs:[...row.estimate.pcs]}:null};
}

function approachBonus(row,s,approach) {
  if (approach==="key") {
    const outside = row.context.key ? s.keyOutside.length :
      row.estimate ? s.pcs.filter(p=>!row.estimate.pcs.includes(p)).length : null;
    if (outside===null) return 0;
    const amount = (s.pcs.length-outside)/s.pcs.length*16-outside*(row.minorResolution?1.5:2.2);
    if (!row.context.key) return amount*(row.estimate.confidence==="moderate"?0.55:0.25);
    return amount+(s.id==="song_mode"?12:0);
  }
  if (approach==="performance") {
    if (s.id==="song_mode") return 25;
    if (phrase.has(s.id)) return s.id.endsWith("_pent")?19:s.id.startsWith("bebop")?18:17;
    if (row.cadence && chromatic.has(s.id)) return 2;
  }
  return 0;
}

function local(row,s,strategy) {
  let value = s.score-10*conflicts(s);
  if (strategy==="smooth") {
    value -= Math.min(5,s.keyOutside.length)*1.5;
    if (inside.has(s.mode)) value++;
  }
  if (strategy==="tension" && row.harmony.dominant && tense.has(s.mode)) {
    value += row.cadence || row.substitute ? (s.id==="altered"?10:7) : -4;
  }
  return value;
}

function connection(left,right,a,b,strategy) {
  if (!left || !right || !a.pcs.length || !b.pcs.length || left.endTick!==right.startTick || left.context.keyEvent!==right.context.keyEvent)
    return 0;
  const shared = a.pcs.filter(p=>b.pcs.includes(p)).length;
  const near = (p,d) => right.harmony.pcs.some(q=>distance(p,q)===d);
  const approaches = a.pcs.filter(p=>!left.harmony.pcs.includes(p)&&near(p,1)).length;
  const resolved = left.harmony.guides.filter(p=>right.harmony.pcs.some(q=>distance(p,q)<=2)).length;
  const continuity = (shared-3)*({smooth:2.1,balanced:1.3,tension:0.75})[strategy];
  const moving = left.cadence && strategy==="tension";
  const pull = Math.min(3,approaches)*(moving?2.7:left.cadence?1.5:0.55) + (moving&&tense.has(a.mode)?2:0);
  return Math.max(-9,Math.min(15,continuity+pull+Math.min(2,resolved)*0.6));
}

function savedAt(row,entries,target) {
  const matching = entries.filter(e=>e.start<row.endTick && row.startTick<e.start+e.duration &&
    (target!=="harmony" || !e.targets?.length || e.targets.some(t=>t.type==="chord" && t.id===row.id)));
  if (!matching.length) return {status:"none"};
  const e = matching[0];
  if (matching.length!==1 || e.start!==row.startTick || e.start+e.duration!==row.endTick)
    return {status:"overlap"};
  const scale = target==="harmony"?e:e.parameters?.pitchSource?.scale;
  if (!scale?.tonic || !Array.isArray(scale.intervals) || !scale.intervals.length ||
      !scale.intervals.every(Number.isSafeInteger)) return {status:"custom",id:e.id};
  const root = rootOf(scale.tonic);
  const pcs = [...new Set(scale.intervals.map(n=>mod(root+mod(n))))].sort((a,b)=>a-b);
  const match = row.candidates.find(s=>s.pcs.length===pcs.length && s.pcs.every(p=>pcs.includes(p)));
  const protectedScope = target==="harmony" ? e.targets?.length>1 :
    e.parameters?.pitchSource?.type!=="explicitScale";
  return {status:"exact",id:e.id,protected:protectedScope,scale:match??{id:"fixed",root,tonic:{...scale.tonic},pcs,score:64,
    missing:[],extra:[],melOutside:[],keyOutside:[]}};
}

function eligible(s,options) {
  if (s.extra.length || s.melOutside.length) return false;
  if (options.target==="harmony" && phrase.has(s.id)) return false;
  const expressive = options.target!=="harmony" && options.approach==="performance" && options.allowExpressive;
  if (s.id==="song_mode") return expressive && !s.missing.length;
  return !s.missing.length || (expressive && phrase.has(s.id));
}

function optimize(rows,opts) {
  // Keep a predecessor for each candidate. Local winners can lose once the
  // following chord supplies evidence for a different resolution.
  const layers = [];
  for (const [i,row] of rows.entries()) {
    const prior = layers[i-1];
    const safe = row.scored.filter(x=>eligible(x.scale,opts));
    let pool = safe.length?safe:row.scored.filter(x=>opts.target!=="harmony" || !phrase.has(x.scale.id));
    if (opts.lockExisting && row.saved.scale) {
      const scale = row.saved.scale;
      pool = [pool.find(x=>x.scale===scale) ?? {scale,value:local(row,scale,opts.strategy)}];
    }
    if (!pool.length) pool=[{scale:{id:null,pcs:[],missing:[],extra:[],melOutside:[]},value:0}];
    const layer = [...pool].sort((a,b)=>b.value-a.value).map(({scale,value})=>{
      let total = prior?-Infinity:value, parent = -1;
      prior?.forEach((option,j)=>{
        const trial = option.total+connection(rows[i-1],row,option.scale,scale,opts.strategy)+value;
        if (trial>total) { total=trial; parent=j; }
      });
      return {total,parent,scale};
    });
    layers.push(layer);
  }
  let index = -1;
  for (let i=layers.length-1;i>=0;--i) {
    const layer = layers[i];
    if (index<0) index=layer.reduce((j,x,k)=>x.total>layer[j].total?k:j,0);
    rows[i].choice=layer[index].scale;
    index=layer[index].parent;
  }
}

function assignment(row,opts,referenced) {
  const {saved,choice:s} = row;
  if (opts.mode==="fill" && saved.status!=="none")
    return saved.status==="overlap"?"overlap":"preserved";
  if (!row.candidates.length) return "unsupported";
  if (row.keyChanges.length || (!row.context.key && !row.harmony.third)) return "caution";
  if (saved.status==="overlap") return "overlap";
  if (saved.status==="custom" || saved.protected || (opts.lockExisting && saved.scale)) return "preserved";
  if (referenced.has(saved.id)) return "referenced";
  if (!eligible(s,opts) || (opts.adherence==="strict" && (s.missing.length || s.id==="song_mode")))
    return "caution";
  return saved.id?"replace":"apply";
}

function selectEntries(score,target) {
  if (target==="harmony") return score.harmony.scales??[];
  const matches = score.tracks.filter(t=>t.id===target);
  const drums = ["drum","drums","percussion"];
  if (matches.length!==1 || [matches[0].trackType,matches[0].type,matches[0].role].some(x=>drums.includes(x)))
    throw RangeError("Expected a unique pitched track");
  return (matches[0].directions??[]).filter(e=>e.type==="improvisation");
}

function validateEntries(entries) {
  const ids = new Set();
  if (!Array.isArray(entries)) throw RangeError("Expected placements");
  for (const e of entries) {
    if (typeof e.id!=="string" || !e.id || ids.has(e.id) || !Number.isSafeInteger(e.start) ||
        e.start<0 || !Number.isSafeInteger(e.duration) || e.duration<1 ||
        !Number.isSafeInteger(e.start+e.duration)) throw RangeError("Invalid or duplicate placement");
    ids.add(e.id);
  }
}

function definition(s) {
  return {tonic:{step:s.tonic.step,alter:s.tonic.alter??0},intervals:s.pcs.map(p=>mod(p-s.root))};
}

// styleWeights is host-owned data indexed by chord ID and scale ID.
// No product-specific presets, scripts or network access are required.
function planScales(score,options={},style=null) {
  if (!options || typeof options!=="object" || Array.isArray(options)) throw RangeError("Expected options");
  if (style!==null && (typeof style!=="function" || options.styleWeights!==undefined))
    throw RangeError("Supply a host callback or a weight table");
  const opts = {target:"harmony",strategy:"balanced",approach:"chord",allowExpressive:false,
    mode:"fill",adherence:"preferred",lockExisting:options.mode!=="replace",styleWeights:{}};
  if (Object.keys(options).some(k=>!Object.prototype.hasOwnProperty.call(opts,k))) throw RangeError("Unknown planning field");
  Object.assign(opts,options);
  if (!["smooth","balanced","tension"].includes(opts.strategy) ||
      !["chord","key","performance"].includes(opts.approach) ||
      !["fill","replace"].includes(opts.mode) || !["preferred","strict"].includes(opts.adherence) ||
      typeof opts.allowExpressive!=="boolean" || typeof opts.lockExisting!=="boolean" ||
      typeof opts.target!=="string" || !opts.target || !opts.styleWeights ||
      typeof opts.styleWeights!=="object" || Array.isArray(opts.styleWeights))
    throw RangeError("Invalid scale plan options");
  const rows = analyzeChart(score,{includeContext:true,skipUnknown:true});
  const entries = selectEntries(score,opts.target);
  validateEntries(entries);
  if (entries.length*rows.length>8000000) throw RangeError("Too many placement comparisons");
  const referenced = new Set();
  if (opts.target==="harmony") for (const track of score.tracks) for (const d of track.directions??[]) {
    const src=d.parameters?.pitchSource;
    if (src?.type==="harmonyScales") for (const id of src.scaleIds??[]) referenced.add(id);
  }
  const byId = new Map(rows.map(row=>[row.id,row]));
  for (const [id,weights] of Object.entries(opts.styleWeights)) {
    if (!byId.has(id) || !weights || typeof weights!=="object" || Array.isArray(weights))
      throw RangeError("Unknown chord ID or invalid weights");
    for (const [name,value] of Object.entries(weights)) {
      if (!byId.get(id).candidates.some(s=>s.id===name) || !Number.isFinite(value) || Math.abs(value)>100)
        throw RangeError("Invalid style weight or candidate");
    }
  }
  for (const row of rows) row.harmony=describe(row);
  for (const [i,row] of rows.entries()) {
    const next=rows[i+1];
    const motion=row.harmony.dominant && next?.startTick===row.endTick && next.harmony.base!==null ?
      mod(row.harmony.base-next.harmony.base):null;
    row.cadence=motion===7;
    row.substitute=motion===1;
    row.minorResolution=row.cadence && next.harmony.minor;
    row.saved=savedAt(row,entries,opts.target);
    const weights=Object.prototype.hasOwnProperty.call(opts.styleWeights,row.id)?opts.styleWeights[row.id]:{};
    row.scored=row.candidates.map(scale=>{
      const base=local(row,scale,opts.strategy);
      const approach=approachBonus(row,scale,opts.approach);
      const bonus=style ? style(styleContext(row),{id:scale.id,pcs:[...scale.pcs]},opts.approach)
        : Object.prototype.hasOwnProperty.call(weights,scale.id)?weights[scale.id]:0;
      if (!Number.isFinite(bonus) || Math.abs(bonus)>100) throw RangeError("Invalid style bonus");
      return {scale,base,approach,style:bonus,value:base+approach+bonus};
    });
  }
  optimize(rows,opts);
  return rows.map((row,i)=>{
    const prev=rows[i-1], next=rows[i+1];
    const ranked=row.scored.map(({scale,base,approach,style})=>{
      const left=connection(prev,row,prev?.choice,scale,opts.strategy);
      const right=connection(row,next,scale,next?.choice,opts.strategy);
      const score=Math.round((base+left+right+approach+style)*10)/10;
      return {scale,score,base,approach,style,left,right};
    }).sort((a,b)=>b.score-a.score);
    const action=assignment(row,opts,referenced);
    const proposal=["apply","replace"].includes(action)?{
      target:opts.target,existingId:row.saved.id??null,start:row.startTick,duration:row.endTick-row.startTick,
      ...definition(row.choice),...(opts.target!=="harmony" && {adherence:opts.adherence})}:null;
    const issues=[];
    if (row.keyChanges.length) issues.push("key-change");
    if (!row.candidates.length) issues.push("unsupported");
    else if (!row.context.key && !row.harmony.third) issues.push("unresolved-quality");
    if (["overlap","custom"].includes(row.saved.status)) issues.push(row.saved.status);
    if (conflicts(row.choice)) issues.push("tone-conflict");
    if (row.saved.status==="none" && row.candidates.length>1 &&
        row.candidates[0].score-row.candidates[1].score<7) issues.push("alternative");
    const review = issues.some(x=>["key-change","unresolved-quality","overlap","unsupported"].includes(x)) ? "conflict" :
      row.saved.status==="exact" ? null : conflicts(row.choice) ? "conflict" :
      issues.includes("alternative") ? "alternative" : null;
    return {id:row.id,startTick:row.startTick,endTick:row.endTick,choice:row.choice.id===null?null:row.choice,review,
      chordClasses:row.harmony.pcs,guideClasses:row.harmony.guides,reference:row.saved.scale??ranked[0]?.scale??null,
      saved:row.saved.status,ranked,action,issues,proposal};
  });
}

// Revision 1 add-only exchange. Clip to the requested interval, subtract
// every occupied span, and leave final ID/freshness checks to the host.
function proposeScales(context) {
  const {ppq,startTick,endTick,chords,scales}=context;
  if (!Array.isArray(chords) || !Array.isArray(scales) || chords.length+scales.length>4096)
    throw RangeError("Expected bounded harmony placements");
  if (![ppq,startTick,endTick].every(Number.isSafeInteger) || ppq<1 || startTick<0 || endTick<=startTick)
    throw RangeError("Invalid scale context");
  validateEntries(chords);
  validateEntries(scales);
  const rows=analyzeHarmony(chords);
  const occupied=[...scales].sort((a,b)=>a.start-b.start);
  const reserved=new Set([...scales,...chords].map(e=>e.id));
  const additions=[];
  let index=0;
  for (const row of rows) {
    if (!row.candidates.length) continue;
    let left=Math.max(startTick,row.startTick);
    const right=Math.min(endTick,row.endTick);
    const add=end=>{
      if (left>=end) return;
      const base="scale.sdk."+left;
      let id=base, suffix=0;
      while (reserved.has(id)) id=base+"."+(++suffix);
      reserved.add(id);
      additions.push({id,start:left,duration:end-left,...definition(row.candidates[0])});
    };
    while (left<right && index<occupied.length && occupied[index].start<right) {
      const span=occupied[index];
      add(span.start);
      left=Math.max(left,span.start+span.duration);
      if (left<=right) ++index;
    }
    add(right);
  }
  if (JSON.stringify(additions).length>65536) throw RangeError("Narrow the proposal range");
  return additions;
}

// Resolve the first compatible ranked scale per chord against the host's
// ordered interval catalogue. Never return a partial set of assignments.
function selectAssignments(score,catalog,options={},style=null) {
  if (!Array.isArray(catalog) || !catalog.length || catalog.length>1024)
    throw RangeError("Expected a host scale catalogue");
  const indices=new Map();
  for (const [i,intervals] of catalog.entries()) {
    if (!Array.isArray(intervals) || intervals[0]!==0 || intervals.length>12 ||
        !intervals.every((x,k)=>Number.isInteger(x) && x<=11 && (!k || x>intervals[k-1])))
      throw RangeError("Expected ascending scale intervals from zero");
    const key=intervals.join();
    if (!indices.has(key)) indices.set(key,i);
  }
  const rows=planScales(score,options,style);
  if (!rows.length) throw RangeError("No chords");
  const order=new Map(score.harmony.chords.map((c,i)=>[c.id,i]));
  return rows.map(row=>{
    for (const {scale} of row.ranked) {
      const mode=indices.get(definition(scale).intervals.join());
      if (mode!==undefined) return {id:row.id,index:order.get(row.id),root:scale.root,mode,
        candidate:scale.id,issues:row.issues,conflicts:conflicts(scale),planAction:row.action};
    }
    throw RangeError("No compatible scale for "+row.id);
  }).sort((a,b)=>a.index-b.index);
}

// Compare one ranked candidate with a pinned scale and the two adjacent
// selections. Keep pitch classes numeric so hosts control display spelling.
function inspectSelection(rows,id,candidateId,pinned=null) {
  const index=rows.findIndex(r=>r.id===id);
  const current=rows[index];
  const selected=current?.ranked.find(r=>r.scale.id===candidateId)?.scale;
  if (!selected) throw RangeError("Unknown chord or scale candidate");
  const reference=pinned??current.reference.pcs;
  if (!Array.isArray(reference) || !reference.length || reference.length>12 ||
      !reference.every(p=>Number.isInteger(p)&&p>=0&&p<12) || new Set(reference).size!==reference.length)
    throw RangeError("Expected distinct reference pitch classes");
  const added=selected.pcs.filter(p=>!reference.includes(p));
  const common=selected.pcs.filter(p=>reference.includes(p));
  const removed=reference.filter(p=>!selected.pcs.includes(p));
  const matrix=rows.slice(Math.max(0,index-1),index+2).map(r=>({
    id:r.id,selected:r===current,assigned:r.saved!=="none",chord:[...r.chordClasses],
    scale:[...(r===current?selected:r.choice)?.pcs??[]]
  }));
  const next=rows[index+1];
  const moves=[];
  if (next?.choice && next.chordClasses.length) {
    const source=new Set(current.guideClasses);
    for (const pc of selected.pcs)
      if (!current.chordClasses.includes(pc) && next.chordClasses.some(p=>distance(pc,p)===1)) source.add(pc);
    for (const from of source) {
      const to=next.chordClasses.reduce((a,b)=>distance(from,a)<=distance(from,b)?a:b);
      const delta=mod(to-from+5)-5;
      if (Math.abs(delta)<=2) moves.push({from,to,delta,kind:current.chordClasses.includes(from)?"guide":"approach",
        inNext:next.choice.pcs.includes(to)});
    }
    moves.sort((a,b)=>a.kind===b.kind?Math.abs(a.delta)-Math.abs(b.delta):a.kind==="guide"?-1:1);
  }
  return {added,common,removed,matrix,moves:moves.slice(0,8),adjacent:current.endTick===next?.startTick};
}

Object.assign(api,{planScales,proposeScales,selectAssignments,inspectSelection});
}
globalThis.ostfTheory=Object.freeze(api);
})({});
