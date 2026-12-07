'use strict';
(async () => {
 const $=id=>document.getElementById(id);
 const bytes=Uint8Array.from(atob(DialReplayWasm),c=>c.charCodeAt(0));
 const e=(await WebAssembly.instantiate(bytes,{})).instance.exports;
 e.__wasm_call_ctors();
 const pages=['조명','환경','조도 기록','조작 감도','추천','연결','센서 상태','접근성·음향','즐겨찾기','활동','성능','시스템','안내','타이머','스톱워치','블록 게임'];
 const browse=[0,13,14,9,15,1,3,4,5,7,12,8,2,10,6,11];
 const text=ptr=>{const v=new Uint8Array(e.memory.buffer);return new TextDecoder().decode(v.subarray(ptr,v.indexOf(0,ptr)));};
 let offset=0,now=()=>Math.floor(performance.now()+offset)>>>0;
 let raw=0,oldPage=-1,lastFrame='',savedRev=0,playRev=-1,ctx=null,nodes=[];
 const storageKey='AccessibleDialWhiteV2StudioSettings';
 try{
   const saved=JSON.parse(localStorage.getItem(storageKey));
   if(Array.isArray(saved)&&saved.length===10){saved.forEach((v,i)=>e.loadByte(i,v));e.loadSettings();}
 }catch{}
 e.replayInit(now());
 const bootEnd=performance.now()+900;
 const sense=()=>e.replayAngle(raw,Number($('healthy').checked),0,now());
 sense();
 for(const id of browse)$('page').add(new Option(pages[id],id));
 const message=value=>{$('notice').textContent=value;};
 function save(){
   if(savedRev===e.saveRev())return;
   savedRev=e.saveRev();
   try {localStorage.setItem(storageKey,JSON.stringify(Array.from({length:10},(_,i)=>e.savedByte(i))));e.saveStatus(1);}
   catch {e.saveStatus(0);}
 }
 function refreshOptions(page){
   if(page===oldPage)return;
   $('page').value=String(page);oldPage=page;
   $('option').options.length=0;
   for(let i=0;i<e.menuCount(page);i++)$('option').add(new Option(text(e.menuLabel(page,i)),i));
   $('option').disabled=!$('option').length;
   $('apply').disabled=!$('option').length;
 }
 function sound(){
   const rev=e.get(17);
   if(rev===playRev)return;
   playRev=rev;
   for(const n of nodes){try{n.stop();}catch{}}
   nodes=[];
   if(!ctx||ctx.state!=='running')return;
   let at=ctx.currentTime+0.015;
   for(let i=0;i<e.get(18);i++){
     const hz=e.audioHz(i), length=e.audioMs(i)/1000;
     if(hz>0 && length>0){
       const osc=ctx.createOscillator(),g=ctx.createGain();
       osc.type='square';osc.frequency.value=hz;g.gain.value=0.03;
       osc.connect(g).connect(ctx.destination);osc.start(at);osc.stop(at+length);nodes.push(osc);
     }
     at+=length;
   }
 }
 function paint(){
   const page=e.get(0),glyph=e.get(10),phase=e.webGamePhase(),state=e.get(16);
   const f={heading:text(e.text(0)),value:text(e.text(1)),subtitle:text(e.text(2)),detail:text(e.text(3)),footer:text(e.text(4)),
     theme:e.get(4),ring:!!e.get(8),gauge:e.get(9),glyph,tone:e.get(11),footerTone:e.get(12),ringTone:e.get(13),
     bars:page===3?({1:1,10:3,25:5}[e.get(3)]||0):3,large:!!e.get(25),
     blank:!!e.get(22),sensorHealthy:!!e.webHealthy(),graph:!!e.get(23),samples:Array.from({length:e.get(24)},(_,i)=>e.sample(i)),
     gameVisible:phase!==0,gamePhase:phase,gameReason:e.webGameReason(),gameScore:e.webGameScore(),gameLines:e.webGameLines(),gameNext:e.webGameNext(),
     gameStatus:!e.webHealthy()?2:state<=1?1:0};
   if(phase)f.game=Array.from({length:12},(_,y)=>Array.from({length:6},(_,x)=>e.webGameCell(x,y)));
   const key=performance.now()<bootEnd?'boot':JSON.stringify(f);
   if(key!==lastFrame){
     if(key==='boot')WhiteLCD.boot($('lcd'));else WhiteLCD.draw($('lcd'),f);
     $('lcdText').textContent=key==='boot'?'Accessible Dial · White Edition':phase?'BLOCKS · '+f.gameScore:[f.heading,f.value,f.footer].filter(Boolean).join(' · ');
     lastFrame=key;
   }
   refreshOptions(page);save();sound();
   for(const [id,k] of [['actual',1],['desired',2],['step',3]])$(id).textContent=(k!==3&&state===0)?'—':e.get(k)+'%';
   const g=$('matrix').getContext('2d');
   g.fillStyle='#191919';g.fillRect(0,0,126,112);
   for(let i=0;i<72;i++){
     const v=e.pixel(i);g.fillStyle=v?'rgb('+Math.min(255,65+v*3)+','+Math.min(218,45+v*2)+',54)':'#363530';
     g.fillRect((i%9)*14+2,Math.floor(i/9)*14+2,10,10);
   }
 }
 const turn=n=>{e.turn(n,now());sense();paint();};
 function fast(ms){

   for(let d=0;d<ms;){const delta=Math.min(30,ms-d);offset+=delta;d+=delta;sense();}
 }
 function quick(page,option){
   if(page!==0&&page!==9)return e.webAction(page,option,now());
   if(!e.webHealthy()||e.get(16)!==2||e.webTimeLocked()||e.webGamePhase())return 0;
   if(!e.webSelect(page,now()))return 0;
   turn(1);fast(135);turn(-1);fast(1550);
   if(!e.get(5)||e.get(0)!==page)return 0;
   if(page===0)return 1;
   let d=(option-e.get(7)+e.menuCount(page))%e.menuCount(page);
   if(d===0){turn(1);fast(135);turn(-1);}
   else while(d-->0){fast(135);turn(1);}
   fast(2050);return 1;
 }
 $('apply').onclick=()=>{const ok=quick(e.get(0),Number($('option').value));paint();message(ok?(text(e.text(5))||'동작 입력됨'):'현재 상태에서 이 동작을 실행할 수 없습니다.');};
 function select(p){if(!e.webSelect(p,now()))message('진행 중인 세션을 다이얼로 종료한 후 이동하세요.');else message('');$('page').value=String(e.get(0));paint();}
 $('page').onchange=()=>select(Number($('page').value));$('home').onclick=()=>select(0);
 $('left').onclick=()=>turn(-1);$('right').onclick=()=>turn(1);
 $('restart').onclick=()=>location.reload();
 document.addEventListener('keydown',ev=>{
   if(ev.target.matches('select,input,textarea'))return;
   if(ev.key==='ArrowLeft'||ev.key==='ArrowRight'){ev.preventDefault();turn(ev.key==='ArrowLeft'?-1:1);}
 });
 $('lcd').addEventListener('wheel',ev=>{ev.preventDefault();if(ev.deltaY)turn(Math.sign(ev.deltaY));},{passive:false});
 function setRaw(v){raw=(v%4096+4096)%4096;$('raw').value=raw;$('angleValue').textContent=(raw*360/4096).toFixed(1)+'°';sense();paint();}
 $('raw').oninput=()=>setRaw(Number($('raw').value));
 const rad=ev=>{const b=$('lcd').getBoundingClientRect();return Math.atan2(ev.clientY-b.top-b.height/2,ev.clientX-b.left-b.width/2);};
 let previous=null,remainder=0;
 $('lcd').onpointerdown=ev=>{$('lcd').setPointerCapture(ev.pointerId);previous=rad(ev);remainder=0;};
 $('lcd').onpointermove=ev=>{if(previous===null)return;const a=rad(ev);let d=a-previous;if(d>Math.PI)d-=2*Math.PI;if(d< -Math.PI)d+=2*Math.PI;previous=a;remainder+=d*4096/(2*Math.PI);const ticks=Math.trunc(remainder);remainder-=ticks;if(ticks)setRaw(raw+ticks);};
 $('lcd').onlostpointercapture=()=>{previous=null;};
 for(const [id,k] of [['link',0],['ambient',1],['healthy',3],['matrixOn',4],['soundOn',5]])
   $(id).onchange=()=>{e.lab(k,+$(id).checked,now());sense();paint();};
 $('adc').oninput=()=>{$('adcValue').textContent=$('adc').value;e.lab(2,Number($('adc').value),now());paint();};
 $('audio').onclick=async()=>{
   try {
     if(!ctx)ctx=new AudioContext();
     if(ctx.state==='running' && $('audio').dataset.on==='yes'){
       await ctx.suspend();$('audio').dataset.on='no';$('audio').textContent='확인음 듣기';$('soundState').textContent='브라우저 오디오 꺼짐';
     } else {await ctx.resume();$('audio').dataset.on='yes';$('audio').textContent='음소거';$('soundState').textContent='가상 수신기 음향 켜짐';}
   } catch {message('브라우저가 오디오를 열 수 없습니다.');}
 };
 $('lab').removeAttribute('inert');$('engine').textContent='원본 V2 각도·메뉴 엔진 · 가상 수신기 · 실제 모터 출력 없음';
 paint();setInterval(()=>{sense();paint();},35);
})().catch(err=>{document.getElementById('engine').textContent='시뮬레이터 시작 실패 · '+err.message;});
