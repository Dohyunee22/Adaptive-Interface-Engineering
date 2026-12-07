

(() => {
'use strict';
const compiled={};
async function createCore(legacy=false){
  const key=legacy?'legacy':'click';
  if(!compiled[key]){
    const bytes=Uint8Array.from(atob(legacy?DialReplayWasm:DialClickWasm),c=>c.charCodeAt(0));
    compiled[key]=WebAssembly.compile(bytes);
  }
  const e=(await WebAssembly.instantiate(await compiled[key],{})).exports;
  e.__wasm_call_ctors();
  return e;
}
const decoder=new TextDecoder();
const str=(e,p)=>{const data=new Uint8Array(e.memory.buffer);return decoder.decode(data.subarray(p,data.indexOf(0,p)));};
function frame(e) {
  const page=e.get(0),phase=e.webGamePhase(),state=e.get(16),healthy=!!e.webHealthy();
  const f={heading:str(e,e.text(0)),value:str(e,e.text(1)),subtitle:str(e,e.text(2)),detail:str(e,e.text(3)),footer:str(e,e.text(4)),large:!!e.get(25),
    theme:e.get(4),ring:!!e.get(8),gauge:e.get(9),glyph:e.get(10),tone:e.get(11),footerTone:e.get(12),ringTone:e.get(13),bars:e.viewBars(),
    blank:!!e.get(22),sensorHealthy:healthy,graph:!!e.get(23),samples:Array.from({length:e.get(24)},(_,i)=>e.sample(i)),
    gameVisible:phase!==0,gamePhase:phase,gameScore:e.webGameScore(),gameLines:e.webGameLines(),gameNext:e.webGameNext(),gameReason:e.webGameReason(),gameStatus:!healthy?2:state<2?1:0};
  f.clickMode=!!e.arcadeInfo(8);f.arcadePaused=!!e.arcadeInfo(0);f.charge=e.arcadeInfo(1);f.combo=e.arcadeInfo(2);
  f.shipColumn=e.arcadeInfo(3);f.pulseColumn=e.arcadeInfo(4);f.pulseRow=e.arcadeInfo(5);f.pulseLife=e.arcadeInfo(6);
  f.arcadeEvent=e.arcadeInfo(7);f.ghost=Array.from({length:12},(_,y)=>e.arcadeRow(y,0));
  f.activePiece=Array.from({length:12},(_,y)=>e.arcadeRow(y,1));
  if(phase)f.game=Array.from({length:12},(_,y)=>Array.from({length:6},(_,x)=>e.webGameCell(x,y)));
  return f;
}
function audioPlayer(){
 let ctx=null,enabled=false,nodes=[];
 function clear(){for(const n of nodes){try{n.stop();}catch{}} nodes=[];}
 return {
   get enabled(){return enabled;},
   async on(){if(!ctx)ctx=new AudioContext();await ctx.resume(); enabled=ctx.state==='running';return enabled;},
   async off(){enabled=false;clear();if(ctx)await ctx.suspend();},
   clear,
   play(notes){
     clear();if(!enabled||!ctx)return;
     let at=ctx.currentTime+0.015;
     for(const [hz,ms] of notes){
       if(hz && ms){const osc=ctx.createOscillator(),amp=ctx.createGain();osc.type='square';osc.frequency.value=hz; amp.gain.value=.025;
         osc.connect(amp).connect(ctx.destination);osc.start(at);osc.stop(at+ms/1000);nodes.push(osc);}
       at+=ms/1000;
     }
   },
   close(){clear();enabled=false;if(ctx){ctx.close().catch(()=>{});ctx=null;}}
 };
}
async function create(onData) {
 const e=await createCore(),origin=performance.now(),player=audioPlayer();let raw=0,valid=true;
 let interval=null,lastSound=0,lastPending=false,pendingLevel=null,ack=null,ackCount=0,saved=0,movement=0;
 const store='DialBench-V2-local';
 const now=()=>Math.floor(performance.now()-origin)>>>0;
 try{const settings=JSON.parse(localStorage.getItem(store));if(Array.isArray(settings)&&settings.length===10){settings.forEach((v,i)=>e.loadByte(i,v));e.loadSettings();}}catch{}
 e.replayInit(now());
 const sense=()=>e.replayAngle(raw,Number(valid),0,now());
 function render(){
   e.projectIfDirty();
   const state=e.get(16),actual=state?e.get(1):null,desired=state?e.get(2):null;
   if(state===1)pendingLevel=desired;
   if(lastPending&&state===2&&pendingLevel===actual)ack={request:++ackCount,level:actual,duty:Math.floor((actual*255+50)/100)};
   if(!state)ack=null;
   lastPending=state===1;
   const notes=Array.from({length:e.get(18)},(_,i)=>[e.audioHz(i),e.audioMs(i)]);
   if(lastSound!==e.get(17)){lastSound=e.get(17);player.play(notes);}
   if(saved!==e.saveRev()){saved=e.saveRev();try{localStorage.setItem(store,JSON.stringify(Array.from({length:10},(_,i)=>e.savedByte(i))));e.saveStatus(1);}catch{e.saveStatus(0);}}
   const f=frame(e);
   const gamePlaying=f.gamePhase===1&&!f.arcadePaused;
   onData({f,gameKind:f.clickMode&&f.gamePhase?1:0,gamePhase:f.gamePhase,gameVisible:f.gameVisible,blank:f.blank,quiet:!!e.get(28),timeLocked:!!e.webTimeLocked(),clickMode:f.clickMode,arcadePaused:f.arcadePaused,gamePlaying,
     charge:f.charge,combo:f.combo,shipColumn:f.shipColumn,pulseColumn:f.pulseColumn,pulseRow:f.pulseRow,pulseLife:f.pulseLife,arcadeEvent:f.arcadeEvent,
     gameScore:f.gameScore,gameLines:f.gameLines,ghost:f.ghost,activePiece:f.activePiece,
     timerRunning:!!e.get(29),stopwatchRunning:!!e.get(30),timerRemainingMs:e.webRemaining(),timerSpanMs:e.webFocusSpan(),stopwatchMs:e.webElapsed(),page:e.get(0),option:e.get(7),editing:!!e.get(5),armed:!!e.get(6),actual,desired,pending:state===1,step:e.get(3),healthy:!!e.webHealthy(),
     linked:state!==0,raw,movement,ack,level:actual,duty:actual===null?null:Math.floor((actual*255+50)/100),audioOn:player.enabled,
     pixels:e.webMatrixAvailable()?Array.from({length:72},(_,i)=>e.pixel(i)):null,notes,revision:e.get(17),notice:str(e,e.text(5))});
 }
 const tick=()=>{sense();render();};
 function button(code){sense();const ok=e.pressButton(code,now());render();return ok;}
 function turn(n){if(!n)return 0;movement++;return button(n<0?0:1);}
 function select(p){sense();const ok=e.webHealthy()&&e.get(16)===2&&e.webSelect(p,now());render();return ok;}
 function option(i){sense();const ok=e.selectOption(e.get(0),i,now());render();return ok;}
 function inputMode(on){sense();const ok=e.setInputMode(Number(on),now());render();return ok;}
 tick();interval=setInterval(tick,45);
 return {
   turn,select,option,button,inputMode,raw(value){raw=Math.max(0,Math.min(4095,Math.trunc(value)));movement++;tick();},
   brightness(sign){if(e.get(0)!==0&&!select(0))return 0;const ok=e.webTurn(sign,now());if(ok)movement++;render();return ok;},
   lab(k,v){if(k===3)valid=!!v;e.lab(k,v,now());tick();},
   menu(p){return Array.from({length:e.menuCount(p)},(_,i)=>str(e,e.menuLabel(p,i)));},
   async audio(on){if(on)await player.on();else await player.off();render();},
   stop(){clearInterval(interval);interval=null;player.close();}
 };
}
function runClickRoute(e,page,option){
 let t=0;
 const wait=ms=>{while(ms){const delta=Math.min(25,ms);t+=delta;ms-=delta;e.replayAngle(1000,1,0,t,0);}};
 e.replayInit(0);wait(25);
 if(!e.webSelect(page,t)||!e.pressButton(2,t))throw Error('페이지 선택 실패');
 const count=e.menuCount(page),steps=(option-e.get(7)+count)%count;
 for(let i=0;i<steps;++i){wait(175);if(!e.pressButton(1,t))throw Error('방향 입력 거절');}
 wait(2250);
 if(!e.get(5)||e.get(7)!==option)throw Error('버튼을 누르기 전에 선택이 바뀌었습니다.');
 if(!e.pressButton(2,t))throw Error('버튼 선택 거절');
 wait(200);e.projectIfDirty();
 const state=[0,7,5,6,1,2,3,18,29,30].map(k=>e.get(k));
 state.push(e.webRemaining(),e.webElapsed(),e.webGamePhase(),e.webGameScore(),e.webGameLines(),
   e.arcadeInfo(8),e.get(14),e.get(15),e.webGamePhase()?e.webGameNext():0,e.get(17));
 const pixels=Array.from({length:72},(_,i)=>e.pixel(i).toString(16).padStart(2,'0')).join('');
 return state.join(' ')+' '+pixels;
}
async function verifyClick(onProgress){
 if(!Array.isArray(globalThis.DialClickExpected)||DialClickExpected.length!==90)throw Error('버튼 선택 기준값 90개를 읽을 수 없습니다.');
 const result=[];
 const fields=['페이지','항목','편집','진입 대기','적용 밝기','요청 밝기','밝기 단계','음표 수','타이머','스톱워치','남은 시간','경과 시간','게임 상태','점수','줄','입력 방식','매트릭스 모드','매트릭스 값','다음 블록','음향 버전','매트릭스 픽셀'];
 const describe=s=>{const v=s.split(' ');return '페이지 '+v[0]+' · 밝기 '+v[4]+'% · 음표 '+v[7]+' · 게임 '+v[12];};
 for(const [page,option,golden] of DialClickExpected){
   const e=await createCore();let actual='',detail='';
   try{
     actual=runClickRoute(e,page,option);
     if(golden!==actual){const a=actual.split(' '),b=golden.split(' '),k=b.findIndex((v,i)=>v!==a[i]);detail=fields[k]+' 값 불일치';}
   }catch(err){detail=err.message;}
   result.push({page,option,label:str(e,e.menuLabel(page,option)),ok:!detail,detail,expected:describe(golden),actual:actual?describe(actual):'선택 실패'});
   if(result.length%8===0||result.length===90){
     if(onProgress)onProgress(result.length,90);
     await new Promise(done=>{const ch=new MessageChannel();ch.port1.onmessage=()=>{ch.port1.close();ch.port2.close();done();};ch.port2.postMessage(0);});
   }
 }
 return result;
}
async function check(onProgress) {
 const e=await createCore(true);let t=0;const checks=[];
 const test=(label,ok,reason)=>checks.push({label,ok:Boolean(ok),reason});
 e.replayInit(t);e.replayAngle(4090,1,0,t);e.replayAngle(5,1,0,t+=20);
 test('각도 경계 통과',e.replayStatus()===2 && Math.abs(e.replayAngle(6,1,0,t+=20))<=1,'4090 → 5 → 6 counts');
 const routes=await DialMenuPaths.verify(()=>createCore(true),onProgress);
 const misses=routes.filter(r=>!r.ok);
 checks.push({label:'원본 V2 회전·정지 89개 경로',ok:!misses.length,reason:(routes.length-misses.length)+' / '+routes.length+' · 펌웨어 출력 대조',routes});
 const clicks=await verifyClick(onProgress),passes=clicks.filter(r=>r.ok).length;
 checks.push({label:'버튼 선택 90개 경로',ok:passes===90,reason:passes+' / 90 · 펌웨어 상태와 매트릭스 72픽셀 대조',routes:clicks});
 e.webSelect(0,t);t+=130;e.webTurn(1,t);
 const desired=e.get(2),pending=e.get(16)===1 && e.get(1)!==desired; e.tick(t+=210);
 test('가상 밝기 ACK',pending&&e.get(1)===desired&&e.get(16)===2,'요청 '+desired+'% · 적용 '+e.get(1)+'%');
 const matrix=Array.from({length:72},(_,i)=>e.pixel(i));test('매트릭스 생성',matrix.length===72&&matrix.some(Boolean),'9 × 8 · '+matrix.filter(Boolean).length+'픽셀 점등');
 e.webSelect(7,t);e.webAction(7,0,t);const noteCount=e.get(18);test('확인음 생성',noteCount>0,'음표·쉼표 '+noteCount+'개');
 e.webSelect(13,t);e.webAction(13,1,t);e.tick(t+=1050);test('타이머 상태',e.webTimeLocked()&&e.get(29)&&e.webRemaining()>0,'5분 시작 · 1.05초 경과');
 e.turn(1,t+=125);e.tick(t+=900);e.turn(1,t+=125);
 e.webSelect(15,t);e.webAction(15,1,t);
 test('블록 게임',e.webGamePhase()===1&&Array.from({length:72},(_,i)=>e.webGameCell(i%6,Math.floor(i/6))).some(Boolean),'6 × 12 보드 · 현재 블록');
 e.lab(0,0,t);
 test('수신기 끊김',e.get(16)===0,'Unavailable 상태 진입');
 return checks;
}
globalThis.DialBenchDemo={create,check,verifyClick};
})();
