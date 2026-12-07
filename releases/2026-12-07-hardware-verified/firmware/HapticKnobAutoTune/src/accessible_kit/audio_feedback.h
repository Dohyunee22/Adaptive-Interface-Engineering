#pragma once
#include <stdint.h>
// Logical audio cues only. Percent readback uses standard Morse digit rhythms.
namespace audio {
struct Note { uint16_t hz, duration; };
#if defined(DIAL_ADAPTIVE_UX) && DIAL_ADAPTIVE_UX
constexpr int Capacity=128; // bounded longer melody; original exact patterns unchanged
#else
constexpr int Capacity=32;
#endif
struct Pattern { Note notes[Capacity]; int count; Pattern():notes{},count(0){} };
inline void append(Pattern& p,uint16_t hz,uint16_t ms){if(p.count<Capacity)p.notes[p.count++]={hz,ms};}
inline void digit(Pattern& p,int d){
 for(int i=0;i<5;i++){
  bool shortTone=d>=1&&d<=5?i<d:(d>=6?i>=d-5:false);
  append(p,440,shortTone?100:300);
  if(i!=4)append(p,0,100);
 }
}
inline Pattern exact(int value){
 Pattern p;if(value<0||value>100)return p;
 // Canonical decimal representation; zero is not an empty pattern.
 if(value==100){digit(p,1);append(p,0,350);digit(p,0);append(p,0,350);digit(p,0);}
 else if(value>=10){digit(p,value/10);append(p,0,350);digit(p,value%10);}
 else digit(p,value);
 return p;
}
inline Pattern endpoint(int value){Pattern p;if(value!=0&&value!=100)return p;const uint16_t hz=value==0?220:660;append(p,hz,130);append(p,0,70);append(p,hz,130);return p;}
inline int confirmationCode(int value){return value>=0&&value<=100?-1000-value:0;}
inline bool isConfirmation(int code){return code<=-1000&&code>=-1100;}
inline bool confirmationMatches(int code,int value){return isConfirmation(code)&&value>=0&&value<=100&&code==confirmationCode(value);}
inline Pattern changed(){Pattern p;append(p,440,55);return p;}
inline bool allowChange(bool enabled,bool busy,bool seen,uint32_t last,uint32_t now){return enabled&&!busy&&(!seen||uint32_t(now-last)>=150u);}
}
