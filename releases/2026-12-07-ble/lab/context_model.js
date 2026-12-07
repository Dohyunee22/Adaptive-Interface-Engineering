'use strict';
(() => {
 const names=['OFF','BROWSE','READ','ADJUST','APPLY','SAVE','CLEAR','TOGGLE','PRESET','BACK','TIME_PICK','SOUND','ARCADE','BRIGHTNESS','COUNTDOWN','STOPWATCH','VOLUME'];
 const options=[[13],[],[9,6,2,2,2],[3,3,3,7,2,9],[9,4,5,2,4,6],[9,4],[],[11,8,8,8,7,7,7,5,7,9,7,7],[8,8,8,5,5,5,8,8,8,5,4,5,4,4,9],[9,6,10,10,4,2,10,10,7,2,6,7],[9,6,2],[9,5,6,7,7,7,2,9,2,2],[9,11,11,11,11,9],[9,10,10,10,10,4,6],[9,4,6],[9,12]];
 function family(s){if(s.active===false||s.blank)return 0;if(s.musicActive)return 16;if(s.timerRunning&&s.page===13)return 14;if(s.stopwatchRunning&&s.page===14)return 15;if(s.gamePlaying&&s.page===15)return 12;return s.editing?(options[s.page]?.[s.option]??0):1;}
 const clamp=(v,l,h)=>Math.max(l,Math.min(h,v));
 async function create(){let old=0,origin=0,initial=0,prior=null;function reset(){old=0;origin=0;initial=0;prior=null;}
 function step(s,angle,speed,dt,now){let f=family(s),tracking=f===14||f===15,clock=f===14?(s.timerRemainingMs||0):(s.stopwatchMs||0);if(f!==old){origin=angle;initial=clock;old=f;}let pitch=f===16||f===13?12:30,target=tracking?(clock-initial)*.006:0,error=target-(angle-origin);let v=tracking?clamp(error*.015,-.2,.2):f?-0.2*Math.sin(2*Math.PI*(angle-origin)/pitch):0;
 if(s.quiet)v*=.5;
 if(!Number.isFinite(v))v=0;
 return {family:f,name:names[f],pitch:f?pitch:0,normalized:v,target,error,tracking,handOverride:false,yielded:false};}
 function advance(s,a,t){let speed=prior&&t>prior.t?(a-prior.a)*1000/(t-prior.t):0;let r=step(s,a,speed,.001,t);prior={a,t};return r;}
 return {step,advance,reset,family};}
 const api={create,names};if(typeof module==='object'&&module.exports)module.exports=api;else globalThis.DialContext=api;
})();
