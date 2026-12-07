#pragma once
#include <stdint.h>
#ifndef DIAL_ADAPTIVE_UX
#define DIAL_ADAPTIVE_UX 0
#endif
namespace Sonic {
enum class Cue : int { Up=0, Down, Enter, Option, Applied, Cancel, Warning, Trout, Stop,
#if DIAL_ADAPTIVE_UX
 Secret,
#endif
#if defined(DIAL_STUDIO_UX) && DIAL_STUDIO_UX
 Note0,Note1,Note2,Note3,Note4,Note5,Note6,Note7,
#endif
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 PolicyNormal,PolicyQuiet,PolicyMute,
#endif
 Count };
inline bool valid(int n){return n>=0&&n<int(Cue::Count);}
inline int encode(int n){return valid(n)?-4000-n:0;}
inline bool decode(int code,Cue& cue){if(code> -4000||code< -4000-int(Cue::Count)+1)return false;cue=Cue(-4000-code);return true;}
inline bool transient(Cue c){return c==Cue::Up||c==Cue::Down||c==Cue::Option;}
struct Rate {bool seen=false;uint32_t at=0;bool allow(uint32_t now,uint32_t interval){if(seen&&uint32_t(now-at)<interval)return false;seen=true;at=now;return true;}};
}
