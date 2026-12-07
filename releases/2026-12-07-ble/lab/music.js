
'use strict';
(() => {
 const $=id=>document.getElementById(id),now=()=>performance.now();
 const score=DialScores.tracks.map(notes=>{
   let duration=0;
   const events=notes.map(([hz,ms])=>{const event={hz,ms,start:duration};duration+=ms;return event;});
   return {events,duration};
 });
 let hooks,track=-1,paused=false,volume=40,pos=0,anchor=0,version=null,liveAt=0,epoch=0;
 let ctx=null,master=null,masterConnected=false,voices=new Set(),scheduledUntil=0,activationPending=false,playRequest=0;
 let lastRaw=-1,residual=0,queuedVolume=null,volumeTimer=0,volumeBusy=false,turnQueue=[],sendingTurns=false;
 let lastPaint='',lastStatus='';
 const mode=()=>hooks&&hooks.getMode(),local=()=>mode()==='offline',physical=()=>mode()==='serial';
 const active=()=>track>=0,posAt=(t=now())=>!active()?0:pos+(paused?0:Math.max(0,t-anchor));
 const ready=()=>Boolean(hooks&&hooks.isReady());
 function stopVoices(){for(const osc of voices){try{osc.stop();}catch{}}voices.clear();scheduledUntil=0;}
 function gain(){
   if(!master||!ctx)return;
   const t=ctx.currentTime,v=.14*Math.pow(volume/100,1.6);
   master.gain.cancelScheduledValues(t);
   if(!v||!active()||paused||physical()){
     master.gain.value=0;master.gain.setValueAtTime(0,t);
     if(masterConnected){master.disconnect();masterConnected=false;}
     return;
   }
   if(!masterConnected){master.connect(ctx.destination);masterConnected=true;}
   master.gain.setValueAtTime(master.gain.value,t);master.gain.linearRampToValueAtTime(v,t+.024);
 }
 async function unlock(){
   if(physical())return;
   const Audio=window.AudioContext||window.webkitAudioContext;
   if(!Audio)throw new Error('이 브라우저는 Web Audio를 지원하지 않습니다.');
   if(!ctx){ctx=new Audio();master=ctx.createGain();master.gain.value=0;}
   if(ctx.state!=='running')await ctx.resume();gain();schedule();
 }
 function note(time,hz,length){
   if(!ctx||length<.006||!hz)return;
   const osc=ctx.createOscillator(),amp=ctx.createGain();
   osc.type=track===2?'sine':'triangle';osc.frequency.setValueAtTime(hz,time);
   const attack=Math.min(.009,length/4),release=Math.min(.040,length*.34),end=time+length;
   amp.gain.setValueAtTime(0,time);amp.gain.linearRampToValueAtTime(.90,time+attack);
   amp.gain.setValueAtTime(.90,end-release);amp.gain.linearRampToValueAtTime(0,end);
   osc.connect(amp);amp.connect(master);voices.add(osc);
   osc.onended=()=>{voices.delete(osc);osc.disconnect();amp.disconnect();};osc.start(time);osc.stop(end+.003);
 }
 function schedule(){
   if(!active()||paused||physical()||!ctx||ctx.state!=='running')return;
   const cursor=posAt(),from=Math.max(cursor,scheduledUntil),horizon=cursor+140,part=score[track];
   if(from>=horizon)return;
   let line=from;
   while(line<horizon){
     const cycle=Math.floor(line/part.duration),within=line-cycle*part.duration;
     const event=part.events.find(n=>n.start+n.ms>within+.00001);
     if(!event){line=(cycle+1)*part.duration;continue;}
     const end=cycle*part.duration+event.start+event.ms;
     if(event.hz)note(ctx.currentTime+Math.max(0,line-cursor)/1000,event.hz,(end-line)/1000);
     line=end;
   }
   scheduledUntil=line;
 }
 function sync(t,p,v,position,observed){
   const stamp=now(),part=score[t],changed=track!==t||paused!==p;
   const current=t>=0&&track===t?posAt(stamp)%part.duration:0;
   const direct=t>=0?Math.abs(current-position):0,drift=t>=0?Math.min(direct,Math.abs(part.duration-direct)):0;
   if(changed||drift>185||!active()){
     stopVoices();track=t;paused=p;anchor=stamp;pos=position;
     if(changed){lastRaw=-1;residual=0;}
   }
   if(observed)liveAt=stamp;
   if(changed&&globalThis.DialArcade)DialArcade.refresh();
   if(volume!==v||changed){volume=v;gain();}
   schedule();paint();
 }
 function setLocalVolume(n){volume=Math.max(0,Math.min(100,Math.round(n)));gain();paint();}
 function turn(n){
   if(!active()||!Number.isInteger(n)||!n)return false;
   if(!ready())return true;
   if(!local()){
     for(let i=0;i<Math.min(30,Math.abs(n))&&turnQueue.length<30;i++)turnQueue.push(n>0?'NEXT':'PREV');
     void flushTurns();return true;
   }
   const d=Math.sign(n);
   for(let j=0;j<Math.min(100,Math.abs(n));j++){
     let v=volume+2*d;
     for(const mark of [25,50,75])if((volume<mark&&v>mark)||(volume>mark&&v<mark)){v=mark;break;}
     setLocalVolume(v);
   }
   return true;
 }
 function raw(v){
   if(!active()||!local())return false;
   if(!Number.isInteger(v)||v<0||v>4095){lastRaw=-1;residual=0;return true;}
   if(lastRaw>=0){
     let d=v-lastRaw;if(d>2048)d-=4096;if(d< -2048)d+=4096;
     residual+=d*30;const steps=Math.trunc(residual/4096);residual-=steps*4096;
     if(steps)turn(steps);
   }
   lastRaw=v;return true;
 }
 async function send(command){
   if(!ready())return false;
   const e=epoch;
   try{const reply=await hooks.send('APP '+command);if(e!==epoch)return false;
     if(typeof reply==='string'&&reply.startsWith('ERR'))throw new Error(reply);return true;
   }catch(err){if(e===epoch)hooks.notify(err.message);return false;}
 }
 async function flushTurns(){
   if(sendingTurns)return;
   const token=epoch;sendingTurns=true;
   try{while(token===epoch&&turnQueue.length&&ready()&&active()){
     const ok=await send(turnQueue.shift());if(!ok){turnQueue=[];break;}
   }}finally{if(token===epoch)sendingTurns=false;}
 }
 function requestVolume(v){
   if(!ready()||!active())return;
   if(local()){setLocalVolume(v);return;}
   queuedVolume=v;
   if(!volumeTimer&&!volumeBusy)volumeTimer=setTimeout(flushVolume,50);
 }
 async function flushVolume(){
   volumeTimer=0;if(volumeBusy||queuedVolume===null)return;
   const e=epoch,v=queuedVolume;queuedVolume=null;volumeBusy=true;
   await send('MUSICVOL '+v);
   if(e!==epoch)return;volumeBusy=false;if(queuedVolume!==null)volumeTimer=setTimeout(flushVolume,50);
 }
 async function play(){
   if(!ready()||activationPending||(hooks.canStart&&!hooks.canStart()))return;
   const e=epoch,n=Number($('musicTrack').value),request=++playRequest;
   activationPending=true;
   try{

     if(!physical())await unlock();
     if(epoch!==e||request!==playRequest||!ready())return;
     if(local()){stopVoices();track=-1;sync(n,false,volume,0,false);}
     else await send('MUSICPLAY '+n);
   }catch(err){if(e===epoch)hooks.notify(err.message);}
   finally{if(e===epoch){activationPending=false;paint();}}
 }
 function click(){
   if(!active())return false;
   if(!ready())return true;
   if(local()){const at=posAt()%score[track].duration;sync(track,!paused,volume,at,false);}
   else void send('MUSICCLICK');
   return true;
 }
 function stop(){
   if(!active()||!ready())return;
   if(local())sync(-1,false,volume,0,false);else void send('MUSICSTOP');
 }
 function accept(line){
   if(local()||!hooks)return false;
   const match=/^APPMUSIC,(-1|[0-2]),([01]),(\d{1,3}),(\d{1,10}),(\d{1,10})$/.exec(line);
   if(!match)return false;
   const [t,p,v,ms,seq]=match.slice(1).map(Number);
   if(t>=0&&!ready())return false;
   if(v>100||seq>0xffffffff||ms>0xffffffff||(t<0&&(p||ms))||(t>=0&&ms>=score[t].duration))return false;
   if(version!==null&&((seq-version)>>>0)>0x7fffffff)return false;
   version=seq;sync(t,!!p,v,ms,true);return true;
 }
 function reset(){
   epoch++;playRequest++;activationPending=false;track=-1;paused=false;volume=40;pos=0;anchor=0;version=null;liveAt=0;lastRaw=-1;residual=0;
   clearTimeout(volumeTimer);queuedVolume=null;volumeTimer=0;volumeBusy=false;sendingTurns=false;turnQueue=[];
   stopVoices();gain();lastPaint='';lastStatus='';if(hooks)paint();if(globalThis.DialArcade)DialArcade.refresh();
 }
 const noteName=hz=>{
   if(!hz)return '쉼표';
   const midi=Math.round(69+12*Math.log2(hz/440)),names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
   return names[(midi+120)%12]+(Math.floor(midi/12)-1);
 };
 function roll(part,within){
   const c=$('musicRoll'),g=c.getContext('2d'),W=c.width,H=c.height,windowMs=3600;
   g.fillStyle='#142735';g.fillRect(0,0,W,H);g.fillStyle='#233c49';
   for(let y=9;y<H-4;y+=10)g.fillRect(0,y,W,1);
   const start=within-650;
   const factors=part.events.filter(n=>n.hz).map(n=>Math.log2(n.hz)),lo=Math.min(...factors),hi=Math.max(...factors);
   const cycleStart=Math.floor(start/part.duration),cycleEnd=Math.floor((start+windowMs)/part.duration);
   for(let k=cycleStart;k<=cycleEnd;k++)for(const e of part.events){
     const x0=(k*part.duration+e.start-start)*W/windowMs,x1=x0+e.ms*W/windowMs;
     if(!e.hz||x1<0||x0>W)continue;
     const y=H-12-(Math.log2(e.hz)-lo)*Math.min(38/(hi-lo||1),84);
     const current=active()&&x0<=650*W/windowMs&&x1>650*W/windowMs;
     g.fillStyle=current?'#f3cd7d':x1<650*W/windowMs?'#5e7d86':'#a1ced2';g.fillRect(Math.round(x0),Math.round(y),Math.max(2,Math.round(x1-x0)-2),5);
   }
   g.fillStyle='#f6e5ab';g.fillRect(Math.floor(650*W/windowMs),3,1,H-6);
 }
 function paint(){
   if(!hooks)return;
   const a=active(),ok=ready(),t=a?track:Number($('musicTrack').value),part=score[t];
   const cursor=a?posAt()%part.duration:0,seen=!local()&&version!==null;
   const event=part.events.find(n=>n.start+n.ms>cursor)||part.events[0],name=DialScores.names[t];
   $('musicPlay').disabled=!ok||activationPending||Boolean(hooks.canStart&&!hooks.canStart());$('musicToggle').disabled=!ok||!a;$('musicStop').disabled=!ok||!a;$('musicVol').disabled=!ok||!a;
   $('musicToggle').textContent=paused?'재개':'일시정지';
   $('musicListen').hidden=!a||physical()||(ctx&&ctx.state==='running');
   const displayed=local()||seen;
   if(queuedVolume===null&&!volumeBusy&&document.activeElement!==$('musicVol'))$('musicVol').value=String(volume);
   const display=queuedVolume!==null?queuedVolume:document.activeElement===$('musicVol')?Number($('musicVol').value):volume;
   $('musicGain').textContent=displayed?display+'%':'—';
   const status=a?name+' · '+(paused?'일시정지':'재생 중'):!displayed?'송신기 상태 대기':'정지';
   if(lastStatus!==status){$('musicStatus').textContent=status;lastStatus=status;}
   $('musicNote').textContent=a&&!paused?noteName(event.hz):'—';
   $('musicWhere').textContent=physical()?'실물 케플러 부저':local()?'이 브라우저에서 재생':'S3 재생 위치에 맞춰 브라우저에서 재생';
   const key=[t,Math.floor(cursor/45),a,paused].join('/');
   if(key!==lastPaint){roll(part,cursor);lastPaint=key;}
 }
 function bind(options){
   if(hooks)return;hooks=options;
   const panel=document.createElement('details');panel.className='tools music-panel';panel.id='musicDemo';
   panel.innerHTML='<summary>음악·볼륨 데모</summary><div class="detail-body music-body"><div class="music-select"><label for="musicTrack">곡 선택</label><select id="musicTrack"></select><button type="button" id="musicPlay">곡 재생</button></div>'+
     '<div class="music-staff"><canvas id="musicRoll" width="600" height="62" aria-hidden="true"></canvas><output id="musicNote" aria-label="현재 음"></output></div>'+
     '<div class="music-status"><span id="musicStatus" role="status"></span><span id="musicWhere"></span></div>'+
     '<div class="music-control"><button type="button" id="musicToggle">일시정지</button><button type="button" id="musicStop">정지</button><button type="button" hidden id="musicListen">브라우저 소리 켜기</button>'+
     '<label for="musicVol">볼륨</label><input type="range" min="0" max="100" step="1" id="musicVol" value="40"><output id="musicGain" for="musicVol">—</output></div>'+
     '<p class="hint">재생 중에는 다이얼을 12° 돌릴 때마다 볼륨이 2%씩 바뀝니다. 버튼을 한 번 눌러 일시정지하거나 이어서 재생하세요.</p></div>';
   const before=$('inputs');if(before)before.before(panel);else document.querySelector('.workbench').after(panel);
   DialScores.names.forEach((n,i)=>$('musicTrack').add(new Option(n,i)));
   $('musicTrack').onchange=paint;$('musicPlay').onclick=play;$('musicToggle').onclick=click;$('musicStop').onclick=stop;
   $('musicListen').onclick=()=>unlock().then(paint).catch(err=>hooks.notify(err.message));
   $('musicVol').oninput=e=>{requestVolume(Number(e.target.value));paint();};
   $('musicVol').onblur=paint;panel.ontoggle=paint;
   setInterval(()=>{
     if(active()&&((hooks.canContinue&&!hooks.canContinue())||(!local()&&now()-liveAt>3500))){reset();return;}
     schedule();if(panel.open||active())paint();
   },55);
   paint();
 }
 function project(f){
   if(active()&&local()&&(f.sensorHealthy===false||(hooks.canContinue&&!hooks.canContinue())))reset();
   if(!active()||!local())return f;
   return {...f,graph:false,blank:false,gameVisible:false,matrixVisible:false,editing:false,ring:true,samples:[],gauge:volume,bars:1,glyph:7,tone:0,footerTone:0,ringTone:0,
     heading:'MUSIC',value:volume+'%',subtitle:['ODE TO JOY','TWINKLE STAR','METRONOME'][track],detail:paused?'PAUSED':'PLAYING',footer:'TURN VOLUME | CLICK'};
 }
 globalThis.DialMusic={bind,project,stop,accept,turn,raw,click,reset,refresh:paint,state:()=>({active:active(),volume,paused,track,position:active()?Math.floor(posAt()%score[track].duration):0})};
})();
