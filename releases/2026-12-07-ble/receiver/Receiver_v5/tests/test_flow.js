const fs=require('fs'),assert=require('assert');
for(const name of ['node_red_flow.json','node_red_lab_dashboard.json']){
 const nodes=JSON.parse(fs.readFileSync(name)); const map=new Map(nodes.map(n=>[n.id,n])); assert.equal(map.size,nodes.length);
 for(const n of nodes){for(const wire of n.wires||[])for(const id of wire)assert(map.has(id),id);if(n.type==='function')new Function('msg','flow','node',n.func);if(n.broker&&n.type!=='mqtt-broker')assert(map.has(n.broker));}
 for(const n of nodes){if(n.type==='ui_slider')assert.equal(n.step,1);if(n.type==='template'&&n.template.includes('id="slider"'))assert(n.template.includes('step="1"'));}
 const store=new Map(),flow={get:k=>store.get(k),set:(k,v)=>store.set(k,v)};const run=(id,msg)=>new Function('msg','flow','node',map.get(id).func)(msg,flow,{});
 const command=v=>run('commandfn',{payload:{value:v}});
 assert.equal(command(50)[1].statusCode,503);assert.equal(run('virtual',{payload:50}),null);
 run('availfn',{payload:'online'});assert.equal(command(50)[1].statusCode,503);
 const q=run('queryfn',{})[0].payload;
 const sync={value:50,seq:q.seq,request_source:q.source,status:'synced',source:'light',duty:128,boot:'1234abcd',revision:5,applied_seq:17,applied_source:'dial'};
 assert.equal(run('syncfn',{payload:{...sync,seq:(q.seq+1)>>>0}}),null);
 assert.equal(command(50)[1].statusCode,503);assert.equal(run('syncfn',{payload:sync,retain:true}),null);assert(run('syncfn',{payload:sync}));assert.equal(store.get('applied').seq,17);
 assert.equal(run('virtual',{payload:50}).payload.value,50);assert.equal(run('virtual',{payload:37}).payload.value,37);assert.equal(run('virtual',{payload:150}),null);
 let [cmd,reply]=command(75);assert.equal(reply.statusCode,202);assert.equal(cmd.payload.value,75);assert.equal(cmd.payload.boot,'1234abcd');assert.equal(store.get('applied').value,50);
 for(const value of [-1,101,1.5,'50',null,true])assert.equal(command(value)[1].statusCode,400);
 const good={value:75,seq:cmd.payload.seq,status:'applied',source:'light',duty:191,boot:'1234abcd',revision:6,request_source:cmd.payload.source};
 assert(run('statefn',{payload:JSON.stringify(good)}));assert.equal(store.get('applied').value,75);
 assert.equal(run('statefn',{payload:{...good,value:90}}),null);assert.equal(run('statefn',{payload:{...good,status:'rejected'}}),null);
 assert.equal(run('statefn',{payload:{...good,revision:5}}),null);assert.equal(run('statefn',{payload:{...good,revision:7,request_source:'bad space'}}),null);assert.equal(run('statefn',{payload:{...good,revision:7,request_source:'dial\n'}}),null);assert.equal(run('statefn',{payload:{...good,revision:7,boot:'1234abcd\n'}}),null);
 const qBad=run('queryfn',{})[0].payload;assert.equal(run('syncfn',{payload:{...sync,seq:qBad.seq,request_source:qBad.source,revision:6,value:50}}),null);assert.equal(command(25)[1].statusCode,503);
 const qFix=run('queryfn',{})[0].payload;assert(run('syncfn',{payload:{...sync,seq:qFix.seq,request_source:qFix.source,revision:6,value:75,duty:191,applied_seq:good.seq,applied_source:good.request_source}}));assert.equal(store.get('applied').value,75);

 assert.equal(run('statefn',{payload:good}),null);assert(store.get('freshUntil')>Date.now());
 for(const conflict of [{...good,value:80,duty:204},{...good,seq:(good.seq+1)>>>0},{...good,request_source:'another_dial'}]){
  assert.equal(run('statefn',{payload:conflict}),null);
  assert.equal(command(25)[1].statusCode,503,'conflicting equal revision must invalidate lease');
  assert.equal(run('virtual',{payload:25}),null);
  if(map.has('native_cmd'))assert.equal(run('native_cmd',{payload:25}),null);
  const qRecover=run('queryfn',{})[0].payload;
  assert(run('syncfn',{payload:{...sync,seq:qRecover.seq,request_source:qRecover.source,revision:6,value:75,duty:191,applied_seq:good.seq,applied_source:good.request_source}}));
 }
 assert.equal(run('rawbad',{}) .payload.value,150);

 assert.equal(run('statefn',{payload:{...good,boot:'aaaa0000',revision:1}}),null);assert.equal(command(25)[1].statusCode,503);
 const q2=run('queryfn',{})[0].payload;assert(run('syncfn',{payload:{...sync,boot:'aaaa0000',revision:1,seq:q2.seq,request_source:q2.source}}));
 assert.equal(command(25)[1].statusCode,202);
 const latest=command(25)[0].payload;assert.equal(latest.boot,'aaaa0000');
 const rejection={status:'rejected',reason:'session_mismatch',request_source:latest.source,seq:latest.seq};
 assert.equal(run('errorfn',{payload:{reason:'session_mismatch'}}),null);
 run('errorfn',{payload:{...rejection,request_source:'dial'}});assert(store.get('freshUntil')>Date.now());
 run('errorfn',{payload:{...rejection,seq:(latest.seq+1000)>>>0}});assert(store.get('freshUntil')>Date.now());
 const newer=run('virtual',{payload:30}).payload;assert.notEqual(newer.seq,latest.seq);
 if(map.has('native_cmd')){
  const native=run('native_cmd',{payload:41}).payload;
  assert((store.get('recentControls')||[]).some(x=>x.seq===native.seq&&x.source===native.source&&x.boot===native.boot),'native dashboard request must be tracked');
 }

 run('errorfn',{payload:rejection,retain:true});assert(store.get('freshUntil')>Date.now());run('errorfn',{payload:rejection});assert.equal(command(25)[1].statusCode,503);assert.equal(run('virtual',{payload:25}),null);
 store.set('freshUntil',Date.now()-1);assert.equal(command(25)[1].statusCode,503);
 assert.equal(run('rawbad',{}),null);assert.equal(run('rawdup',{}),null);
 const qClock=run('queryfn',{})[0].payload;
 store.get('queryPending').at=Date.now()+60000;
 assert.equal(run('syncfn',{payload:{...sync,seq:qClock.seq,request_source:qClock.source,boot:'aaaa0000',revision:1}}),null);
 const qClockFix=run('queryfn',{})[0].payload;assert.notEqual(qClockFix.seq,qClock.seq);
 assert(run('syncfn',{payload:{...sync,seq:qClockFix.seq,request_source:qClockFix.source,boot:'aaaa0000',revision:1}}));
 const qIdentity=run('queryfn',{})[0].payload;
 assert.equal(run('syncfn',{payload:{...sync,seq:qIdentity.seq,request_source:qIdentity.source,boot:'aaaa0000',revision:1,applied_seq:18}}),null);
 assert.equal(command(25)[1].statusCode,503);
 store.set('freshUntil',Date.now()+6000);store.set('applied',null);
 assert.equal(command(25)[1].statusCode,503);assert.equal(run('virtual',{payload:25}),null);
 if(map.has('native_cmd'))assert.equal(run('native_cmd',{payload:25}),null);
 assert.equal(run('statusfn',{}).payload.verified,false);
 run('brokerstatusfn',{status:{fill:'red'}});assert.equal(command(25)[1].statusCode,503);
 console.log('PASS:',name,'graph, JS, correlated sync, stale/old revision, reboot, input, state-only, offline guards, native tracking, retained replies, clock rollback, identity, equal revision conflict/recovery and missing state');
}
