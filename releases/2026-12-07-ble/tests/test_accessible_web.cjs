'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {parse,Capture} = require('../accessible/protocol.js');


const raw = fs.readFileSync(process.argv[2] || 0, 'utf8').trim().split(/\r?\n/);
const cases = new Map();
let current;
for (const line of raw) {
  if (line.startsWith('#')) {current=[];cases.set(line.slice(1),current);}
  else if (line.startsWith('APP')) {
    const msg=parse(line);assert.ok(msg,line);current.push(msg);
  }
}
const from=(label,kind)=>cases.get(label).find(m=>m.kind===kind);
const pending=from('pending','APPSTATE'), applied=from('applied','APPSTATE');
assert.deepEqual([pending.desired,pending.actual,pending.pending],[76,75,1]);
assert.deepEqual([applied.desired,applied.actual,applied.pending],[76,76,0]);
for(const group of cases.values()){
  const state=group.find(m=>m.kind==='APPSTATE');
  if(!state)continue;
  for (const kind of ['APPVIEW','APPINFO','APPCTX','APPMATRIX']){
    const m=group.find(m=>m.kind===kind);assert.equal(m.seq,state.seq);
  }
}
assert.equal(from('game','APPMATRIX').pixels.length,72);
assert.equal(from('game','APPGAME').pixels.length,72);
assert.ok(from('game','APPGAME').pixels.some(Boolean));
assert.equal(from('lost','APPCTX').link,0);
assert.equal(from('lost','APPSTATE').actual,-1);
assert.equal(from('off','APPSTATE').active,0);
const audio=cases.get('note').filter(m=>m.kind==='APPNOTES');
assert.equal(audio.length,2);
assert.equal(audio[0].offset,0);assert.equal(audio[1].offset,10);
assert.equal(audio[0].rev,from('note','APPSTATE').audioRev);
assert.equal(audio.flatMap(m=>m.notes).length,19);
assert.equal(parse('APPRAW,4,1,4096,1'),null);
assert.equal(parse('APPMATRIX,1,01111111'),null);
assert.equal(parse('APPNOTES,1,20,20,440:20'),null);

const signals=cases.get('raw').filter(m=>m.kind==='APPRAW');
const c=new Capture();signals.forEach(f=>c.add(f));
assert.equal(c.csv(),'ms,angle,valid\n0,512,1\n20,512,1\n40,513,0\n60,514,1\n');
const f=(seq,ms,raw=4,valid=1)=>({seq,ms,raw,valid});
const loss=new Capture();
for (const p of [f(0xfffffffe,0xffffffea),f(0xffffffff,0xfffffffe),f(0,18),f(3,78),f(4,190)])loss.add(p);
assert.deepEqual(loss.rows.map(r=>[r[0],r[2]]),[[0,1],[20,1],[40,1],[41,0],[100,1],[101,0],[212,1]]);
assert.equal(loss.gaps,2);
assert.ok(!loss.add(f(4,190)));assert.ok(!loss.add(f(0,0)));assert.ok(loss.ended);
const crowded=new Capture();crowded.add(f(7,0));crowded.add(f(9,1));
assert.deepEqual(crowded.rows,[[0,4,1],[1,4,0]]);
const sameMs=new Capture();sameMs.add(f(1,0));sameMs.add(f(2,0));sameMs.add(f(3,20));
assert.deepEqual(sameMs.rows,[[0,4,1],[1,-1,0],[20,4,1]]);
if(process.argv[3]){
 const replay=require(path.resolve(process.argv[3]));
 for(const capture of [c,loss,crowded,sameMs])assert.equal(replay.parse(capture.csv(),'raw12').length,capture.rows.length);
}
console.log('PASS accessible browser protocol: real app frames, virtual 75→76 pending/ACK, 72 matrix/game cells, 19 notes, link loss and wrap/loss-safe replay CSV');
