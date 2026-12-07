// Offline simulation only: uses original virtual transport and UI services.
#include "bridge.cpp"
#include "angle_port.h"
static AnglePort::Adapter port;
static bool seen=false;
static uint32_t lastSample=0;
static AnglePort::Event event{AnglePort::Status::Invalid,0,false};
extern "C" {
void replayInit(uint32_t t){port.reset();seen=false;event={AnglePort::Status::Invalid,0,false};init(t);}
int replayAngle(int raw,int valid,int reverse,uint32_t t){
  // Mark stale before advancing virtual time: do not infer motion or dwell across a gap.
  bool gap=seen && uint32_t(t-lastSample)>100u;
  if(gap||!valid||raw<0||raw>=4096){port.reset();rotary.cancel();sensorHealth=ReportHardware::SensorHealth::Stale;}
  advance(t);
  event=port.sample(raw,t,valid!=0,rotary.brightnessMode(),dial.step,reverse!=0);
  seen=true;lastSample=t;
  if(event.status==AnglePort::Status::Invalid){sensorHealth=ReportHardware::SensorHealth::Stale;rotary.cancel();advance(t);return 0;}
  sensorHealth=ReportHardware::SensorHealth::Healthy;
  if(event.motion){motion(t);}
  if(event.clicks){turn(event.clicks,t);}else{advance(t);}
  return event.clicks;
}
int replayStatus(){return int(event.status);}
int replayMoved(){return event.motion;}
}
