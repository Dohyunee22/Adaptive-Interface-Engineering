'use strict';
const assert=require('node:assert/strict');const {create,parse}=require('../replay.cjs');
(async()=>{
 assert.deepEqual(parse('ms,angle,valid\n0,90,1\n50,,0','degrees'),[{t:0,raw:1024,v:true},{t:50,raw:-1,v:false}]);
 for(const text of ['ms,angle,valid\n0,360,1','ms,angle,valid\n0,,1','ms,angle,valid\n50,2,1\n50,3,1'])assert.throws(()=>parse(text,'degrees'));
 let e=await create();e.replayInit(0);let t=0,raw=4000;
 const sample=(a,dt=50,v=1)=>{raw=a;return e.replayAngle(a,v,0,t+=dt)};
 const hold=(ms)=>{for(let i=0;i<ms/50;i++)sample(raw);};
 assert.equal(e.replayAngle(raw,1,0,0),0);assert.equal(sample(250),1);assert.equal(e.get(0),13); // Timer
 hold(1550);assert.equal(e.get(5),1);assert.equal(sample(600),1);assert.equal(e.get(7),1);hold(2050);assert.equal(e.get(29),1);assert.equal(e.webTimeLocked(),1);
 assert.equal(sample(150),-1);assert.equal(e.get(29),0);hold(850);sample(650);assert.equal(e.get(0),14); // Stopwatch
 sample(1000,150);assert.equal(e.replayStatus(),1);assert.equal(e.get(0),14); // rebase after gap
 sample(-1,50,0);assert.equal(e.replayStatus(),0);assert.equal(e.webHealthy(),0);sample(2000);assert.equal(e.replayStatus(),1);assert.equal(e.webHealthy(),1);assert.equal(e.get(0),14);
 e=await create();e.replayInit(0);t=0;raw=1000;e.replayAngle(raw,1,0,t);sample(650);assert.equal(e.get(0),11);hold(150);sample(1000);assert.equal(e.get(0),0);hold(1550);assert.equal(e.get(5),1);sample(1140);assert.equal(e.get(2),76);hold(250);assert.equal(e.get(1),76);
 console.log('PASS: CSV validation, raw wrap → Timer, dwell/action, stop → Stopwatch, gap/recovery, Light navigation and virtual ACK');
})().catch(e=>{console.error(e);process.exitCode=1});
