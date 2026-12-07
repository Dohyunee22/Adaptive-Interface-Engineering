#pragma once
#include "audio_feedback.h"
#include "sonic_wire.h"
namespace Sonic {
using audio::Pattern; using audio::append;
// Original short, monophonic earcons. Passive buzzer; no sampled audio.
inline Pattern cue(Cue c){Pattern p;
 switch(c){
 case Cue::Up:append(p,784,38);append(p,0,12);append(p,1047,48);break;
 case Cue::Down:append(p,784,38);append(p,0,12);append(p,523,48);break;
 case Cue::Enter:append(p,659,55);append(p,0,20);append(p,880,85);break;
 case Cue::Option:append(p,880,35);break;
 case Cue::Applied:append(p,523,60);append(p,0,20);append(p,659,60);append(p,0,20);append(p,784,115);break;
 case Cue::Cancel:append(p,659,55);append(p,0,20);append(p,523,75);break;
 case Cue::Warning:append(p,440,100);append(p,0,90);append(p,349,140);break;
 case Cue::Trout:{ // Schubert D.550 vocal opening, transposed Db to C, simplified rhythm.
  const uint16_t notes[]={392,523,523,659,659,523,392,392};
  for(unsigned i=0;i<sizeof(notes)/sizeof(notes[0]);++i){append(p,notes[i],i==5?300:145);append(p,0,25);}break;}
#if DIAL_ADAPTIVE_UX
 case Cue::Secret:{ // Original monophonic composition: Bauhaus Miniature No. 1.
  const uint16_t notes[]={523,659,784,659,587,698,880,698,659,784,988,784,
                         698,880,1047,880,784,659,587,659,523,659,587,392,
                         659,784,1047,988,880,784,659,698,587,698,880,784,
                         659,523,587,659,784,659,587,392,523,587,659,523};
  for(unsigned i=0;i<sizeof(notes)/sizeof(notes[0]);++i){append(p,notes[i],(i%12==11)?660:445);append(p,0,35);}break;}
#endif
#if defined(DIAL_STUDIO_UX) && DIAL_STUDIO_UX
 case Cue::Note0:case Cue::Note1:case Cue::Note2:case Cue::Note3:case Cue::Note4:case Cue::Note5:case Cue::Note6:case Cue::Note7:{
  const uint16_t hz[]={523,587,659,698,784,880,988,1047};append(p,hz[int(c)-int(Cue::Note0)],100);break;}
#endif
 default:break;
 }return p;}
inline Pattern brightness(int before,int after){Pattern p;if(before==after||after<0||after>100)return p;
 if(after==0){append(p,523,80);append(p,0,25);append(p,392,130);}
 else if(after==100){append(p,784,80);append(p,0,25);append(p,1047,130);}
 else {return cue(after>before?Cue::Up:Cue::Down);}
 return p;}
// Only a playing decorative melody can be stopped by Stop; warning/readback never by it.
// Navigation may interrupt music but cannot override higher-priority functional feedback.
inline bool mayReplace(int active,int incoming){return active==1||incoming>=active;}
constexpr int Music=1,Navigation=2,Confirmation=3,Readback=4,Warning=5;
inline int priority(Cue c){
#if DIAL_ADAPTIVE_UX
 if(c==Cue::Secret)return Music;
 if(c==Cue::Trout)return Confirmation;
#else
 if(c==Cue::Trout)return Music;
#endif
 if(c==Cue::Warning)return Warning;
 if(c==Cue::Applied||c==Cue::Cancel)return Confirmation;
 return Navigation;
}
}
