// Exercise the published editor's panel and MIDI inputs against the shared firmware.
const assert = require('node:assert/strict');
const fs = require('node:fs');
async function check() {
  const html = fs.readFileSync(process.argv[2], 'utf8');
  const wasm = Buffer.from(html.match(/wasm='([^']+)'/)[1], 'base64');
  const w = (await WebAssembly.instantiate(wasm)).instance.exports;
  w.init();
  let ms = 10;
  function step(delta = 10) { ms += delta; w.step(ms); w.audio(); }
  function press(id) { w.button(id,1); step(); w.button(id,0); step(); }
  const leds = new Uint8Array(w.memory.buffer,w.leds(),64);
  step();
  assert.equal(leds[8],3);
  for (const [button,page] of [[4,8],[3,2],[5,10],[6,1],[2,9],[11,22],[11,16],[11,37],[11,14],[11,21],[7,34],[7,11],[7,12],[7,15]]) {
    press(button); assert.equal(w.page(),page); assert.equal(leds[button],3);
    assert.equal(leds[8],0);
  }
  for (const level of [0,1,2]) {
    w.set_param(0,level); step();
    assert(leds.slice(14,41).every(v=>v===level));
    for (let k=0;k<27;k++) {
      w.keys(1<<k); step(); assert.equal(leds[14+k],3);
      w.keys(0); step(); assert.equal(leds[14+k],level);
    }
  }
  w.keys(1); w.midi(144,53,100); step(); w.keys(0); step(); assert.equal(leds[14],3);
  w.midi(128,53,0); step(); assert.equal(leds[14],2);
  assert.equal(leds[63],0); assert.equal(leds[12],0);                    // 1.23: nothing on the tape, PLAY dark
  press(13); step(); assert.equal(leds[63],3); assert.equal(leds[12],0); assert.equal(leds[13],3);   // 1.22: PLAY green while the tape moves
  step(250); assert.equal(leds[13],0); step(250); assert.equal(leds[13],3);
  press(13); step(); assert.equal(w.state()>>4&3,2);
  press(13); step(); assert.equal(leds[13],0); assert.equal(leds[63],3); assert.equal(leds[12],0);
  press(12); step(); assert.equal(leds[12],3); assert.equal(leds[63],3);   // stopped: green + red = yellow
  w.button(13,1); for(let t=0;t<14;t++)step(100); w.button(13,0); step(); assert.equal(w.state()>>4&3,0);   // 1.24: stopped: erased and still stopped,
  assert.equal(leds[63],0); assert.equal(leds[12],0);                                                         // PLAY dark: the looper is empty
  press(13); for(let t=0;t<30;t++)step(); press(13); step(); assert.notEqual(w.state()>>4&3,0);   // a new loop, moving
  w.button(13,1); for(let t=0;t<14;t++)step(100); w.button(13,0); step(); assert.equal(w.state()>>4&3,1);   // moving: erased, recording goes on
}
check().catch(e=>{console.error(e);process.exitCode=1});
