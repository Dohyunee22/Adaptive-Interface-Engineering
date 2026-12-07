"use strict";
(() => {
  const $ = id => document.getElementById(id);
  const transport=window.DialBridgeSerial || navigator.serial;
  const {parse,Capture,pages} = window.DialProtocol;
  const labels = window.dialMenuLabels;
  const text = (id,value) => {const el=$(id);if(el.textContent!==String(value))el.textContent=value;};
  const now = () => performance.now();
  let port=null, opening=false, closing=false, epoch=0, reader=null, writer=null, chain=Promise.resolve();
  let pollBusy=false, lastPoll=0, connectedAt=0, lastState=0, lastMotor=0, state=null, busyUntil=0, recognized=false;
  let stale=false, incompatible=false, visiblePage=-1, inputMenuDirty=false;
  let capture=new Capture(), capturing=false, captureStart=0, lastRaw=0, unsaved=false;
  let sound=null, soundEnabled=false, audioRev=null, queue=null, voices=[];
  const logs=[];
  const display=new LiveLCD($('liveLcd'));
  let rxSession=null, lastRxPoll=0;
  const source=()=>rxSession===null?'수신기':rxSession===0?'가상 수신기':window.DialBridgeSerial?'USB 실물 수신기':'외부 수신기';
  const motorControls=['start','center','timing','motorMode','setMode','gain','setGain','volts','setVolts'];
  const motorNames=['자유 회전','기계식 클릭','강약 인덱스','불균등 기어','방향성 래칫','다단 선택기','가상 회전 제한','중앙 걸림','자동 복귀 스프링','양안정 토글','오일 댐퍼','건식 마찰','돌기 통과','표면 질감','진동 피드백','회전 단계 알림'];
  motorNames.forEach((name,i)=>$('motorMode').add(new Option((i+1)+' · '+name,String(i+1))));
  $('motorMode').selectedIndex=-1;
  function motorAction(cmd){if(fresh())void send(cmd);}
  $('start').onclick=()=>motorAction('START');
  $('center').onclick=()=>motorAction('CENTER');
  $('timing').onclick=()=>motorAction('TIMING');
  for(const [form,input,cmd] of [['motorProfile','motorMode','MODE'],['motorGain','gain','GAIN'],['motorVolt','volts','VOLT']]){
    $(form).onsubmit=e=>{
      e.preventDefault();
      if($(input).value!=='' && $(form).reportValidity())motorAction(cmd+' '+$(input).value);
    };
  }

  pages.forEach((name,i)=>$('pages').add(new Option(name,String(i))));
  function log(s) {
    logs.push(new Date().toLocaleTimeString()+'  '+s);if(logs.length>90)logs.shift();
    text('log',logs.join('\n'));
    $('log').scrollTop=$('log').scrollHeight;
  }
  function inform(s){text('message',s);}
  function fresh(){return !!(port && state && now()-lastState<1500);}
  function active(){return fresh() && !!state.active;}
  function sync(){
    const ready=fresh(), on=active(), free=now()>=busyUntil;
    $('connect').disabled=!!port||opening||closing;
    $('disconnect').disabled=!port||closing;
    $('stop').disabled=!writer||!recognized||closing;
    for(const id of motorControls)$(id).disabled=!ready;
    $('enable').disabled=!ready||state.active||!free;
    $('disable').disabled=!on||!free;
    if(window.DialBridgeSerial)text('connect','브리지 콘솔 연결');
    const inputReady=on && free && state.healthy && !state.pending && state.actual>=0 && state.actual===state.desired;
    for(const id of ['prev','next','select','back','pages','go','timeToggle','timeReset'])
      $(id).disabled=!inputReady;
    const localOwner=on && free && state.healthy &&
      (state.gamePhase!==0 || state.timerOn || state.stopwatchOn ||
       (state.page===13 && state.timerMs>0 && state.optionCount===7));
    if(localOwner){
      for(const id of ['prev','next','select','back'])$(id).disabled=false;
      if([13,14].includes(state.page))for(const id of ['timeToggle','timeReset'])$(id).disabled=false;
    }
    $('direction').disabled=!on||!free;
    $('labApply').disabled=!on||!free||(rxSession>0 && [0,1,2].includes(Number($('labTarget').value)));
    $('options').disabled=!inputReady||!state.optionCount;
    $('apply').disabled=$('options').disabled;
    $('record').disabled=!on||capturing;
    $('recordStop').disabled=!capturing;
    $('sound').disabled=!on&&!soundEnabled;
    $('saveCsv').disabled=!capture.rows.length;
    let status = !port ? (opening?'USB 선택 중':'USB 연결 대기') : incompatible?'펌웨어 응답 없음':ready?'기기 연결됨':state?'수신 지연':'펌웨어 응답 대기';
    text('connection',status);
    document.querySelector('.status').classList.toggle('online',ready);
  }
  function drawMatrix(pixels=[]){
    const canvas=$('matrix'),ctx=canvas.getContext('2d');ctx.clearRect(0,0,canvas.width,canvas.height);
    let count=0;
    for(let i=0;i<72;i++){
      const level=pixels[i]||0;ctx.beginPath();ctx.arc((i%9+.5)*34,(Math.floor(i/9)+.5)*34,10,0,Math.PI*2);
      const a=Math.min(1,level/60);
      ctx.fillStyle=level?'rgb('+[Math.round(95+129*a),Math.round(71+96*a),Math.round(12+13*a)].join(',')+')':'#303030';
      ctx.fill();if(level)count++;
    }
    canvas.setAttribute('aria-label','가상 LED 매트릭스, 9열 8행, 켜진 픽셀 '+count+'개');
  }
  function drawGame(cells=[]){
    const ctx=$('game').getContext('2d');const palette=['#f5f2e9','#234bbe','#9e750c','#c6372d','#9e750c','#234bbe','#234bbe','#c6372d'];
    ctx.clearRect(0,0,108,216);for(let i=0;i<72;i++){
      ctx.fillStyle=palette[(cells[i]||0)%8];ctx.fillRect((i%6)*18+1,Math.floor(i/6)*18+1,16,16);
    }
  }
  function clearProjection(){
    display.reset();
    for(const id of ['heading','value','subtitle','detail','footer','notice'])text(id,id==='value'?'—':'');
    drawMatrix();drawGame();
  }
  function showOptions(s){
    const sel=$('options');sel.textContent='';
    for(let i=0;i<s.optionCount;i++)sel.add(new Option(labels[s.page][i]||('항목 '+(i+1)),String(i)));
    if(!sel.length)sel.add(new Option('선택할 동작 없음',''));
    if(s.option>=0&&s.option<sel.length)sel.value=String(s.option);
    inputMenuDirty=false;
  }
  function clock(ms){return Math.floor(ms/60000)+':'+String(Math.floor(ms/1000)%60).padStart(2,'0');}
  function updateState(s){
    const changed=visiblePage!==s.page || !state || !!state.active!==!!s.active ||
      state.optionCount!==s.optionCount;
    if(!state)inform(s.active?'기기 연결 완료 · 노브나 화면 버튼으로 현재 페이지를 조작할 수 있습니다.':'기기 연결 완료 · 접근성 앱 시작을 눌러 페이지를 엽니다.');
    state=s;recognized=true;incompatible=false;lastState=now();
    if(stale){inform('장치 상태 수신이 재개되었습니다.');stale=false;}
    if(changed){
      clearProjection();visiblePage=s.page;showOptions(s);$('pages').value=String(s.page);
    }else if(!inputMenuDirty&&document.activeElement!==$('options')&&s.option>=0 && s.option<s.optionCount){
      $('options').value=String(s.option);
    }
    text('appState',s.active?'실행 중':'꺼짐');text('pageIndex',s.active?(s.page+1)+' / 16':'— / 16');
    text('inputStatus',s.active?['무효','기준점','추적 중'][s.inputStatus]:'—');
    $('direction').value=String(s.reverse);
    text('editing',!s.active?'—':s.editing?'편집 중':s.armed?'정지 선택 대기':'탐색 중');
    text('want',s.active&&s.desired>=0?s.desired+'%':'—');text('actual',s.active&&s.actual>=0?s.actual+'%':'—');
    text('ack',!s.active?'앱 대기':s.actual<0?source()+' 상태 미확인':(s.pending||s.desired!==s.actual)?source()+' 확인 대기 중':source()+' 보고값');
    $('timers').hidden=!s.active; text('timer',clock(s.timerMs)+(s.timerOn?' · 진행':''));text('watch',clock(s.stopwatchMs)+(s.stopwatchOn?' · 진행':''));
    $('timeActions').hidden=!s.active||![13,14].includes(s.page);
    text('timeToggle',s.page===14?'스톱워치 시작 / 정지':'타이머 일시정지 / 재개');
    text('timeReset',s.page===14?'스톱워치 초기화':'타이머 초기화');
    $('gameView').hidden=!s.active||s.page!==15;
    text('gameScore',s.score+'점 · '+s.lines+'줄');
    if(!s.active){
      clearProjection();text('heading','앱 대기');text('contextStatus','접근성 앱 꺼짐');text('menuHint','접근성 앱을 시작하면 페이지를 선택할 수 있습니다.');
      if(soundEnabled)disableSound();if(capturing)endCapture('앱 종료로 각도 기록을 마쳤습니다.',true);
    }
    sync();
    if(soundEnabled&&s.active)observeSound(s);
  }

  function frame(s){
    if(s.startsWith('APPRX,')){
      const values=s.slice(6).split(',');
      if(values.length>=8 && /^\d+$/.test(values[0]) && /^[01]$/.test(values[1])){
        rxSession=Number(values[0]);
      }
      return;
    }
    if(/^(?:OK (?:MODE|GAIN|VOLT|STOP|START|CENTER)|TIMING |ERR )/.test(s)){
      text('motorResult',s);
    }
    if(s.startsWith('T,')){
      const t=s.split(',');if(t.length===28&&['ARMED','IDLE','FAULT','TUNE','CAL'].includes(t[1])){
        if(t.slice(2).some(x=>x===''||!Number.isFinite(Number(x))))return;
        text('liveReading','모드 '+t[2]+' · 중심 기준 '+t[3]+'° · 속도 '+t[4]+' rad/s · Uq '+t[5]+' V · RAW '+t[6]+' · 제어 '+t[10]+' Hz · 강도 '+t[14]+'%');
        recognized=true;lastMotor=now();text('health',t[7]==='1'?'정상':t[7]==='0'?'신호 확인 필요':'—');text('motor',t[1]+(t[27]==='1'?' · 출력 켜짐':' · 출력 꺼짐'));sync();
      }
      return;
    }
    const msg=parse(s);
    if(!msg){
      if(s.startsWith('ERR ')||s.startsWith('WARN ')||s.startsWith('OK APP')||s.startsWith('OK STOP')){
        log(s);
        if(s.startsWith('ERR ')){
          if(!state&&s.includes('UNKNOWN_CMD'))incompatible=true;
          if(s.includes('APP_NOTES'))queue=null;
          if(capturing&&!capture.samples&&s.includes('APP_RAW'))endCapture('RAW 기록 요청이 거절되었습니다.',false);
          inform(s);busyUntil=0;
        }
      }
      return;
    }
    if(msg.kind==='APPSTATE'){updateState(msg);display.accept(msg);return;}
    if(msg.kind==='APPRAW'){
      if(!capturing)return;
      if(capture.add(msg)){lastRaw=now();unsaved=true;text('raw',msg.valid?msg.raw:'무효 ('+msg.raw+')');text('samples',capture.samples);text('gaps',capture.gaps);text('captureStatus','기록 중 · 장치 시각 '+capture.ms+' ms');}
      else if(capture.ended)endCapture(capture.ended,true);
      return;
    }
    if(msg.kind==='APPNOTES'){acceptNotes(msg);return;}
    if(!state||msg.seq!==state.seq||!state.active)return;
    display.accept(msg);
    if(msg.kind==='APPCTX'){
      const on=v=>v?'켜짐':'꺼짐';
      text('contextStatus',source()+' 링크 '+on(msg.link)+' · 조도 '+(msg.ambient?'ADC '+msg.ambientRaw:'꺼짐')+
        ' · 매트릭스 '+on(msg.matrixAvailable)+' · 음향 장치 '+on(msg.audioAvailable)+' / 설정 '+on(msg.audioEnabled));
      if(!msg.link)text('ack',source()+' 링크 끊김 · 적용 확인 대기');
    }
    if(msg.kind==='APPVIEW')['heading','value','subtitle','detail','footer'].forEach((id,i)=>text(id,msg.parts[i]||''));
    if(msg.kind==='APPINFO'){
      text('notice',msg.parts[0]||'');
      text('menuHint',msg.parts[1]?'기기 선택 · '+msg.parts[1]:'노브 또는 이전·다음 버튼으로 탐색합니다.');
    }
    if(msg.kind==='APPMATRIX')drawMatrix(msg.pixels);
    if(msg.kind==='APPGAME'&&state.page===15)drawGame(msg.pixels);
  }

  function send(cmd,quiet=false){
    const w=writer, generation=epoch;
    if(!w||closing)return Promise.resolve(false);
    const sent=chain.catch(()=>{}).then(async()=>{
      if(w!==writer||generation!==epoch||closing)return false;
      await w.write(new TextEncoder().encode(cmd+'\n'));if(!quiet)log('→ '+cmd);return true;
    }).catch(e=>{inform('USB 전송 실패 · '+e.message);return false;});
    chain=sent;return sent;
  }
  function poll(){
    if(!writer||closing||incompatible||pollBusy)return;
    pollBusy=true;lastPoll=now();
    const generation=epoch;
    send('APP STATUS',true).finally(()=>{if(generation===epoch)pollBusy=false;});
  }
  function act(cmd){
    if(!active()||now()<busyUntil)return;
    busyUntil=now()+180;sync();send(cmd).then(()=>poll());
  }
  async function receive(r,generation){
    const decoder=new TextDecoder();let buffer='',discard=false;
    try{
      while(generation===epoch){
        const {value,done}=await r.read();if(done)break;
        const parts=(buffer+decoder.decode(value,{stream:true})).split('\n');buffer=parts.pop();
        for(const part of parts){
          if(discard){discard=false;continue;}
          const line=part.replace(/\r$/,'');if(line&&line.length<=512)frame(line);
        }
        if(buffer.length>512){discard=true;buffer='';}
      }
    }catch(e){if(generation===epoch)log('USB 수신 종료 · '+e.message);}
    finally {try{r.releaseLock();}catch{}if(generation===epoch&&!closing)await close(false);}
  }
  async function open(){
    if(opening||port||closing)return;
    if(!transport){inform('이 화면은 Web Serial을 지원하는 Chrome 또는 Edge에서 열어 주세요.');return;}
    opening=true;sync();
    try{
      port=await transport.requestPort();await port.open({baudRate:115200});
      reader=port.readable.getReader();writer=port.writable.getWriter();epoch++;chain=Promise.resolve();
      pollBusy=false;incompatible=false;recognized=false;lastState=0;lastMotor=0;state=null;visiblePage=-1;stale=false;connectedAt=now();
      log('USB 연결 · 115200 baud');inform('기기 응답 확인 중. 접근성 앱 시작을 누르면 기기에서 앱을 전환합니다.');
      rxSession=null;lastRxPoll=0;void receive(reader,epoch);poll();
    }catch(e){inform('USB 연결 실패 · '+e.message);if(port)await close(false);}
    finally{opening=false;sync();}
  }
  async function close(orderly=true){
    if(closing||!port)return;
    const p=port,r=reader,w=writer;const wasRecording=capturing;
    closing=true;sync();epoch++;
    if(wasRecording)endCapture('USB 연결 종료 · 수집한 샘플을 저장할 수 있습니다.',false);
    disableSound();
    try{
      if(orderly&&wasRecording&&w){
        await Promise.race([chain.then(()=>w.write(new TextEncoder().encode('APP RAW 0\n'))),new Promise(resolve=>setTimeout(resolve,300))]);
      }
    }catch{}
    port=null;reader=null;writer=null;state=null;visiblePage=-1;recognized=false;pollBusy=false;
    try{if(r)await r.cancel();}catch{}try{if(r)r.releaseLock();}catch{}try{if(w)w.releaseLock();}catch{}try{await p.close();}catch{}
    rxSession=null;text('liveReading','모터 텔레메트리 대기');text('motorResult','');closing=false;clearProjection();text('heading','기기 연결 대기');text('appState','—');text('motor','—');
    for(const id of ['health','inputStatus','want','actual','editing','notice'])text(id,'—');
    $('timers').hidden=true;$('gameView').hidden=true;$('timeActions').hidden=true;
    text('ack','가상 수신기의 확인 응답 대기');text('contextStatus','가상 장치 상태 대기');log('USB 연결 해제');sync();
  }
  function endCapture(reason,request){
    const used=capturing;capturing=false;if(request&&used&&writer)void send('APP RAW 0');
    text('captureStatus',reason);sync();
  }
  function startCapture(){
    if(!active()||capturing)return;
    if(unsaved&&!window.confirm('이전 기록을 새 기록으로 바꿀까요? 취소 후 CSV로 저장할 수 있습니다.'))return;
    capture=new Capture();capturing=true;unsaved=false;captureStart=now();lastRaw=0;
    text('raw','—');text('samples','0');text('gaps','0');text('captureStatus','첫 RAW 프레임 대기');
    send('APP RAW 1').then(ok=>{if(!ok)endCapture('RAW 기록 요청 전송 실패',false);});sync();
  }
  function save(){
    if(!capture.rows.length)return;
    const blob=new Blob([capture.csv()],{type:'text/csv;charset=utf-8'});
    const url=URL.createObjectURL(blob);const a=document.createElement('a');
    a.href=url;a.download='accessible-raw12-'+new Date().toISOString().replace(/[:.]/g,'-')+'.csv';a.click();
    setTimeout(()=>URL.revokeObjectURL(url),1000);unsaved=false;
  }

  function stopVoices(){for(const osc of voices){try{osc.stop();}catch{}}voices=[];}
  function disableSound(){stopVoices();queue=null;audioRev=null;soundEnabled=false;$('sound').setAttribute('aria-pressed','false');text('sound','컴퓨터 소리 켜기');text('audioStatus','기기에서 생성한 음의 높이와 길이를 재생합니다.');sync();}
  async function enableSound(){
    if(soundEnabled){disableSound();return;}if(!active())return;
    try{
      if(!sound){const Audio=window.AudioContext||window.webkitAudioContext;sound=new Audio();}
      await sound.resume();if(!active())return;
      audioRev=state.audioRev;soundEnabled=true;$('sound').setAttribute('aria-pressed','true');text('sound','컴퓨터 소리 끄기');
      text('audioStatus','다음 기기 음향 이벤트 대기');sync();
    }catch(e){inform('컴퓨터 오디오를 시작할 수 없습니다. '+e.message);}
  }
  function getNotes(){
    if(!queue||!active())return;
    queue.asked=now();void send('APP NOTES '+queue.rev+' '+queue.notes.length,true);
  }
  function observeSound(s){
    if(audioRev===s.audioRev)return;
    audioRev=s.audioRev;stopVoices();queue=null;
    if(!s.audioNotes){text('audioStatus','음향 정지');return;}
    queue={rev:s.audioRev,total:s.audioNotes,notes:[],tries:0,asked:0};getNotes();
  }
  function acceptNotes(msg){
    if(!soundEnabled||!active()||!queue||queue.rev!==msg.rev||state.audioRev!==msg.rev||
      queue.total!==msg.total||msg.offset!==queue.notes.length)return;
    queue.notes.push(...msg.notes);queue.tries=0;
    if(queue.notes.length<queue.total){getNotes();return;}
    let t=sound.currentTime+.02;
    for(const [hz,ms] of queue.notes){
      const duration=ms/1000;
      if(hz>0&&duration>0){
        const osc=sound.createOscillator(),amp=sound.createGain();osc.frequency.value=hz;osc.type='sine';
        const edge=Math.min(.006,duration/3);amp.gain.setValueAtTime(0,t);amp.gain.linearRampToValueAtTime(.055,t+edge);
        amp.gain.setValueAtTime(.055,t+duration-edge);amp.gain.linearRampToValueAtTime(0,t+duration);
        osc.connect(amp);amp.connect(sound.destination);osc.start(t);osc.stop(t+duration);
        voices.push(osc);osc.onended=()=>{osc.disconnect();amp.disconnect();voices=voices.filter(x=>x!==osc);};
      }
      t+=duration;
    }
    text('audioStatus','기기 음향 #'+msg.rev+' · '+queue.total+'개 음 / 쉼표');queue=null;
  }

  const commands={prev:'APP PREV',next:'APP NEXT',select:'APP SELECT',back:'APP BACK',disable:'APP OFF'};
  for(const [id,cmd] of Object.entries(commands))$(id).onclick=()=>act(cmd);
  $('connect').onclick=open;$('disconnect').onclick=()=>close(true);
  $('enable').onclick=()=>{if(fresh()&&!state.active){busyUntil=now()+180;sync();send('APP ON').then(()=>poll());}};
  $('stop').onclick=()=>{if(writer&&recognized){busyUntil=0;send('STOP').then(()=>poll());}};
  $('direction').onchange=()=>act('APP REVERSE '+$('direction').value);
  $('go').onclick=()=>act('APP PAGE '+$('pages').value);
  $('options').onchange=()=>{inputMenuDirty=true;};
  $('apply').onclick=()=>{if(active()&&state.optionCount){inputMenuDirty=false;act('APP ACTION '+state.page+' '+$('options').value);}};
  $('timeToggle').onclick=()=>act('APP TIME '+(state.page===14?0:3)+' 0');
  $('timeReset').onclick=()=>act('APP TIME '+(state.page===14?1:4)+' 0');
  $('labTarget').onchange=()=>{$('labValue').max=$('labTarget').value==='2'?4095:1;sync();};
  $('labApply').onclick=()=>{const value=$('labValue');if(value.value!==''&&value.reportValidity())act('APP LAB '+$('labTarget').value+' '+Number(value.value));};
  $('record').onclick=startCapture;$('recordStop').onclick=()=>endCapture('기록 종료 · '+capture.samples+'개 수신 샘플',true);
  $('saveCsv').onclick=save;$('sound').onclick=enableSound;
  const screen=document.querySelector('.screen');
  screen.onkeydown=e=>{
    const action={ArrowLeft:'APP PREV',ArrowRight:'APP NEXT',Enter:'APP SELECT',Escape:'APP BACK'}[e.key];
    if(action&&!e.repeat&&e.target===screen&&active()){e.preventDefault();act(action);}
  };
  document.querySelectorAll('a[data-panel]').forEach(a=>a.addEventListener('click',async e=>{
    if(!port)return;e.preventDefault();if(capture.rows.length&&unsaved&&!confirm('기록을 CSV로 저장하지 않고 다른 화면으로 이동할까요?'))return;
    await close(true);location.href=a.href;
  }));
  if(transport)transport.addEventListener('disconnect',e=>{if(port&&e.target===port)close(false);});
  setInterval(()=>{
    if(port&&!closing&&!opening){
      if(!state&&now()-connectedAt>3500&&!incompatible){incompatible=true;inform('통합 펌웨어의 응답이 없습니다. 보드·포트를 확인한 뒤 다시 연결하세요.');}
      if(state&&!fresh()&&!stale){stale=true;stopVoices();queue=null;inform('상태 수신 지연 · 화면에는 마지막 수신값이 보입니다.');}
      if(lastMotor&&now()-lastMotor>1800){text('motor','수신 지연');text('health','수신 지연');lastMotor=0;}
      if(now()-lastPoll>=250)poll();
      if(fresh() && now()-lastRxPoll>=1000){lastRxPoll=now();void send('APP RXSTATUS',true);}
      if(queue&&now()-queue.asked>650){
        if(queue.tries++<2)getNotes();else {queue=null;text('audioStatus','음향 데이터 수신 지연 · 다음 이벤트 대기');}
      }
      if(capturing&&now()-(lastRaw||captureStart)>1500)text('captureStatus','RAW 수신 지연 · 다음 장치 시각과 순번으로 누락 판정');
    }
    sync();
  },80);
  window.addEventListener('pagehide',()=>{if(port)void close(true);});
  drawMatrix();sync();
})();
