#pragma once
#include <stdint.h>




namespace context_haptic {
constexpr float Rad=0.01745329251994329577f;
inline float bound(float x,float lo,float hi){return x<lo?lo:(x>hi?hi:x);}
inline float mag(float x){return x<0?-x:x;}
inline int sign(float x){return (x>0)-(x<0);}
struct Input {
  bool active=false,editing=false,reverse=false,blank=false,timerRunning=false,stopwatchRunning=false,gamePlaying=false,quiet=false,musicActive=false;
  int page=0,option=0,brightness=0,step=1,gameScore=0,gameLines=0,gameEvent=0,gameKind=0,volume=50;
  uint32_t timerRemainingMs=0,timerSpanMs=0,stopwatchMs=0,stamp=0;
};
enum Family { Off=0, Browse, Read, Adjust, Apply, Save, Clear, Toggle, Preset,
              Back, TimePick, Sound, Arcade, Brightness, Countdown, Stopwatch, Volume };
constexpr const char* const Names[]={"OFF","BROWSE","READ","ADJUST","APPLY","SAVE","CLEAR","TOGGLE",
  "PRESET","BACK","TIME_PICK","SOUND","ARCADE","BRIGHTNESS","COUNTDOWN","STOPWATCH","VOLUME"};


constexpr uint8_t Count[]={1,0,5,6,6,2,0,12,15,12,3,10,6,7,3,2};
constexpr uint8_t Option[16][15]={
  {Brightness},{}, {Back,Clear,Read,Read,Read}, {Adjust,Adjust,Adjust,Toggle,Read,Back},
  {Back,Apply,Save,Read,Apply,Clear}, {Back,Apply}, {},
  {Sound,Preset,Preset,Preset,Toggle,Toggle,Toggle,Save,Toggle,Back,Toggle,Toggle},
  {Preset,Preset,Preset,Save,Save,Save,Preset,Preset,Preset,Save,Apply,Save,Apply,Apply,Back},
  {Back,Clear,TimePick,TimePick,Apply,Read,TimePick,TimePick,Toggle,Read,Clear,Toggle},
  {Back,Clear,Read}, {Back,Save,Clear,Toggle,Toggle,Toggle,Read,Back,Read,Read},
  {Back,Sound,Sound,Sound,Sound,Back}, {Back,TimePick,TimePick,TimePick,TimePick,Apply,Clear},
  {Back,Apply,Clear}, {Back,Arcade}
};
inline Family family(const Input& s){
  if(!s.active||s.blank||s.page<0||s.page>=16)return Off;
  if(s.musicActive)return Volume;
  if(s.page==13&&s.timerRunning)return Countdown;
  if(s.page==14&&s.stopwatchRunning)return Stopwatch;
  if(s.page==15&&s.gamePlaying)return Arcade;
  if(!s.editing)return Browse;
  return s.option>=0&&s.option<Count[s.page]?Family(Option[s.page][s.option]):Off;
}
struct Output {
 Family kind=Off;
 float command=0,pitch=0,target=0,error=0;
 bool tracking=false,handOverride=false,yielded=false;
};
}
