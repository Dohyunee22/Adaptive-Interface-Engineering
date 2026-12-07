const fs = require('node:fs');
const assert = require('node:assert/strict');
const path = require('node:path');
const wasm = fs.readFileSync(path.join(__dirname, '../site/core.wasm'));
(async () => {
  for (let i = 0; i < 100; i++) {
    const c = (await WebAssembly.instantiate(wasm, {})).instance.exports;
    c.__wasm_call_ctors();
    let t = i * 7;
    c.init(t); c.lab(1, 1, t);
    const wait = ms => { t += ms; c.tick(t); };
    const select = p => assert.equal(c.webSelect(p, t), 1);
    const action = (p, o) => assert.equal(c.webAction(p, o, t), 1);
    const turn = n => { c.turn(n, t); wait(160 + i % 80); };
    select(0); select(13); action(13, 1); wait(61000);
    turn(-1); wait(5000); turn(1); assert.equal(c.get(0), 14);
    action(14, 1); wait(61000); turn(1); wait(800); turn(1);
    select(15); action(15, 1); turn(1); turn(-1); wait(8200);
    assert.equal(c.webGamePhase(), 2); wait(800); turn(1);
    assert.equal(c.webGamePhase(), 0); select(0);
    assert.equal(c.get(0), 0); assert.equal(c.get(1), 75);
    assert.equal(c.webTurn(1, t), 1); assert.equal(c.get(2), 76);
    wait(179); assert.equal(c.get(1), 75);
    wait(1); assert.equal(c.get(1), 76);
  }
  console.log('PASS: 100 timer/stopwatch/game exit and Light request/ACK boundary sequences');
})().catch(e => { console.error(e); process.exit(1); });
