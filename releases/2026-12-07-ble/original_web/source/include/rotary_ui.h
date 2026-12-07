#pragma once
#include "white_ui_core.h"
#include "rotary_wire.h"
#include "calm_input.h"
#ifndef DIAL_SONIC_UX
#define DIAL_SONIC_UX 0
#endif
#ifndef DIAL_ADAPTIVE_UX
#define DIAL_ADAPTIVE_UX 0
#endif
#ifndef DIAL_CONTEXT_UX
#define DIAL_CONTEXT_UX 0
#endif
#ifndef DIAL_STUDIO_UX
#define DIAL_STUDIO_UX 0
#endif
#ifndef DIAL_HANDOVER_UX
#define DIAL_HANDOVER_UX 0
#endif
namespace RotaryUI {
using namespace WhiteUI;
enum class Intent { None, Brightness, Preset, Step, SuggestedStep, Readback, Sync, Trout, FocusStart, FocusCancel, FocusStatus, WatchToggle, WatchStatus, Scene, Teach, Preview, ApplyContext, ClearContext, StopwatchToggle, StopwatchStatus, StudioAction
#if DIAL_BLOCKS_GAME
, GameStart
#endif
 };
struct Result { Intent kind; int value; Result(Intent k=Intent::None,int v=0):kind(k),value(v){} };
struct Matrix {int mode,value;};
// Use accumulated raw-angle displacement for dwell, independently of detent clicks.
// Six counts ~= 0.53 degrees; provisional noise threshold, not a motor parameter.
struct MotionGuard {
 bool seen=false; uint16_t raw=0;
 void clear(){seen=false;}
 bool moved(uint16_t next){
  if(next>=4096u){clear();return false;}
  if(!seen){seen=true;raw=next;return false;}
  int d=int(next)-int(raw);if(d>2048)d-=4096;if(d< -2048)d+=4096;
  if(d>=6||d<=-6){raw=next;return true;}return false;
 }
};
struct Controller {
 bool editing=false,armed=false,moved=false; uint32_t at=0,entered=0,arrowAt=0; int option=0,dir=0;
 Page target=Page::Light;
 static constexpr uint32_t Dwell=CalmInput::EnterMs,Apply=CalmInput::ApplyMs,Exit=CalmInput::ExitMs;
 CalmInput::Gate nav;
 int filterClicks(Model& m,int clicks,uint32_t now){if(clicks)motion(m,now);return nav.filter(clicks,now,brightnessMode());}
 static int count(Page p){
#if DIAL_BLOCKS_GAME
 if(p==Page::BlocksGame)return 2;
#endif
#if DIAL_TIME_PAGES
 if(p==Page::Timer)return 7;
 if(p==Page::Stopwatch)return 3;
#endif
#if DIAL_STUDIO_UX
 switch(p){case Page::Control:return 6;case Page::Accessibility:
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 return 11;
#else
 return 10;
#endif
 case Page::Favorites:return 15;case Page::Trend:return 5;case Page::Performance:return 3;case Page::Activity:return 12;case Page::Guide:return 6;case Page::System:return DIAL_HANDOVER_UX?10:8;default:break;}
#endif
 switch(p){case Page::Light:return 1;case Page::Control:return 3;case Page::Suggestion:return DIAL_CONTEXT_UX?6:2;case Page::Network:return 2;case Page::Accessibility:return 8;case Page::Favorites:return DIAL_CONTEXT_UX?9:6;case Page::Activity:return DIAL_CONTEXT_UX?10:DIAL_ADAPTIVE_UX?6:2;case Page::Performance:case Page::Trend:return 2;case Page::System:return DIAL_ADAPTIVE_UX?7:5;case Page::Guide:return DIAL_SONIC_UX?3:2;default:return 0;}}
 static const char* label(Page p,int n){
  if(n<0||n>=count(p))return "INVALID OPTION";
#if DIAL_BLOCKS_GAME
  if(p==Page::BlocksGame)return n?"START GAME":"CANCEL";
#endif
#if DIAL_TIME_PAGES
  if(p==Page::Timer){const char* a[]={"CANCEL","START 5 MIN","START 15 MIN","START 25 MIN","START 45 MIN","RESUME TIMER","RESET TIMER"};return a[n];}
  if(p==Page::Stopwatch){const char* a[]={"CANCEL","START / RESUME","RESET STOPWATCH"};return a[n];}
#endif
#if DIAL_STUDIO_UX
  // Existing indices never move. Extended actions use one bounded table.
  if(p==Page::Control&&n>=3&&n<6){const char* a[]={"TOGGLE DIAL DNA","DIAL DNA STATUS","CANCEL"};return a[n-3];}
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
  if(p==Page::Accessibility&&n==10)return "TOGGLE AUDIO";
#endif
  if(p==Page::Accessibility&&n>=8&&n<10)return n==8?"TOGGLE QUIET":"CANCEL";
  if(p==Page::Favorites&&n>=9&&n<15){const char* a[]={"STORE CAPSULE 1","RESTORE CAPSULE 1","STORE CAPSULE 2","RESTORE CAPSULE 2","RECALL LAST STATE","CANCEL"};return a[n-9];}
  if(p==Page::Trend&&n>=2&&n<5)return n==2?"AMBIENT RHYTHM":n==3?"COMPARE CAPSULE 1":"COMPARE CAPSULE 2";
  if(p==Page::Performance&&n==2)return "INTERACTION RHYTHM";
  if(p==Page::Activity&&n>=10&&n<12)return n==10?"RESET STOPWATCH":"PAUSE RESUME FOCUS";
  if(p==Page::System&&n==7)return "QUICK HOME";
  if(DIAL_HANDOVER_UX&&p==Page::System&&n>=8&&n<=9)return n==8?"MATRIX STATUS":"AUDIO STATUS";
  if(p==Page::Guide&&n>=3&&n<6){const char* a[]={"SOUND SCULPTURE","SIGNATURE PREVIEW","QUICK HOME"};return a[n-3];}
#endif
  switch(p){
   case Page::Control:{const char* a[]={"STEP 1%","STEP 10%","STEP 25%"};return a[n];}
   case Page::Suggestion:{const char* a[]={"CANCEL","APPLY SUGGESTION","TEACH CURRENT","PREVIEW PREFERENCE","APPLY PREFERENCE","CLEAR PREFERENCES"};return a[n];}
   case Page::Network:return n?"REFRESH LINK":"CANCEL";
   case Page::Accessibility:{const char* a[]={"AUDIO READBACK","WHITE THEME","DARK THEME","HIGH CONTRAST","TOGGLE LARGE","TOGGLE AUTO HOME","TOGGLE IDLE","SAVE SETTINGS"};return a[n];}
   case Page::Favorites:{const char* a[]={"APPLY PRESET 1","APPLY PRESET 2","APPLY PRESET 3","STORE PRESET 1","STORE PRESET 2","STORE PRESET 3","RELAX 25%","READ 65%","WORK 85%"};return a[n];}
   case Page::Activity:{const char* a[]={"CANCEL","CLEAR SESSION","FOCUS 5 MIN","FOCUS 25 MIN","STOP FOCUS","FOCUS STATUS","FOCUS 15 MIN","FOCUS 45 MIN","STOPWATCH TOGGLE","STOPWATCH STATUS"};return a[n];}
   case Page::Performance:case Page::Trend:return n?"CLEAR SESSION":"CANCEL";
   case Page::System:{const char* a[]={"CANCEL","SAVE SETTINGS","RESTORE DEFAULTS","TOGGLE IDLE","TOGGLE AUTO HOME","TOGGLE AMBIENT ALERT","AMBIENT ALERT STATUS"};return a[n];}
   case Page::Guide:return n==2?"SECRET MELODY":n?"AUDIO READBACK":"CANCEL";
   default:return "ROTATE TO ADJUST";
  }
 }
 void cancel(){editing=false;armed=false;moved=false;dir=0;nav.reset();}
 bool brightnessMode()const{return editing&&target==Page::Light;}
 void motion(Model& m,uint32_t now){if(armed||editing){at=now;m.lastInput=now;}}
 Result turn(Model& m,int clicks,uint32_t now,bool allowed){
  if(!allowed){cancel();return {};}
  if(!clicks)return {};
  bool wasBlank=m.blank(now);m.lastInput=now;dir=clicks>0?1:-1;arrowAt=now;at=now;
  if(wasBlank){cancel();return {};}
  if(!editing){
   int n=int(Page::Count); int v=(int(m.page)+clicks%n+n)%n;
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
   // Activity adjacent to Light; stable page IDs and existing renderers preserved.
   static const Page order[]={Page::Light,
#if DIAL_TIME_PAGES
 Page::Timer,Page::Stopwatch,
#endif
 Page::Activity,
#if DIAL_BLOCKS_GAME
 Page::BlocksGame,
#endif
 Page::Environment,Page::Control,Page::Suggestion,Page::Network,Page::Accessibility,Page::Guide,Page::Favorites,Page::Trend,Page::Performance,Page::Sensor,Page::System};
   int i=0;while(i<n&&order[i]!=m.page)++i;if(i==n)i=0;v=int(order[(i+clicks%n+n)%n]);
#endif
   m.action({Action::Select,uint8_t(v)},now); target=m.page;armed=count(target)>0;
   m.message(armed?"STOP TO ENTER":"ROTATE TO BROWSE",now);return {};
  }
  if(m.page!=target){cancel();return {};}
  if(brightnessMode())return {Intent::Brightness,clicks};
  int n=count(target);if(n<=0){cancel();return {};}
  option=(option+clicks%n+n)%n;moved=true;
  if(target==Page::Favorites&&option<6)m.action({Action::Favorite,uint8_t(option%3)},now);
  m.message(label(target,option),now);return {};
 }
 Result tick(Model& m,uint32_t now,bool allowed,bool confirmed){
#if DIAL_BLOCKS_GAME
  if(m.game.locked()){cancel();return {};}
#endif
#if DIAL_TIME_PAGES
  if(m.timeLocked){cancel();return {};}
#endif
  if(!allowed){cancel();return {};}
#if DIAL_STUDIO_UX
  if(!strcmp(m.notice,"SAVE FAILED")){cancel();return {};}
#endif
  if((editing||armed)&&m.page!=target){cancel();return {};}
  if(!editing){if(armed&&uint32_t(now-at)>=Dwell){armed=false;editing=true;moved=false;option=0;entered=at=now;
    if(target==Page::Control)option=m.current.step==25?2:m.current.step==10?1:0;
    if(target==Page::Favorites)m.action({Action::Favorite,0},now);
    m.message(label(target,option),now);
   }return {};}
  if(brightnessMode()){if(uint32_t(now-at)>=Exit){cancel();m.message("ROTATE TO BROWSE",now);}return {};}
  if(!moved){if(uint32_t(now-at)>=Exit){cancel();m.message("ROTATE TO BROWSE",now);}return {};}
  if(uint32_t(now-at)<Apply)return {};
  const Page p=target;int o=option;cancel();
#if DIAL_BLOCKS_GAME
  if(p==Page::BlocksGame){if(!o){m.message("CANCELLED",now);return {};}if(confirmed)return {Intent::GameStart,0};m.message("NO ACTION / WAIT",now);return {};}
#endif
#if DIAL_TIME_PAGES
  if(p==Page::Timer||p==Page::Stopwatch){
   if(!o){m.message("CANCELLED",now);return {};}
   if(!confirmed){m.message("NO ACTION / WAIT",now);return {};}
   if(p==Page::Timer){const int mins[]={0,5,15,25,45};if(o<=4)return {Intent::FocusStart,mins[o]};if(o==5)return {Intent::StudioAction,14};return {Intent::FocusCancel,0};}
   return o==1?Result{Intent::StopwatchToggle,0}:Result{Intent::StudioAction,10};
  }
#endif
#if DIAL_STUDIO_UX
  // Every new option is confirmed, one-shot, and rejects unavailable state.
  int studio=-1;
  if(p==Page::Control&&o>=3)studio=o==3?0:o==4?1:99;
  else if(p==Page::Accessibility&&o>=8){studio=o==8?2:99;
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 if(o==10)studio=17;
#endif
 }
  else if(p==Page::Favorites&&o>=9)studio=o<14?3+o-9:99;
  else if(p==Page::Trend&&o>=2)studio=o==2?8:o==3?15:16;
  else if(p==Page::Performance&&o==2)studio=9;
  else if(p==Page::Activity&&o>=10)studio=o==10?10:14;
  else if(p==Page::Guide&&o>=3)studio=o==3?11:o==4?12:13;
  else if(p==Page::System&&o==7)studio=13;
  else if(DIAL_HANDOVER_UX&&p==Page::System&&o>=8)studio=o==8?18:19;
  if(studio>=0){if(studio==99){m.message("CANCELLED",now);return {};}if(confirmed)return {Intent::StudioAction,studio};m.message("NO ACTION / WAIT",now);return {};}
  if(!confirmed&&p!=Page::Network){m.message("NO ACTION / WAIT",now);return {};}
#endif
  // Settings actions are local; output actions require current confirmed state.
  if(p==Page::Control){if(confirmed)return {Intent::Step,o==0?1:o==1?10:25};}
  else if(p==Page::Suggestion){if(DIAL_CONTEXT_UX&&o>=2){if(confirmed){const Intent a[]={Intent::Teach,Intent::Preview,Intent::ApplyContext,Intent::ClearContext};return {a[o-2],0};}}else if(!o){m.message("CANCELLED",now);return {};}if(o==1&&confirmed&&m.current.ambientValid&&stepOK(m.current.recommendation))return {Intent::SuggestedStep,m.current.recommendation};}
  else if(p==Page::Network){if(o)return {Intent::Sync,0};m.message("CANCELLED",now);return {};}
  else if(p==Page::Accessibility){if(o==0){if(confirmed)return {Intent::Readback,0};}else{const Action a[]={Action::Wake,Action::White,Action::Dark,Action::Contrast,Action::Large,Action::AutoHome,Action::Idle,Action::Save};m.action({a[o],0},now);if(o!=7)m.message("SETTING UPDATED",now);return {};}}
  else if(p==Page::Favorites){if(confirmed){if(DIAL_CONTEXT_UX&&o>=6)return {Intent::Scene,o-6};if(o<3){int v=m.settings.favorites[o];if(percentOK(v))return {Intent::Preset,v};m.message("EMPTY PRESET",now);return {};}m.action({Action::Capture,uint8_t(o-3)},now);return {};}}
  else if(DIAL_ADAPTIVE_UX&&p==Page::Activity&&o>=2){if(confirmed){if(o==2||o==3)return {Intent::FocusStart,o==2?5:25};if(o==4)return {Intent::FocusCancel,0};if(DIAL_CONTEXT_UX&&o>=8)return {o==8?Intent::StopwatchToggle:Intent::StopwatchStatus,0};if(DIAL_CONTEXT_UX&&o>=6)return {Intent::FocusStart,o==6?15:45};return {Intent::FocusStatus,0};}}
  else if(DIAL_ADAPTIVE_UX&&p==Page::System&&o>=5){if(confirmed)return {o==5?Intent::WatchToggle:Intent::WatchStatus,0};}
  else if(p==Page::Activity||p==Page::Performance||p==Page::Trend){if(o)m.action({Action::ClearStats,0},now);else m.message("CANCELLED",now);return {};}
  else if(p==Page::System){const Action a[]={Action::Wake,Action::Save,Action::Reset,Action::Idle,Action::AutoHome};m.action({a[o],0},now);if(o==0)m.message("CANCELLED",now);else if(o>=3)m.message("SETTING UPDATED",now);return {};}
  else if(p==Page::Guide){if(DIAL_SONIC_UX&&o==2&&confirmed)return {Intent::Trout,0};if(o==1&&confirmed)return {Intent::Readback,0};if(!o){m.message("CANCELLED",now);return {};}}
  m.message("NO ACTION / WAIT",now);return {};
 }
 Matrix matrix(const Model& m,uint32_t now,bool healthy)const{
  if(!healthy)return {11,100};
  if(m.current.state==State::Unavailable)return {8,100};
  if(m.current.state==State::Pending)return {11,100};
  if(m.blank(now))return {14,0};
#if DIAL_BLOCKS_GAME
  if(m.game.locked())return {2,int(m.game.lines>99?99:m.game.lines)};
#endif
  if(dir&&uint32_t(now-arrowAt)<350u)return {dir>0?10:9,100};
  if(!strcmp(m.notice,"SAVE FAILED"))return {11,100};
  int v=percentOK(m.current.actual)?m.current.actual:0;
#if DIAL_TIME_PAGES
  if(m.timeLocked){unsigned n=m.page==Page::Timer?(m.timeSeconds+59u)/60u:m.timeSeconds/60u;return {2,int(n>99u?99u:n)};}
#endif
  if(uint32_t(now-m.lastInput)>=10000u)return v==0?Matrix{14,0}:Matrix{12,100};
  switch(m.visiblePage()){
   case Page::Light:return {0,v};
   case Page::Environment:case Page::Trend:return {3,100};
   case Page::Control:return {2,stepOK(m.current.step)?m.current.step:0};
   case Page::Suggestion:return stepOK(m.current.recommendation)?Matrix{2,m.current.recommendation}:Matrix{11,100};
   case Page::Network:return {8,100};
   case Page::Sensor:return {13,100};
   case Page::Accessibility:return {m.settings.theme==1?7:m.settings.theme==2?6:4,100};
   case Page::Favorites:{int f=m.settings.favorites[m.favoriteIndex<3?m.favoriteIndex:0];return percentOK(f)?Matrix{2,f}:Matrix{11,100};}
#if DIAL_TIME_PAGES
   case Page::Timer: case Page::Stopwatch:return {2,int(m.timeSeconds/60u>99u?99u:m.timeSeconds/60u)};
#endif
#if DIAL_BLOCKS_GAME
   case Page::BlocksGame:return {6,100};
#endif
   case Page::Activity:return {2,int(m.stats.changes>100?100:m.stats.changes)};
   case Page::Performance:return m.stats.settleCount?Matrix{5,100}:Matrix{11,100};
   case Page::System:return {1,v};
   case Page::Guide:return {6,100};
   default:return {8,100};
  }
 }
};
}
