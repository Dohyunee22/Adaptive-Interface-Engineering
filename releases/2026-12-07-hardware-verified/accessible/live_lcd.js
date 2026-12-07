"use strict";
class LiveLCD {
  constructor(canvas) { this.canvas=canvas; this.reset(); }
  reset() {
    this.seq=null;
    this.parts={};
    this.canvas.hidden=true;
  }
  accept(m) {
    if (m.kind==="APPSTATE") {
      this.seq=m.active?m.seq:null;
      this.parts={APPSTATE:m};
      if (!m.active) this.canvas.hidden=true;
      return;
    }
    if (m.seq!==this.seq || this.seq===null) return;
    const p=this.parts;
    p[m.kind]=m;
    if (p.drawn || !p.APPVIEW || !p.APPSTYLE || !p.APPGRAPH || !p.APPCTX) return;
    const s=p.APPSTATE;
    const st=p.APPSTYLE;
    const gameVisible=s.gamePhase!==0;
    if (st.graphCount!==p.APPGRAPH.samples.length ||
         (gameVisible && (!p.APPGAME || !p.APPPIECE || (p.APPINPUT && !p.APPARCADE)))) return;
    const [heading,value,subtitle,detail,footer]=p.APPVIEW.parts;
    const f={...st,heading,value,subtitle,detail,footer,samples:p.APPGRAPH.samples,
      blank:st.blank && Boolean(s.healthy),sensorHealthy:Boolean(s.healthy),
      gameVisible,gamePhase:s.gamePhase,gameLines:s.lines,gameScore:s.score};
    if(p.APPINPUT)f.clickMode=p.APPINPUT.clickMode;
    if (gameVisible) {
      f.legacyGame=true;
      if(p.APPARCADE)Object.assign(f,p.APPARCADE);
      Object.assign(f,p.APPPIECE);
      f.game=Array.from({length:12},(_,y)=>p.APPGAME.pixels.slice(y*6,y*6+6));
    }
    if (window.WhiteLCD) {
      window.WhiteLCD.draw(this.canvas,f);
      this.canvas.hidden=false;
      p.drawn=true;
    }
  }
}
