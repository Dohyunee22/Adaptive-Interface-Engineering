
'use strict';
(() => {
  const integer=(v,min,max)=>Number.isInteger(v)&&v>=min&&v<=max;
  const expect=answer=>line=>line===answer?line:undefined;
  const after=ms=>new Promise(done=>setTimeout(done,ms));
  function rxStatus(line) {
    if(!line.startsWith('APPRX,'))return;
    const raw=line.slice(6).split(',');
    if(raw.length!==10||raw.some(x=>!/^[-]?\d+$/.test(x)))throw new Error('수신기 상태 프레임 오류');
    const [session,linked,request,target,mode,value,active,revision,count,needsReadback]=raw.map(Number);
    if(!integer(session,0,2147483647)||!integer(request,0,0xffffffff)||
       !integer(revision,0,0xffffffff)||!integer(count,0,128)||!integer(mode,0,14)||
       !integer(value,0,100)||!integer(target,-1,100)||Boolean(request)!==(target>=0)||
       [linked,active,needsReadback].some(x=>x!==0&&x!==1))throw new Error('수신기 상태 범위 오류');
    return {session,linked,request,target,mode,value,active,revision,count,needsReadback};
  }
  function token(previous) {
    let value;
    do{value=crypto.getRandomValues(new Uint32Array(1))[0]&0x7fffffff;}while(!value||value===previous);
    return value;
  }
  function parseRoute(line){
    if(!line.startsWith('APPROUTE,'))return;
    const route=line.slice(9);
    if(!['BLE_KEPLER','BLE_VIRTUAL','LOCAL','IDLE','USB'].includes(route))throw new Error('수신 경로 식별 오류');
    return route;
  }
  class Buzzer {
    constructor(){this.ctx=null;this.nodes=[];this.enabled=false;}
    stop(){for(const n of this.nodes)try{n.stop();}catch{} this.nodes=[];}
    async enable(){
      const Audio=globalThis.AudioContext||globalThis.webkitAudioContext;
      if(!Audio)throw new Error('브라우저 음향을 사용할 수 없습니다.');
      if(!this.ctx)this.ctx=new Audio();
      await this.ctx.resume();
      this.enabled=this.ctx.state==='running';
      return this.enabled;
    }
    mute(){this.enabled=false;this.stop();}
    play(notes){
      this.stop();
      if(!this.enabled||!this.ctx||this.ctx.state!=='running')return;
      let at=this.ctx.currentTime+0.02;
      for(const [hz,ms] of notes){
        if(hz){
          const osc=this.ctx.createOscillator(),gain=this.ctx.createGain();
          osc.type='square';osc.frequency.value=hz;gain.gain.value=0.026;
          osc.connect(gain);gain.connect(this.ctx.destination);
          osc.onended=()=>{osc.disconnect();gain.disconnect();};
          osc.start(at);osc.stop(at+ms/1000);this.nodes.push(osc);
        }
        at+=ms/1000;
      }
    }
  }
  const empty=()=>({connected:false,transport:null,name:'',linked:false,source:'unknown',route:'IDLE',
    level:null,duty:null,ack:null,pixels:null,notes:null,revision:null,audioOn:false,error:'',rx:null});
  const commandPattern=/^APP (DOUBLE|HOLD|INPUTMODE [01]|MUSICPLAY [0-2]|MUSICCLICK|MUSICSTOP|MUSICVOL (?:100|[1-9]?[0-9])|ON|OFF|NEXT|PREV|SELECT|BACK|PAGE (?:[0-9]|1[0-5])|ACTION (?:[0-9]|1[0-5]) \d{1,2}|TIME [0-4] \d{1,3}|REVERSE [01]|LAB [45] [01])$/;
  class Lab {
    constructor({onLine=()=>{},onUpdate=()=>{},onLog=()=>{}}={}){
      this.onLine=onLine;this.update=onUpdate;this.log=onLog;
      this.buzzer=new Buzzer();this.live=null;this.ackEnabled=true;
      this.virtual={adc:1000,ambient:false,matrixEnabled:true,audioEnabled:true};
    }
    async connect(mode){
      if(this.live)throw new Error('먼저 현재 연결을 해제해 주세요.');
      if(!['ble','usb','serial'].includes(mode))throw new Error('장치 경로 오류');
      const s={mode,owner:0,level:0,revision:null,lastPing:0,previousAck:'',lastPoll:0,abandoned:false};
      const Type=mode==='ble'?KeplerPipes.BlePipe:KeplerPipes.SerialPipe;
      this.live=s;
      const pipe=s.pipe=new Type(line=>{
        if(this.live===s&&!s.abandoned)this.onLine(line);
      },error=>this.fail(s,error));
      this.update(empty());
      try{
        const name=await pipe.open();this.check(s);
        await pipe.request('APP ID',expect('APPID,WHITEUI-V2,BLE1'),6000,mode==='ble'?0:900);
        let caps=[];
        try{caps=await pipe.request('APP CAPS',l=>l.startsWith('APPCAPS,')?l.slice(8).split(','):undefined);}
        catch(e){if(!['ERR APP_SYNTAX','ERR BLE_APP_ONLY'].includes(e.message))throw e;}
        s.usbSensors=caps.includes('USBV1');s.music=caps.includes('MUSIC1');s.haptic=caps.includes('HAPTIC1');s.click=caps.includes('CLICK1');
        this.update({enhanced:s.click,musicReady:s.music,...(mode==='usb'?{usbSensors:s.usbSensors}:{})});
        if(mode==='ble')await pipe.request('APP ROLE VIRTUAL',expect('OK APP ROLE'));
        this.check(s);
        this.update({connected:true,transport:mode,name,error:''});
        this.log(mode==='ble'?'S3 BLE 프로토콜 확인':mode==='usb'?'S3 USB 테스트 연결':'S3 USB 모니터 연결');
        await this.cycle(s);
        this.loop(s);
      }catch(e){this.fail(s,e);throw e;}
    }
    check(s){if(this.live!==s||s.abandoned)throw new Error('연결이 변경됐습니다.');}
    fail(s,error){
      if(this.live!==s)return;
      this.live=null;s.abandoned=true;this.buzzer.mute();
      void s.pipe.close().catch(()=>{});
      this.update({...empty(),error:error.message});this.log(error.message);
    }
    async disconnect(){
      const s=this.live;
      if(!s)return;
      s.abandoned=true;this.live=null;this.buzzer.mute();this.update(empty());
      try{
        if(s.owner&&!s.pipe.closed)await s.pipe.request('APP RXCLOSE '+s.owner,expect('OK APP RX'),700);
      }catch{}finally{await s.pipe.close();}
    }
    async loop(s){
      try {
        while(this.live===s){
          await after(s.mode==='ble'?65:200);this.check(s);
          await this.cycle(s);
        }
      }catch(e){this.fail(s,e);}
    }
    async telemetry(s){
      if(s.haptic)await s.pipe.request('APP HAPTIC',l=>l.startsWith('APPHAPTIC,')?true:undefined);
      if(s.music)await s.pipe.request('APP MUSIC',l=>l.startsWith('APPMUSIC,')?true:undefined);
    }
    async status(s){
      let state=null,pixels=null,seq=null;
      const seen=new Set();
      await s.pipe.request('APP STATUS',line=>{
        const msg=DialProtocol.parse(line);
        if(msg&&msg.kind==='APPSTATE'){state=msg;seq=msg.seq;seen.clear();}
        if(msg&&msg.seq===seq)seen.add(msg.kind);
        if(msg&&msg.kind==='APPMATRIX'&&msg.seq===seq)pixels=msg.pixels;
        if(seq===null)return;
        const ended=s.mode==='ble'?line==='APPEND,'+seq:
          msg&&msg.seq===seq&&msg.kind===(state.page===15?'APPGAME':'APPCTX');
        if(ended){
          const required=['APPVIEW','APPSTYLE','APPGRAPH','APPINFO','APPCTX','APPMATRIX'];
          if(state.page===15)required.push('APPGAME');
          if(state.gamePhase)required.push('APPPIECE');
          if(required.some(k=>!seen.has(k))||!pixels||pixels.some(x=>x>60))throw new Error('LCD·매트릭스 프레임을 완성하지 못했습니다.');
          return true;
        }
      },4500);
      await this.telemetry(s);this.check(s);return {state,pixels};
    }
    async cycle(s){
      const rx=await s.pipe.request('APP RXSTATUS',rxStatus);this.check(s);
      if(s.mode==='serial'){await this.monitor(s,rx);return;}
      if(!rx.active){
        s.owner=0;s.revision=null;this.buzzer.stop();
        this.update({rx,linked:false,source:'unknown',route:'IDLE',level:null,duty:null,ack:null,notes:null,pixels:null});
        await this.status(s);return;
      }
      if(!s.owner||!rx.linked||rx.session!==s.owner){
        if(rx.linked)throw new Error('다른 수신기가 사용 중입니다. 기존 수신기에서 연결을 양보해 주세요.');
        const id=token(rx.session);
        await s.pipe.request((s.mode==='usb'&&s.usbSensors?'APP RXVOPEN ':'APP RXOPEN ')+id+' '+s.level,expect('OK APP RX'));
        this.check(s);
        s.sentSensors=null;s.owner=id;s.lastPing=performance.now();s.revision=rx.revision;s.pendingCue=null;
        this.update({source:'virtual',route:s.mode==='usb'?'USB':'BLE_VIRTUAL',linked:true,level:s.level,duty:this.duty(s.level),ack:null,notes:null,revision:null});
        return;
      }
      this.update({rx,linked:true,source:'virtual',route:s.mode==='usb'?'USB':'BLE_VIRTUAL'});
      if(rx.request&&this.ackEnabled){

        const previous=s.level;
        s.pwm=this.duty(rx.target);
        const applied=s.pwm===this.duty(rx.target)?rx.target:previous;
        try{
          await s.pipe.request('APP RXACK '+s.owner+' '+rx.request+' '+applied,expect('OK APP RX'));
        }catch(e){
          if(e.message==='ERR APP_RX_STALE_OR_RANGE')return;
          throw e;
        }
        this.check(s);s.level=applied;s.lastPing=performance.now();
        const ack={request:rx.request,level:applied,duty:s.pwm};
        this.update({ack,level:applied,duty:s.pwm});this.log('가상 캐플러 ACK #'+rx.request+' · '+applied+'%');
      }else if(rx.needsReadback||performance.now()-s.lastPing>420){
        await this.ping(s,rx.needsReadback?s.level:-1);
      }
      const v=this.virtual;
      const sensors=[v.ambient?v.adc:-1,Number(v.matrixEnabled),Number(v.audioEnabled)].join(' ');
      if((s.mode!=='usb'||s.usbSensors) && (s.sentSensors!==sensors||(v.ambient&&performance.now()-s.sensorsAt>=900))){
        await s.pipe.request((s.mode==='usb'?'APP RXVSENS ':'APP RXSENS ')+s.owner+' '+sensors,expect('OK APP RX'));
        this.check(s);s.sentSensors=sensors;s.sensorsAt=performance.now();
        if(!v.matrixEnabled)this.update({pixels:null});
        if(!v.audioEnabled){this.buzzer.stop();this.update({notes:null,revision:null});}
      }
      await this.notes(s,rx);
      if(performance.now()-s.lastPoll>230||!s.lastPoll){
        if(performance.now()-s.lastPing>250)await this.ping(s,-1);
        const {pixels}=await this.status(s);s.lastPoll=performance.now();
        this.update({pixels:this.virtual.matrixEnabled?pixels:null});
      }
    }
    duty(level){return Math.round(level*255/100);}
    async ping(s,level){
      await s.pipe.request('APP RXPING '+s.owner+' '+level,expect('OK APP RX'));this.check(s);
      s.lastPing=performance.now();
    }
    async notes(s,rx){
      if(rx.revision!==s.revision){
        s.revision=rx.revision;s.pendingCue={id:rx.revision,count:rx.count,pairs:[]};
        this.buzzer.stop();this.update({notes:[],revision:null});
      }
      const cue=s.pendingCue;
      if(!cue)return;

      for(let i=0;i<3&&cue.pairs.length<cue.count;i++){
        const at=cue.pairs.length;
        try{
          const chunk=await s.pipe.request('APP NOTES '+cue.id+' '+at,line=>{
            if(!line.startsWith('APPNOTES,'))return;
            const m=DialProtocol.parse(line);
            if(!m||m.rev!==cue.id||m.offset!==at||m.total!==cue.count||
               m.notes.length!==Math.min(10,cue.count-at)||
               m.notes.some(([hz,ms])=>hz>4000||!ms||ms>2000))throw new Error('음표 프레임 오류');
            return m.notes;
          });
          this.check(s);cue.pairs.push(...chunk);
          if(performance.now()-s.lastPing>450)await this.ping(s,-1);
        }catch(e){if(e.message==='ERR APP_NOTES_STALE_OR_RANGE'){s.pendingCue=null;return;}throw e;}
      }
      if(cue.pairs.length!==cue.count)return;
      const latest=await s.pipe.request('APP RXSTATUS',rxStatus);this.check(s);
      if(latest.session===s.owner&&latest.active&&latest.linked&&latest.revision===cue.id&&this.virtual.audioEnabled){
        this.update({notes:cue.pairs,revision:cue.id});this.buzzer.play(cue.pairs);
      }
      s.pendingCue=null;
    }
    async monitor(s,rx){
      const route=await s.pipe.request('APP ROUTE',parseRoute);
      const {state}=await this.status(s);
      let ack=null;
      if(route==='BLE_KEPLER'&&rx.linked&&rx.active){
        const data=await s.pipe.request('APP LASTACK',line=>{
          const m=/^APPLASTACK,(\d+),(\d+),(-?\d+)$/.exec(line);
          if(m)return m.slice(1).map(Number);
        });
        if(data[0]===rx.session&&data[1]&&integer(data[2],0,100))ack={request:data[1],level:data[2],duty:this.duty(data[2])};
      }
      const endRoute=await s.pipe.request('APP ROUTE',parseRoute);
      const endRx=await s.pipe.request('APP RXSTATUS',rxStatus);this.check(s);
      const physical=route===endRoute&&route==='BLE_KEPLER'&&Boolean(rx.session&&rx.linked&&rx.active&&endRx.session===rx.session&&endRx.linked&&endRx.active);
      const actual=physical&&state.actual>=0?state.actual:null;
      this.update({rx,route:endRoute,linked:physical,source:physical?'physical':'unknown',level:actual,
        duty:actual===null?null:this.duty(actual),ack:physical?ack:null,pixels:null,notes:null});
      const key=physical&&ack?rx.session+'/'+ack.request:'';
      if(key&&key!==s.previousAck)this.log('실물 캐플러 ACK #'+ack.request+' · '+ack.level+'%');
      s.previousAck=key;
    }
    async command(value){
      const s=this.live;
      if(!s||s.abandoned)throw new Error('S3 연결이 필요합니다.');
      if(!commandPattern.test(value))throw new Error('이 화면에서 지원하는 앱 명령이 아닙니다.');
      this.log('→ '+value);
      const result=await s.pipe.request(value,line=>/^OK APP /.test(line)?line:undefined);
      this.check(s);return result;
    }
    setVirtual(settings){
      if(typeof settings.ackEnabled==='boolean')this.ackEnabled=settings.ackEnabled;
      for(const key of ['ambient','matrixEnabled','audioEnabled']){
        if(typeof settings[key]==='boolean')this.virtual[key]=settings[key];
      }
      if(integer(settings.adc,0,4095))this.virtual.adc=settings.adc;
    }
    async audioUnlock(){
      const on=await this.buzzer.enable();this.update({audioOn:on});return on;
    }
    audioMute(){this.buzzer.mute();this.update({audioOn:false});}
  }

  async function keplerControl(command){
    if(!['PAUSE','RESUME'].includes(command))throw new Error('캐플러 전환 명령 오류');
    const pipe=new KeplerPipes.SerialPipe(()=>{},()=>{});
    try{
      await pipe.open();
      await pipe.request('STATUS',line=>/^KEPLER STATUS (?:PAUSED|SCANNING|CONNECTED) level=(?:-1|\d{1,3}) matrix=[01] buzzer=[01]$/.test(line)?true:undefined,5000,900);
      return await pipe.request(command,expect('OK KEPLER '+command),5500);
    }finally{await pipe.close();}
  }
  globalThis.DialLab={create:options=>new Lab(options),keplerControl};
})();
