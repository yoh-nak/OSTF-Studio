// Native adapter for the supplied Max device's read-only analysis and audition modules.
// All writes to OSTF go through the Studio schema-validated ScaleDocument.
let score, flow, currentChord, candidates, reference, pinned;

// Revision 1 of edit-scale shares the intersecting harmony events in score ticks.
// Use the same chord-scale ranking as the editor, with only that musical context.
function proposeHarmonyScales(json) {
    const c = JSON.parse(json);
    const tick = n => Number.isSafeInteger(n) && n >= 0;
    if (!tick(c.ppq) || !c.ppq || !tick(c.startTick) || !tick(c.endTick) || c.startTick >= c.endTick)
        throw Error('Invalid harmony range');
    for (const rows of [c.chords, c.scales]) {
        if (!Array.isArray(rows)) throw Error('Expected harmony events');
        const ids = new Set();
        for (const row of rows) {
            if (!row || typeof row.id !== 'string' || !row.id || ids.has(row.id) ||
                !tick(row.start) || !tick(row.duration) || !row.duration || !tick(row.start + row.duration))
                throw Error('Invalid harmony event');
            ids.add(row.id);
        }
    }
    const doc = {ppq:c.ppq, harmony:{chords:c.chords, scales:c.scales}, song:{}, timeline:{}, tracks:[]};
    const occupied = c.scales.slice().sort((a,b) => a.start-b.start);
    const chords = c.chords.slice().sort((a,b) => a.start-b.start);
    const additions = [];
    let previousEnd = c.startTick;
    for (const chord of chords) {
        let start = Math.max(c.startTick, chord.start);
        const end = Math.min(c.endTick, chord.start + chord.duration);
        if (start >= end) continue;
        if (start < previousEnd) throw Error('Overlapping chords');
        previousEnd = end;
        const choice = SA.candidates(doc, chord).items[0];
        if (!choice) continue;
        const add = (a,b) => {
            if (b > a) additions.push({id:'scale.sdk.'+a, start:a, duration:b-a,
                tonic:{step:choice.tonic.step, alter:choice.tonic.alter || 0}, intervals:choice.intervals});
        };
        for (const span of occupied) {
            if (span.start >= end) break;
            if (span.start+span.duration <= start) continue;
            add(start, span.start);
            start = Math.max(start, span.start+span.duration);
            if (start >= end) break;
        }
        add(start,end);
    }
    // Keep the editor's original ranking when it disagrees with the SDK.
    // SDK IDs avoid collisions with saved IDs. Compare all other fields.
    if (typeof ostfTheory !== "undefined") {
        try {
            const proposed = ostfTheory.proposeScales(c);
            const same = proposed.length === additions.length && proposed.every((item,i) => {
                const old = additions[i];
                return item.start === old.start && item.duration === old.duration &&
                    item.tonic.step === old.tonic.step && item.tonic.alter === old.tonic.alter &&
                    JSON.stringify(item.intervals) === JSON.stringify(old.intervals);
            });
            if (same) return JSON.stringify(proposed);
        } catch (_) { /* Existing Studio contexts can exceed the SDK preview limits. */ }
    }
    return JSON.stringify(additions);
}
function openScore(bytes) {
    score = JSON.parse(bytes);
    flow = null;
    pinned = null;
    // Store source tick intervals once per document, outside candidate selection.
    noteTracks = (score.tracks || []).filter(t => t.trackType !== 'drum').map(t => ({
        name: t.name || t.id,
        notes: (t.clips || []).filter(c => c.enabled !== false).flatMap(c => (c.notes || []).filter(n =>
            Number.isInteger(n.pitch) && n.enabled !== false).map(n => ({
                start: c.start + n.start, end: c.start + n.start + n.duration, pitch: n.pitch
            }))).sort((a,b) => a.start-b.start)
    })).filter(t => t.notes.length);
}
let noteTracks = [];
function noteFit(index) {
    const scale = candidates[index];
    if (!scale || !currentChord) return '[]';
    const start = currentChord.start, end = start+currentChord.duration;
    return JSON.stringify(noteTracks.map(t => {
        let weight=0, inside=0;
        const outside = new Set();
        for (const n of t.notes) {
            if (n.start >= end) break;
            const overlap = Math.min(end,n.end)-Math.max(start,n.start);
            if (overlap<=0) continue;
            weight += overlap;
            if (scale.pcs.includes(n.pitch%12)) inside += overlap;
            else outside.add(n.pitch%12);
        }
        return {track:t.name, percent:weight ? Math.round(100*inside/weight) : -1,
                outside:[...outside].sort((a,b)=>a-b).map(pc=>SA.flow.spellScalePc(scale,pc)).join('  ')};
    }));
}
function compareNotes(index) {
    const b=candidates[index], a=pinned || reference;
    if (!a || !b) return '';
    const diff=SA.flow.differences(b,a);
    const pitches=list=>list.map(pc=>SA.flow.spellScalePc(b,pc)).join('  ') || '—';
    return 'A   '+SA.pitchName(a.tonic)+' '+a.name+'\nB   '+SA.pitchName(b.tonic)+' '+b.name
        +'\nShared   '+pitches(diff.common)+'\nB adds   '+pitches(diff.added)+'\nB omits   '+pitches(diff.removed);
}
function resetReference() { pinned=null; }
function genreStyles() { return JSON.stringify(SA.genre.styles); }
function rankChord(index, strategy, lens, genre = 'auto') {
    const chord = score.harmony.chords[index];
    const key = strategy + '/' + lens + '/' + genre;
    if (!flow || flow.key !== key)
        flow = {key, genre, plan: SA.flow.plan(score, 'harmony', strategy, true, lens, genre)};
    currentChord = chord;
    const analysis = SA.flow.ranked(score, chord, 'harmony', strategy, flow.plan, lens, genre);
    candidates = analysis.items;
    const assigned = SA.flow.savedInfo(score, chord, 'harmony', analysis);
    reference = assigned.scale || candidates[0];
    return JSON.stringify(candidates.map(s => ({
        name: SA.pitchName(s.tonic) + ' ' + s.name, root: s.root, intervals: s.intervals,
        pitches: s.pcs.map(pc => SA.flow.spellScalePc(s, pc)).join('   '),
        description: s.description, warnings: s.warnings.join(' '), reason: s.flowReason
    })));
}
function pinReference(index) { pinned = candidates[index] || null; }
function reviewChords() {
    if (!flow) return '[]';
    if (!flow.reviewRows) {
        const indices = new Map(flow.plan.chords.map((ch, i) => [ch.id, i]));
        flow.reviewRows = SA.flow.review(score, 'harmony', flow.plan).map(row => ({
            index: indices.get(row.id), chord: row.chord, level: row.level, reason: row.reason
        }));
    }
    return JSON.stringify(flow.reviewRows);
}
function flowView(index) {
    const choice = candidates?.[index];
    if (!flow || !choice) return '{}';
    const plan = flow.plan, chords = plan.chords;
    const at = chords.findIndex(ch => ch.id === currentChord.id);
    const next = chords[at+1], nextScale = next && plan.chosen[next.id];
    return JSON.stringify({
        matrix: SA.flow.noteMatrix(score, chords, at, choice, 'harmony', plan),
        from: currentChord.label, to: next?.label || '',
        motions: SA.flow.transitions(currentChord, choice, next, nextScale)
    });
}
function listenTo(index, compare) {
    const choice = candidates[index];
    if (!choice || !reference) return '[]';
    const chords = flow.plan.chords, i = chords.findIndex(c => c.id === currentChord.id);
    const style = SA.genre.resolve(score, flow.genre).id;
    const pair = SA.audition.pair(score, currentChord, chords[i+1], pinned || reference, choice, chords[i-1], style);
    if (!pair.b) return '[]';
    if (!compare || !pair.a) return JSON.stringify(pair.b.events);
    return JSON.stringify(pair.a.events.concat(pair.b.events.map(e => ({...e, at:e.at + pair.a.duration + 400}))));
}
