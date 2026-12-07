'use strict';
const fs=require('node:fs'), path=require('node:path');
async function create(){
 const e=(await WebAssembly.instantiate(fs.readFileSync(path.join(__dirname,'simulation/angle_replay.wasm')),{})).instance.exports;
 e.__wasm_call_ctors(); return e;
}
const names=['Light','Environment','Trend','Control','Suggestion','Network','Sensor','Accessibility','Favorites','Activity','Performance','System','Guide','Timer','Stopwatch','Blocks'];
function parse(csv,unit){
 const lines=csv.trim().split(/\r?\n/);if(lines.shift()!=='ms,angle,valid')throw Error('Expected header ms,angle,valid');
 let prev=-1;
 return lines.map((line,i)=>{
  const c=line.split(',').map(x=>x.trim());if(c.length!==3||!/^\d+$/.test(c[0])||!['0','1'].includes(c[2]))throw Error(`Invalid CSV line ${i+2}`);
  const t=Number(c[0]);if(!Number.isSafeInteger(t)||t>0xffffffff||t<=prev)throw Error(`Timestamp must increase, uint32 milliseconds, line ${i+2}`);prev=t;
  const v=c[2]==='1';if(v&&!/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(c[1]))throw Error(`Invalid angle line ${i+2}`);
  const a=Number(c[1]);let raw=-1;
  if(v){if(unit==='raw12'&&Number.isInteger(a)&&a>=0&&a<4096)raw=a;else if(unit==='degrees'&&Number.isFinite(a)&&a>=0&&a<360)raw=Math.floor(a*4096/360);else throw Error(`Angle outside ${unit} range, line ${i+2}`);}
  return {t,raw,v};
 });
}
async function main(){
 const [file,unit='raw12',direction='normal']=process.argv.slice(2);
 if(!file||!['raw12','degrees'].includes(unit)||!['normal','reverse'].includes(direction))throw Error('Usage: node replay.cjs FILE.csv raw12|degrees normal|reverse');
 const samples=parse(fs.readFileSync(file,'utf8'),unit);if(!samples.length)throw Error('Empty trace');
 const e=await create();e.replayInit(samples[0].t);console.log('ms,raw,valid,status,clicks,motion,page,editing,requested_virtual,applied_virtual,timer_running,stopwatch_running,game_phase');
 for(const {t,raw,v} of samples){const n=e.replayAngle(raw,+v,+(direction==='reverse'),t);console.log([t,raw,+v,['invalid','baseline','tracking'][e.replayStatus()],n,e.replayMoved(),names[e.get(0)]??'Unknown',e.get(5),e.get(2),e.get(1),e.get(29),e.get(30),e.webGamePhase()].join(','));}
}
module.exports={create,parse};if(require.main===module)main().catch(e=>{console.error(e.message);process.exitCode=1});
