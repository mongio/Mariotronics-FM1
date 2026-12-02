// 1.22 b5: the sample bank saved to a file and loaded back gives the same bank (recordings, notes, layout, names).
const fs = require('node:fs'), vm = require('node:vm'), path = require('node:path');
const assert = require('node:assert/strict');
const html = fs.readFileSync(process.argv[2], 'utf8');
const src = fs.readFileSync(path.join(__dirname, '..', 'web', 'mt_service.js'), 'utf8');
const els = {};
const el = id => els[id] || (els[id] = { id, value: '0', textContent: '', disabled: false, style: {}, innerHTML: '', append() {}, setAttribute() {}, click() {} });
const ctx = { $: el, document: { createElement: () => ({ append() {}, setAttribute() {}, style: {} }) }, TextEncoder, TextDecoder, Uint8Array, Math, JSON, Array, Error,
  enoTail: html.match(/enoTail='([^']+)'/)[1], bytes: b => Uint8Array.from(Buffer.from(b, 'base64')), console, setTimeout, URL: {}, Blob: class {}, presetPrefix: [0], navigator: {} };
vm.createContext(ctx);
vm.runInContext(src + '\n;this.api={pianoImage,loadSampleBank,get slots(){return pianoSlots},get roots(){return pianoRoot},get layout(){return pianoLayout},set layout(v){pianoLayout=v},seconds,drawPianoSlots};', ctx);
const api = ctx.api;
// a bank with two own recordings, one sustain slot, the rest factory, 12x1 layout
const rec = n => { const d = new Uint8Array(35 * n); for (let i = 0; i < d.length; i++) d[i] = (i * 7 + n) & 255; return d; };
api.layout = 1;
for (let z = 0; z < 12; z++) api.slots[z] = { mode: 0, data: null, name: '' };
api.slots[0] = { mode: 2, data: rec(40), name: 'Rhodes A1.wav' }; api.roots[0] = 33;
api.slots[7] = { mode: 2, data: rec(25), name: 'Rhodes C#4.wav' }; api.roots[7] = 61;
api.slots[3] = { mode: 1, data: null, name: '' };
const img = api.pianoImage();
const names = new TextEncoder().encode('\nMTSAMPLES-NAMES' + JSON.stringify(api.slots.map(s => s.name || '')));
const file = new Uint8Array(img.length + names.length); file.set(img); file.set(names, img.length);
for (let z = 0; z < 12; z++) api.slots[z] = { mode: 3, data: null, name: 'on the FM-1' };   // before a read-back: must not crash
api.drawPianoSlots(); assert.equal(api.seconds(5), 0);
api.layout = 0; api.loadSampleBank(file.buffer);
assert.equal(api.layout, 1);
assert.deepEqual(Array.from(api.slots[0].data), Array.from(rec(40))); assert.equal(api.slots[0].name, 'Rhodes A1.wav'); assert.equal(api.roots[0], 33);
assert.deepEqual(Array.from(api.slots[7].data), Array.from(rec(25))); assert.equal(api.roots[7], 61);
assert.equal(api.slots[3].mode, 1); assert.equal(api.slots[5].mode, 0);
assert.deepEqual(Array.from(api.pianoImage()), Array.from(img));                             // the same bank goes back to the FM-1
const bad = file.slice(); bad[200] ^= 1; assert.throws(() => api.loadSampleBank(bad.buffer), /damaged/);
console.log('Sample bank file: save, load, notes, layout, names, checksum; no crash before a read-back.');
