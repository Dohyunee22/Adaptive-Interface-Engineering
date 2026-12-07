
'use strict';
const {strict:assert}=require('node:assert');
const {spawn}=require('node:child_process');
const {createInterface}=require('node:readline');
const path=require('node:path');
const fs=require('node:fs');
const vm=require('node:vm');
const exec=process.argv[2];
if(!exec)throw new Error('Pass the path to the native ble_sender_console executable.');
const board=spawn(exec,[],{stdio:['pipe','pipe','inherit']});
const pending=[];let lines=[];
createInterface({input:board.stdout}).on('line',line=>{
  if(line==='@DONE'){pending.shift()(lines.filter(Boolean));lines=[];}else lines.push(line);
});
function wire(input){
  return new Promise(resolve=>{pending.push(resolve);board.stdin.write(input+'\n');});
}
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
async function until(match,label){
  for(let i=0;i<130;i++){if(match())return;await pause(60);}
  throw new Error('Timed out: '+label);
}
global.window=global;
if(!global.crypto)global.crypto=require('node:crypto').webcrypto;
global.DialProtocol=require('../accessible/protocol.js');
const service='6e400001-b5a3-f393-e0a9-e50e24dcca9e';
const text=new TextEncoder();
let notify,buffer='',writes=[],active=false;
const tx={addEventListener:(name,fn)=>notify=fn,removeEventListener:()=>notify=null,startNotifications:async()=>{}};
const rx={writeValueWithResponse:async bytes=>{
  assert(bytes.length<=20);writes.push(bytes.length);
  buffer+=Buffer.from(bytes).toString('ascii');
  if(!buffer.endsWith('\n'))return;
  const cmd=buffer.trim();buffer='';
  const response=(await wire(cmd)).join('\n')+'\n';
  const bytesOut=text.encode(response);
  for(let i=0;i<bytesOut.length;i+=19){
    if(notify){const v=bytesOut.subarray(i,i+19);notify({target:{value:new DataView(v.buffer,v.byteOffset,v.length)}});}
  }
}};
const dev={name:'fixture S3',addEventListener(){},removeEventListener(){},gatt:{
 get connected(){return active;},disconnect(){active=false;void wire('@disconnect');},
 connect:async()=>{await wire('@connect');active=true;return {getPrimaryService:async id=>{
    assert.equal(id,service);return {getCharacteristic:async uuid=>uuid.startsWith('6e400002')?rx:tx};
 }};}
}};
function fakePort(){
  let ctrl;
  const port={open:async()=>{
    port.readable=new ReadableStream({start(c){ctrl=c;}});
    port.writable=new WritableStream({write:async bytes=>{
      const response=await wire('@usb '+Buffer.from(bytes).toString().trim());
      ctrl.enqueue(text.encode(response.join('\n')+'\n'));
    }});
  },close:async()=>{}};
  return port;
}
Object.defineProperty(global,'navigator',{configurable:true,value:{
 bluetooth:{requestDevice:async options=>{assert.equal(options.filters[0].services[0],service);return dev;}},
 serial:{requestPort:async()=>fakePort()}
}});
for(const f of ['link.js','kepler.js'])vm.runInThisContext(fs.readFileSync(path.join(__dirname,'../lab',f),'utf8'),{filename:f});
let state={},raw=[],message=[];
const runtime=DialLab.create({onLine:s=>raw.push(s),onUpdate:u=>Object.assign(state,u),onLog:s=>message.push(s)});
function packet(prefix){return raw.filter(x=>x.startsWith(prefix)).at(-1);}
async function verifyMusicAndGame(label){
  await until(()=>state.musicReady,'music capability ('+label+')');
  await runtime.command('APP MUSICPLAY 1');
  await until(()=>/^APPMUSIC,1,0,/.test(packet('APPMUSIC,')||''),'playing '+label);
  await runtime.command('APP MUSICVOL 63');
  await runtime.command('APP MUSICCLICK');
  await until(()=>/^APPMUSIC,1,1,63,/.test(packet('APPMUSIC,')||''),'paused + volume '+label);
  await runtime.command('APP MUSICSTOP');
  await until(()=>/^APPMUSIC,-1,/.test(packet('APPMUSIC,')||''),'music released '+label);
  await runtime.command('APP PAGE 15');await runtime.command('APP ACTION 15 1');
  await runtime.command('APP DOUBLE');
  await until(()=>{const line=packet('APPARCADE,');const p=line&&DialProtocol.parse(line);return p&&p.pulseColumn<6;},'actual arcade shot '+label);
  await runtime.command('APP HOLD');
  await until(()=>{const line=packet('APPARCADE,');return line&&DialProtocol.parse(line)?.arcadePaused;},'actual arcade pause '+label);
  await runtime.command('APP HOLD');
  await until(()=>{const line=packet('APPSTATE,');return line&&DialProtocol.parse(line)?.gamePhase===0;},'actual arcade release '+label);
  assert(/^APPHAPTIC,/.test(packet('APPHAPTIC,')));
  console.log('PASS '+label+' MUSICPLAY/VOL/CLICK/STOP and game DOUBLE/HOLD/HOLD with S3 telemetry');
}
async function main(){
  await runtime.connect('ble');
  await until(()=>state.pixels?.length===72,'virtual matrix');
  assert.equal(state.source,'virtual');assert.equal(state.level,0);
  assert.equal((await wire('@usb APP ROUTE')).find(x=>x.startsWith('APPROUTE')),'APPROUTE,BLE_VIRTUAL');
  runtime.setVirtual({ambient:true,adc:2473});
  await until(()=>/APPCTX,\d+,1,1,2473,1,1,1/.test(packet('APPCTX,')),'owner ADC');
  await runtime.command('APP PAGE 0');await runtime.command('APP ACTION 0 0');
  runtime.setVirtual({ackEnabled:false});
  await runtime.command('APP NEXT');
  await until(()=>state.rx?.request&&state.rx.target===1,'ACK hold');
  assert.equal(state.level,0);assert.equal(state.ack,null);
  runtime.setVirtual({ackEnabled:true});
  await until(()=>state.ack?.level===1,'applied ACK');
  assert.equal(state.duty,3);
  await until(()=>DialProtocol.parse(packet('APPSTATE,')).actual===1,'S3 readback');
  await runtime.command('APP BACK');
  await wire('@wait 1500');
  await runtime.command('APP PAGE 7');
  const menuFile=fs.readFileSync(path.join(__dirname,'../accessible/menus.js'),'utf8');
  vm.runInThisContext(menuFile);
  const menu=window.dialMenuLabels.findIndex(labels=>labels.includes('SECRET MELODY'));
  await runtime.command('APP PAGE '+menu);
  await runtime.command('APP ACTION '+menu+' '+window.dialMenuLabels[menu].indexOf('SECRET MELODY'));
  await until(()=>state.notes?.length===96,'48 notes and 48 rests');
  assert.equal(state.notes.filter(n=>n[0]===0).length,48);
  assert(writes.includes(20));assert(raw.some(s=>s.startsWith('APPEND,')));
  assert(message.some(s=>s.includes('가상 캐플러 ACK')));
  await verifyMusicAndGame('BLE');
  await runtime.disconnect();assert.equal(state.connected,false);
  await runtime.connect('usb');
  await until(()=>state.source==='virtual'&&state.pixels?.length===72,'USB virtual matrix');
  assert.equal(state.usbSensors,true);assert.equal(state.route,'USB');
  await verifyMusicAndGame('USB');
  assert.equal((await wire('@usb APP ROUTE')).find(x=>x.startsWith('APPROUTE')),'APPROUTE,USB');
  runtime.setVirtual({ambient:true,adc:1995,ackEnabled:false});
  await until(()=>/APPCTX,\d+,1,1,1995,1,1,1/.test(packet('APPCTX,')),'USB virtual ADC');
  await runtime.command('APP PAGE 0');await runtime.command('APP ACTION 0 0');await runtime.command('APP NEXT');
  await until(()=>state.rx?.request&&state.rx.target>0,'USB pending ACK');
  assert.equal(state.ack,null);const expected=state.rx.target;runtime.setVirtual({ackEnabled:true});
  await until(()=>state.ack?.level===expected,'USB ACK');assert.equal(state.duty,Math.round(expected*255/100));
  await runtime.disconnect();assert.equal(state.connected,false);
  console.log('PASS USB virtual receiver: firmware identity, owned lease, ADC 1995, 72 pixels, withheld/confirmed brightness ACK, PWM and release.');
  await wire('@connect');
  assert((await wire('APP ROLE KEPLER')).includes('OK APP ROLE'));
  assert((await wire('APP RXOPEN 1024 25')).includes('OK APP RX'));
  assert((await wire('APP RXSENS 1024 -1 1 1')).includes('OK APP RX'));
  await runtime.connect('serial');
  await until(()=>state.source==='physical'&&state.level===25,'physical source detection');
  assert.equal(state.ack,null);
  await runtime.command('APP PAGE 0');await runtime.command('APP ACTION 0 0');await runtime.command('APP NEXT');
  const frame=(await wire('APP RXSTATUS')).find(s=>s.startsWith('APPRX,')).split(',');
  const req=Number(frame[3]),target=Number(frame[4]);assert(req&&target===26);
  assert((await wire('APP RXACK 1024 '+req+' '+target)).includes('OK APP RX'));
  await until(()=>state.ack?.request===req&&state.ack?.level===target,'physical source last ACK');
  assert.equal(state.pixels,null);assert.equal(state.notes,null);
  await wire('@disconnect');await until(()=>!state.linked&&state.level===null,'physical loss invalidated');
  await runtime.disconnect();

  let paused=false,known=true,commands=[];
  navigator.serial.requestPort=async()=>{
    let input;
    const port=fakePort();
    port.open=async()=>{
      port.readable=new ReadableStream({start(controller){input=controller;}});
      port.writable=new WritableStream({write:bytes=>{
        const cmd=Buffer.from(bytes).toString().trim();commands.push(cmd);
        let answer='ERR KEPLER COMMAND';
        if(known&&cmd==='STATUS')answer='KEPLER STATUS '+(paused?'PAUSED':'SCANNING')+' level=25 matrix=1 buzzer=1';
        if(known&&cmd==='PAUSE'){paused=true;answer='OK KEPLER PAUSE';}
        if(known&&cmd==='RESUME'){paused=false;answer='OK KEPLER RESUME';}
        input.enqueue(text.encode(answer+'\n'));
      }});
    };
    return port;
  };
  assert.equal(await DialLab.keplerControl('PAUSE'),'OK KEPLER PAUSE');
  assert.equal(await DialLab.keplerControl('RESUME'),'OK KEPLER RESUME');
  known=false;
  await assert.rejects(DialLab.keplerControl('PAUSE'),/ERR KEPLER COMMAND/);
  assert.deepEqual(commands,['STATUS','PAUSE','STATUS','RESUME','STATUS']);
  console.log('PASS Kepler USB handover buttons verify receiver identity before PAUSE or RESUME.');
  console.log('PASS browser BLE (20-byte writes / 19-byte notifications) and serial monitor against shipping S3 host fixture: live route identity, 72 pixels, ADC 2473, withheld and confirmed ACK, 48 notes + 48 rests, physical-only receipt and disconnect.');
}
main().catch(e=>{console.error(e);console.error(message.slice(-8),packet('APPRX,'),packet('APPINFO,'));process.exitCode=1;}).finally(async()=>{
  await runtime.disconnect();board.stdin.end();board.kill();
});
