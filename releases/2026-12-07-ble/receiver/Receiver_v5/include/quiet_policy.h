#pragma once
#include "sonic_wire.h"
namespace QuietPolicy {
enum Mode { Normal=0, Quiet=1, Mute=2 };
inline Mode select(bool enabled,bool quiet,bool focus,bool blank){return !enabled?Mute:quiet||focus||blank?Quiet:Normal;}
struct Lease {
 Mode mode=Normal; bool seen=false; uint32_t at=0;
 void clear(){seen=false;mode=Normal;}
 void set(Mode m,uint32_t now){mode=m;at=now;seen=true;}
 Mode get(uint32_t now)const{return seen&&uint32_t(now-at)<3000u?mode:Normal;}
};
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
inline Sonic::Cue encode(Mode m){return Sonic::Cue(int(Sonic::Cue::PolicyNormal)+int(m));}
inline bool decode(Sonic::Cue c,Mode& m){int n=int(c)-int(Sonic::Cue::PolicyNormal);if(n<0||n>2)return false;m=Mode(n);return true;}
#endif
}
