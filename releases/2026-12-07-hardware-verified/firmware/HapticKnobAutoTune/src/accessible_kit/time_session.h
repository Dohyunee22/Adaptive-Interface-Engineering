#pragma once
// Shared local time-tool presentation and rotation interception. No actuator control.
#include "rotary_ui.h"
#include "adaptive_session.h"
#include "context_services.h"
#include "studio_services.h"
namespace TimeUI {
struct Session {
 enum Kind:uint8_t {None=0,Timer=1,Watch=2};
 Kind owner=None; bool result=false,timerStopped=false; uint32_t timerSpan=0,stoppedRemaining=0,quietAt=0;
 static constexpr uint32_t Quiet=700;
 bool locked()const{return owner!=None;}
 bool resume(Adaptive::Focus& f,Studio::Pause& p,uint32_t now){
  if(!timerStopped||!stoppedRemaining||f.running||p.paused()||owner!=None)return false;
  f.started=now;f.span=stoppedRemaining;f.running=true;f.finished=false;p.clear();owner=Timer;result=false;timerStopped=false;return true;
 }
 void resetTimer(){timerStopped=false;stoppedRemaining=0;timerSpan=0;}
 bool running()const{return locked()&&!result;}
 static uint32_t remaining(const Adaptive::Focus& f,const Studio::Pause& p,uint32_t now){if(p.paused())return p.remaining;if(!f.running)return 0;uint32_t e=now-f.started;return e>=f.span?0u:f.span-e;}
 void update(WhiteUI::Model& m,RotaryUI::Controller& c,const Adaptive::Focus& f,const Studio::Pause& p,const ContextServices::Stopwatch& w,uint32_t now){
  const bool timerActive=f.running||p.paused();
  if(owner==None){if(timerActive){owner=Timer;timerSpan=f.span;timerStopped=false;}else if(w.running){owner=Watch;}if(owner!=None){result=false;c.cancel();}}
  if(owner!=None){
   bool active=owner==Timer?timerActive:w.running;
   // A paused timer remains owned; no home/sleep transition.
   if(!active&&!result){result=true;quietAt=now;c.cancel();}
   if(!result&&owner==Timer&&f.running&&!timerSpan)timerSpan=f.span;
   m.page=owner==Timer?WhiteUI::Page::Timer:WhiteUI::Page::Stopwatch;
   c.cancel();
  }
  m.timeLocked=locked();
  if(m.page==WhiteUI::Page::Timer){
   uint32_t rem=remaining(f,p,now);
   m.timeState=f.finished?3:f.running?1:p.paused()?2:timerStopped?4:0;
   if(timerStopped&&!timerActive&&!f.finished)rem=stoppedRemaining;
   if(!locked()&&c.editing&&c.option>=1&&c.option<=4){const int mins[]={0,5,15,25,45};rem=uint32_t(mins[c.option])*60000u;m.timeState=0;}
   m.timeSeconds=(rem+999u)/1000u;
   uint32_t span=timerSpan?timerSpan:rem;m.timeProgress=span?int(uint64_t(rem)*100u/span):0;
   if(m.timeProgress>100)m.timeProgress=100;
  }else if(m.page==WhiteUI::Page::Stopwatch){uint32_t ms=w.elapsed(now);m.timeSeconds=ms/1000u;m.timeState=ms>=ContextServices::Stopwatch::Limit?3:w.running?1:(ms||(owner==Watch&&result))?4:0;m.timeProgress=int((ms%60000u)*100u/60000u);}
 }
 // Returns true if the rotation belongs to the timer/watch rather than the page controller.
 bool turn(WhiteUI::Model& m,RotaryUI::Controller& c,Adaptive::Focus& f,Studio::Pause& p,ContextServices::Stopwatch& w,Adaptive::Alerts& alerts,uint32_t now,bool mayBrowse,bool& stopped){
  stopped=false;if(!locked())return false;
  if(result){uint32_t age=now-quietAt;quietAt=now;if(age<Quiet||!mayBrowse)return true;owner=None;result=false;m.timeLocked=false;m.notice="";return false;}
  if(owner==Timer){stoppedRemaining=remaining(f,p,now);timerStopped=true;f.cancel();p.clear();alerts.clear(Adaptive::Alerts::FocusDone);}else if(w.running)w.toggle(now);
  result=true;quietAt=now;c.cancel();m.lastInput=now;stopped=true;
  update(m,c,f,p,w,now);return true;
 }
};
}
