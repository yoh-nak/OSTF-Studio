const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.join(__dirname, '../src/plugins/tools/caged-guide/CagedGuide.html'), 'utf8');
const start = html.indexOf("(()=>{'use strict';");
const end = html.indexOf("document.addEventListener('pointerdown'", start);
assert.ok(start >= 0 && end > start);

const elements = new Map();
const document = {
  getElementById(id) {
    if (!elements.has(id)) {
      elements.set(id, {
        style: {setProperty() {}},
        addEventListener() {},
        appendChild() {},
        parentElement: {open: true},
      });
    }
    return elements.get(id);
  },
  createElement() { return {}; },
  querySelectorAll() { return []; },
  addEventListener() {},
};

// Run the page's theory and fingering functions without mounting the editor.
const tests = `
assert.equal(testTemplates().length, 0);
let checked = 0;
for (const quality of BASE_TYPES) {
  for (const shape of Object.keys(ROOTS)) {
    for (let root = 0; root < 12; ++root) {
      for (const barre of ['avoid', 'auto', 'allow']) {
        Object.assign(st, {root, quality, barre});
        const compact = compactify(referenceAt(shape, 0).frets, root, quality);
        const tones = [...new Set(voicingMidi(compact).map(note => mod(note - root, 12)))];
        assert.equal(tones.sort((a, b) => a - b).join(), INTERVALS[quality].join(),
          [quality, shape, root, barre].join(' '));
        ++checked;
      }
    }
  }
}

Object.assign(st, {root: 5, quality: 'Major', shape: 'E', fingering: 'full', barre: 'avoid', octave: 0});
assert.equal(voicingAt(0).valid, false);
assert.equal(voicingAt(0).bar, null);
st.barre = 'allow';
assert.ok(voicingAt(0).valid && voicingAt(0).bar.required);
assert.ok(fingerPlan([null, 0, 2, 2, 2, 0], 'allow').bar.optional);
assert.equal(fingerPlan([null, 0, 2, 2, 2, 0], 'avoid').bar, null);

Object.assign(st, {root: 0, shape: 'C', barre: 'auto'});
const next = nextFormPosition();
assert.equal(next.shape, 'A');
const current = voicingAt(0);
const other = voicingAt(next.octave, next.shape);
const common = compareFrets(current.frets, other.frets);
assert.equal(common.sharedPitches.join(), '48,55,60,64');
assert.equal(common.sharedFrets.length, 1);
assert.equal(common.sharedFrets[0].string, 1);
assert.equal(common.sharedFrets[0].fret, 3);
assert.equal(st.shape, 'C');

Object.assign(st, {octave: 12, viewport: '12'});
assert.ok(!inCagedWindow(0, 'C') && inCagedWindow(12, 'C'));
st.viewport = 'full';
assert.ok(inCagedWindow(0, 'C') && inCagedWindow(12, 'C'));
console.log('CAGED theory and comparison passed for ' + checked + ' compact grips.');
})();`;
vm.runInNewContext(html.slice(start, end) + tests, {
  assert, console, document, window: {}, innerHeight: 900, innerWidth: 1440,
});
