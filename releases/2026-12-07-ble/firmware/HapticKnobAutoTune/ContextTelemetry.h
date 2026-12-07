#pragma once
#include "ContextHaptics.h"
#include "SerialOutput.h"
#include <stdio.h>
namespace context_haptic {


struct Status {
  bool automatic=true,engaged=false;
  Output output{};
  float volts=0;
  unsigned overrides=0;
};
struct Monitor {hk::OutputLock lock; Status status;};
inline Monitor& monitor(){static Monitor m;return m;}
inline void publishStatus(const Status& s){auto& m=monitor();hk::OutputGuard lock(m.lock);m.status=s;}
inline Status latestStatus(){auto& m=monitor();hk::OutputGuard lock(m.lock);return m.status;}
inline int milli(float x){return int(x*1000.f+(x<0?-.5f:.5f));}
inline void formatStatus(char* dst,size_t size){
  const auto s=latestStatus();const auto& o=s.output;
  snprintf(dst,size,"APPHAPTIC,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u",int(s.automatic),int(s.engaged),int(o.kind),
           milli(o.pitch/Rad),milli(o.command),milli(s.volts),milli(o.target/Rad),milli(o.error/Rad),int(o.tracking),s.overrides);
}
}
