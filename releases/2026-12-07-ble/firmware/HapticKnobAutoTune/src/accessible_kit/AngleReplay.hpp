
static AnglePort::Adapter port;
static bool seen=false;
static uint32_t lastSample=0;
static AnglePort::Event event{AnglePort::Status::Invalid,0,false};
void replayInit(uint32_t t){port.reset();seen=false;event={AnglePort::Status::Invalid,0,false};init(t);}
int replayAngle(int raw,int valid,int reverse,uint32_t t,
                ReportHardware::SensorHealth reason=ReportHardware::SensorHealth::Stale){

  const auto invalidHealth=valid||reason==ReportHardware::SensorHealth::Healthy
                         ?ReportHardware::SensorHealth::Stale:reason;

  bool gap=seen && uint32_t(t-lastSample)>100u;
  if(gap||!valid||raw<0||raw>=4096){port.reset();rotary.cancel();sensorHealth=invalidHealth;}
  advance(t);
  event=port.sample(raw,t,valid!=0,rotary.brightnessMode(),dial.step,reverse!=0);
  seen=true;lastSample=t;
  if(event.status==AnglePort::Status::Invalid){sensorHealth=invalidHealth;rotary.cancel();advance(t);return 0;}
  sensorHealth=ReportHardware::SensorHealth::Healthy;
  if(event.motion){motion(t);}
  if(event.clicks){turn(event.clicks,t);}else{advance(t);}
  return event.clicks;
}
int replayStatus(){return int(event.status);}
int replayMoved(){return event.motion;}
