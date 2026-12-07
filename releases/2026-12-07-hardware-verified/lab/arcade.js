
'use strict';
(() => {
 const id=name=>document.getElementById(name);
 const buttonWords=['PREV','NEXT','SELECT','BACK','DOUBLE','HOLD'];
 const HOLD_MS=700,DOUBLE_MS=240;
 let hooks=null,frame=null,generation=0,busy=false,expanded=false,source=null,backFocus=null;
 let holdTimer=0,tapTimer=0,held=false,pressed=null;
 const activeGame=()=>Boolean(frame&&frame.gameVisible);
 const modern=()=>Boolean(frame&&typeof frame.clickMode==='boolean');
 const ready=()=>Boolean(hooks&&hooks.isReady());
 function cancelPress(){
   clearTimeout(holdTimer);clearTimeout(tapTimer);holdTimer=tapTimer=0;
   if(pressed)pressed.classList.remove('is-down');
   pressed=null;held=false;
 }
 function write(el,value){if(el.textContent!==value)el.textContent=value;}
 function update(){
   if(!hooks)return;
   const game=activeGame(),ok=ready()&&!busy,supported=modern(),p=frame||{};
   const music=window.DialMusic&&DialMusic.state().active,flight=supported&&p.clickMode;
   const phase=p.gamePhase===2?'결과':p.arcadePaused?'일시정지':'플레이 중';
   id('arcLaunch').disabled=!ok||music;write(id('arcLaunch'),game?'게임 종료':'게임 시작');
   id('arcExpand').hidden=!game;id('arcExpand').disabled=!ok;
   id('arcMode').disabled=!ok||!supported||music||game;
   const selection=supported?(p.clickMode?'click':'dwell'):'unknown';
   if(id('arcMode').value!==selection)id('arcMode').value=selection;
   for(const btn of document.querySelectorAll('.arc-trigger'))btn.disabled=!ok||!supported;
   for(const btn of document.querySelectorAll('[data-arc-code]')){
     const code=Number(btn.dataset.arcCode);
     btn.disabled=!ok||!supported||!game||(code===4&&(!flight||p.arcadePaused||p.gamePhase!==1||p.charge<100));
   }
   const meaning=music?(DialMusic.state().paused?'재개':'일시정지'):!game?'선택':p.gamePhase===2?'메뉴로':p.arcadePaused?'재개':'회전';
   for(const el of document.querySelectorAll('.arc-action-label'))write(el,meaning);
   write(id('arcHint'),music?'다이얼로 볼륨 조절 · 버튼으로 재생 또는 일시정지':game?'다이얼로 좌우 이동 · 한 번 눌러 '+meaning+(p.gamePhase===1&&!p.arcadePaused&&flight?' · 두 번 눌러 발사 · 길게 눌러 일시정지':(p.arcadePaused||!flight)?' · 길게 눌러 종료':''):
     '다이얼로 항목을 찾고 버튼을 한 번 눌러 선택합니다.');
   const status=game?(phase+' · 점수 '+p.gameScore+' · '+p.gameLines+'줄'+(supported?' · 충전 '+p.charge+'%':'')):'';
   write(id('arcSummary'),status);write(id('arcFocusStatus'),status);
   if(expanded&&!game)closeFocus();
 }
 async function act(task){
   if(busy||!ready())return;
   const run=generation,mode=source,local=mode==='offline',live=hooks.demo();
   const valid=()=>run===generation&&ready();
   const cmd=async(line)=>{if(!valid())return false;const result=await hooks.send('APP '+line);return result!==0&&result!==false&&!(typeof result==='string'&&result.startsWith('ERR'));};
   busy=true;update();
   try{
     let ok=false;
     if(task==='launch'){
       if(activeGame())ok=local?live.button(3):await cmd('BACK');
       else {
         const selected=local?live.select(15):await cmd('PAGE 15');
         if(selected&&valid()){
           ok=local?live.option(1):await cmd('ACTION 15 1');
           if(run===generation&&ok&&window.DialCoverage)DialCoverage.action(mode,15,1);
         }
       }
     }else if(task==='click'||task==='dwell'){
       if(!modern())return;
       const click=task==='click';
       ok=local?live.inputMode(click):await cmd('INPUTMODE '+Number(click));
     }else{
       if(!modern())return;
       ok=local?live.button(task):await cmd(buttonWords[task]);
     }
     if(run===generation&&(ok===false||ok===0))hooks.notify('현재 상태에서는 이 입력을 적용할 수 없습니다.');
   }catch(err){if(run===generation)hooks.notify(err.message);}
   finally{if(run===generation){busy=false;update();}}
 }
 function tap(){
   if(!ready()||busy)return;
   if(window.DialMusic&&DialMusic.click())return;
   if(!modern())return;
   if(!activeGame()||!frame.clickMode||frame.arcadePaused||frame.gamePhase!==1){act(2);return;}
   if(tapTimer){clearTimeout(tapTimer);tapTimer=0;act(4);return;}
   tapTimer=setTimeout(()=>{tapTimer=0;act(2);},DOUBLE_MS);
 }
 function down(btn){
   if(btn.disabled||pressed)return;
   pressed=btn;held=false;btn.classList.add('is-down');
   holdTimer=setTimeout(()=>{
     if(pressed!==btn)return;
     clearTimeout(tapTimer);tapTimer=0;held=true;
     if(window.DialMusic&&DialMusic.state().active)DialMusic.stop();else act(5);
   },HOLD_MS);
 }
 function up(btn){
   if(pressed!==btn)return;
   clearTimeout(holdTimer);holdTimer=0;pressed=null;btn.classList.remove('is-down');
   if(!held)tap();held=false;
 }
 function installTrigger(btn){
   btn.addEventListener('pointerdown',e=>{
     if(e.button!==0||btn.disabled||!e.isPrimary)return;
     if(btn.setPointerCapture)btn.setPointerCapture(e.pointerId);down(btn);
   });
   btn.addEventListener('pointerup',()=>up(btn));
   btn.addEventListener('pointercancel',cancelPress);
   btn.oncontextmenu=e=>e.preventDefault();
   btn.addEventListener('keydown',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();if(!e.repeat)down(btn);}});
   btn.addEventListener('keyup',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();up(btn);}});
   btn.addEventListener('blur',()=>{if(pressed===btn)cancelPress();});

   btn.addEventListener('click',e=>{if(e.detail===0&&!btn.disabled)tap();});
 }
 function closeFocus(){
   if(!expanded)return;
   expanded=false;cancelPress();id('arcDialog').hidden=true;
   document.body.classList.remove('arc-focus-open');
   if(backFocus&&!backFocus.hidden&&!backFocus.disabled)backFocus.focus();else if(id('arcLaunch'))id('arcLaunch').focus();
   backFocus=null;
 }
 function openFocus(){
   if(!activeGame()||!ready())return;
   backFocus=document.activeElement;expanded=true;
   id('arcDialog').hidden=false;document.body.classList.add('arc-focus-open');id('arcClose').focus();
   renderFocus();
 }
 function renderFocus(){
   if(!expanded||!activeGame())return;
   const canvas=id('arcFocusLCD');
   if(frame.legacyGame){
     const ctx=canvas.getContext('2d');ctx.drawImage(id('lcd'),0,0);
   }else ArcadePixels.draw(canvas,frame);
 }
 function reset(){
   cancelPress();closeFocus();generation++;busy=false;frame=null;update();
 }
 function observeFrame(f){frame=f;update();renderFocus();}
 function bind(options){
   if(hooks)return;
   hooks=options;
   const trigger='<span class="arc-button-icon" aria-hidden="true"></span><span class="arc-action-label">선택</span>';
   const area=document.createElement('div');area.className='arc-panel';
   area.innerHTML='<div class="arc-main"><button type="button" class="arc-trigger" id="arcKey" aria-describedby="arcHint">'+trigger+'</button>'+
     '<label class="arc-mode">선택 방식<select id="arcMode"><option value="unknown" disabled>상태 대기</option><option value="click">버튼 누르기</option><option value="dwell">회전 후 정지</option></select></label></div>'+
     '<p class="hint" id="arcHint"></p><div class="arc-gamebar"><span class="arc-game-name">블록 아케이드</span><button type="button" id="arcLaunch">게임 시작</button><button type="button" id="arcExpand" hidden>화면 확대</button></div><p id="arcSummary" class="arc-summary"></p>';
   id('turnButtons').insertAdjacentElement('afterend',area);
   const modal=document.createElement('div');modal.id='arcDialog';modal.className='arc-dialog';modal.hidden=true;
   modal.setAttribute('role','dialog');modal.setAttribute('aria-modal','true');modal.setAttribute('aria-labelledby','arcFocusTitle');
   modal.innerHTML='<div class="arc-focus"><header><h2 id="arcFocusTitle">블록 아케이드</h2><button id="arcClose" type="button">확대 닫기</button></header>'+
     '<canvas width="240" height="240" id="arcFocusLCD" aria-label="원형 게임 화면"></canvas><p id="arcFocusStatus"></p>'+
     '<div class="arc-pad"><button type="button" data-arc-code="0" aria-label="왼쪽 이동">←</button><button type="button" class="arc-trigger" aria-label="게임 버튼">'+trigger+'</button><button type="button" data-arc-code="1" aria-label="오른쪽 이동">→</button></div>'+
     '<div class="arc-aux"><button type="button" data-arc-code="4">발사</button><button type="button" data-arc-code="5">길게 누르기</button></div></div>';
   document.body.appendChild(modal);
   id('arcLaunch').onclick=()=>{cancelPress();act('launch');};
   id('arcExpand').onclick=openFocus;id('arcClose').onclick=closeFocus;
   id('arcMode').onchange=e=>{const value=e.target.value;update();act(value);};
   modal.onclick=e=>{if(e.target===modal)closeFocus();};
   for(const btn of document.querySelectorAll('.arc-trigger'))installTrigger(btn);
   for(const btn of document.querySelectorAll('[data-arc-code]'))btn.onclick=()=>act(Number(btn.dataset.arcCode));
   window.addEventListener('blur',cancelPress);
   document.addEventListener('visibilitychange',()=>{if(document.hidden)cancelPress();});
   document.addEventListener('keydown',e=>{
     if(!expanded)return;
     if(e.key==='Escape'){e.preventDefault();e.stopImmediatePropagation();closeFocus();return;}
     if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
       e.preventDefault();e.stopImmediatePropagation();
       if(!e.repeat)act(e.key==='ArrowLeft'?0:1);
     }
     if(e.key==='Tab'){
       const keys=Array.from(modal.querySelectorAll('button:not(:disabled)')),first=keys[0],last=keys[keys.length-1];
       if(e.shiftKey&&document.activeElement===first){e.preventDefault();last.focus();}
       else if(!e.shiftKey&&document.activeElement===last){e.preventDefault();first.focus();}
     }
   },true);
   update();
 }
 globalThis.DialArcade={bind,refresh:update,observeFrame,setMode(mode){source=mode;reset();},reset};
})();
