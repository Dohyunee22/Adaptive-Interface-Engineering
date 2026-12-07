#pragma once
#include <stdint.h>
#ifndef DIAL_CALM_UX
#define DIAL_CALM_UX 0
#endif
namespace CalmInput {
constexpr uint32_t EnterMs=DIAL_CALM_UX?1500u:1200u;
constexpr uint32_t ApplyMs=DIAL_CALM_UX?2000u:1200u;
constexpr uint32_t ExitMs=DIAL_CALM_UX?8000u:5000u;
constexpr uint32_t NavMs=120u;
constexpr double FineDegrees=DIAL_CALM_UX?12.0:3.6;
constexpr double MenuDegrees=30.0;
struct Gate {
 bool seen=false; uint32_t at=0;
 void reset(){seen=false;}
 int filter(int clicks,uint32_t now,bool brightness){
  if(!DIAL_CALM_UX||brightness){reset();return clicks;}
  if(!clicks)return 0;
  if(seen&&uint32_t(now-at)<NavMs)return 0;
  seen=true;at=now;return clicks>0?1:-1;
 }
};
}
