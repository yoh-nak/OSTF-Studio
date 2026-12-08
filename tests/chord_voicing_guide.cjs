const assert = require('node:assert/strict');
const guide = require('../src/plugins/tools/chord-voicing-guide/VoicingEngine.js');

const base = {root: 0, instrument: 0, genre: 3, chord: 3, players: 1, role: 0, voices: 0, technique: 0};
const candidates = overrides => guide.study({...base, ...overrides}).items;
assert.deepEqual(guide.auditChordDefinitions(), []);
assert.equal(guide.note({...base, chord: 8}, 69), 'Bbb4');
assert.equal(guide.note({...base, chord: 22}, 63), 'D#4');
assert.deepEqual(guide.bounds[0], [21, 108]);
assert.ok(guide.cvPlayableNote(0, 21) && guide.cvPlayableNote(0, 108));
const piano = candidates();
assert.ok(piano.length > 4 && piano.some(item => item.exactDrop));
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
let count = 0;
for (let index = 0; index < catalogue.chords.length; ++index) {
  const settings = {...base, chord:index, root:index%12, genre:index%catalogue.genres.length};
  const items = guide.study(settings).items;
  assert.ok(items.length, catalogue.chords[index]);
  const allowed = new Set(guide.quality[index].map(interval => (interval + settings.root) % 12));
  for (const item of items) {
    assert.ok(item.out.flat().every(note => allowed.has(note%12) && guide.cvPlayableNote(0,note)));
    assert.deepEqual(guide.describe(settings,item).parts,item.out.slice(0,2));
    ++count;
  }
}
for (let instrument = 0; instrument < catalogue.instruments.length; ++instrument) {
  const items = candidates({instrument,players:2});
  assert.ok(items.length, catalogue.instruments[instrument]);
  for (const item of items) assert.ok(item.out.flat().every(note => guide.cvPlayableNote(instrument,note)));
}
console.log('Validated '+count+' piano candidates, and every instrument profile.');
