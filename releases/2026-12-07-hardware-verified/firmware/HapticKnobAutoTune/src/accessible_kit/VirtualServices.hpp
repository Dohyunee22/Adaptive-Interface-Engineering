
using namespace WhiteUI;
constexpr bool clickMode=false;
uint32_t clockNow=0;uint32_t millis(){return clockNow;}
int actual=75,endpointQueued=-1;bool simulated=false;
bool link=true,actualKnown=true,pending=false,queryPending=false,displayQueue=true;

int receiverSession=0;
int receiverBleRole=0;
uint32_t receiverAmbientAt=0;
uint32_t receiverSeen=0,receiverRequest=0;
constexpr uint32_t receiverLeaseMs=2200;
uint32_t pendingAt=0,sampleAt=0,sampleId=0;int pendingValue=75;bool ambientEnabled=false;bool matrixAvailable=true,audioAvailable=true;
ReportHardware::SensorHealth sensorHealth=ReportHardware::SensorHealth::Healthy;
constexpr int AMBIENT_DARK_THRESHOLD=1800;constexpr bool AMBIENT_LOW_IS_DARK=true,AMBIENT_RECOMMENDATION_ENABLED=true;
struct Ambient {int raw=1000;int suggested(uint32_t,bool enabled,int threshold,bool low){int b=ContextServices::classify(ambientEnabled,raw,threshold,low);return enabled&&b>=0?(b==0?1:10):0;}} ambient;
int contextBand(uint32_t){return ContextServices::classify(link&&ambientEnabled,ambient.raw,AMBIENT_DARK_THRESHOLD,true);}
WhiteUI::Model rotaryModel;RotaryUI::Controller rotary;DialLogic dial;
Studio::Journal studioJournal;Studio::DNA studioDNA;Studio::Sculpture studioArt;Studio::Pause studioPause;bool studioQuiet=false,studioRestoreCue=false,studioAudio=true;
Adaptive::Focus focus;uint32_t focusOriginalSpan=0;Adaptive::AmbientWatch watch;Adaptive::Alerts alerts;ContextServices::Stopwatch stopwatch;ContextServices::Preferences contextPrefs;
#if DIAL_TIME_PAGES
TimeUI::Session timeSession;
#endif
Sonic::Rate navRate;bool sonicMayPlay=false;audio::Pattern audioPattern;uint32_t audioRevision=0,audioAt=0,audioLength=0;int audioPriority=0;
void stopAudio(){audioPattern=audio::Pattern{};audioLength=0;sonicMayPlay=false;++audioRevision;}
int quietPolicy(){return !studioAudio?4:focus.running?2:rotaryModel.blank(clockNow)?3:studioQuiet?1:0;}
void play(audio::Pattern p,int priority){if(!link||!audioAvailable||!studioAudio||!p.count)return;if(uint32_t(clockNow-audioAt)<audioLength&&!Sonic::mayReplace(audioPriority,priority))return;audioPattern=p;audioAt=clockNow;audioLength=0;for(int i=0;i<p.count;i++)audioLength+=p.notes[i].duration;audioPriority=priority;++audioRevision;}
void sonicEvent(Sonic::Cue c){if(c!=Sonic::Cue::Stop&&c!=Sonic::Cue::Warning&&c!=Sonic::Cue::Trout&&!link)return;if(c==Sonic::Cue::Stop){if(audioPriority==Sonic::Music){audioPattern=audio::Pattern{};audioLength=0;++audioRevision;}sonicMayPlay=false;return;}if((Sonic::transient(c)||c==Sonic::Cue::Enter)&&quietPolicy()!=0)return;if((Sonic::transient(c)||(c>=Sonic::Cue::Note0&&c<=Sonic::Cue::Note7))&&!navRate.allow(clockNow,Studio::navigationInterval(focus.running)))return;play(Sonic::cue(c),Sonic::priority(c));if(c==Sonic::Cue::Secret)sonicMayPlay=true;}
void stopDecorative(){if(sonicMayPlay)sonicEvent(Sonic::Cue::Stop);}
void feedback(const char*){} bool ready(){return link;}
void studioLinkLost();void invalidate(const char*){pending=false;if(receiverSession&&link)queryPending=true;dial.sync(actual);studioLinkLost();rotaryModel.message("LINK NOT READY",clockNow);}
uint8_t saved[WhiteUI::Settings::Size]={};uint32_t saveRevision=0;
void rotarySave(uint32_t now){if(rotaryModel.saveRequested){rotaryModel.saveRequested=false;rotaryModel.settings.encode(saved);++saveRevision;rotaryModel.message("SAVE REQUEST",now);}}
constexpr int FEEDBACK_TOPIC=0;uint32_t seq=0;bool sendRequest(int,uint32_t,int v,const char*){play(audio::exact(v),Sonic::Readback);return true;}

Studio::Profile studioProfile(){
 Studio::Profile p;p.brightness=actual;p.step=dial.step;p.theme=rotaryModel.settings.theme;p.large=rotaryModel.settings.large;p.autoHome=rotaryModel.settings.autoHome;p.idle=rotaryModel.settings.idle;p.adaptive=studioDNA.enabled;p.quiet=studioQuiet;
 p.audio=studioAudio;for(int i=0;i<3;i++)p.favorites[i]=rotaryModel.settings.favorites[i];p.ambient=link&&contextBand(millis())>=0?ambient.raw:-1;return p;
}

void studioLinkLost(){stopAudio();contextPrefs.clearPreview();studioJournal.resetLink();studioDNA.reset();studioArt.stop();studioRestoreCue=false;rotary.cancel();}

void studioComplete(int v){
 if(!studioJournal.active)return;
 if(sensorHealth!=ReportHardware::SensorHealth::Healthy){studioJournal.abort();rotaryModel.message("RESTORE UNCERTAIN",millis());return;}
 Studio::Profile p;
 if(!studioJournal.complete(v,millis(),p)){rotaryModel.message("RESTORE UNCERTAIN",millis());return;}
 rotaryModel.settings.theme=p.theme;rotaryModel.settings.large=p.large;rotaryModel.settings.autoHome=p.autoHome;rotaryModel.settings.idle=p.idle;
 dial.profile(p.step);studioDNA.enabled=p.adaptive;studioDNA.reset();studioQuiet=p.quiet;studioAudio=p.audio;if(!studioAudio)stopAudio();for(int i=0;i<3;i++)rotaryModel.settings.favorites[i]=p.favorites[i];
 rotaryModel.message(simulated?"SIMULATED RESTORE":"PROFILE RESTORED",millis());
 studioJournal.observe(studioProfile());
 studioRestoreCue=true;
}

void rotateBrightness(int clicks){
 if(!ready()){feedback("NOT_READY");return;}if(!clicks)return;
 int next=dial.move(clicks);
 if(next==dial.value){feedback("ENDPOINT");endpointQueued=next;return;}
 endpointQueued=-1;dial.value=next;
 if((next==100&&dial.residual>0)||(next==0&&dial.residual<0))dial.residual=0;
 feedback("VALUE_CHANGED");
 if(pending)feedback("QUEUED_LATEST");
}

void studioAction(int action,uint32_t now){
 using namespace Studio;
 if(studioJournal.active)return;
 switch(action){
 case 0:studioDNA.enabled=!studioDNA.enabled;studioDNA.reset();rotaryModel.message(studioDNA.enabled?"DIAL DNA ON":"DIAL DNA OFF",now);break;
 case 1:rotaryModel.message(studioDNA.enabled?"DIAL DNA ON":"DIAL DNA OFF",now);return;
 case 2:studioQuiet=!studioQuiet;rotaryModel.message(studioQuiet?"QUIET MODE ON":"QUIET MODE OFF",now);break;
 case 3:case 5:if(!studioJournal.store(action==3?0:1,studioProfile())){rotaryModel.message("CAPSULE NOT STORED",now);sonicEvent(Sonic::Cue::Warning);return;}rotaryModel.message("CAPSULE STORED",now);break;
 case 4:case 6:case 7:{
  int slot=action==4?0:action==6?1:2;
  if(!studioJournal.begin(slot,studioProfile(),now)){rotaryModel.message("NO SAVED PROFILE",now);sonicEvent(Sonic::Cue::Warning);return;}
  endpointQueued=-1;
  int v=studioJournal.target.brightness;
  if(v==actual){studioComplete(v);}else{dial.sync(v);rotaryModel.message("RESTORE REQUEST",now);}return;
 }
 case 8:if(rhythm(rotaryModel.history,contextBand(now)>=0)<0){rotaryModel.message("WAIT FOR SENSOR",now);sonicEvent(Sonic::Cue::Warning);}else rotaryModel.message("AMBIENT RHYTHM",now);return;
 case 9:rotaryModel.message("INTERACTION RHYTHM",now);return;
 case 10:stopwatch=ContextServices::Stopwatch{};rotaryModel.message("STOPWATCH RESET",now);break;
 case 11:if(!audioAvailable||!studioAudio){rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":"AUDIO MUTED",now);return;}studioArt.start(now);rotaryModel.message("ROTATE TO PLAY",now);sonicEvent(Sonic::Cue::Note0);return;
 case 12:if(!audioAvailable||!studioAudio){rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":"AUDIO MUTED",now);return;}sonicEvent(Sonic::Cue::Trout);rotaryModel.message("SIGNATURE REQUEST",now);return;
 case 13:rotary.cancel();rotaryModel.action({WhiteUI::Action::Home,0},now);rotary.target=WhiteUI::Page::Light;rotary.armed=true;rotary.at=now;rotaryModel.message("STOP TO ENTER",now);return;
 case 14:
#if DIAL_TIME_PAGES
 if(!stopwatch.running&&timeSession.resume(focus,studioPause,now)){alerts.clear(Adaptive::Alerts::FocusDone);rotaryModel.message("TIMER RESUMED",now);break;}
#endif
 if(!studioPause.toggle(focus,now)){rotaryModel.message("NO RUNNING FOCUS",now);sonicEvent(Sonic::Cue::Warning);return;}rotaryModel.message(studioPause.paused()?"FOCUS PAUSED":"FOCUS RESUMED",now);break;
 case 17:studioAudio=!studioAudio;if(!studioAudio){stopAudio();studioArt.stop();}rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":studioAudio?"AUDIO ON":"AUDIO MUTED",now);return;
 case 18:rotaryModel.message(matrixAvailable?"VIRTUAL MATRIX READY":"VIRTUAL MATRIX OFF",now);return;
 case 19:rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":studioAudio?"VIRTUAL AUDIO READY":"AUDIO MUTED",now);return;
 case 15:case 16:{int v=echo(studioJournal.candidate(action-15),ambient.raw,contextBand(now)>=0);if(v<0){rotaryModel.message("NO FRESH COMPARISON",now);sonicEvent(Sonic::Cue::Warning);}else rotaryModel.message(action==15?"CAPSULE 1 ECHO":"CAPSULE 2 ECHO",now);return;}
 default:return;
 }
 sonicEvent(Sonic::Cue::Applied);
}

void applyRotary(RotaryUI::Result result){
 using I=RotaryUI::Intent;
 if(result.kind==I::None)return;
 if(result.kind==I::Sync){if(!simulated)invalidate("DIAL_SYNC");return;}
 if(!ready()||!displayQueue||sensorHealth!=ReportHardware::SensorHealth::Healthy)return;
 const bool confirmed=!pending&&!queryPending&&dial.value==actual&&(actualKnown||simulated);
#if DIAL_STUDIO_UX
 if(studioJournal.active)return;
 if(result.kind==I::GameStart){
  if(!confirmed||timeSession.locked()||focus.running||studioPause.paused()||stopwatch.running){rotaryModel.message("NO ACTION / WAIT",millis());return;}
  studioArt.stop();rotary.cancel();rotaryModel.page=Page::BlocksGame;rotaryModel.game.start(millis());rotaryModel.lastInput=millis();rotaryModel.notice="";return;
 }
 if(result.kind==I::StudioAction){if(confirmed&&(rotaryModel.confirmed()||simulated))studioAction(result.value,millis());return;}
 if(result.kind==I::Brightness){result.value=studioDNA.transform(result.value,dial.step,millis());}
#endif
 #if DIAL_SONIC_UX
 if(confirmed&&result.kind==I::Trout){
 if(!audioAvailable||!studioAudio){rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":"AUDIO MUTED",millis());return;}
#if DIAL_ADAPTIVE_UX
  sonicEvent(Sonic::Cue::Secret);
#else
  sonicEvent(Sonic::Cue::Trout);
#endif
  rotaryModel.message("MELODY REQUEST",millis());return;}
#if DIAL_ADAPTIVE_UX
 if(confirmed){uint32_t now=millis();
#if DIAL_CONTEXT_UX
  if(result.kind==I::StopwatchToggle){
#if DIAL_TIME_PAGES
 if(focus.running||studioPause.paused()){rotaryModel.message("TIMER ACTIVE",now);return;}
#endif
 stopwatch.toggle(now);rotaryModel.message(stopwatch.running?"STOPWATCH STARTED":"STOPWATCH STOPPED",now);sonicEvent(Sonic::Cue::Applied);return;}
  if(result.kind==I::StopwatchStatus){rotaryModel.message(ContextServices::elapsedText(stopwatch.minutes(now)),now);return;}
  const int band=contextBand(now);
  if(result.kind==I::Teach){if(contextPrefs.teach(band,actual)){rotaryModel.message("PREFERENCE TAUGHT",now);sonicEvent(Sonic::Cue::Applied);}else{rotaryModel.message("WAIT FOR SENSOR",now);sonicEvent(Sonic::Cue::Warning);}return;}
  if(result.kind==I::Preview){int v=contextPrefs.preview(band,now);rotaryModel.message(ContextServices::previewText(v),now);if(v<0)sonicEvent(Sonic::Cue::Warning);else{rotary.cancel();rotary.target=Page::Suggestion;rotary.editing=true;rotary.option=3;rotary.at=rotary.entered=now;rotaryModel.lastInput=now;}return;}
  if(result.kind==I::ClearContext){contextPrefs.clear();rotaryModel.message("PREFERENCES CLEARED",now);sonicEvent(Sonic::Cue::Applied);return;}
  if(result.kind==I::Scene||result.kind==I::ApplyContext){
   int v=result.kind==I::Scene?ContextServices::scene(result.value):contextPrefs.apply(band,now);
   if(!WhiteUI::percentOK(v)){rotaryModel.message("PREVIEW REQUIRED",now);sonicEvent(Sonic::Cue::Warning);return;}
   contextPrefs.clearPreview();endpointQueued=-1;
   if(v==actual){rotaryModel.message("ALREADY APPLIED",now);sonicEvent(Sonic::Cue::Applied);return;}
   dial.sync(v);rotaryModel.message("BRIGHTNESS REQUEST",now);return;
  }
#endif
  if(result.kind==I::FocusStart){if(focus.running||studioPause.paused()||stopwatch.running){rotaryModel.message("TIME TOOL ALREADY ACTIVE",now);return;}if(focus.start(result.value,now)){timeSession.resetTimer();focusOriginalSpan=focus.span;
#if DIAL_STUDIO_UX
 studioPause.clear();
#endif
alerts.clear(Adaptive::Alerts::FocusDone);rotaryModel.message(Adaptive::focusText(focus,now),now);sonicEvent(Sonic::Cue::Applied);}return;}
  if(result.kind==I::FocusCancel){focus.cancel();
#if DIAL_TIME_PAGES
 timeSession.resetTimer();
#endif
#if DIAL_STUDIO_UX
 studioPause.clear();
#endif
alerts.clear(Adaptive::Alerts::FocusDone);rotaryModel.message("FOCUS TIMER OFF",now);sonicEvent(Sonic::Cue::Cancel);return;}
  if(result.kind==I::FocusStatus){
#if DIAL_STUDIO_UX
 if(studioPause.paused()){rotaryModel.message("FOCUS PAUSED",now);return;}
#endif
 rotaryModel.message(Adaptive::focusText(focus,now),now);return;}
  if(result.kind==I::WatchToggle){if(!watch.enabled&&!ambientEnabled){rotaryModel.message("AMBIENT UNAVAILABLE",now);return;}watch.set(!watch.enabled);alerts.clear(Adaptive::Alerts::AmbientChanged);rotaryModel.message(watch.enabled?"AMBIENT ALERT ON":"AMBIENT ALERT OFF",now);sonicEvent(Sonic::Cue::Applied);return;}
  if(result.kind==I::WatchStatus){rotaryModel.message(!watch.enabled?"AMBIENT ALERT OFF":!rotaryModel.current.ambientValid||!rotaryModel.current.classified?"WAIT FOR SENSOR":!watch.baseline?"LEARNING BASELINE":"AMBIENT ALERT ON",now);return;}
 }
#endif
#endif
 if(result.kind==I::Brightness){rotateBrightness(result.value);}
 else if(confirmed&&result.kind==I::Preset&&WhiteUI::percentOK(result.value)){endpointQueued=-1;if(result.value==actual){rotaryModel.message("ALREADY APPLIED",millis());return;}dial.sync(result.value);rotaryModel.message("PRESET REQUEST",millis());}
 else if(confirmed&&(result.kind==I::Step||result.kind==I::SuggestedStep)){
  if(result.kind==I::SuggestedStep&&ambient.suggested(millis(),AMBIENT_RECOMMENDATION_ENABLED,AMBIENT_DARK_THRESHOLD,AMBIENT_LOW_IS_DARK)!=result.value){rotaryModel.message("NO FRESH SUGGESTION",millis());return;}
  endpointQueued=-1;dial.profile(result.value);rotaryModel.message("STEP APPLIED",millis());
#if DIAL_SONIC_UX
  sonicEvent(Sonic::Cue::Applied);
#endif
 }
 else if(confirmed&&result.kind==I::Readback){if(!audioAvailable||!studioAudio){rotaryModel.message(!audioAvailable?"VIRTUAL AUDIO OFF":"AUDIO MUTED",millis());return;}if(simulated)feedback("SIM_READBACK");else if(!sendRequest(FEEDBACK_TOPIC,++seq,actual,"confirm"))invalidate("READBACK_FAILED");else rotaryModel.message("READBACK REQUEST",millis());}
}

void serviceRotary(){
 uint32_t now=millis();bool healthy=sensorHealth==ReportHardware::SensorHealth::Healthy;
 rotaryModel.tick(now);
 rotaryModel.game.tick(now,healthy);
 if(rotaryModel.game.locked()){rotaryModel.page=Page::BlocksGame;rotary.cancel();}
 bool allowed=displayQueue&&ready()&&healthy;
 bool confirmed=allowed&&!pending&&!queryPending&&dial.value==actual&&(actualKnown||simulated);
 if(!confirmed&&!rotary.brightnessMode())rotary.cancel();
 if(confirmed&&(rotary.editing||rotary.armed)&&rotary.target==rotaryModel.page&&strcmp(rotaryModel.notice,"SAVE FAILED")){
   const char* label=rotary.editing?RotaryUI::Controller::label(rotary.target,rotary.option):"STOP TO ENTER";
   if(strcmp(rotaryModel.notice,label)||uint32_t(now-rotaryModel.noticeAt)>=1500u)rotaryModel.message(label,now);
 }
#if DIAL_SONIC_UX
 bool wasEditing=rotary.editing;uint32_t noticeAt=rotaryModel.noticeAt;const char* notice=rotaryModel.notice;
#endif
#if DIAL_STUDIO_UX
 if(studioJournal.expired(now)){invalidate("RESTORE_TIMEOUT");allowed=false;confirmed=false;rotaryModel.message("RESTORE UNCERTAIN",now);}
 if(studioJournal.active){rotary.cancel();}else{
  if(studioArt.tick(now,confirmed&&rotaryModel.visiblePage()==WhiteUI::Page::Guide)){rotaryModel.message("ROTATE TO BROWSE",now);}
  if(!studioArt.active)applyRotary(rotary.tick(rotaryModel,now,allowed,confirmed));
 }
 confirmed=allowed&&!pending&&!queryPending&&dial.value==actual&&(actualKnown||simulated);
 if(confirmed&&!studioJournal.active)studioJournal.observe(studioProfile());
 if(studioRestoreCue){studioRestoreCue=false;if(confirmed)sonicEvent(Sonic::Cue::Applied);}
#else
 applyRotary(rotary.tick(rotaryModel,now,allowed,confirmed));
#endif
 rotarySave(now);
#if DIAL_ADAPTIVE_UX
 if(focus.tick(now)){alerts.clear(Adaptive::Alerts::FocusDone);studioArt.stop();rotaryModel.message("FOCUS COMPLETE",now);sonicEvent(Sonic::Cue::Trout);}
 const auto& s=rotaryModel.current;

 const bool ambientFresh=link&&ambientEnabled&&adcOK(ambient.raw);
#if DIAL_CONTEXT_UX
 stopwatch.tick(now);
#if DIAL_TIME_PAGES
 timeSession.update(rotaryModel,rotary,focus,studioPause,stopwatch,now);
#endif

 contextPrefs.validate(contextBand(now),now);
 if(!confirmed||rotaryModel.page!=WhiteUI::Page::Suggestion)contextPrefs.clearPreview();
#endif
 if(!ambientFresh)alerts.clear(Adaptive::Alerts::AmbientChanged);
 if(watch.observe(ambientFresh,ambient.raw,sampleId,now,AMBIENT_DARK_THRESHOLD,AMBIENT_LOW_IS_DARK)&&!focus.running&&!studioQuiet)alerts.add(Adaptive::Alerts::AmbientChanged,now);
 if(focus.running||studioQuiet)alerts.clear(Adaptive::Alerts::AmbientChanged);

 int event=alerts.take(now,confirmed&&!rotary.editing&&!rotary.armed&&strcmp(rotaryModel.notice,"SAVE FAILED")&&uint32_t(now-rotaryModel.lastInput)>=1500u);
 if(event>=0){
#if DIAL_STUDIO_UX
 studioArt.stop();
#endif
 rotaryModel.message(event==Adaptive::Alerts::FocusDone?"FOCUS COMPLETE":"AMBIENT CHANGED",now);sonicEvent(Sonic::Cue::Trout);}
 if(!rotary.editing&&!rotary.armed&&rotaryModel.visiblePage()==WhiteUI::Page::Activity&&!rotaryModel.notice[0]&&(focus.running||focus.finished))rotaryModel.message(Adaptive::focusText(focus,now),now);
#if DIAL_CONTEXT_UX

 rotaryModel.contextKind=0;rotaryModel.contextValue=-1;
 if(confirmed&&!pending&&!queryPending&&dial.value==actual&&strcmp(rotaryModel.notice,"SAVE FAILED")&&strcmp(rotaryModel.notice,"AMBIENT CHANGED")){
  auto p=rotaryModel.visiblePage();
  if((p==WhiteUI::Page::Favorites||p==WhiteUI::Page::Suggestion)&&(!strcmp(rotaryModel.notice,"BRIGHTNESS APPLIED")||!strcmp(rotaryModel.notice,"ALREADY APPLIED")||!strcmp(rotaryModel.notice,"SIMULATED APPLIED")||!strcmp(rotaryModel.notice,"PROFILE RESTORED"))){rotaryModel.contextKind=5;rotaryModel.contextValue=actual;}
  else if(p==WhiteUI::Page::Favorites&&rotary.editing&&rotary.option>=6&&rotary.option<=8){rotaryModel.contextKind=1;rotaryModel.contextValue=ContextServices::scene(rotary.option-6);}
  else if(p==WhiteUI::Page::Suggestion&&contextPrefs.previewed&&(!rotary.editing||rotary.option==3||rotary.option==4)){rotaryModel.contextKind=2;rotaryModel.contextValue=contextPrefs.previewValue;}
  else if(p==WhiteUI::Page::Activity&&!rotary.editing&&!rotary.armed){
   if(!strncmp(rotaryModel.notice,"ELAPSED ",8)){rotaryModel.contextKind=4;rotaryModel.contextValue=stopwatch.minutes(now);}
   else if(focus.running||focus.finished){rotaryModel.contextKind=3;rotaryModel.contextValue=focus.minutes(now);}
  }
 }
#if DIAL_STUDIO_UX
 if(confirmed&&!studioJournal.active&&!rotaryModel.blank(now)&&strcmp(rotaryModel.notice,"SAVE FAILED")&&strcmp(rotaryModel.notice,"AMBIENT CHANGED")&&strcmp(rotaryModel.notice,"FOCUS COMPLETE")){
  auto p=rotaryModel.visiblePage();
  if(p==WhiteUI::Page::Favorites&&rotary.editing&&(rotary.option==10||rotary.option==12||rotary.option==13)){
   auto c=studioJournal.candidate(rotary.option==10?0:rotary.option==12?1:2);
   if(c.valid()){rotaryModel.contextKind=6;rotaryModel.contextValue=c.brightness;}
  }else if(p==WhiteUI::Page::Trend&&!strcmp(rotaryModel.notice,"AMBIENT RHYTHM")){
   int v=Studio::rhythm(rotaryModel.history,contextBand(now)>=0);if(v>=0){rotaryModel.contextKind=7;rotaryModel.contextValue=v;}
  }else if(p==WhiteUI::Page::Trend&&(!strcmp(rotaryModel.notice,"CAPSULE 1 ECHO")||!strcmp(rotaryModel.notice,"CAPSULE 2 ECHO"))){
   int v=Studio::echo(studioJournal.candidate(!strcmp(rotaryModel.notice,"CAPSULE 1 ECHO")?0:1),ambient.raw,contextBand(now)>=0);if(v>=0){rotaryModel.contextKind=11;rotaryModel.contextValue=v;}
  }else if(p==WhiteUI::Page::Activity&&studioPause.paused()&&!rotary.editing&&!rotary.armed&&strcmp(rotaryModel.notice,"STOPWATCH RESET")&&strcmp(rotaryModel.notice,"FOCUS COMPLETE")&&rotaryModel.contextKind!=4){rotaryModel.contextKind=10;rotaryModel.contextValue=studioPause.minutes();}
  else if(p==WhiteUI::Page::Guide&&studioArt.active){rotaryModel.contextKind=8;rotaryModel.contextValue=studioArt.note+1;}
  else if(p==WhiteUI::Page::Performance&&!strcmp(rotaryModel.notice,"INTERACTION RHYTHM")){rotaryModel.contextKind=9;rotaryModel.contextValue=studioDNA.pace();}
  else if(p==WhiteUI::Page::Control&&!strcmp(rotaryModel.notice,"DIAL DNA ON")){rotaryModel.contextKind=9;rotaryModel.contextValue=studioDNA.pace();}
 }
#endif
#endif
#endif
#if DIAL_SONIC_UX
 if(!allowed){stopDecorative();}

 else if(!wasEditing&&rotary.editing)sonicEvent(Sonic::Cue::Enter);
 else if(noticeAt!=rotaryModel.noticeAt||strcmp(notice,rotaryModel.notice)){
  const char* n=rotaryModel.notice;
  if(!strcmp(n,"SETTING UPDATED")||!strcmp(n,"SETTINGS SAVED")||!strcmp(n,"ALREADY SAVED")||!strcmp(n,"DEFAULTS LOADED")||!strcmp(n,"PRESET STORED")||!strcmp(n,"SESSION RESET"))sonicEvent(Sonic::Cue::Applied);
  else if(!strcmp(n,"CANCELLED"))sonicEvent(Sonic::Cue::Cancel);
  else if(!strcmp(n,"SAVE FAILED")||!strcmp(n,"NO ACTION / WAIT")||!strcmp(n,"EMPTY PRESET")||!strcmp(n,"NO FRESH SUGGESTION")||!strcmp(n,"SAVE LATER"))sonicEvent(Sonic::Cue::Warning);
 }
#endif
}

void rotate(int clicks){
#if DIAL_ROTARY_ONLY
 if(clicks&&rotaryModel.game.locked()){
  uint32_t t=millis();bool healthy=sensorHealth==ReportHardware::SensorHealth::Healthy;
  rotaryModel.game.tick(t,healthy);
  if(!healthy||rotaryModel.game.turn(clicks,t,displayQueue&&ready()&&!pending&&!queryPending&&dial.value==actual))return;
  rotary.cancel();rotaryModel.lastInput=t;rotaryModel.notice="";
 }
#if DIAL_TIME_PAGES
 if(clicks&&sensorHealth==ReportHardware::SensorHealth::Healthy&&displayQueue&&timeSession.locked()){
  uint32_t t=millis();if(focus.tick(t))alerts.add(Adaptive::Alerts::FocusDone,t);stopwatch.tick(t);
  timeSession.update(rotaryModel,rotary,focus,studioPause,stopwatch,t);
  bool stopped=false;bool consumed=timeSession.turn(rotaryModel,rotary,focus,studioPause,stopwatch,alerts,t,ready()&&!pending&&!queryPending&&dial.value==actual,stopped);
  if(stopped){sonicEvent(Sonic::Cue::Cancel);rotaryModel.message("TIME STOPPED",t);}
  if(consumed)return;
 }
#endif
#if DIAL_STUDIO_UX
 if(studioJournal.active)return;
 if(studioArt.active&&uint32_t(millis()-studioArt.at)>=5000u)studioArt.stop();
 if(studioArt.active){
  if(!ready()||pending||queryPending||dial.value!=actual||sensorHealth!=ReportHardware::SensorHealth::Healthy){studioArt.stop();return;}
  int note=studioArt.turn(clicks,millis());if(note>=0){rotaryModel.lastInput=millis();rotaryModel.message("ROTATE TO PLAY",millis());sonicEvent(Sonic::Cue(int(Sonic::Cue::Note0)+note));}return;
 }
 if(!rotary.brightnessMode())studioDNA.reset();
#endif
#if DIAL_CALM_UX
 if(!ready()||!displayQueue||sensorHealth!=ReportHardware::SensorHealth::Healthy){rotary.cancel();return;}
 if((pending||queryPending||dial.value!=actual)&&!rotary.brightnessMode()){rotary.cancel();return;}
 clicks=rotary.filterClicks(rotaryModel,clicks,millis());if(!clicks)return;
#endif
#if DIAL_SONIC_UX
 if(clicks){stopDecorative();if(!rotary.brightnessMode()&&displayQueue&&ready()&&sensorHealth==ReportHardware::SensorHealth::Healthy)sonicEvent(rotary.editing?Sonic::Cue::Option:clicks>0?Sonic::Cue::Up:Sonic::Cue::Down);}
#endif
 applyRotary(rotary.turn(rotaryModel,clicks,millis(),displayQueue&&ready()&&sensorHealth==ReportHardware::SensorHealth::Healthy));
#else
 rotateBrightness(clicks);
#endif
}

WhiteUI::View view;MatrixExt::Frame matrixFrame;int matrixMode=0,matrixValue=0;
void publishSnapshot(){Snapshot s;s.state=!link?State::Unavailable:(pending||queryPending)?State::Pending:State::Confirmed;s.actual=link?actual:-1;s.desired=link?dial.value:-1;s.step=dial.step;s.recommendationEnabled=true;s.ambientValid=link&&ambientEnabled;s.raw=ambient.raw;s.classified=contextBand(clockNow)>=0;s.dark=contextBand(clockNow)==0;s.recommendation=ambient.suggested(clockNow,true,1800,true);s.sampleId=sampleId;for(int i=0;i<4;i++)s.boot[i]=(receiverBleRole==1?"BLS1":receiverBleRole==2?"BLE1":receiverSession?"USB1":"WEB1")[i];const char* status=ReportHardware::healthName(sensorHealth);for(int i=0;status[i];i++)s.sensor[i]=status[i];rotaryModel.update(s,clockNow);}


bool projectionDirty=true;
void outputs(){projectionDirty=true;}
void projectIfDirty(){
 if(!projectionDirty)return;
 projectionDirty=false;
 view=WhiteUI::makeView(rotaryModel);auto mx=rotary.matrix(rotaryModel,clockNow,sensorHealth==ReportHardware::SensorHealth::Healthy);if(rotaryModel.confirmed()&&!rotaryModel.blank(clockNow)&&(!rotary.dir||uint32_t(clockNow-rotary.arrowAt)>=350)&&rotaryModel.contextKind&&percentOK(rotaryModel.contextValue))mx={2,rotaryModel.contextValue};if(rotaryModel.confirmed()&&rotaryModel.contextKind==8)mx={2,rotaryModel.contextValue};if(!strcmp(rotaryModel.notice,"FOCUS COMPLETE"))mx={2,0};if(pending||dial.value!=actual)mx={11,100};if(rotaryModel.confirmed()&&!rotaryModel.current.ambientValid&&(rotaryModel.visiblePage()==Page::Environment||rotaryModel.visiblePage()==Page::Trend)&&(!rotary.dir||uint32_t(clockNow-rotary.arrowAt)>=350u))mx={11,100};if(!matrixAvailable)mx={int(MatrixExt::Mode::Off),0};matrixMode=mx.mode;matrixValue=mx.value;if(mx.mode==int(MatrixExt::Mode::Bar)){matrixFrame=MatrixExt::Frame{};auto original=brightnessFrame(actual);for(int y=0;y<8;y++)for(int x=0;x<9;x++)matrixFrame.put(x,y,original.pixels[y][x]?60:0);}else matrixFrame=MatrixExt::build(MatrixExt::Mode(mx.mode),mx.value,link?MatrixExt::Link::Ready:MatrixExt::Link::Lost,ambientEnabled,ambient.raw);}
void applyPending(uint32_t t){
 int before=actual;
 actual=pendingValue;
 pending=false;
 const bool restoring=studioJournal.active;
 studioComplete(actual);
 if(!restoring)rotaryModel.message("BRIGHTNESS APPLIED",t);
 if(before!=actual&&quietPolicy()==0&&navRate.allow(t,100u))
  play(Sonic::brightness(before,actual),Sonic::Navigation);
}
void disconnectReceiver(uint32_t t){
 clockNow=t;
 link=false;
 actualKnown=false;
 queryPending=false;
 if(receiverBleRole){ambientEnabled=false;matrixAvailable=false;audioAvailable=false;}
 invalidate("RECEIVER LOST");
 publishSnapshot();
 outputs();
}
void checkReceiverLease(uint32_t t){
 if(receiverSession&&link&&uint32_t(t-receiverSeen)>=receiverLeaseMs)disconnectReceiver(t);
}
void advance(uint32_t t){
 clockNow=t;
 checkReceiverLease(t);
 if(receiverBleRole&&ambientEnabled&&uint32_t(t-receiverAmbientAt)>2500u)ambientEnabled=false;
 if(!receiverBleRole&&uint32_t(t-sampleAt)>=500){sampleAt=t;++sampleId;}
 if(!receiverSession&&pending&&link&&uint32_t(t-pendingAt)>=180)applyPending(t);
 publishSnapshot();
 serviceRotary();
 if(link&&!queryPending&&!pending&&actual!=dial.value){
  pending=true;
  pendingAt=t;
  pendingValue=dial.value;
  if(++receiverRequest==0)++receiverRequest;
 }
 publishSnapshot();
 outputs();
}
bool receiverOpen(int session,int level,uint32_t t,int bleRole=0){
 checkReceiverLease(t);
 if(session<=0||!percentOK(level)||(receiverSession&&link)||receiverSession==session)return false;
 disconnectReceiver(t);
 receiverSession=session;receiverBleRole=bleRole;
 matrixAvailable=audioAvailable=!bleRole;
 receiverSeen=t;
 link=actualKnown=true;
 actual=level;
 dial.sync(level);
 rotaryModel.message(bleRole==2?"KEPLER BLE READY":bleRole==1?"VIRTUAL BLE READY":bleRole==3?"VIRTUAL USB READY":"USB RECEIVER READY",t);

 ambientEnabled=false;
 advance(t);
 return true;
}
bool receiverPing(int session,int level,uint32_t t){
 checkReceiverLease(t);
 if(!session||session!=receiverSession||!link||(level!=-1&&!percentOK(level)))return false;
 receiverSeen=t;

 if(!pending&&level>=0){
  if(actual!=level||queryPending)dial.sync(level);
  actual=level;
  queryPending=false;
 }
 advance(t);
 return true;
}
bool receiverAck(int session,uint32_t request,int level,uint32_t t){
 checkReceiverLease(t);
 if(!session||session!=receiverSession||!link||!pending||request!=receiverRequest||level!=pendingValue)return false;
 clockNow=receiverSeen=t;
 applyPending(t);
 advance(t);
 return true;
}
bool receiverClose(int session,uint32_t t){
 if(!session||session!=receiverSession)return false;
 disconnectReceiver(t);
 advance(t);
 return true;
}
bool receiverLocal(uint32_t t){
 disconnectReceiver(t);
 receiverSession=0;receiverBleRole=0;matrixAvailable=audioAvailable=true;ambientEnabled=false;
 rotaryModel.message("LOCAL RECEIVER",t);
 link=actualKnown=true;
 dial.sync(actual);
 advance(t);
 return true;
}
int saveRev(){return saveRevision;}
int savedByte(int i){return i>=0&&i<10?saved[i]:-1;}
void loadByte(int i,int v){if(i>=0&&i<10&&v>=0&&v<=255)saved[i]=v;}
int loadSettings(){return rotaryModel.settings.decode(saved,10);}
void saveStatus(int ok){rotaryModel.message(ok?"SETTINGS SAVED":"SAVE FAILED",clockNow);}
void init(uint32_t t){clockNow=t;rotaryModel.settings.applyBootTheme();dial.sync(actual);rotaryModel.lastInput=t;publishSnapshot();studioJournal.observe(studioProfile());outputs();}
void tick(uint32_t t){advance(t);}
void motion(uint32_t t){if(rotaryModel.game.running()&&sensorHealth==ReportHardware::SensorHealth::Healthy)rotaryModel.game.motion(t);if(link&&sensorHealth==ReportHardware::SensorHealth::Healthy)rotary.motion(rotaryModel,t);advance(t);}
void turn(int clicks,uint32_t t){if(clicks&&link&&sensorHealth==ReportHardware::SensorHealth::Healthy)rotary.motion(rotaryModel,t);advance(t);if(clicks>12)clicks=12;if(clicks< -12)clicks=-12;rotate(clicks);advance(t);}
void lab(int k,int v,uint32_t t){advance(t);if(k==0){bool was=link;link=v!=0;if(!link){invalidate("LINK LOST");if(was)sonicEvent(Sonic::Cue::Warning);}}if(k==1)ambientEnabled=v!=0;if(k==2&&adcOK(v)){ambient.raw=v;++sampleId;}if(k==3){bool was=sensorHealth==ReportHardware::SensorHealth::Healthy;sensorHealth=v?ReportHardware::SensorHealth::Healthy:ReportHardware::SensorHealth::Stale;if(!v){rotary.cancel();studioJournal.abort();studioArt.stop();stopAudio();if(was)sonicEvent(Sonic::Cue::Warning);}}if(k==4)matrixAvailable=v!=0;if(k==5){audioAvailable=v!=0;if(!audioAvailable){stopAudio();studioArt.stop();}}advance(t);}


int webSelect(int p,uint32_t t){
 if(p<0||p>=int(Page::Count))return 0;
 advance(t);if(studioJournal.active)return 0;
#if DIAL_TIME_PAGES
 if(timeSession.locked()||rotaryModel.game.locked())return 0;
#endif
 if(int(rotaryModel.page)!=p){stopDecorative();studioArt.stop();contextPrefs.clearPreview();}
 rotary.cancel();rotaryModel.action({Action::Select,uint8_t(p)},t);rotaryModel.message("",t);advance(t);return 1;
}
int webAction(int p,int o,uint32_t t){
 if(p<=0||p>=int(Page::Count)||o<0||o>=RotaryUI::Controller::count(Page(p)))return 0;
 advance(t);if(!link||pending||queryPending||dial.value!=actual||studioJournal.active||sensorHealth!=ReportHardware::SensorHealth::Healthy||int(rotaryModel.page)!=p)return 0;
#if DIAL_TIME_PAGES
 if(timeSession.locked()||rotaryModel.game.locked())return 0;
#endif
 rotary.cancel();rotary.target=Page(p);rotary.editing=true;rotary.moved=true;rotary.option=o;rotary.at=t-RotaryUI::Controller::Apply;
 if(p==8&&o<6)rotaryModel.action({Action::Favorite,uint8_t(o%3)},t);
 auto result=rotary.tick(rotaryModel,t,true,true);applyRotary(result);advance(t);return 1;
}
int webTurn(int sign,uint32_t t){
 advance(t);if(!link||studioJournal.active||sensorHealth!=ReportHardware::SensorHealth::Healthy||!sign)return 0;
#if DIAL_TIME_PAGES
 if(timeSession.locked()||rotaryModel.game.locked())return 0;
#endif
 if(rotaryModel.visiblePage()!=Page::Light&&!studioArt.active)return 0;
 rotaryModel.lastInput=t;
 if(studioArt.active){rotate(sign>0?1:-1);}
 else {int n=rotary.nav.filter(sign>0?1:-1,t,true);if(!n)return 0;rotateBrightness(studioDNA.transform(n,dial.step,t));}
 advance(t);return 1;
}
int webHealthy(){return sensorHealth==ReportHardware::SensorHealth::Healthy;}
int webAmbient(){return ambientEnabled&&link;}
int webRaw(){return ambient.raw;}
int webRecommendation(){return link&&ambientEnabled?ambient.suggested(clockNow,true,1800,true):0;}
int webPreset(int slot){return slot>=0&&slot<3?rotaryModel.settings.favorites[slot]:-1;}
int webPreview(){return contextPrefs.previewed?contextPrefs.previewValue:-1;}
int webPrevious(){return studioJournal.previous.brightness;}

int webPreferenceCount(int band){return band>=0&&band<2?contextPrefs.bands[band].used:0;}
int webPreferenceSample(int band,int i){return band>=0&&band<2&&i>=0&&i<int(contextPrefs.bands[band].used)?contextPrefs.bands[band].recent[i]:-1;}
int webPreferenceValue(int band){return contextPrefs.get(band);}
int webProfile(int slot,int field){if(slot<0||slot>3)return -1;auto p=slot==3?studioProfile():studioJournal.candidate(slot);if(!p.valid())return -1;switch(field){case 0:return p.brightness;case 1:return p.theme;case 2:return p.audio;case 3:return p.step;case 4:return p.ambient;case 5:return p.quiet;case 6:return p.large;case 7:return p.adaptive;case 8:case 9:case 10:return p.favorites[field-8]==255?-1:p.favorites[field-8];default:return -1;}}
int webAudioEnabled(){return studioAudio;}
int webMatrixAvailable(){return matrixAvailable;}
int webAudioAvailable(){return audioAvailable;}
int webAudioPolicy(){return quietPolicy();}
int webAudioPriority(){return audioPriority;}
int webAudioSet(int on,uint32_t t){advance(t);if(on!=0&&on!=1)return 0;if(studioJournal.active||!link||pending||dial.value!=actual||sensorHealth!=ReportHardware::SensorHealth::Healthy)return 0;if(studioAudio!=bool(on)){studioAudio=on;if(!on){stopAudio();studioArt.stop();}rotaryModel.message(on?"AUDIO ON":"AUDIO MUTED",t);}advance(t);return 1;}
int webNote(){return studioArt.active?studioArt.note:-1;}
int webArtExit(uint32_t t){advance(t);if(!studioArt.active)return 0;studioArt.stop();if(audioPriority==Sonic::Navigation)stopAudio();rotaryModel.message("SOUND SCULPTURE CLOSED",t);advance(t);return 1;}

int webTime(int action,int minutes,uint32_t t){
 advance(t);if(rotaryModel.game.locked())return 0;
#if DIAL_TIME_PAGES
 if(action==0&&!stopwatch.running&&stopwatch.held>=ContextServices::Stopwatch::Limit)return 0;
 if(timeSession.locked()){
  if(timeSession.owner==TimeUI::Session::Timer){if(action!=3&&action!=4)return 0;}
  else if(action!=0&&action!=1)return 0;
  if(action==4||action==1){timeSession.owner=TimeUI::Session::None;timeSession.result=false;rotaryModel.timeLocked=false;}
  else if(timeSession.result){timeSession.owner=TimeUI::Session::None;timeSession.result=false;rotaryModel.timeLocked=false;}
 }
#endif
 switch(action){
 case 0:if(!stopwatch.running&&stopwatch.held>=ContextServices::Stopwatch::Limit)return 0;stopwatch.toggle(t);break;
 case 1:stopwatch=ContextServices::Stopwatch{};break;
 case 2:if(focus.running||studioPause.paused()||stopwatch.running||!focus.start(minutes,t))return 0;timeSession.resetTimer();focusOriginalSpan=focus.span;studioPause.clear();alerts.clear(Adaptive::Alerts::FocusDone);break;
 case 3:if(!studioPause.toggle(focus,t))return 0;break;
 case 4:focus.cancel();studioPause.clear();timeSession.resetTimer();alerts.clear(Adaptive::Alerts::FocusDone);break;
 default:return 0;
 }advance(t);return 1;
}
uint32_t webFocusSpan(){return focusOriginalSpan;}
uint32_t webElapsed(){return stopwatch.elapsed(clockNow);}
int webGamePhase(){return rotaryModel.game.phase;}
int webGameReason(){return rotaryModel.game.reason;}
int webGameCell(int x,int y){return rotaryModel.game.cell(x,y);}
int webGameNext(){return rotaryModel.game.next;}
int webGameNextCell(int x,int y){if(x<0||x>=4||y<0||y>=4)return 0;return (Blocks::Game::shape(rotaryModel.game.next,0)&(1u<<(y*4+x)))?rotaryModel.game.next+1:0;}
int webGameScore(){return rotaryModel.game.score;}
int webGameLines(){return rotaryModel.game.lines;}
int webTimeLocked(){return rotaryModel.timeLocked;}
int webTimeState(){return rotaryModel.timeState;}
int webTimerStopped(){return timeSession.timerStopped;}
uint32_t webRemaining(){if(timeSession.timerStopped&&!focus.running&&!studioPause.paused()&&!focus.finished)return timeSession.stoppedRemaining;if(studioPause.paused())return studioPause.remaining;if(!focus.running)return 0;uint32_t e=clockNow-focus.started;return e>=focus.span?0:focus.span-e;}
int webFinished(){return focus.finished;}
int get(int k){switch(k){case 0:return int(rotaryModel.page);case 1:return actual;case 2:return dial.value;case 3:return dial.step;case 4:return rotaryModel.settings.theme;case 5:return rotary.editing;case 6:return rotary.armed;case 7:return rotary.option;case 8:return view.ring;case 9:return view.gauge;case 10:return int(view.glyph);case 11:return int(view.tone);case 12:return int(view.footerTone);case 13:return int(view.ringTone);case 14:return matrixMode;case 15:return matrixValue;case 16:return int(rotaryModel.current.state);case 17:return audioRevision;case 18:return audioPattern.count;case 19:return focus.minutes(clockNow);case 20:return stopwatch.minutes(clockNow);case 21:return studioArt.active;case 22:return rotaryModel.blank(clockNow);case 23:return view.frame.graph;case 24:return view.frame.count;case 25:return rotaryModel.settings.large;case 26:return studioPause.paused();case 27:return studioDNA.enabled;case 28:return studioQuiet;case 29:return focus.running;case 30:return stopwatch.running;case 31:return rotaryModel.settings.autoHome;case 32:return rotaryModel.settings.idle;case 33:return rotaryModel.stats.changes;case 34:return watch.enabled;case 35:return studioJournal.active;case 36:return studioJournal.capsule[0].brightness;case 37:return studioJournal.capsule[1].brightness;case 38:return contextBand(clockNow);case 39:return contextPrefs.get(contextBand(clockNow));case 40:return int(clockNow-rotary.at);case 41:return rotary.moved;default:return 0;}}
const char* text(int k){switch(k){case 0:return view.frame.heading;case 1:return view.frame.value;case 2:return view.frame.subtitle;case 3:return view.frame.detail;case 4:return view.frame.footer;case 5:return rotaryModel.notice;default:return "";}}
int menuCount(int p){return p>=0&&p<int(Page::Count)?RotaryUI::Controller::count(Page(p)):0;}
const char* menuLabel(int p,int i){return p>=0&&p<int(Page::Count)?RotaryUI::Controller::label(Page(p),i):"";}
int pixel(int i){return i>=0&&i<72?matrixFrame.pixels[i/9][i%9]:0;}
int sample(int i){return i>=0&&i<view.frame.count?view.frame.samples[i]:0;}
int audioHz(int i){return i>=0&&i<audioPattern.count?audioPattern.notes[i].hz:0;}
int audioMs(int i){return i>=0&&i<audioPattern.count?audioPattern.notes[i].duration:0;}
