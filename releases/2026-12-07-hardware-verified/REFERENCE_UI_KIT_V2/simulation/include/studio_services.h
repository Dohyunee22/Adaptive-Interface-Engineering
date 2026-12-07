#pragma once
#include "white_ui_core.h"
#include "adaptive_session.h"
#include "calm_input.h"
namespace Studio {
using WhiteUI::percentOK; using WhiteUI::stepOK;
// All services are bounded, session-local and independent of motor control.
struct Profile {
 int brightness=-1,step=1; uint8_t theme=0; bool large=true,autoHome=true,idle=false,adaptive=false,quiet=false;
 bool audio=true; uint8_t favorites[3]={255,255,255}; // web profile extension
 int ambient=-1; // metadata only; never restored as sensor input
 bool valid()const{return percentOK(brightness)&&stepOK(step)&&theme<=2&&(favorites[0]<=100||favorites[0]==255)&&(favorites[1]<=100||favorites[1]==255)&&(favorites[2]<=100||favorites[2]==255);}
 bool same(const Profile& b)const{return brightness==b.brightness&&step==b.step&&theme==b.theme&&large==b.large&&autoHome==b.autoHome&&idle==b.idle&&adaptive==b.adaptive&&quiet==b.quiet&&audio==b.audio&&favorites[0]==b.favorites[0]&&favorites[1]==b.favorites[1]&&favorites[2]==b.favorites[2];}
};
struct Journal {
 Profile current,previous,capsule[2],target; bool active=false; uint32_t at=0;
 void resetLink(){current=Profile{};previous=Profile{};active=false;}
 void observe(Profile p){if(active||!p.valid())return;if(current.valid()&&!current.same(p))previous=current;current=p;}
 bool store(int slot,Profile p){if(active||slot<0||slot>1||!p.valid())return false;capsule[slot]=p;return true;}
 Profile candidate(int slot)const{return slot==2?previous:slot>=0&&slot<2?capsule[slot]:Profile{};}
 bool begin(int slot,Profile base,uint32_t now){if(active||!base.valid())return false;Profile p=candidate(slot);if(!p.valid())return false;observe(base);target=p;active=true;at=now;return true;}
 bool expired(uint32_t now)const{return active&&uint32_t(now-at)>=3000u;}
 void abort(){active=false;}
 bool complete(int actual,uint32_t now,Profile& out){if(!active)return false;active=false;if(uint32_t(now-at)>=3000u||actual!=target.brightness)return false;out=target;return true;}
};
// Software sensitivity only: explicit opt-in, step-1 brightness mode only.
// Direction reversals and slow clicks are precise, menus never accelerated.
struct DNA {
 bool enabled=false,seen=false;uint32_t at=0;int dir=0;uint8_t rapid=0;unsigned fine=0,fast=0;
 void reset(){seen=false;rapid=0;dir=0;}
 int transform(int clicks,int step,uint32_t now){if(!clicks)return 0;int sign=clicks>0?1:-1;int bounded=clicks>12?12:clicks< -12?-12:clicks;
  if(!enabled||step!=1){reset();return clicks;}
  uint32_t dt=now-at;if(seen&&dir==sign&&dt<=90u){if(rapid<3)++rapid;}else rapid=0;
  seen=true;at=now;dir=sign;int gain=rapid>=3&&!DIAL_CALM_UX?3:rapid>=2?2:1;
  if(gain==1){if(fine<UINT32_MAX)++fine;}else if(fast<UINT32_MAX)++fast;
  int out=bounded*gain;return out>12?12:out< -12?-12:out;
 }
 int pace()const{return fine||fast?int(uint64_t(fast)*100/(uint64_t(fine)+fast)):0;}
};
// Existing history only, real samples and fresh classified sensor required.
inline int rhythm(const WhiteUI::History& h,bool fresh){if(!fresh||h.count<3)return -1;unsigned lo=4095,hi=0;for(unsigned i=0;i<h.count;i++){unsigned v=h.at(i);if(v>4095)return -1;if(v<lo)lo=v;if(v>hi)hi=v;}return int(((hi-lo)*100u+2047u)/4095u);}
struct Sculpture {
 bool active=false;int note=0;uint32_t at=0;
 void start(uint32_t now){active=true;note=0;at=now;}
 void stop(){active=false;}
 bool tick(uint32_t now,bool allowed){if(active&&(!allowed||uint32_t(now-at)>=5000u)){stop();return true;}return false;}
 int turn(int clicks,uint32_t now){if(!active||!clicks)return -1;note=(note+clicks%8+8)%8;at=now;return note;}
};
inline const char* noteName(int n){static const char* const names[]={"C5","D5","E5","F5","G5","A5","B5","C6"};return n>=0&&n<8?names[n]:"-";}
// Pausing retains only bounded remaining duration; a new timer or cancel clears it.
struct Pause {
 uint32_t remaining=0;
 bool paused()const{return remaining!=0;}
 void clear(){remaining=0;}
 int minutes()const{return int((remaining+59999u)/60000u);}
 bool toggle(Adaptive::Focus& f,uint32_t now){
  if(remaining){f.started=now;f.span=remaining;f.running=true;f.finished=false;clear();return true;}
  if(!f.running)return false;
  uint32_t elapsed=now-f.started;if(elapsed>=f.span)return false;
  remaining=f.span-elapsed;f.running=false;f.finished=false;return true;
 }
};
// Absolute difference from the captured ADC value. No inferred lux or calibration.
inline int echo(const Profile& p,int raw,bool fresh){if(!p.valid()||!fresh||!WhiteUI::adcOK(raw)||!WhiteUI::adcOK(p.ambient))return -1;int d=raw-p.ambient;if(d<0)d=-d;return (d*100+2047)/4095;}
// Noncritical navigation cues can be quieted without suppressing safety/readback/alerts.
inline bool quietNavigation(bool userQuiet){return userQuiet;}
inline uint32_t navigationInterval(bool focusRunning){return focusRunning?250u:100u;}
}
