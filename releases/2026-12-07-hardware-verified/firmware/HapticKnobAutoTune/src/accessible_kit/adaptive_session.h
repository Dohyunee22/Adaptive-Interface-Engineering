#pragma once
#include <stdint.h>
#ifndef DIAL_CONTEXT_UX
#define DIAL_CONTEXT_UX 0
#endif
namespace Adaptive {
// RAM-only, independent of actuator state. Durations are bounded well below wrap interval.
struct Focus {
 bool running=false,finished=false; uint32_t started=0,span=0;
 bool start(int minutes,uint32_t now){if(minutes!=5&&minutes!=25&&!(DIAL_CONTEXT_UX&&(minutes==15||minutes==45)))return false;started=now;span=uint32_t(minutes)*60000u;running=true;finished=false;return true;}
 void cancel(){running=false;finished=false;span=0;}
 bool tick(uint32_t now){if(!running||uint32_t(now-started)<span)return false;running=false;finished=true;return true;}
 int minutes(uint32_t now)const{if(!running)return 0;uint32_t e=now-started;if(e>=span)return 0;return int((span-e+59999u)/60000u);}
};
// Observe only validated distinct samples. Deadband in raw ADC counts; no lux claims.
struct AmbientWatch {
 bool enabled=false,seen=false,baseline=false,baseDark=false,candidate=false,candidateDark=false,notified=false;
 uint32_t lastId=0,since=0,lastAlert=0; unsigned samples=0;
 void reset(){seen=false;baseline=false;candidate=false;samples=0;}
 void set(bool on){enabled=on;reset();notified=false;}
 bool observe(bool valid,int raw,uint32_t id,uint32_t now,int threshold,bool lowIsDark){
  if(!enabled||!valid||raw<0||raw>4095||threshold<64||threshold>4031){reset();return false;}
  if(seen&&lastId==id)return false;
  seen=true;lastId=id;
  int d=raw-threshold;
  if(d>-64&&d<64){candidate=false;samples=0;return false;}
  bool dark=lowIsDark?d<0:d>0;
  if(baseline&&dark==baseDark){candidate=false;samples=0;return false;}
  if(!candidate||candidateDark!=dark){candidate=true;candidateDark=dark;since=now;samples=1;return false;}
  if(samples<3)++samples;
  if(samples<3||uint32_t(now-since)<5000u)return false;
  candidate=false;samples=0;
  if(!baseline){baseline=true;baseDark=dark;return false;}
  baseDark=dark;
  if(notified&&uint32_t(now-lastAlert)<60000u)return false;
  notified=true;lastAlert=now;return true;
 }
};
// One pending notification of each kind, bounded delivery window; no retries after enqueue attempt.
struct Alerts {
 enum Kind { FocusDone=0, AmbientChanged=1 };
 bool pending[2]={false,false}; uint32_t at[2]={0,0};
 bool delivered=false;uint32_t last=0;
 void add(Kind k,uint32_t now){pending[int(k)]=true;at[int(k)]=now;}
 void clear(Kind k){pending[int(k)]=false;}
 int take(uint32_t now,bool allowed){for(int i=0;i<2;++i)if(pending[i]&&uint32_t(now-at[i])>=60000u)pending[i]=false;if(!allowed||(delivered&&uint32_t(now-last)<2500u))return -1;for(int i=0;i<2;++i)if(pending[i]){pending[i]=false;delivered=true;last=now;return i;}return -1;}
};
inline const char* focusText(const Focus& f,uint32_t now){
 static const char* const labels[]={"FOCUS COMPLETE","FOCUS 1 MIN LEFT","FOCUS 2 MIN LEFT","FOCUS 3 MIN LEFT","FOCUS 4 MIN LEFT","FOCUS 5 MIN LEFT","FOCUS 6 MIN LEFT","FOCUS 7 MIN LEFT","FOCUS 8 MIN LEFT","FOCUS 9 MIN LEFT","FOCUS 10 MIN LEFT","FOCUS 11 MIN LEFT","FOCUS 12 MIN LEFT","FOCUS 13 MIN LEFT","FOCUS 14 MIN LEFT","FOCUS 15 MIN LEFT","FOCUS 16 MIN LEFT","FOCUS 17 MIN LEFT","FOCUS 18 MIN LEFT","FOCUS 19 MIN LEFT","FOCUS 20 MIN LEFT","FOCUS 21 MIN LEFT","FOCUS 22 MIN LEFT","FOCUS 23 MIN LEFT","FOCUS 24 MIN LEFT","FOCUS 25 MIN LEFT","FOCUS 26 MIN LEFT","FOCUS 27 MIN LEFT","FOCUS 28 MIN LEFT","FOCUS 29 MIN LEFT","FOCUS 30 MIN LEFT","FOCUS 31 MIN LEFT","FOCUS 32 MIN LEFT","FOCUS 33 MIN LEFT","FOCUS 34 MIN LEFT","FOCUS 35 MIN LEFT","FOCUS 36 MIN LEFT","FOCUS 37 MIN LEFT","FOCUS 38 MIN LEFT","FOCUS 39 MIN LEFT","FOCUS 40 MIN LEFT","FOCUS 41 MIN LEFT","FOCUS 42 MIN LEFT","FOCUS 43 MIN LEFT","FOCUS 44 MIN LEFT","FOCUS 45 MIN LEFT"};
 if(f.running)return labels[f.minutes(now)];
 return f.finished?labels[0]:"FOCUS TIMER OFF";
}
}
