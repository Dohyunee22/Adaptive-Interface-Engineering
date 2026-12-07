"use strict";
(() => {
  const U32 = 0xffffffff;
  const unsigned = (s, max = U32) => /^\d+$/.test(s) && Number(s) <= max;
  const between = (v, low, high) => Number.isInteger(v) && v >= low && v <= high;
  function parse(line) {
    const comma = line.indexOf(",");
    if (comma < 0) return null;
    const kind = line.slice(0, comma), body = line.slice(comma + 1);
    const fields = body.split(","), f = fields.map(Number);
    if (kind === "APPSTATE") {
      if (f.length !== 23 || fields.some(x => !/^-?\d+$/.test(x)) || !unsigned(fields[0])) return null;
      const [seq,active,page,option,editing,armed,step,desired,actual,pending,healthy,inputStatus,reverse,
        timerMs,stopwatchMs,timerOn,stopwatchOn,gamePhase,score,lines,audioRev,optionCount,audioNotes] = f;
      const bits = [active,editing,armed,pending,healthy,reverse,timerOn,stopwatchOn];
      if (!between(page,0,15) || bits.some(v=>v!==0 && v!==1) || !between(inputStatus,0,2) ||
          ![1,10,25].includes(step) || !between(desired,-1,100) || !between(actual,-1,100) ||
          !between(optionCount,0,32) || !between(audioNotes,0,128) || !between(audioRev,0,U32) ||
          !between(timerMs,0,U32) || !between(stopwatchMs,0,U32)) return null;
      return {kind,seq,active,page,option,editing,armed,step,desired,actual,pending,healthy,inputStatus,reverse,
        timerMs,stopwatchMs,timerOn,stopwatchOn,gamePhase,score,lines,audioRev,optionCount,audioNotes};
    }
    if (kind==="APPSTYLE" || kind==="APPPIECE" || kind==="APPGRAPH") {
      if(!unsigned(fields[0]) || fields.slice(1).some(x=>!(/^-?\d+$/.test(x))))return null;
      const seq=f[0];
      if(kind==="APPGRAPH") {
        if(f.length>25 || f.slice(1).some(v=>!between(v,0,4095)))return null;
        return {kind,seq,samples:f.slice(1)};
      }
      if(kind==="APPPIECE") {
        if(f.length!==4 || !between(f[1],0,7) || !between(f[2],0,3) || !between(f[3],0,2))return null;
        return {kind,seq,gameNext:f[1],gameReason:f[2],gameStatus:f[3]};
      }
      const bounds=[[0,15],[0,14],[0,4],[0,4],[0,4],[0,1],[-1,100],[0,5],[0,1],[0,2],[0,1],[0,1],[0,24]];
      if(f.length!==14 || bounds.some(([a,b],i)=>!between(f[i+1],a,b)))return null;
      const [,page,glyph,tone,footerTone,ringTone,ring,gauge,bars,large,theme,blank,graph,graphCount]=f;
      return {kind,seq,page,visiblePage:page,glyph,tone,footerTone,ringTone,ring,gauge,bars,large,theme,blank,graph,graphCount};
    }
    if (kind==="APPINPUT") {
      if(fields.length!==2||!unsigned(fields[0])||!(/^[01]$/.test(fields[1])))return null;
      return {kind,seq:f[0],clickMode:!!f[1]};
    }
    if (kind==="APPARCADE") {
      const bounds=[[0,1],[0,100],[0,255],[0,5],[0,255],[0,255],[0,100],[0,U32]];
      if(fields.length!==11||!unsigned(fields[0])||
          bounds.some(([lo,hi],i)=>!unsigned(fields[i+1])||!between(f[i+1],lo,hi))||
          !(f[5]<6||f[5]===255)||!(f[6]<12||f[6]===255)||
          (f[7]>0 && (f[5]===255||f[6]===255)))return null;
      const masks=fields.slice(9).map(v=>/^(?:[0-3][0-9a-f]){12}$/i.test(v)?v.match(/../g).map(n=>parseInt(n,16)):null);
      if(masks.some(v=>!v))return null;
      return {kind,seq:f[0],arcadePaused:!!f[1],charge:f[2],combo:f[3],shipColumn:f[4],
        pulseColumn:f[5],pulseRow:f[6],pulseLife:f[7],arcadeEvent:f[8],ghost:masks[0],activePiece:masks[1]};
    }
    if (kind === "APPCTX") {
      if(f.length!==7||!unsigned(fields[0])||![1,2,4,5,6].every(i=>/^[01]$/.test(fields[i]))||
         !/^-?\d+$/.test(fields[3])||!between(f[3],-1,4095))return null;
      const [seq,link,ambient,ambientRaw,matrixAvailable,audioAvailable,audioEnabled]=f;
      return {kind,seq,link,ambient,ambientRaw,matrixAvailable,audioAvailable,audioEnabled};
    }
    if (kind === "APPRAW") {
      if(f.length!==4 || !unsigned(fields[0]) || !unsigned(fields[1]) ||
        !/^-?\d+$/.test(fields[2]) || !between(f[2], -1,4095) || !/^[01]$/.test(fields[3]) ||
        (f[3] && f[2]<0)) return null;
      return {kind,seq:f[0],ms:f[1],raw:f[2],valid:f[3]};
    }
    if (kind === "APPNOTES") {
      const [rev,offset,total] = f;
      if (f.length<3 || f.length>13 || !unsigned(fields[0]) || !unsigned(fields[1],128) ||
          !unsigned(fields[2],128)) return null;
      const pairs=fields.slice(3).map(x=>/^(\d{1,5}):(\d{1,5})$/.exec(x));
      if (pairs.some(x=>!x || Number(x[1])>24000 || Number(x[2])>30000) || offset+pairs.length>total ||
          (!pairs.length && offset < total)) return null;
      return {kind,rev,offset,total,notes:pairs.map(x=>[Number(x[1]),Number(x[2])])};
    }
    const split=body.indexOf(",");
    if(split<0 || !unsigned(body.slice(0,split))) return null;
    const seq=Number(body.slice(0,split)), payload=body.slice(split+1);
    if(kind==="APPVIEW" || kind==="APPINFO"){
      const parts=payload.split("|");
      if(parts.length!==(kind==="APPVIEW"?5:2))return null;
      return {kind,seq,parts};
    }
    if(kind==="APPMATRIX" && /^[0-9a-f]{144}$/i.test(payload))
      return {kind,seq,pixels:payload.match(/../g).map(x=>parseInt(x,16))};
    if(kind==="APPGAME" && /^[0-9a-f]{72}$/i.test(payload))
      return {kind,seq,pixels:[...payload].map(x=>parseInt(x,16))};
    return null;
  }



  class Capture {
    constructor(limit=100000) {
      this.limit=limit;this.rows=[];this.samples=0;this.gaps=0;this.last=null;
      this.ms=0;this.breakNext=false;this.ended="";
    }
    add(frame) {
      if(this.ended)return false;
      if(this.last){
        const sequence=(frame.seq-this.last.seq)>>>0;
        const elapsed=(frame.ms-this.last.ms)>>>0;
        if(!sequence)return false;
        if(sequence>0x7fffffff || elapsed>0x7fffffff || this.ms+elapsed>U32){
          this.ended="장치 시각 또는 순번이 초기화되어 기록을 마쳤습니다."; return false;
        }
        if(!elapsed){this.last=frame;this.breakNext=true;return false;}
        if(this.rows.length+2>this.limit){this.ended="기록 한도에 도달했습니다.";return false;}
        const gap=this.breakNext || sequence>1 || elapsed>100;
        this.breakNext=false;
        if(gap){
          this.gaps++;
          if(elapsed>1)this.rows.push([this.ms+1,-1,0]);
          else this.breakNext=true;
        }
        this.ms+=elapsed;
      }
      const valid=this.breakNext?0:frame.valid;
      this.breakNext=false;
      this.rows.push([this.ms,frame.raw,valid]);this.samples++;this.last=frame;
      return true;
    }
    csv(){return "ms,angle,valid\n"+this.rows.map(row=>row.join(",")+"\n").join("");}
  }
  const pages=["밝기","환경","추세","조절","추천","네트워크","센서","접근성","즐겨찾기","활동","성능","시스템","가이드","타이머","스톱워치","블록 게임"];
  const api={parse,Capture,pages};
  if(typeof module!=="undefined"&&module.exports)module.exports=api;
  else window.DialProtocol=api;
})();
