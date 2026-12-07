#include "AccessibleApp.h"
#include <cstring>
#include <cstdio>
#include <type_traits>

#include "AccessibleEdition.h"
#include "src/accessible_kit/angle_port.h"
#include "src/accessible_kit/rotary_ui.h"
#include "src/accessible_kit/white_ui_view.h"
#include "src/accessible_kit/studio_services.h"
#include "src/accessible_kit/time_session.h"
#include "src/accessible_kit/context_services.h"
#include "src/accessible_kit/sonic_audio.h"
#include "src/accessible_kit/matrix_extended.h"
#include "src/accessible_kit/matrix_frame.h"

namespace {
namespace kit {
#include "src/accessible_kit/VirtualServices.hpp"
#include "src/accessible_kit/AngleReplay.hpp"

}
bool active=false;
bool fresh(uint32_t now){
  return active && kit::seen && kit::webHealthy() && uint32_t(now-kit::lastSample)<=100u;
}
bool confirmed(){
  return kit::link && !kit::pending && !kit::queryPending && !kit::studioJournal.active &&
         kit::actual==kit::dial.value;
}

}

namespace accessible {
static_assert(std::is_trivially_copyable<Snapshot>::value,"LCD and telemetry require a copyable snapshot");

void begin(uint32_t ms){


  active=true;
  kit::sensorHealth=ReportHardware::SensorHealth::Stale;
  kit::replayInit(ms);
}
void sample(int raw,bool valid,uint32_t ms,bool reverse,ReportHardware::SensorHealth reason){
  active=true;
  kit::replayAngle(raw,valid,reverse,ms,reason);
}
void suspend(uint32_t ms){
  if(!active)return;
  if(kit::receiverSession&&kit::link)kit::disconnectReceiver(ms);


  kit::rotary.cancel();
  kit::studioJournal.abort();
  kit::studioArt.stop();
  kit::stopAudio();
  kit::replayAngle(-1,0,0,ms);
  active=false;
}
int menuCount(int page){return kit::menuCount(page);}
const char* menuLabel(int page,int option){
  if(option<0||option>=kit::menuCount(page))return "";
  return kit::menuLabel(page,option);
}
const char* pageName(int page){
  static const char* const pages[]={"Light","Environment","Trend","Control","Suggestion",
    "Network","Sensor","Accessibility","Favorites","Activity","Performance","System",
    "Guide","Timer","Stopwatch","Blocks"};
  static_assert(sizeof(pages)/sizeof(pages[0])==int(WhiteUI::Page::Count),"page table mismatch");
  return page>=0&&page<int(WhiteUI::Page::Count)?pages[page]:"";
}
bool selectPage(int page,uint32_t ms){
  if(!fresh(ms))return false;
  kit::advance(ms);
  return confirmed()&&kit::webSelect(page,ms)!=0;
}
bool applyOption(int page,int option,uint32_t ms){
  if(!fresh(ms)||!confirmed()||page!=int(kit::rotaryModel.page)||option<0||option>=kit::menuCount(page))return false;
  if(page==int(WhiteUI::Page::Light))return false;
  return kit::webAction(page,option,ms)!=0;
}
bool press(Button,uint32_t){return false;}
bool setInputMode(bool click,uint32_t){return active&&!click;}
void stopTimeByHand(uint32_t){}
void resetAngleBaseline(){kit::port.reset();kit::seen=false;}
bool musicModalAvailable(){return !kit::timeSession.locked()&&!kit::rotaryModel.game.locked();}
void musicFocus(uint32_t ms){
  kit::rotary.cancel();kit::studioArt.stop();kit::stopAudio();
  kit::rotaryModel.lastInput=ms;resetAngleBaseline();
}
void musicSample(int raw,bool valid,uint32_t ms,bool reverse,ReportHardware::SensorHealth reason){


  kit::rotary.cancel();kit::rotaryModel.lastInput=ms;
  sample(raw,valid,ms,reverse,reason);
}
bool timeAction(int action,int minutes,uint32_t ms){
  if(!fresh(ms)||action<0||action>4)return false;
  kit::advance(ms);
  if(!confirmed()&&!kit::timeSession.locked())return false;
  return kit::webTime(action,minutes,ms)!=0;
}
bool virtualInput(int channel,int value,uint32_t ms){
  if(kit::receiverSession&&(kit::receiverBleRole||channel==0||channel==1||channel==2))return false;
  const bool flag=channel==0||channel==1||channel==4||channel==5;
  if(!active || (flag ? (value!=0&&value!=1) : (channel!=2||value<0||value>4095)))return false;
  if(!fresh(ms))kit::replayAngle(-1,0,0,ms);
  kit::lab(channel,value,ms);
  return true;
}
bool receiverCommand(ReceiverCommand command,int session,uint32_t request,int level,uint32_t ms){
  switch(command){
    case ReceiverCommand::Open:return kit::receiverOpen(session,level,ms);
    case ReceiverCommand::Ping:return kit::receiverPing(session,level,ms);
    case ReceiverCommand::Acknowledge:return kit::receiverAck(session,request,level,ms);
    case ReceiverCommand::Close:return kit::receiverClose(session,ms);
    case ReceiverCommand::Local:return kit::receiverLocal(ms);
  }
  return false;
}
bool receiverVirtualUsbOpen(int session,int level,uint32_t ms){
  return kit::receiverOpen(session,level,ms,3);
}
bool receiverVirtualUsbSensors(int session,int raw,int matrix,int sound,uint32_t ms){
  return kit::receiverBleRole==3 && receiverSensors(session,raw,matrix,sound,ms);
}
bool receiverBleOpen(int session,int level,bool virtualBoard,uint32_t ms){
  return kit::receiverOpen(session,level,ms,virtualBoard?1:2);
}
bool receiverSensors(int session,int raw,int matrix,int sound,uint32_t ms){
  kit::checkReceiverLease(ms);
  if(!kit::receiverBleRole||!kit::link||session!=kit::receiverSession||raw< -1||raw>4095||
     (matrix!=0&&matrix!=1)||(sound!=0&&sound!=1))return false;
  const bool wasAmbient=kit::ambientEnabled;
  const uint32_t gap=ms-kit::receiverAmbientAt;
  if(raw>=0){
    kit::receiverAmbientAt=ms;
    if(!wasAmbient||kit::ambient.raw!=raw||gap>=500u)kit::lab(2,raw,ms);
  }
  if(wasAmbient!=(raw>=0))kit::lab(1,raw>=0,ms);
  if(kit::matrixAvailable!=bool(matrix))kit::lab(4,matrix,ms);
  if(kit::audioAvailable!=bool(sound))kit::lab(5,sound,ms);
  kit::advance(ms);return true;
}
ReceiverState receiverState(uint32_t ms){
  kit::checkReceiverLease(ms);
  kit::projectIfDirty();
  return {kit::receiverSession,kit::receiverSession!=0&&kit::link,
          kit::receiverSession&&kit::pending?kit::receiverRequest:0u,
          kit::receiverSession&&kit::pending?kit::pendingValue:-1,kit::matrixMode,kit::matrixValue,kit::audioRevision,kit::audioPattern.count,kit::queryPending};
}
int noteHz(int i){return kit::audioHz(i);}
int noteMs(int i){return kit::audioMs(i);}
int matrixPixel(int i){kit::projectIfDirty();return kit::pixel(i);}
int gameCell(int x,int y){return kit::webGameCell(x,y);}
uint32_t settingsRevision(){return kit::saveRevision;}
bool readSettings(uint8_t bytes[10]){
  static_assert(WhiteUI::Settings::Size==10,"saved payload size changed");
  if(!bytes||!kit::saveRevision)return false;
  std::memcpy(bytes,kit::saved,10);return true;
}
bool loadSettings(const uint8_t bytes[10]){
  if(!bytes)return false;
  auto settings=kit::rotaryModel.settings;
  if(!settings.decode(bytes,10))return false;
  kit::rotaryModel.settings=settings;
  std::memcpy(kit::saved,bytes,10);
  kit::advance(kit::clockNow);
  return true;
}
void settingsSaved(bool ok){kit::saveStatus(ok);kit::outputs();}

Snapshot snapshot(){
  kit::projectIfDirty();
  Snapshot s{};
  auto& v=s.view;
  s.stamp=kit::clockNow;s.timerSpanMs=kit::focusOriginalSpan;s.quiet=kit::studioQuiet;
  v.clickMode=kit::clickMode;
  const auto& frame=kit::view.frame;
  const auto& model=kit::rotaryModel;
  s.page=int(model.page);
  s.option=kit::rotary.option;
  s.optionCount=kit::menuCount(s.page);
  s.editing=kit::rotary.editing;s.armed=kit::rotary.armed;s.sensorHealthy=kit::webHealthy();
  s.pending=kit::pending||kit::queryPending;s.actual=kit::link?kit::actual:-1;s.desired=kit::link?kit::dial.value:-1;s.step=kit::dial.step;
  s.inputStatus=int(kit::event.status);s.lastClicks=kit::event.clicks;s.motion=kit::event.motion;
  s.timerRunning=kit::focus.running;s.stopwatchRunning=kit::stopwatch.running;
  s.timeState=kit::webTimeState();s.timerRemainingMs=kit::webRemaining();s.stopwatchMs=kit::webElapsed();
  s.gamePhase=kit::webGamePhase();s.gameReason=kit::webGameReason();s.gameScore=kit::webGameScore();s.gameLines=kit::webGameLines();
  s.audioRevision=kit::audioRevision;s.audioNotes=kit::audioPattern.count;s.audioHz=kit::audioHz(0);
  s.matrixMode=kit::matrixMode;s.matrixValue=kit::matrixValue;
  s.link=kit::link;s.ambient=kit::webAmbient();s.ambientRaw=s.ambient?kit::ambient.raw:-1;
  s.matrixAvailable=kit::matrixAvailable;s.audioAvailable=kit::audioAvailable;s.audioEnabled=kit::studioAudio;
  s.blank=model.blank(kit::clockNow);
  WhiteUI::put(s.optionLabel,s.editing?menuLabel(s.page,s.option):"");
  std::snprintf(s.notice,sizeof(s.notice),"%s",model.notice);
  v.active=active;v.page=uint8_t(model.visiblePage());v.tone=uint8_t(kit::view.tone);v.large=frame.large;
  v.glyph=uint8_t(kit::view.glyph);v.footerTone=uint8_t(kit::view.footerTone);
  v.ringTone=uint8_t(kit::view.ringTone);v.ring=kit::view.ring;v.bars=kit::view.bars;
  v.state=uint8_t(model.current.state);v.sensorHealthy=WhiteUI::sensorHealthy(model.current.sensor);
  v.dark=model.settings.theme!=0;v.contrast=model.settings.theme==2;v.blank=s.blank&&v.sensorHealthy;v.editing=s.editing;v.gauge=kit::view.gauge;
  v.graph=frame.graph;v.graphCount=frame.count;
  std::memcpy(v.samples,frame.samples,sizeof(frame.samples));
  std::memcpy(v.heading,frame.heading,sizeof(frame.heading));std::memcpy(v.value,frame.value,sizeof(frame.value));
  std::memcpy(v.subtitle,frame.subtitle,sizeof(frame.subtitle));std::memcpy(v.detail,frame.detail,sizeof(frame.detail));
  std::memcpy(v.footer,frame.footer,sizeof(frame.footer));
  v.matrixVisible=kit::matrixAvailable&&kit::matrixMode!=int(MatrixExt::Mode::Off);
  for(int row=0;row<8;row++){
    for(int col=0;col<9;col++)if(kit::pixel(row*9+col))v.matrixRows[row]|=uint16_t(1u<<col);
  }
  v.gameVisible=kit::rotaryModel.game.locked();
  if(v.gameVisible){
    v.gamePhase=uint8_t(s.gamePhase);v.gameReason=uint8_t(s.gameReason);
    v.gameNext=uint8_t(kit::webGameNext());v.gameScore=uint32_t(s.gameScore);
    v.gameLines=uint16_t(s.gameLines);
    v.gameStatus=!v.sensorHealthy?2:(model.current.state==WhiteUI::State::Unavailable||model.current.state==WhiteUI::State::Pending?1:0);
    for(int row=0;row<Blocks::Game::H;row++)
      for(int col=0;col<Blocks::Game::W;col++)v.game[row][col]=uint8_t(gameCell(col,row));
  }
  return s;
}
}
