#pragma once
#include "MusicScores.h"
namespace music_demo {
class State {
  int selection=-1,level=40,lastRaw=-1,residual=0;
  bool resting=false;
  uint32_t clock=0,cursor=0,version=0;
 public:
  bool active()const{return selection>=0;}
  int volume()const{return level;}
  bool paused()const{return resting;}
  int track()const{return selection;}
  const char* title()const{return selection==0?"ODE TO JOY":selection==1?"TWINKLE STAR":selection==2?"METRONOME":"";}
  uint32_t position()const{return cursor;}
  uint32_t revision()const{return version;}
  void tick(uint32_t now){
    if(int32_t(now-clock)<0)return;
    if(active()&&!resting)cursor=(cursor+(now-clock)%dial_score::Tracks[selection].duration)%dial_score::Tracks[selection].duration;
    clock=now;
  }
  void start(int track,uint32_t now){
    if(track<0||track>2)return;
    selection=track;resting=false;cursor=0;clock=now;lastRaw=-1;residual=0;++version;
  }
  void stop(){if(active())++version;selection=-1;resting=false;cursor=0;lastRaw=-1;residual=0;}
  void click(){if(active()){resting=!resting;++version;}}
  void setVolume(int value){if(value>=0&&value<=100&&value!=level){level=value;++version;}}
  void turn(int steps){
    if(!active()||!steps)return;
    const int dir=steps>0?1:-1;
    for(int n=0;n<(steps>0?steps:-steps)&&n<100;++n){
      int v=level+2*dir;
      for(int landmark=25;landmark<100;landmark+=25){
        if((level<landmark&&v>landmark)||(level>landmark&&v<landmark)){v=landmark;break;}
      }
      setVolume(v<0?0:v>100?100:v);
    }
  }
  void angle(int raw,bool valid,bool reverse,uint32_t now){
    tick(now);
    if(!active()||!valid||raw<0||raw>4095){lastRaw=-1;residual=0;return;}
    if(lastRaw<0){lastRaw=raw;return;}
    int delta=raw-lastRaw;lastRaw=raw;
    if(delta==2048||delta== -2048){residual=0;return;}
    if(delta>2048)delta-=4096;
    if(delta< -2048)delta+=4096;
    residual+=(reverse?-delta:delta)*30;
    const int steps=residual/4096;
    residual-=steps*4096;turn(steps);
  }
};
inline State& current(){static State instance;return instance;}
static State& player=current();
}
