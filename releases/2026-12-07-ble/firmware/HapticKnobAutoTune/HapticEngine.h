#pragma once
#include <cmath>
#include <cstdint>
namespace hk {
constexpr float kPi=3.14159265358979323846f,kTau=2*kPi;
constexpr int kModes=16;
inline float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
struct Params {int steps=12,half=90,style=1,dir=1,cue=0;};
inline Params defaults(int mode){Params p;if(mode==6)p.steps=5;return p;}
inline bool validParams(int m,const Params&p){return m>=1&&m<=kModes&&p.steps>=3&&p.steps<=24&&p.half>=20&&p.half<=180&&p.style>=0&&p.style<=4&&(p.dir==1||p.dir==-1)&&p.cue>=0&&p.cue<=1;}
inline float referenceForce(int mode,const Params&p,float angle,float velocity){
 if(!validParams(mode,p)||!std::isfinite(angle)||!std::isfinite(velocity))return 0;
 const float pitch=kTau/p.steps,limit=p.half*kPi/180.f;
 float command=0;
 switch(mode){
 case 1: return 0;
 case 6: case 7: case 8: command=-std::copysign(std::fmax(0.f,std::fabs(angle)-limit),angle);break;
 case 9: command=-angle;break;
 case 10: command=-angle+std::copysign(limit*.5f,angle);break;
 case 11: command=-.05f*velocity;break;
 case 12: command=-.1f*std::tanh(velocity);break;
 case 15: case 16: return 0;
 default: command=-.2f*std::sin(kTau*angle/pitch);break;
 }
 return clamp(command,-1.f,1.f);
}
}
