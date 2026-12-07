'use strict';
(() => {
const $=id=>document.getElementById(id);
const names=['밝기','환경','조도 기록','조작 감도','추천','연결','센서 상태','접근성·음향','즐겨찾기','활동','성능','시스템','안내','타이머','스톱워치','블록 게임'];
const order=[0,13,14,9,15,1,3,4,5,7,12,8,2,10,6,11];
const guides={
 offline:['화면 오른쪽의 ‘밝기 +’를 눌러 요청값과 적용값, 가상 PWM이 함께 바뀌는지 확인하세요.','왼쪽 버튼이나 원형 화면으로 다이얼을 돌리세요. 돌려 항목을 고르고 다이얼 버튼을 눌러 선택하세요. 자동 선택은 입력 방식에서 켤 수 있습니다.','페이지에서 타이머·블록 게임을 고르거나, 기능 검증에서 별도 가상 세션을 시험하세요.'],
 usb:['S3를 데이터 통신이 되는 USB 케이블로 연결하고 Arduino IDE의 시리얼 모니터를 닫으세요.','‘S3 USB 연결’을 누르고 S3 포트를 선택하세요. 앱이 꺼져 있으면 ‘앱 켜기’를 누르세요.','밝기 +를 눌러 가상 적용값·PWM·ACK 번호를 확인하세요. 연결 방식을 바꾸면 이전 수신기 세션을 해제합니다.'],
 ble:['BLE 송신기 펌웨어가 올라간 햅틱 다이얼에 전원을 공급하세요. 실물 케플러가 이미 붙어 있다면 전원을 끄거나 ‘입력·연결 조건’에서 연결을 양보하세요.','‘다이얼 BLE 연결’을 누르고 HapticDial-V2를 선택하세요. 앱이 꺼져 있으면 ‘앱 켜기’를 누르세요.','실물 노브로 밝기를 조절하거나 화면의 밝기 버튼을 누르세요. 가상 케플러의 ACK와 RGB·매트릭스를 확인하세요. 소리는 ‘소리 켜기’ 후 새 확인음 요청에서 들을 수 있습니다.'],
 serial:['햅틱에는 BLE 송신기 펌웨어, 케플러에는 BLE 중앙 장치 펌웨어를 업로드하세요. 두 보드에 전원을 공급하고 브라우저의 가상 수신기 연결을 해제하세요.','두 보드는 BLE로 직접 통신합니다. 화면에서 확인하려면 햅틱 ESP32-S3를 USB로 연결하고 ‘S3 USB 모니터’에서 S3 포트를 선택하세요.','실물 다이얼을 돌려 화면의 수신 경로와 최근 ACK를 확인하세요. LED·매트릭스와 부저는 케플러에서 직접 확인한 뒤 검증란에 표시하세요.']
};
const observations={
 transport:['송신기 프로토콜','S3 장치 식별'],route:['수신기 경로','활성 세션 확인'],lcd:['LCD 프레임','메뉴·문구·스타일 조립'],ack:['밝기 ACK','연결 이후 ACK 확인'],matrix:['매트릭스','9 × 8 가상 출력'],sound:['부저 패턴','새 음표 묶음 수신']
};
let mode=null,epoch=0,runtime=null,demo=null,data={},frame=null,sessionMarks=new Set(),lastPaint='',oldPage=-1;
let connecting=false,actionBusy=false,liveView=null,lastStatus=0,coveragePage=null,demoChecks=[],knownSeq=null,ackSession=null,ackKey=null,ackSeenFresh=false,logItems=[];
const physical=()=>mode==='serial',offline=()=>mode==='offline';
const percent=v=>Number.isFinite(v)&&v>=0?v+'%':'—';
const write=(id,v)=>{const text=String(v);if($(id).textContent!==text)$(id).textContent=text;};
const visible=(id,b)=>{$(id).hidden=!b;};
function report(msg=''){write('feedback',msg);}
function log(msg){if(!msg)return;logItems.push(new Date().toLocaleTimeString('ko',{hour12:false,hour:'2-digit',minute:'2-digit',second:'2-digit'})+'   '+msg);logItems=logItems.slice(-22);const ol=$('events');ol.textContent='';for(const t of logItems.slice().reverse()){const li=document.createElement('li');li.textContent=t;ol.append(li);}}
function matrix(pixels) {
 const ctx=$('matrix').getContext('2d');ctx.fillStyle='#15211c';ctx.fillRect(0,0,178,158);
 for(let i=0;i<72;i++) {
  const z=(pixels&&pixels[i])||0,x=13+(i%9)*19,y=12+Math.floor(i/9)*19;
  if(z){const a=Math.max(0,Math.min(1,z/60));ctx.fillStyle='rgb('+Math.round(76+166*a)+','+Math.round(75+114*a)+','+Math.round(48+21*a)+')';}
  else ctx.fillStyle='#34443c';
  ctx.beginPath();ctx.arc(x,y,5.4,0,Math.PI*2);ctx.fill();
 }
}
function echoOutput() {
 const sourceOK=offline() || data.source===(physical()?'physical':'virtual') && data.connected && data.linked;
 const amt=sourceOK&&Number.isFinite(data.level)?data.level:null,duty=amt===null?null:data.duty;
 const desired=offline()?data.desired:(sourceOK&&frame?frame.desired:null);
 write('requested',percent(desired));write('applied',percent(amt));write('duty',Number.isFinite(duty)?duty:'—');
 const lamp=$('rgb'),z=amt===null?0:amt/100;
 if(physical() || amt===null){lamp.style.background='#26342b';lamp.style.boxShadow='inset 0 0 3px #0008';}
 else {const c=Math.round(43+212*z);lamp.style.background='rgb('+c+','+c+','+c+')';lamp.style.boxShadow='0 0 '+(3+15*z)+'px rgba(241,240,213,'+z*.6+')';}
 const pix=sourceOK&&!physical()?data.pixels:null;const mk=pix?pix.join(','):'';
 if($('matrix').dataset.last!==mk){matrix(pix);$('matrix').dataset.last=mk;}
 $('wave').classList.toggle('on',!!(sourceOK&&!physical()&&data.notes&&data.notes.some(n=>n[0]>0)));
 const ack=sourceOK?data.ack:null;
 if(ack)write('ackText',(physical()?(ackSeenFresh?'새 실물 ACK':'최근 저장된 실물 ACK'):'가상 ACK')+' #'+ack.request+' · '+ack.level+'%'+((frame&&frame.pending)?'  /  다음 요청 대기':''));
 else if(frame&&frame.pending)write('ackText','새 요청 전송 · 수신기 ACK 대기');
 else write('ackText',sourceOK?'새 밝기 요청의 ACK를 기다립니다.':physical()?'실물 전송 경로 확인 대기':'수신기 연결 대기');
 const verified=offline()?Boolean(frame && frame.healthy && frame.linked):
    Boolean(sourceOK&&liveView&&liveView.parts&&liveView.parts.drawn&&frame&&frame.active&&Date.now()-lastStatus<6500);
 if(window.DialCoverage&&verified&&coveragePage!==frame.page){DialCoverage.page(mode,frame.page,true);coveragePage=frame.page;}
 if(!offline()){
   if(data.connected)sessionMarks.add('transport');
   if(sourceOK)sessionMarks.add('route');
   if(sourceOK&&ack&&ackSeenFresh)sessionMarks.add('ack');
   if(sourceOK&&pix&&pix.length===72)sessionMarks.add('matrix');
   if(sourceOK&&data.notes&&data.notes.length)sessionMarks.add('sound');
 }
 if(!offline())drawChecks();
 visible('channels',physical());
 const ctx=physical()&&sourceOK&&frame&&Date.now()-lastStatus<6500&&data.context&&data.context.seq===frame.seq?data.context:null;
 write('sampleADC','ADC '+(ctx?(ctx.ambient&&ctx.ambientRaw>=0?ctx.ambientRaw:'미사용'):'—'));
 write('boardMatrix','매트릭스 '+(ctx?(ctx.matrixAvailable?'준비':'미사용'):'—'));
 write('boardBuzzer','부저 '+(ctx?(ctx.audioAvailable?'준비':'미사용'):'—'));
}
function setPage(id) {
 if(!Number.isInteger(id)||id<0||id>15)return;
 $('page').value=String(id);
 if(oldPage===id)return;oldPage=id;
 const options=Array.isArray(window.dialMenuLabels[id])?window.dialMenuLabels[id]:[];
 $('action').options.length=0;
 options.forEach((t,i)=>$('action').add(new Option(t,String(i))));
 if(!options.length)$('action').add(new Option('조회 전용',''));
}
function controls() {
 const active=offline()?!!demo:!!(data.connected&&data.linked&&data.source===(physical()?'physical':'virtual')&&frame&&frame.active&&liveView.parts&&liveView.parts.drawn&&Date.now()-lastStatus<6500);
 const inputOK=active&& (offline()?!!data.healthy&&!!data.linked:!!frame.healthy);
 const allow=inputOK&&!actionBusy;
 for(const id of ['left','right','page','action','execute','plus','minus'])$(id).disabled=!allow;
 if(oldPage<0||!window.dialMenuLabels[oldPage].length)$('execute').disabled=$('action').disabled=true;
 $('audio').disabled=physical()||(!offline()&&!data.connected);write('audio',data.audioOn?'음소거':'소리 켜기');
 visible('wake',!offline()&&data.connected&&data.rx&&data.rx.active===0);visible('connect',!offline()&&!data.connected);
 visible('release',!offline()&&!!data.connected);$('connect').disabled=connecting;
 write('connect',connecting?'연결 중…':physical()?'S3 USB 모니터':mode==='usb'?'S3 USB 연결':'다이얼 BLE 연결');
 if(DialMusic.state().active)for(const id of ['page','action','execute','plus','minus'])$(id).disabled=true;
 DialArcade.refresh();DialMusic.refresh();
 visible('turnButtons',true);visible('quick',true);visible('plus',true);visible('minus',true);visible('audio',!physical());
}
function route() {
 let title,detail,on;
 if(offline()){title='가상 다이얼 ↔ 가상 케플러';detail=data.linked?'로컬 시뮬레이션':'가상 링크 끊김';on=!!data.linked;}
 else if(!data.connected){title=physical()?'실물 다이얼 ↔ 실물 케플러':'실물 다이얼 ↔ 가상 케플러';detail=physical()?'USB 모니터 대기':mode==='usb'?'USB 연결 대기':'Bluetooth 연결 대기';on=false;}
 else if(physical()){title=data.source==='physical'&&data.linked?'실물 BLE 통신 확인':'S3 USB 모니터 연결';detail=data.source==='physical'?data.name:'실물 케플러 경로 대기'+(data.route?' · '+data.route:'');on=data.source==='physical';}
 else {title=data.linked?(mode==='usb'?'USB · 가상 케플러 연결됨':'Bluetooth · 가상 케플러 연결됨'):(mode==='usb'?'S3 USB 연결됨':'S3 BLE 연결됨');detail=data.name||'수신기 세션 확인 중';on=!!data.linked;}
 write('route',title);write('routeInfo',detail);$('presence').classList.toggle('on',on);
 controls();echoOutput();
}
function showLCD(label,wait=false){
 visible('lcdWait',wait);if(wait){write('lcdWait',label);$('lcd').hidden=true;write('lcdRead','');}
 else{$('lcd').hidden=false;write('lcdRead',label);}
}
function liveLine(line) {
 DialMotion.line(line);DialMusic.accept(line);
 const m=DialProtocol.parse(line);if(!m)return;
 if(m.kind==='APPSTATE'){frame=m;knownSeq=m.seq;lastStatus=Date.now();setPage(m.page);}
 if(!frame||m.seq!==knownSeq)return;
 liveView.accept(m);
 if(m.kind==='APPCTX')data.context=m;
 if(m.kind==='APPVIEW'){data.view=m.parts;data.viewSeq=m.seq;}
 if(liveView.parts&&liveView.parts.drawn&&m.seq===liveView.seq){
  sessionMarks.add('lcd');showLCD((data.view||[]).filter((_,i)=>i===0||i===1||i===4).join(' · '));
 }else if(m.kind==='APPSTATE'&&!m.active)showLCD('송신기 앱 꺼짐',true);
}
function cleanState(){
 data={connected:false,linked:false,source:'unknown',level:null,duty:null,ack:null,pixels:null,notes:null,audioOn:false};frame=null;knownSeq=null;oldPage=-1;lastPaint='';lastStatus=0;sessionMarks=new Set();ackSession=null;ackKey=null;ackSeenFresh=false;demoChecks=[];coveragePage=null;logItems=[];
 for(const id of ['ambient','adc','matrixReady','audioReady'])$(id).disabled=false;
 $('events').textContent='';$('checks').dataset.signature='';$('matrix').dataset.last='uninitialized';report();liveView=new LiveLCD($('lcd'));
 for(const id of ['ledSeen','mxSeen','heard'])$(id).checked=false;
 for(const id of ['demoLink','healthy','ackEnabled','matrixReady','audioReady'])$(id).checked=true;
 $('ambient').checked=false;$('adc').value='1000';write('adcValue','1000');$('raw').value='0';write('angle','0.0°');
}
function row(label,note,status,className) {
 const el=document.createElement('div');el.className='check-row';
 const title=document.createElement('span');title.textContent=label;el.appendChild(title);
 if(note){const desc=document.createElement('small');desc.textContent=note;el.appendChild(desc);}
 const pill=document.createElement('span');pill.className='check-state '+className;pill.textContent=status;el.appendChild(pill);return el;
}
function drawChecks(){
 let lines;
 if(offline()){
   lines=demoChecks.length?demoChecks.map(it=>[it.label,it.reason,it.ok?'통과':'실패',it.ok?'ok':'fail']):
    [['메뉴·센서·시간·게임','독립 가상 세션','실행 대기',''],['수신기·매트릭스·부저','가상 데이터','실행 대기','']];
 } else {
   const keys=physical()?['transport','route','lcd','ack']:Object.keys(observations);
   lines=keys.map(k=>[observations[k][0],observations[k][1],sessionMarks.has(k)?'관측됨':'대기',sessionMarks.has(k)?'ok':'']);
   if(physical())for(const [id,name] of [['ledSeen','RGB LED'],['mxSeen','매트릭스'],['heard','부저']])
     lines.push([name,'실물 직접 관찰',$(id).checked?'사용자 확인':'미확인',$(id).checked?'ok':'']);
 }
 const key=JSON.stringify(lines);if($('checks').dataset.signature===key)return;
 $('checks').dataset.signature=key;$('checks').textContent='';for(const v of lines)$('checks').appendChild(row(...v));
}
function configure(){
 document.querySelectorAll('[data-mode]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.mode===mode)));
 write('senderTag',offline()?'가상 다이얼':'ESP32-S3');
 write('rxTag',physical()?'실물 케플러':'브라우저 시뮬레이션');
 write('boardType',physical()?'실물 모니터':'가상 출력');write('levelLabel',physical()?'S3 보고값':'가상 적용');write('dutyLabel',physical()?'환산 PWM':'PWM / 255');
 write('receiverHint',physical()?'S3가 보고한 밝기로 PWM을 환산합니다. 점등 상태와 소리는 실물 보드에서 확인하세요.':'RGB 세 채널에 같은 8비트 듀티를 적용합니다.');
 write('inputHint',offline()?'LCD 드래그·방향키로 회전합니다.':physical()?'실물 노브를 돌리거나 아래 버튼으로 USB 앱 입력을 보내세요.':'실물 노브를 돌리거나 아래에서 앱 입력을 보내세요.');
 write('testHeading',offline()?'기능 검증':'연결 관측');write('test',offline()?'검증 실행':'관측 초기화');
 write('testIntro',offline()?'별도의 V2 세션에서 시험합니다. 조작 중인 다이얼은 계속 사용할 수 있습니다.':'이 연결에서 실제로 받은 응답을 표시합니다.');
 write('support',offline()?'보드나 별도 프로그램 없이 브라우저에서 실행됩니다.':physical()?'USB 모니터는 Web Serial이 제공되는 브라우저에서 사용할 수 있습니다. 연결하지 않아도 두 보드는 직접 통신합니다.':mode==='usb'?'데스크톱 Chrome 또는 Edge에서 S3 포트를 선택하세요. 장치 선택창을 열 수 없으면 일반 브라우저에서 이 주소를 여세요.':'Web Bluetooth가 제공되는 보안 연결(HTTPS 또는 localhost)에서 장치를 선택할 수 있습니다.');
 $('guide').textContent='';for(const t of guides[mode]){const li=document.createElement('li');li.textContent=t;$('guide').append(li);}
 visible('usbConsole',!offline());visible('virtualInputs',!physical());visible('liveInputs',!offline());visible('ackSwitch',mode==='ble'||mode==='usb');visible('manual',physical());
 for(const id of ['rawLabel','raw','demoLinkLabel','healthyLabel'])visible(id,offline());
 write('liveInputsHint',physical()?'실물 출력과 센서는 케플러 쪽에서 확인합니다.':'가상 센서 값만 송신기로 전달합니다. 실제 각도 센서는 햅틱 보드에서 읽습니다.');
 visible('menuReport',false);write('keplerControlResult','');showLCD(offline()?'V2 시작 중':'LCD 수신 대기',true);drawChecks();route();
}
async function switchMode(next) {
 if(mode===next)return;
 if(window.DialCoverage){DialCoverage.link(false);DialCoverage.mode(next);}
 const expected=++epoch,old=runtime;mode=next;DialMotion.reset(next);DialArcade.setMode(next);DialMusic.reset();connecting=false;actionBusy=false;
 if(demo){demo.stop();demo=null;}runtime=null;cleanState();configure();

 if(old){connecting=true;controls();try{await old.disconnect();}catch{}if(epoch!==expected)return;connecting=false;controls();}
 if(offline()){
  try {
   const d=await DialBenchDemo.create(s=>{
    if(expected!==epoch)return;data=s;frame=s;DialMotion.update(s);s.f=DialMusic.project(s.f);setPage(s.page);
    const k=JSON.stringify(s.f);if(k!==lastPaint){lastPaint=k;WhiteLCD.draw($('lcd'),s.f);showLCD([s.f.heading,s.f.value,s.f.footer].filter(Boolean).join(' · '));}
    route();
   });if(expected!==epoch){d.stop();return;}demo=d;controls();log('V2 가상 다이얼 시작');
  }catch(e){if(epoch===expected)report('가상 다이얼을 시작하지 못했습니다. '+e.message);}
 }else{
   runtime=DialLab.create({onLine:l=>{if(epoch===expected)liveLine(l);},onLog:m=>{if(epoch===expected)log(m);},onUpdate:patch=>{
     if(epoch!==expected)return;
     Object.assign(data,patch);
     if(mode==='usb' && typeof patch.usbSensors==='boolean'){for(const id of ['ambient','adc','matrixReady','audioReady'])$(id).disabled=!patch.usbSensors;if(!patch.usbSensors)write('liveInputsHint','기존 펌웨어에서는 USB 밝기·PWM·ACK·LCD를 시험할 수 있습니다. 가상 센서 입력은 새 펌웨어에서 지원합니다.');}
     if(patch.connected===false){
       DialArcade.reset();DialMusic.reset();DialMotion.reset(mode);
       frame=null;lastStatus=0;knownSeq=null;coveragePage=null;if(window.DialCoverage)DialCoverage.link(false);liveView.reset();showLCD('LCD 수신 대기',true);
       sessionMarks.clear();for(const id of ['ledSeen','mxSeen','heard'])$(id).checked=false;
     }
     if(Object.prototype.hasOwnProperty.call(patch,'ack')){
       const routeOK=data.linked&&data.source===(physical()?'physical':'virtual');
       const sid=routeOK&&data.rx?data.rx.session:null;
       const key=patch.ack?String(sid)+'/'+patch.ack.request:null;
       if(!routeOK){ackSession=null;ackKey=null;ackSeenFresh=false;}
       else if(physical()&&sid!==ackSession){ackSession=sid;ackKey=key;ackSeenFresh=false;}
       else if(key&&key!==ackKey){ackSeenFresh=true;ackKey=key;}
     }
     if(patch.error)report(patch.error);route();
   }});
   if(!window.isSecureContext)report('장치 연결은 HTTPS 또는 localhost에서 실행해 주세요.');
   else if((mode==='ble'&&!navigator.bluetooth)||(mode!=='ble'&&!navigator.serial))report('이 브라우저에는 '+(mode==='ble'?'Web Bluetooth':'Web Serial')+' 장치 선택 기능이 없습니다. 가상 모드는 바로 사용할 수 있습니다.');
 }
}
for(const id of order)$('page').add(new Option(names[id],String(id)));
document.querySelectorAll('[data-mode]').forEach(b=>b.onclick=()=>switchMode(b.dataset.mode));
async function handle(action){
 if(actionBusy)return;
 const expected=epoch;actionBusy=true;report();controls();
 try{const ok=await action();if(expected===epoch&&ok===0)report('현재 세션을 마치거나, 수신기와 센서 상태를 확인한 뒤 실행하세요.');}
 catch(e){if(expected===epoch)report(e.message);}
 finally{if(expected===epoch){actionBusy=false;controls();}}
}
$('connect').onclick=async()=>{
 const r=runtime,key=epoch;if(!r||connecting)return;connecting=true;report();controls();
 try{await r.connect(mode);}
 catch(e){if(epoch===key)report(e.name==='NotFoundError'?'장치를 선택하지 않았습니다. 준비 후 다시 연결하세요.':e.message);}
 finally{if(epoch===key){connecting=false;route();}}
};
$('release').onclick=()=>handle(()=>runtime.disconnect());
$('wake').onclick=()=>handle(()=>runtime.command('APP ON'));
const cmd=(s)=>runtime.command('APP '+s);
$('page').onchange=()=>{const p=Number($('page').value);if(!offline()&&frame)$('page').value=frame.page;handle(()=>offline()?demo.select(p):cmd('PAGE '+p));};
$('execute').onclick=()=>{const p=Number($('page').value),v=Number($('action').value);handle(async()=>{
 const start=epoch, virtual=offline(),ok=virtual?demo.option(v):await cmd('ACTION '+p+' '+v);
 const valid=virtual?Boolean(ok):ok==='OK APP APPLIED'&&data.connected&&data.linked&&data.source===(physical()?'physical':'virtual');
 if(start===epoch&&valid&&window.DialCoverage)DialCoverage.action(mode,p,v);
 return ok;
 });};
const turn=n=>{if($(n<0?'left':'right').disabled)return;DialMotion.nudge(n);if(DialMusic.turn(n))return;handle(()=>offline()?demo.turn(n):cmd(n<0?'PREV':'NEXT'));};
$('left').onclick=()=>turn(-1);$('right').onclick=()=>turn(1);
const brightness=n=>handle(async()=>{
 if(offline())return demo.brightness(n);
 await cmd('PAGE 0');await cmd('ACTION 0 0');await cmd(n<0?'PREV':'NEXT');
});
$('plus').onclick=()=>brightness(1);$('minus').onclick=()=>brightness(-1);
$('audio').onclick=()=>handle(()=>offline()?demo.audio(!data.audioOn):data.audioOn?runtime.audioMute():runtime.audioUnlock());
function pushVirtual() {
 const v={ackEnabled:$('ackEnabled').checked,ambient:$('ambient').checked,adc:Number($('adc').value),matrixEnabled:$('matrixReady').checked,audioEnabled:$('audioReady').checked};
 write('adcValue',v.adc);
 if((mode==='ble'||mode==='usb')&&runtime)runtime.setVirtual(v);
}
for(const [id,channel] of [['demoLink',0],['ambient',1],['healthy',3],['matrixReady',4],['audioReady',5]]){
 $(id).onchange=()=>{if(offline()&&demo)demo.lab(channel,Number($(id).checked));else pushVirtual();};
}
$('ackEnabled').onchange=pushVirtual;$('adc').oninput=()=>{pushVirtual();if(offline()&&demo)demo.lab(2,Number($('adc').value));};
function rawValue(v){const n=(Math.trunc(v)%4096+4096)%4096;$('raw').value=n;write('angle',(n*360/4096).toFixed(1)+'°');if(offline()&&demo){if(DialMusic.raw(n))DialMotion.musicRaw(n);else demo.raw(n);}}
$('raw').oninput=()=>rawValue(Number($('raw').value));
let angle=null,remainder=0;
function polar(e){const r=$('lcd').getBoundingClientRect();return Math.atan2(e.clientY-r.top-r.height/2,e.clientX-r.left-r.width/2);}
$('lcd').onpointerdown=e=>{if(!offline()||!demo)return;angle=polar(e);remainder=0;$('lcd').setPointerCapture(e.pointerId);};
$('lcd').onpointermove=e=>{if(angle===null||!offline()||!demo)return;const a=polar(e);let d=a-angle;if(d>Math.PI)d-=2*Math.PI;if(d< -Math.PI)d+=2*Math.PI;angle=a;
 remainder+=d*4096/(2*Math.PI);const n=Math.trunc(remainder);remainder-=n;if(n)rawValue(Number($('raw').value)+n);};
$('lcd').onlostpointercapture=()=>{angle=null;};
$('lcd').addEventListener('wheel',e=>{if(!offline())return;e.preventDefault();if(e.deltaY)turn(Math.sign(e.deltaY));},{passive:false});
document.addEventListener('keydown',e=>{if(e.target.matches('input,select,textarea')||e.altKey||e.metaKey||e.ctrlKey)return;if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();turn(e.key==='ArrowLeft'?-1:1);}});
$('test').onclick=async()=>{
 if(offline()){const start=epoch;$('test').disabled=true;try{const result=await DialBenchDemo.check((done,total)=>{if(start===epoch)write('test',done+' / '+total);});if(start===epoch){demoChecks=result;drawChecks();showMenuResults(true);log('가상 기능 검증 '+result.filter(t=>t.ok).length+' / '+result.length);}}
 catch(e){if(start===epoch)report(e.message);}finally{$('test').disabled=false;if(start===epoch)write('test','검증 실행');}}
 else{sessionMarks.clear();ackSeenFresh=false;for(const id of ['ledSeen','mxSeen','heard'])$(id).checked=false;drawChecks();log('관측 목록 초기화');}
};
function showMenuResults(reset=false){
 const batches=demoChecks.filter(c=>Array.isArray(c.routes));if(!batches.length)return;
 if(reset){$('menuSuite').options.length=0;for(const [i,b] of batches.entries())$('menuSuite').add(new Option(b.label,String(i)));$('menuSuite').value=String(batches.length-1);}
 const batch=batches[Number($('menuSuite').value)]||batches[0];
 visible('menuReport',true);
 const outcomes=batch.routes,issues=outcomes.filter(r=>!r.ok);
 write('menuSummary','메뉴별 자동 시험 · '+(outcomes.length-issues.length)+' / '+outcomes.length+' 일치');
 const groups=Array.from(new Set(outcomes.map(v=>v.page)));
 if(reset||$('menuGroup').dataset.suite!==$('menuSuite').value){$('menuGroup').dataset.suite=$('menuSuite').value;$('menuGroup').options.length=0;for(const p of groups)$('menuGroup').add(new Option(names[p],String(p)));$('menuGroup').value=String(issues.length?issues[0].page:groups[0]);$('menuReport').open=Boolean(issues.length);}
 const list=$('menuResults');list.textContent='';
 for(const item of outcomes.filter(v=>v.page===Number($('menuGroup').value))){
   const container=document.createElement('div');
   const head=row(item.label,'',item.ok?'일치':'불일치',item.ok?'ok':'fail');
   const description=document.createElement('p');description.className='hint';
   description.textContent=(item.ok?'예상·관측 일치  ':'예상  ')+item.expected+(item.ok?'':' / 관측  '+(item.actual||'계산 중단')+' / '+item.detail);
   container.appendChild(head);container.appendChild(description);list.appendChild(container);
 }
}
$('menuSuite').onchange=()=>showMenuResults();
$('menuGroup').onchange=()=>showMenuResults();
for(const id of ['ledSeen','mxSeen','heard'])$(id).onchange=drawChecks;
for(const [id,s] of [['pauseKepler','PAUSE'],['resumeKepler','RESUME']]){
 $(id).onclick=async()=>{const e=epoch;const a=$('pauseKepler'),b=$('resumeKepler');a.disabled=b.disabled=true;write('keplerControlResult','실물 케플러 USB 포트를 선택하세요.');
 try{const result=await DialLab.keplerControl(s);if(epoch===e){write('keplerControlResult',result);log(result);}}
 catch(err){if(epoch===e)write('keplerControlResult','처리 결과 · '+err.message);}
 finally{a.disabled=b.disabled=false;}};
}
setInterval(()=>{if(!offline()&&data.connected&&lastStatus&&Date.now()-lastStatus>6500){
 showLCD('새 LCD 프레임 대기',true);controls();
}},800);
const ready=()=>!$('left').disabled;
DialMotion.bind({});
DialMusic.bind({getMode:()=>mode,isReady:()=>ready()&&(offline()||!!data.musicReady),send:s=>runtime.command(s),notify:report,canContinue:()=>offline()?!!(data.healthy&&data.linked):!!(data.connected&&data.linked&&data.source===(physical()?'physical':'virtual')&&frame&&frame.active&&frame.healthy), canStart:()=>offline()?!!(frame&&!frame.f.blank&&!frame.f.gameVisible&&!frame.timeLocked&&!data.timerRunning&&!data.stopwatchRunning):!!(frame&&!frame.gamePhase&&!frame.timerOn&&!frame.stopwatchOn)});
DialArcade.bind({getMode:()=>mode,isReady:ready,send:s=>runtime.command(s),demo:()=>demo,notify:report});
switchMode('offline');
})();
