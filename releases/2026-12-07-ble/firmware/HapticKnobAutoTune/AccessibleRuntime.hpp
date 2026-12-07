#pragma once
#include "AccessibleApp.h"
#include "MusicDemo.h"
#include "SerialOutput.h"
#include "BleWire.h"
#include "ContextTelemetry.h"
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>



namespace app_runtime {
enum class Kind {
  Sample, Status, Power, Reverse, Previous, Next, Select, Back, Double, Hold, InputMode, Haptic, Page,
  Action, Time, Lab, Notes, Menu, Raw, Suspend,
  RxStatus, RxOpen, RxPing, RxAck, RxClose, RxLocal, VirtualUsbOpen, VirtualUsbSensors, MusicState, MusicPlay, MusicClick, MusicStop, MusicVolume, Capabilities, Id, Pixels, Route, LastAck
};
struct Event {
  Kind kind;
  uint32_t ms, seq;
  int first, second;
};
constexpr unsigned queueSize=32;
static Event queue[queueSize]{};
static unsigned head=0, count=0;
static hk::OutputLock lock;
static hk::SerialOutput* output=nullptr;
static bool available=false, workerEnabled=true, reverse=false, record=false;
static std::atomic<bool> frontEnabled{true};
enum class Route { USB, VirtualBLE, KeplerBLE };
static Route sessionRoute=Route::USB,peerRole=Route::USB;
static uint32_t roleEpoch=0,ownerEpoch=0;
static int ownerSession=0,lastAckSession=0,lastAckLevel=-1;
static uint32_t lastAckRequest=0;
inline void clearReceipt(){lastAckSession=0;lastAckRequest=0;lastAckLevel=-1;}
static uint32_t sampleSequence=0, consumedSequence=0, lastPublish=0, wireSequence=0;
static bool hadSample=false, hadInvalid=false;
using Health=ReportHardware::SensorHealth;
static Health invalidReason=Health::Stale;


struct EncoderBus {
  bool angleSeen=false,angleOK=false,statusSeen=false,statusOK=false;
  void record(uint8_t reg,bool ok) {
    if(reg==ReportHardware::RAW_REGISTER){angleSeen=true;angleOK=ok;}
    if(reg==ReportHardware::STATUS_REGISTER){statusSeen=true;statusOK=ok;}
  }
  Health diagnosis(bool valid,uint8_t status) const {
    if(valid)return Health::Healthy;
    if((angleSeen&&!angleOK)||(statusSeen&&!statusOK))return Health::ReadFailed;
    if(!statusSeen)return Health::Waiting;
    const auto magnet=ReportHardware::magnetHealth(status);
    return magnet==Health::Healthy?Health::Stale:magnet;
  }
};
static EncoderBus encoderBus;
static accessible_ui::Snapshot display{};
static context_haptic::Input hapticView{};
static bool motorTracking=false, heldTracking=false;
static int heldRaw=-1;
static uint32_t timeGeneration=0,pendingOverrideGeneration=0;
inline context_haptic::Input hapticContext(){hk::OutputGuard guard(lock);return hapticView;}
inline void setHapticTracking(bool tracking){motorTracking=tracking;}
inline void timeHandOverride(uint32_t){
  hk::OutputGuard guard(lock);
  if(hapticView.timerRunning||hapticView.stopwatchRunning)pendingOverrideGeneration=timeGeneration;
}
struct Save {uint32_t revision=0;uint8_t bytes[10]{};};
static Save requestedSave{};
static uint32_t observedSave=0, saveResultRevision=0, reportedSave=0;
static bool saveResultOK=false;

inline bool push(const Event& e) {
  hk::OutputGuard guard(lock);
  unsigned cap=e.kind==Kind::Sample?queueSize:queueSize-3;
  if(count>=cap)return false;
  queue[(head+count)%queueSize]=e;
  ++count;
  return true;
}
inline bool pop(Event& e) {
  hk::OutputGuard guard(lock);
  if(!count)return false;
  e=queue[head];
  head=(head+1)%queueSize;
  --count;
  return true;
}
inline bool sendCommand(Kind kind,uint32_t ms,int a=0,int b=0) {
  if(!available || !push({kind,ms,0,a,b})) {
    if(output)output->enqueue("ERR APP_BUSY_OR_UNAVAILABLE");
    return false;
  }
  if(kind==Kind::Power)frontEnabled=a!=0;
  return true;
}
inline accessible_ui::Snapshot displayView() {
  hk::OutputGuard guard(lock);
  return display;
}
inline void invalidate() { hadInvalid=true;invalidReason=Health::Stale; }
inline void publishAngle(uint32_t now,int raw,bool valid,bool interactive,Health health=Health::Stale) {
  if(!available)return;
  if(!valid){hadInvalid=true;invalidReason=health;}
  if(uint32_t(now-lastPublish)<20u)return;
  lastPublish=now;
  const int flags=(valid&&!hadInvalid?1:0)|(interactive?2:0)|(int(invalidReason)<<2)|(motorTracking?0x1000:0);

  if(push({Kind::Sample,now,++sampleSequence,raw,flags}))hadInvalid=false;
}
inline bool nextSave(uint32_t last,Save& result) {
  hk::OutputGuard guard(lock);
  if(!requestedSave.revision||requestedSave.revision==last)return false;
  result=requestedSave;return true;
}
inline void saved(uint32_t revision,bool ok) {
  hk::OutputGuard guard(lock);
  saveResultRevision=revision;saveResultOK=ok;
}

struct Packet {
  char bytes[1140]{};
  size_t used=0;
  bool ok=true;
  void append(const char* format,...) {
    if(!ok)return;
    va_list args;va_start(args,format);
    int n=vsnprintf(bytes+used,sizeof(bytes)-used,format,args);va_end(args);
    if(n<0 || size_t(n)>=sizeof(bytes)-used){ok=false;return;}
    used+=size_t(n);
  }
  void field(const char* s) {
    while(*s) {
      if(used+2>=sizeof(bytes)){ok=false;return;}
      char c=*s++;
      bytes[used++]=c=='|'||c=='\n'||c=='\r'?' ':c;
    }
    bytes[used]=0;
  }
};
inline void pixelsHex(char (&pixels)[145]) {
  constexpr char digits[]="0123456789ABCDEF";
  for(int i=0;i<72;++i){
    unsigned v=unsigned(accessible::matrixPixel(i))&255u;
    pixels[2*i]=digits[v>>4];pixels[2*i+1]=digits[v&15];
  }
  pixels[144]=0;
}
template<class Tx> inline void status(const accessible::Snapshot& s,Tx& tx,bool wireless) {
  Packet p;
  const unsigned long id=++wireSequence;
  p.append("APPSTATE,%lu,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%lu,%lu,%d,%d,%d,%d,%d,%lu,%d,%d\n",
      id,int(workerEnabled),int(s.page),int(s.option),int(s.editing),int(s.armed),int(s.step),
      int(s.desired),int(s.actual),int(s.pending),int(s.sensorHealthy),int(s.inputStatus),int(reverse),
      (unsigned long)s.timerRemainingMs,(unsigned long)s.stopwatchMs,int(s.timerRunning),
      int(s.stopwatchRunning),int(s.gamePhase),int(s.gameScore),int(s.gameLines),
      (unsigned long)s.audioRevision,int(s.optionCount),int(s.audioNotes));
  p.append("APPVIEW,%lu,",id);
  p.field(s.view.heading);p.append("|");p.field(s.view.value);p.append("|");p.field(s.view.subtitle);
  p.append("|");p.field(s.view.detail);p.append("|");p.field(s.view.footer);
  p.append("\nAPPINFO,%lu,",id);p.field(s.notice);p.append("|");p.field(s.optionLabel);
  p.append("\nAPPMATRIX,%lu,",id);
  constexpr char hex[]="0123456789ABCDEF";
  char pixels[145]{};
  pixelsHex(pixels);
  p.append("%s\n",pixels);
  const auto& v=s.view;
  p.append("APPSTYLE,%lu,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u\n",
           id,unsigned(v.page),unsigned(v.glyph),unsigned(v.tone),unsigned(v.footerTone),
           unsigned(v.ringTone),unsigned(v.ring),int(v.gauge),unsigned(v.bars),unsigned(v.large),
           v.contrast?2u:v.dark?1u:0u,unsigned(v.blank),unsigned(v.graph),unsigned(v.graphCount));
  p.append("APPGRAPH,%lu",id);
  for (unsigned i=0;i<v.graphCount&&i<24;++i)p.append(",%u",unsigned(v.samples[i]));
  p.append("\n");
  if (v.gameVisible) p.append("APPPIECE,%lu,%u,%u,%u\n",id,unsigned(v.gameNext),
                             unsigned(v.gameReason),unsigned(v.gameStatus));
  p.append("APPINPUT,%lu,%d\n",id,int(v.clickMode));
  if(s.page==15){
    char ghost[25]{},active[25]{};
    for(unsigned y=0;y<12;++y){
      ghost[2*y]=hex[v.ghost[y]>>4];ghost[2*y+1]=hex[v.ghost[y]&15];
      active[2*y]=hex[v.activePiece[y]>>4];active[2*y+1]=hex[v.activePiece[y]&15];
    }
    p.append("APPARCADE,%lu,%u,%u,%u,%u,%u,%u,%u,%lu,%s,%s\n",id,unsigned(v.arcadePaused),
             unsigned(v.charge),unsigned(v.combo),unsigned(v.shipColumn),unsigned(v.pulseColumn),
             unsigned(v.pulseRow),unsigned(v.pulseLife),(unsigned long)v.arcadeEvent,ghost,active);
  }
  p.append("APPCTX,%lu,%d,%d,%d,%d,%d,%d\n",id,int(s.link),int(s.ambient),s.ambientRaw,
           int(s.matrixAvailable),int(s.audioAvailable),int(s.audioEnabled));
  if(s.page==15){
    char cells[73]{};
    for(int i=0;i<72;++i)cells[i]=hex[s.view.game[i/6][i%6]&15u];
    p.append("APPGAME,%lu,%s\n",id,cells);
  }
  if(wireless)p.append("APPEND,%lu\n",id);
  if(!p.ok||!tx.enqueuePacket(p.bytes,p.used))tx.enqueue("ERR APP_TX_BUSY");
}
inline void status(const accessible::Snapshot& s){status(s,*output,false);}
template<class Tx> inline void notes(uint32_t revision,int offset,const accessible::Snapshot& s,Tx& tx) {
  if(revision!=s.audioRevision || offset<0 || offset>=s.audioNotes){
    tx.enqueue("ERR APP_NOTES_STALE_OR_RANGE");return;
  }
  Packet p;p.append("APPNOTES,%lu,%d,%d",(unsigned long)revision,offset,int(s.audioNotes));
  for(int i=offset;i<s.audioNotes&&i<offset+10;++i)p.append(",%d:%d",accessible::noteHz(i),accessible::noteMs(i));
  p.append("\n");
  if(!tx.enqueuePacket(p.bytes,p.used))tx.enqueue("ERR APP_TX_BUSY");
}
static bool musicFocused=false;
static int musicHeldRaw=-1,musicSession=0;
static uint32_t musicSourceEpoch=0;
static std::atomic<bool> stopMusicRequested{false};
inline void requestMusicRelease(){stopMusicRequested.store(true);}
inline void musicStartedBy(uint32_t epoch){musicSourceEpoch=epoch;}
inline bool musicCanStart(const accessible::Snapshot& s){
  return ownerSession>0 && s.link && s.sensorHealthy && s.audioAvailable && s.audioEnabled && !s.quiet &&
         accessible::musicModalAvailable();
}
inline void musicView(accessible_ui::Snapshot& v){
  const auto& m=music_demo::player;
  if(!m.active())return;
  v.blank=false;v.editing=false;v.matrixVisible=false;v.gameVisible=false;v.graph=false;
  v.gauge=m.volume();v.large=true;
  snprintf(v.heading,sizeof v.heading,"MUSIC TEST");
  snprintf(v.value,sizeof v.value,"%d%%",m.volume());
  snprintf(v.subtitle,sizeof v.subtitle,"%s",m.title());
  snprintf(v.detail,sizeof v.detail,"%s",m.paused()?"PAUSED":"TURN: VOLUME");
  snprintf(v.footer,sizeof v.footer,"USB: APP MUSICSTOP");
}
inline void syncMusicMode(){
  bool active=music_demo::player.active();
  if(active && (!workerEnabled || (musicSourceEpoch&&musicSourceEpoch!=blewire::bus.link()) ||
                (musicFocused&&musicSession!=ownerSession) || !musicCanStart(accessible::snapshot()))){
    music_demo::player.stop();active=false;
  }
  if(active!=musicFocused){
    musicHeldRaw=-1;
    if(active){musicSession=ownerSession;accessible::musicFocus(accessible::snapshot().stamp);}
    else{musicSourceEpoch=0;musicSession=0;accessible::resetAngleBaseline();}
    musicFocused=active;
  }
}
inline void cache() {
  syncMusicMode();
  auto s=accessible::snapshot();musicView(s.view);
  s.view.active=workerEnabled;
  auto rev=accessible::settingsRevision();
  Save next;
  context_haptic::Input h;
  h.active=workerEnabled&&s.sensorHealthy;h.editing=s.editing;h.reverse=reverse;h.blank=s.blank;
  h.timerRunning=s.timerRunning;h.stopwatchRunning=s.stopwatchRunning;
  h.musicActive=music_demo::player.active();h.volume=music_demo::player.volume();
  h.gameKind=s.view.clickMode&&s.gamePhase!=0?1:0;
  h.gamePlaying=s.gamePhase==1&&!s.view.arcadePaused;h.quiet=s.quiet;
  h.page=s.page;h.option=s.option;h.brightness=s.desired;h.step=s.step;
  h.gameScore=s.gameScore;h.gameLines=s.gameLines;h.gameEvent=int(s.view.arcadeEvent);
  h.timerRemainingMs=s.timerRemainingMs;h.timerSpanMs=s.timerSpanMs;h.stopwatchMs=s.stopwatchMs;h.stamp=s.stamp;
  const bool save=rev!=observedSave && accessible::readSettings(next.bytes);
  next.revision=rev;
  {
    hk::OutputGuard guard(lock);
    display=s.view;
    if(h.timerRunning!=hapticView.timerRunning||h.stopwatchRunning!=hapticView.stopwatchRunning){
      if(++timeGeneration==0)++timeGeneration;
    }
    hapticView=h;
    if(save)requestedSave=next;
  }
  if(save)observedSave=rev;
}
template<class Tx> inline void processFrom(const Event& e,uint32_t current,Tx& tx,uint32_t epoch) {
  const bool wireless=epoch!=0;
  if(e.kind==Kind::Capabilities){tx.enqueue("APPCAPS,USBV1,CLICK0,HAPTIC0,MUSIC1");return;}
  if(e.kind>=Kind::MusicState&&e.kind<=Kind::MusicVolume){
    auto& music=music_demo::player;music.tick(current);
    if(e.kind==Kind::MusicState){
      char line[98];snprintf(line,sizeof line,"APPMUSIC,%d,%d,%d,%lu,%lu",music.track(),int(music.paused()),music.volume(),
                             (unsigned long)music.position(),(unsigned long)music.revision());
      tx.enqueue(line);return;
    }
    if(!workerEnabled||(e.kind==Kind::MusicPlay&&!musicCanStart(accessible::snapshot()))||
       (wireless&&(!ownerEpoch||ownerEpoch!=epoch))){tx.enqueue("ERR APP_MUSIC_UNAVAILABLE");return;}
    if(e.kind==Kind::MusicPlay&&e.first>=0&&e.first<=2){musicStartedBy(epoch);music.start(e.first,current);}
    else if(e.kind==Kind::MusicStop)music.stop();
    else if(e.kind==Kind::MusicClick&&music.active())music.click();
    else if(e.kind==Kind::MusicVolume&&music.active()&&e.first>=0&&e.first<=100)music.setVolume(e.first);
    else{tx.enqueue("ERR APP_MUSIC_RANGE");return;}
    cache();tx.enqueue("OK APP MUSIC");return;
  }
  if(e.kind==Kind::VirtualUsbOpen || e.kind==Kind::VirtualUsbSensors){
    bool ok=false;
    if(!wireless && workerEnabled && int32_t(current-e.ms)<=300){
      if(e.kind==Kind::VirtualUsbOpen){
        ok=accessible::receiverVirtualUsbOpen(e.first,e.second,e.ms);
        if(ok){sessionRoute=Route::USB;ownerEpoch=0;ownerSession=e.first;clearReceipt();}
      }else if(!ownerEpoch && ownerSession==e.first){
        ok=accessible::receiverVirtualUsbSensors(e.first,e.second,int(e.seq&1),int((e.seq>>1)&1),e.ms);
      }
    }
    if(ok)cache();
    tx.enqueue(ok?"OK APP RX":"ERR APP_RX_STALE_OR_RANGE");return;
  }
  if(e.kind==Kind::Id){tx.enqueue("APPID,WHITEUI-V2,BLE1");return;}
  if(e.kind==Kind::Route||e.kind==Kind::LastAck){
    const auto rx=accessible::receiverState(current);
    const bool live=workerEnabled&&rx.linked&&rx.session!=0;
    if(e.kind==Kind::Route){
      const char* name=!workerEnabled?"IDLE":!rx.session?"LOCAL":!live?"IDLE":
                       sessionRoute==Route::VirtualBLE?"BLE_VIRTUAL":sessionRoute==Route::KeplerBLE?"BLE_KEPLER":"USB";
      char line[40];snprintf(line,sizeof line,"APPROUTE,%s",name);tx.enqueue(line);
    }else{
      const bool valid=live&&lastAckSession==rx.session;
      char line[64];snprintf(line,sizeof line,"APPLASTACK,%d,%lu,%d",valid?lastAckSession:0,
                             (unsigned long)(valid?lastAckRequest:0),valid?lastAckLevel:-1);tx.enqueue(line);
    }
    return;
  }
  if(e.kind==Kind::Pixels){
    char pixels[145],line[156];pixelsHex(pixels);
    snprintf(line,sizeof line,"APPPIX,%s",pixels);tx.enqueue(line);return;
  }
  if(e.kind==Kind::Sample) {
    bool valid=(e.second&1)!=0;
    if(record) {
      char msg[80];int n=snprintf(msg,sizeof msg,"APPRAW,%lu,%lu,%d,%d",
        (unsigned long)e.seq,(unsigned long)e.ms,e.first,int(valid));
      if(n>0&&size_t(n)<sizeof(msg))output->setRaw(msg,size_t(n));
    }
    bool contiguous=!hadSample || uint32_t(e.seq-consumedSequence)==1;
    hadSample=true;consumedSequence=e.seq;
    if(workerEnabled) {
      bool allowed=valid && contiguous && (e.second&2) && int32_t(current-e.ms)<=100;
      const bool tracking=(e.second&0x1000)!=0;
      if(tracking!=heldTracking){
        accessible::resetAngleBaseline();heldTracking=tracking;heldRaw=-1;
      }
      if(!allowed)heldRaw=-1;
      else if(tracking&&heldRaw<0)heldRaw=e.first;
      const Health reason=!valid?static_cast<Health>((e.second>>2)&0xff):Health::Stale;
      if(music_demo::player.active()){
        music_demo::player.tick(e.ms);
        if(!allowed){music_demo::player.stop();syncMusicMode();accessible::sample(e.first,false,e.ms,reverse,reason);}
        else{
          if(musicHeldRaw<0)musicHeldRaw=e.first;
          music_demo::player.angle(e.first,true,reverse,e.ms);
          accessible::musicSample(musicHeldRaw,true,e.ms,reverse,reason);
        }
      }else accessible::sample(tracking&&allowed?heldRaw:e.first,allowed,e.ms,reverse,reason);
      cache();
    }
    return;
  }
  if(e.kind==Kind::RxStatus){
    const auto rx=accessible::receiverState(e.ms);
    char line[128];
    snprintf(line,sizeof line,"APPRX,%d,%d,%lu,%d,%d,%d,%d,%lu,%d,%d",rx.session,int(rx.linked),
             (unsigned long)rx.request,rx.target,rx.mode,rx.value,int(workerEnabled),(unsigned long)rx.audioRevision,rx.audioCount,int(rx.needsReadback));
    tx.enqueue(line);
    return;
  }
  if(e.kind>=Kind::RxOpen && e.kind<=Kind::RxLocal){
    using Cmd=accessible::ReceiverCommand;
    Cmd cmd=Cmd::Local;
    if(e.kind==Kind::RxOpen)cmd=Cmd::Open;
    if(e.kind==Kind::RxPing)cmd=Cmd::Ping;
    if(e.kind==Kind::RxAck)cmd=Cmd::Acknowledge;
    if(e.kind==Kind::RxClose)cmd=Cmd::Close;
    const bool open=e.kind==Kind::RxOpen;
    const bool ownerMatches=wireless?(ownerEpoch==epoch && sessionRoute!=Route::USB)
                                    :sessionRoute==Route::USB;
    const bool permitted=open?(!wireless||(roleEpoch==epoch&&peerRole!=Route::USB)):
                         e.kind==Kind::RxLocal?(!wireless && !(ownerEpoch&&accessible::receiverState(current).linked)):ownerMatches;
    bool ok=permitted && (workerEnabled||e.kind!=Kind::RxOpen) && int32_t(current-e.ms)<=300 &&
      (wireless&&open?accessible::receiverBleOpen(e.first,e.second,peerRole==Route::VirtualBLE,e.ms):
                      accessible::receiverCommand(cmd,e.first,e.seq,e.second,e.ms));
    if(ok&&open){
      sessionRoute=wireless?peerRole:Route::USB;ownerEpoch=epoch;ownerSession=e.first;clearReceipt();
    }else if(ok&&e.kind==Kind::RxAck){
      lastAckSession=e.first;lastAckRequest=e.seq;lastAckLevel=e.second;
    }else if(ok&&(e.kind==Kind::RxLocal||e.kind==Kind::RxClose)){
      ownerEpoch=0;ownerSession=0;sessionRoute=Route::USB;clearReceipt();
    }
    cache();
    tx.enqueue(ok?"OK APP RX":"ERR APP_RX_STALE_OR_RANGE");
    return;
  }
  if(e.kind==Kind::Haptic){char line[140];context_haptic::formatStatus(line,sizeof(line));tx.enqueue(line);return;}
  if(e.kind==Kind::Status){auto s=accessible::snapshot();musicView(s.view);status(s,tx,wireless);return;}
  if(e.kind==Kind::Notes){notes(e.seq,e.first,accessible::snapshot(),tx);return;}
  if(e.kind==Kind::Menu){
    if(e.first<0||e.first>15||e.second<0||e.second>=accessible::menuCount(e.first)){
      tx.enqueue("ERR APP_MENU_RANGE");return;
    }
    char msg[90];
    snprintf(msg,sizeof msg,"APPMENU,%d,%d,%s",e.first,e.second,accessible::menuLabel(e.first,e.second));
    tx.enqueue(msg);return;
  }
  if(e.kind==Kind::Raw){record=e.first!=0;tx.enqueue(record?"OK APP RAW ON":"OK APP RAW OFF");return;}
  if(e.kind==Kind::Power || e.kind==Kind::Reverse || e.kind==Kind::Suspend) {
    if(e.kind==Kind::Power){
      if(!e.first)music_demo::player.stop();
      if(workerEnabled!=bool(e.first))accessible::suspend(e.ms);
      workerEnabled=e.first!=0;frontEnabled=workerEnabled;
      tx.enqueue(workerEnabled?"OK APP ON":"OK APP OFF");
    }else if(e.kind==Kind::Reverse){
      if(reverse!=bool(e.first))accessible::suspend(e.ms);
      reverse=e.first!=0;tx.enqueue("OK APP REVERSE");
    }else{music_demo::player.stop();accessible::suspend(e.ms);}
    cache();return;
  }
  if(!workerEnabled || int32_t(current-e.ms)>500){tx.enqueue("ERR APP_OFF_OR_STALE");return;}
  if(music_demo::player.active()){
    bool handled=true;music_demo::player.tick(e.ms);
    switch(e.kind){
      case Kind::Previous:music_demo::player.turn(-1);break;
      case Kind::Next:music_demo::player.turn(1);break;
      case Kind::Select:music_demo::player.click();break;
      case Kind::Back:case Kind::Hold:music_demo::player.stop();break;
      case Kind::Lab:handled=accessible::virtualInput(e.first,e.second,e.ms);break;
      default:handled=false;break;
    }
    cache();tx.enqueue(handled?"OK APP APPLIED":"ERR APP_MUSIC_ACTIVE");return;
  }
  bool ok=false;
  switch(e.kind) {
    case Kind::Previous:ok=accessible::press(accessible::Button::Previous,e.ms);break;
    case Kind::Next:ok=accessible::press(accessible::Button::Next,e.ms);break;
    case Kind::Select:ok=accessible::press(accessible::Button::Select,e.ms);break;
    case Kind::Double:ok=accessible::press(accessible::Button::Double,e.ms);break;
    case Kind::Hold:ok=accessible::press(accessible::Button::Hold,e.ms);break;
    case Kind::InputMode:ok=(e.first==0||e.first==1)&&accessible::setInputMode(bool(e.first),e.ms);break;
    case Kind::Back:ok=accessible::press(accessible::Button::Back,e.ms);break;
    case Kind::Page:ok=accessible::selectPage(e.first,e.ms);break;
    case Kind::Action:ok=accessible::applyOption(e.first,e.second,e.ms);break;
    case Kind::Time:ok=accessible::timeAction(e.first,e.second,e.ms);break;
    case Kind::Lab:ok=accessible::virtualInput(e.first,e.second,e.ms);break;
    default:break;
  }
  cache();
  tx.enqueue(ok?"OK APP APPLIED":"ERR APP_LOCKED_OR_RANGE");
}
inline void process(const Event& e,uint32_t now){processFrom(e,now,*output,0);}
#include "BleAppCommands.hpp"
inline void work(uint32_t now) {
  uint32_t rev;bool ok;
  {hk::OutputGuard guard(lock);rev=saveResultRevision;ok=saveResultOK;}
  if(rev!=reportedSave){
    if(rev==observedSave)accessible::settingsSaved(ok);
    reportedSave=rev;
  }
  Event e{};
  reconcileWireless(now);
  for(unsigned i=0;i<8&&pop(e);++i)process(e,now);
  wirelessWork(now);
  if(stopMusicRequested.exchange(false)&&music_demo::player.active()){music_demo::player.stop();cache();}
  if(musicSourceEpoch&&musicSourceEpoch!=blewire::bus.link()&&music_demo::player.active()){music_demo::player.stop();cache();}
  bool overrideActive;
  {
    hk::OutputGuard guard(lock);
    overrideActive=pendingOverrideGeneration&&pendingOverrideGeneration==timeGeneration;
    pendingOverrideGeneration=0;
  }
  if(overrideActive&&workerEnabled){accessible::stopTimeByHand(now);cache();}
}
#if defined(ARDUINO_ARCH_ESP32)
static StaticTask_t taskStorage;
alignas(16) static StackType_t taskStack[12288/sizeof(StackType_t)];
inline void task(void*) {for(;;){work(millis());vTaskDelay(1);}}
#endif
inline void begin(hk::SerialOutput& tx,uint32_t now,const uint8_t* settings) {
  output=&tx;
  if(settings)accessible::loadSettings(settings);
  accessible::begin(now);
  accessible::suspend(now);
  cache();lastPublish=now;
#if defined(ARDUINO_ARCH_ESP32)
  available=xTaskCreateStaticPinnedToCore(task,"access_app",sizeof(taskStack),nullptr,1,taskStack,&taskStorage,0)!=nullptr;
#else
  available=true;
#endif
  if(!available){frontEnabled=false;tx.enqueue("ERR APP_TASK_INIT - MOTOR DISPLAY ACTIVE");}
}



inline bool command(const char* line,uint32_t now) {
  if(strncmp(line,"APP ",4)!=0)return false;
  if(!available){if(output)output->enqueue("ERR APP_UNAVAILABLE");return true;}
  const char* sub=line+4;
  struct Plain {const char* name; Kind kind;int value;};
  static const Plain plain[]={{"MUSIC",Kind::MusicState,0},{"MUSICCLICK",Kind::MusicClick,0},{"MUSICSTOP",Kind::MusicStop,0},{"CAPS",Kind::Capabilities,0},{"ID",Kind::Id,0},{"PIXELS",Kind::Pixels,0},{"LASTACK",Kind::LastAck,0},{"ROUTE",Kind::Route,0},{"RXSTATUS",Kind::RxStatus,0},{"RXLOCAL",Kind::RxLocal,0},{"STATUS",Kind::Status,0},{"ON",Kind::Power,1},{"OFF",Kind::Power,0},
      {"HAPTIC",Kind::Haptic,0},{"DOUBLE",Kind::Double,0},{"HOLD",Kind::Hold,0},{"PREV",Kind::Previous,0},{"NEXT",Kind::Next,0},{"SELECT",Kind::Select,0},{"BACK",Kind::Back,0}};
  for(const auto& p:plain)if(!strcmp(sub,p.name)){sendCommand(p.kind,now,p.value);return true;}
  int a=0,b=0;char extra;
  unsigned long request=0;
  int matrix=0,sound=0;
  if(sscanf(sub,"MUSICPLAY %d %c",&a,&extra)==1)sendCommand(Kind::MusicPlay,now,a);
  else if(sscanf(sub,"MUSICVOL %d %c",&a,&extra)==1)sendCommand(Kind::MusicVolume,now,a);
  else if(sscanf(sub,"RXVOPEN %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::VirtualUsbOpen,now,a,b);
  else if(sscanf(sub,"RXVSENS %d %d %d %d %c",&a,&b,&matrix,&sound,&extra)==4 && (matrix==0||matrix==1) && (sound==0||sound==1)){
    if(!push({Kind::VirtualUsbSensors,now,uint32_t(matrix+2*sound),a,b}))output->enqueue("ERR APP_BUSY");
  }
  else if(sscanf(sub,"RXOPEN %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::RxOpen,now,a,b);
  else if(sscanf(sub,"RXPING %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::RxPing,now,a,b);
  else if(sscanf(sub,"RXCLOSE %d %c",&a,&extra)==1)sendCommand(Kind::RxClose,now,a);
  else if(sscanf(sub,"RXACK %d %lu %d %c",&a,&request,&b,&extra)==3){
    if(!push({Kind::RxAck,now,uint32_t(request),a,b}))output->enqueue("ERR APP_BUSY");
  }
  else if(sscanf(sub,"RAW %d %c",&a,&extra)==1 && (a==0||a==1))sendCommand(Kind::Raw,now,a);
  else if(sscanf(sub,"INPUTMODE %d %c",&a,&extra)==1 && (a==0||a==1))sendCommand(Kind::InputMode,now,a);
  else if(sscanf(sub,"REVERSE %d %c",&a,&extra)==1 && (a==0||a==1))sendCommand(Kind::Reverse,now,a);
  else if(sscanf(sub,"PAGE %d %c",&a,&extra)==1)sendCommand(Kind::Page,now,a);
  else if(sscanf(sub,"ACTION %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::Action,now,a,b);
  else if(sscanf(sub,"TIME %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::Time,now,a,b);
  else if(sscanf(sub,"LAB %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::Lab,now,a,b);
  else if(sscanf(sub,"MENU %d %d %c",&a,&b,&extra)==2)sendCommand(Kind::Menu,now,a,b);
  else {
    unsigned long revision=0;
    if(sscanf(sub,"NOTES %lu %d %c",&revision,&a,&extra)==2) {
      if(!push({Kind::Notes,now,uint32_t(revision),a,0}))output->enqueue("ERR APP_BUSY");
    } else output->enqueue("ERR APP_SYNTAX");
  }
  return true;
}
}
