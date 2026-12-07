'use strict';
(() => {
 const id=s=>document.getElementById(s);
 const names=['대기','페이지 탐색','읽기','미세 조정','적용','저장','지우기','켜기·끄기','프리셋','뒤로','시간 선택','음향','아케이드','밝기','타이머','스톱워치','음량'];
 let mode='offline',engine,input,lastInput=0,out=null,shaft=0,speed=0,manual=0,previous=0,lastRaw=null,held=false;
 let telemetryAt=0,refreshAt=0,drag=0;
 const write=(s,v)=>{const el=id(s);if(el&&el.textContent!==v)el.textContent=v;};
 const deg=v=>v==null?'—':(Math.abs(v)<.05?'0.0':v.toFixed(1))+'°';
 function reset(m){
   mode=m;input=out=null;shaft=speed=manual=previous=drag=0;lastRaw=null;held=false;telemetryAt=0;
   engine?.reset();if(id('motionHold')){id('motionHold').checked=false;id('motionLocal').hidden=m!=='offline';}display();
 }
 function update(state){
   if(mode!=='offline')return;
   lastInput=performance.now();input={...state,active:state.healthy,brightness:state.desired,gameEvent:state.arcadeEvent,stamp:Math.floor(lastInput)};
   if(!window.DialMusic?.state().active)musicRaw(state.raw);
 }
 function line(s){
   if(!/^APPHAPTIC,(?:-?\d+,){9}\d+$/.test(s))return;
   const [automatic,engaged,family,pitch,drive,volts,target,error,tracking,overrides]=s.slice(10).split(',').map(Number);
   if(!names[family]||![0,1].includes(automatic)||![0,1].includes(engaged)||![0,1].includes(tracking))return;
   out={family,pitch:pitch/1000,normalized:drive/1000,volts:volts/1000,target:target/1000,error:error/1000,tracking:!!tracking,engaged:!!engaged,automatic:!!automatic,overrides};
   telemetryAt=performance.now();display();
 }
 function display(){
   if(!id('motionFamily'))return;
   const local=mode==='offline',d=local?out:performance.now()-telemetryAt<4500?out:null;
   const title=d?names[d.family]:'대기';
   const angle=d?(d.tracking?d.target-d.error:local?shaft:null):null;
   const target=d?.tracking?d.target:null;
   write('motionFamily',title); write('motionShaft',deg(angle));write('motionTarget',deg(target));
   write('motionTorque',d?(d.normalized*100).toFixed(1)+'%':'—');
   write('motionState',!d?(local?'가상 축 준비 중':'S3의 햅틱 보고 대기'):local?(d.yielded?'축 정체 · 구동 해제':'가상 축 · 모터 모델'):(!d.automatic?'수동 모터 모드':d.engaged?'S3 구동 명령 '+d.volts.toFixed(3)+' V':'S3 구동 대기'));
   id('shaftNeedle').hidden=angle==null;id('targetNeedle').hidden=target==null;
   if(angle!=null)id('shaftNeedle').style.transform='rotate('+angle+'deg)';
   if(target!=null)id('targetNeedle').style.transform='rotate('+target+'deg)';
   write('motionSummary',title==='대기'?'햅틱과 축 움직임':'햅틱과 축 움직임 · '+title);
 }
 function animate(now){
   if(mode==='offline'&&engine&&input){
     const data={...input};const music=window.DialMusic?.state?.();
     if(music?.active){data.musicActive=true;data.volume=music.volume;}
     let span=previous?Math.min(2500,Math.max(1,now-previous)):1;
     const steps=Math.ceil(span),dt=span/steps/1000;
     for(let i=0;i<steps;i++){
       const t=Math.floor(now-span+(i+1)*span/steps);
       data.stamp=t;
       if(data.timerRunning)data.timerRemainingMs=Math.max(0,Math.round(input.timerRemainingMs-(t-lastInput)));
       if(data.stopwatchRunning)data.stopwatchMs=Math.max(0,Math.round(input.stopwatchMs+(t-lastInput)));
       if(!data.timerRunning&&!data.stopwatchRunning){
         const a=manual+drag;speed=(a-shaft)/dt;shaft=a;
       }
       out=engine.step(data,shaft,Math.max(-12000,Math.min(12000,speed)),dt,t);
       if(out.tracking){
         if(held)speed=0;
         else{speed+=(out.normalized*1750-3.4*speed)*dt;shaft+=speed*dt;}
         manual=shaft;
       }
     }
     previous=now;
   }else previous=0;
   if(now-refreshAt>=64){display();refreshAt=now;}

 }
 function musicRaw(raw){
   if(lastRaw!==null){let delta=raw-lastRaw;if(delta>2048)delta-=4096;if(delta< -2048)delta+=4096;manual+=delta*360/4096;}
   lastRaw=raw;
 }
 function nudge(n){if(mode==='offline'&&n)manual+=Math.sign(n)*(out?.pitch||30);}
 function bind(api){
   id('motionHold').onchange=()=>{held=id('motionHold').checked;};
   const spring=id('motionPush'); const release=()=>{drag=0;spring.setAttribute('aria-pressed','false');};
   spring.onpointerdown=e=>{spring.setPointerCapture(e.pointerId);const music=window.DialMusic?.state();const v=music?.active?music.volume:input?.desired;drag=(v<=1?-1:1)*4;spring.setAttribute('aria-pressed','true');};
   spring.onlostpointercapture=release;spring.onpointerup=release;
   spring.onkeydown=e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();drag=4;spring.setAttribute('aria-pressed','true');}};
   spring.onkeyup=release;spring.onblur=release;
   DialContext.create().then(e=>{engine=e;}).catch(()=>write('motionState','햅틱 모델을 불러올 수 없습니다.'));
   setInterval(()=>animate(performance.now()),32);
 }
 globalThis.DialMotion={bind,reset,update,line,nudge,musicRaw};
})();
