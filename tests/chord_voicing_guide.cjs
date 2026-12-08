const assert = require('node:assert/strict');
const guide = require('../src/plugins/tools/chord-voicing-guide/VoicingEngine.js');

const base = {root: 0, instrument: 0, genre: 3, chord: 3, players: 1, role: 0, voices: 0, technique: 0};
const candidates = overrides => guide.study({...base, ...overrides}).items;
assert.deepEqual(guide.auditChordDefinitions(), []);
assert.equal(guide.note({...base, chord: 8}, 69), 'Bbb4');
assert.equal(guide.note({...base, chord: 22}, 63), 'D#4');
const quartal = catalogueIndex('Quartal 4-note');
assert.equal(guide.note({...base, chord: quartal}, 70), 'Bb4');
assert.equal(guide.note({...base, chord: quartal}, 75), 'Eb5');
assert.deepEqual(guide.bounds[0], [21, 108]);
assert.ok(guide.cvPlayableNote(0, 21) && guide.cvPlayableNote(0, 108));
const piano = candidates();
assert.ok(piano.length > 4 && piano.some(item => item.exactDrop));
for(const item of piano.filter(item=>item.exactDrop)){
  const {drop,info}=guide.describe(base,item);
  const original=drop.source;
  const expected=original.map((pitch,index)=>index===4-drop.number?pitch-12:pitch).sort((a,b)=>a-b);
  assert.ok(original[3]-original[0]<12);
  assert.deepEqual(item.out.flat().sort((a,b)=>a-b),expected);
  assert.equal(info.position,drop.number===2?'second':'first');
}
for(const [chordLabel,formula,omissions] of [
  ['7#9',[0,4,10],[3,7]],['Diminished 7',[0,3,9],[6]],
]){
  const chord=catalogueIndex(chordLabel);
  const shell=candidates({chord}).find(item=>item.exactShell);
  assert.ok(shell,chordLabel);
  assert.deepEqual(shell.out.flat().map(pitch=>pitch%12).sort((a,b)=>a-b),formula);
  assert.deepEqual(shell.info.intentional.slice().sort((a,b)=>a-b),omissions);
  assert.deepEqual(shell.info.constrained,[]);
}
const addedSixth=candidates({chord:catalogueIndex('Major 7 add6')}).find(item=>item.exactDrop);
assert.ok(addedSixth && addedSixth.out.flat().some(pitch=>pitch%12===11));
assert.deepEqual(addedSixth.info.intentional,[9]);
assert.ok(candidates({chord:catalogueIndex('Major 7 add6')}).filter(item=>item.info.bass===9)
  .every(item=>item.info.position==='member'));
assert.ok(candidates({chord:quartal}).every(item=>item.info.bass===0 || item.info.position==='member'));
assert.ok(candidates({chord:catalogueIndex('Power 5')}).every(item=>!['first','second','third'].includes(item.info.position)));
assert.ok(candidates({instrument:20}).every(item=>item.info.position==='member'));
const fourHands=candidates({players:2});
assert.ok(fourHands.length && fourHands.every(item=>item.out.slice(2).flat().length && !item.exactDrop && !item.exactShell));
const twoLeftHands=candidates({players:2,technique:1});
assert.ok(twoLeftHands.length && twoLeftHands.every(({out})=>out[0].length && !out[1].length && out[2].length && !out[3].length));
const bothHands=candidates({technique:3});
assert.ok(bothHands.length && bothHands.every(({out})=>out[0].length && out[1].length));
assert.equal(guide.applicableTech(0,3).length,1);
assert.equal(guide.applicableTech(57,1).length,1);
assert.equal(new Set(piano.map(item => item.id)).size, piano.length);
piano[0].out[0].push(127);
assert.ok(candidates().every(item => !item.out.flat().includes(127)));
const leftHand = candidates({technique: 1});
assert.ok(leftHand.length && leftHand.every(item => !item.out.slice(1).flat().length));

for (const pattern of [{instrument: 16, technique: 2, expected: 2}, {instrument: 16, technique: 3, expected: 4},
                      {instrument: 18, technique: 2, expected: 2}]) {
  const settings = {...base, ...pattern, players: 2, voices: 2};
  const result = guide.study(settings).items;
  assert.ok(result.length, 'bowed technique yields a candidate for multiple performers');
  for (const item of result) {
    const view = guide.describe(settings, item);
    assert.deepEqual(view.parts.map(part => part.length), [pattern.expected, pattern.expected]);
    assert.equal(view.rolled, pattern.technique === 3);
  }
}
assert.ok(candidates({instrument: 16, technique: 2, players: 2}).length > 1,
  'double stops can vary in register and bass');
assert.equal(candidates({instrument: 16, technique: 3, voices: 2}).length, 0);
const guitar = candidates({instrument: 40, technique: 1});
assert.ok(guitar.length && guitar.every(item => item.out.flat().length <= 4));
assert.deepEqual(guide.audition([[60,64],[60,67]],120,'chord',false), [[60,0,675],[64,0,675],[67,0,675]]);
assert.deepEqual(guide.audition([[60,64],[62,65]],120,'chord',true), [[60,0,170],[62,0,170],[64,250,170],[65,250,170]]);
assert.deepEqual(guide.audition([[60,64],[67]],120,'down',false).map(event=>event[0]),[67,64,60]);

const catalogue = guide.catalogue;
function catalogueIndex(label){return guide.catalogue.chords.indexOf(label);}
let count = 0;
for (let index = 0; index < catalogue.chords.length; ++index) {
  for(let root=0;root<12;root++){
    const settings = {...base, chord:index, root, genre:index%catalogue.genres.length};
    const items = guide.study(settings).items;
    assert.ok(items.length, catalogue.chords[index]);
    const allowed = new Set(guide.quality[index].map(interval => (interval + root) % 12));
    for (const item of items) {
      const notes=item.out.flat();
      assert.ok(notes.every(note => allowed.has(note%12) && guide.cvPlayableNote(0,note)));
      assert.equal(item.info.bassMidi,Math.min(...notes));
      assert.deepEqual(guide.describe(settings,item).parts,item.out.slice(0,2));
      ++count;
    }
  }
}
for (let instrument = 0; instrument < catalogue.instruments.length; ++instrument) {
  const items = candidates({instrument,players:2});
  assert.ok(items.length, catalogue.instruments[instrument]);
  for (const item of items) {
    const view=guide.describe({...base,instrument,players:2},item);
    assert.deepEqual(view.parts.flat(),item.out.flat());
    assert.ok(item.out.flat().every(note => guide.cvPlayableNote(instrument,note)));
  }
}
console.log('Validated '+count+' piano candidates, and every instrument profile.');
