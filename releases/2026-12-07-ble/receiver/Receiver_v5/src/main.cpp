#include "matrix_extended.h"
#include <Arduino.h>
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION_MAJOR != 2
#error "This project requires Arduino-ESP32 2.x (PlatformIO espressif32 6.9.0)."
#endif
#include <WiFi.h>
#include <esp_system.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_IS31FL3731.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "logic.h"
#include "audio_feedback.h"
#include "touch_confirm.h"
#include "replay.h"
#include "session_guard.h"
#include "matrix_frame.h"
#include "serial_frame.h"
#include <atomic>
#include "config.h"
#ifndef DIAL_ROTARY_ONLY
#define DIAL_ROTARY_ONLY 0
#endif
#if DIAL_ROTARY_ONLY
#include "rotary_wire.h"
#ifndef DIAL_SONIC_UX
#define DIAL_SONIC_UX 0
#endif
#if DIAL_SONIC_UX
#include "sonic_audio.h"
#endif
#endif


constexpr int RED=12, GREEN=13, BLUE=14;
constexpr int BUZZER=25, BUZZER_EN=2;
constexpr int SDA_PIN=21, SCL_PIN=22;
constexpr int LED_CH[]={0,1,2};
constexpr int LED_PIN[]={RED,GREEN,BLUE};
constexpr int BUZZ_CH=4;
constexpr int MATRIX_ADDR=0x74;
static_assert(LED_CH[0]/2!=BUZZ_CH/2&&LED_CH[1]/2!=BUZZ_CH/2&&LED_CH[2]/2!=BUZZ_CH/2,"RGB and buzzer timers must differ");
static_assert(RED!=GREEN&&RED!=BLUE&&GREEN!=BLUE&&BUZZER!=BUZZER_EN,"GPIO collision");

constexpr char TOPIC_SET[]="home/light/set";
constexpr char TOPIC_STATE[]="home/light/state";
constexpr char TOPIC_AVAIL[]="home/light/availability";
constexpr char TOPIC_ERROR[]="home/light/error";
constexpr char TOPIC_QUERY[]="home/light/query";
constexpr char TOPIC_SYNC[]="home/light/sync";
constexpr char TOPIC_FEEDBACK[]="home/light/feedback";
char bootId[9];
std::atomic<uint32_t> connectionEpoch{0};
std::atomic<bool> acceptingRemote{false};
SessionGuard sequenceGuard; uint32_t guardEpoch=0;
bool matrixDirty=true; uint32_t lastMatrixDraw=0;
MatrixFrame lastFrame;bool frameValid=false;
bool buzzerAvailable=false;
constexpr char TOPIC_AMBIENT[]="accessibledial/state/ambient";

struct State { int value; uint32_t seq; char requestSource[24]; bool matrixOK; uint32_t revision; };
struct Event { uint32_t epoch; State state; bool sync; bool error; char reason[32]; uint32_t seq; char source[24]; };
QueueHandle_t commands, events, snapshot, ambientQueue;
struct Ambient { uint16_t raw; uint32_t uptime; };
uint32_t lastAdc=0;
bool matrixTestActive=false;
bool matrixInitialized=false;
bool wireReady=false;
bool networkEnabled=false;
uint32_t lastMatrixCheck=0;
uint32_t matrixTestAt=0;
WiFiClient wifi;
PubSubClient mqtt(wifi);
Adafruit_IS31FL3731 matrix;
State current={0,0,"boot",false,0};
ReplayCache seen;
uint32_t localSeq=0;



void pixel(int x,int y,uint8_t brightness){
 if(MATRIX_ROTATION==2){x=8-x;y=7-y;}
 matrix.drawPixel(x,y,brightness);
}
bool matrixResponds(){
 if(!wireReady)return false;
 Wire.beginTransmission(MATRIX_ADDR);
 return Wire.endTransmission()==0;
}






static MatrixExt::Mode mxMode = MatrixExt::Mode::Bar;
#if DIAL_ROTARY_ONLY
static RotaryWire::Lease rotaryLease;
static RotaryWire::Owner rotaryOwner;
static char lastRotaryOwner[24]={};
static uint32_t rotaryEpoch=0;
static int mxValue=100;
static_assert(unsigned(MatrixExt::Mode::Count)==RotaryWire::Modes,"Matrix wire enum mismatch");
static void rotaryMatrix(int mode,int value){
 auto m=MatrixExt::Mode(mode);
 if(mxMode!=m||mxValue!=value){mxMode=m;mxValue=value;frameValid=false;matrixDirty=true;}
}
#endif

static MatrixExt::Frame mxLast;

static MatrixExt::LinkTracker mxTracker;

static MatrixExt::Link mxLink = MatrixExt::Link::Local;

static bool mxRawSeen = false;
static uint16_t mxRaw = 0;
static uint32_t mxRawAt = 0;
static bool mxFresh = false;

static bool mxHandle(const char* input) {

    if (!input) return false;

    if (!strcmp(input,"mx") ||
        !strcmp(input,"mx list")) {

        Serial.println(
            "MATRIX EXTENDED MODES:"
        );

        for (
            unsigned i=0;
            i<unsigned(MatrixExt::Mode::Count);
            ++i
        ) {

            Serial.println(
                MatrixExt::name(MatrixExt::Mode(i))
            );
        }

        Serial.printf(
            "CURRENT MODE: %s\n",
            MatrixExt::name(mxMode)
        );

        return true;
    }

    if (strncmp(input,"mx ",3)!=0) {
        return false;
    }

    MatrixExt::Mode next = mxMode;

    if (!MatrixExt::parse(input+3,next)) {

        Serial.println("INVALID MATRIX MODE");

        return true;
    }




    if (next == mxMode &&
        frameValid &&
        current.matrixOK &&
        !matrixTestActive) {

        Serial.printf(
            "MATRIX MODE: %s\n",
            MatrixExt::name(mxMode)
        );

        return true;
    }

    mxMode = next;

    matrixTestActive = false;
    frameValid = false;
    matrixDirty = true;

    Serial.printf(
        "MATRIX MODE: %s\n",
        MatrixExt::name(mxMode)
    );

    return true;
}

static void mxRefresh() {

    const uint32_t now = millis();
#if DIAL_ROTARY_ONLY
    if(!acceptingRemote.load()||rotaryEpoch!=connectionEpoch.load()){
      rotaryLease.clear();rotaryOwner.clear();rotaryEpoch=connectionEpoch.load();
    }
    if(rotaryOwner.expire(now))rotaryLease.clear();
    if(!rotaryLease.fresh(now))rotaryMatrix(int(MatrixExt::Mode::Status),100);
#endif
    MatrixExt::Link link = mxTracker.update(
        networkEnabled,
        acceptingRemote.load(),
        now
    );
#if DIAL_ROTARY_ONLY
    if(networkEnabled&&!rotaryLease.fresh(now))link=MatrixExt::Link::Lost;
#endif

    if (link != mxLink) {

        mxLink = link;

        if (mxMode==MatrixExt::Mode::Status)
            matrixDirty = true;
    }

    bool fresh = MatrixExt::ambientFresh(
        mxRawSeen,
        mxRaw,
        mxRawAt,
        now
    );

    if (fresh != mxFresh) {

        mxFresh = fresh;

        if (mxMode==MatrixExt::Mode::Ambient)
            matrixDirty = true;
    }
}

void renderMatrix(int value){
 current.matrixOK=matrixInitialized && matrixResponds();
 if(!current.matrixOK){frameValid=false;return;}
 MatrixFrame next=brightnessFrame(value);

 if(mxMode!=MatrixExt::Mode::Bar){

    MatrixExt::Frame nextExtended =
        MatrixExt::build(
            mxMode,
#if DIAL_ROTARY_ONLY
            mxValue,
#else
            value,
#endif
            mxLink,mxFresh,mxRaw
        );

    if(!frameValid)matrix.clear();

    for(int y=0;y<8;++y){

        for(int x=0;x<9;++x){

            uint8_t nextValue =
                nextExtended.pixels[y][x];

            if(!frameValid ||
                nextValue!=mxLast.pixels[y][x]){

                pixel(x,y,nextValue);
            }
        }
    }


    current.matrixOK=matrixResponds();

    frameValid=current.matrixOK;

    mxLast=nextExtended;

    return;
 }


 if(!frameValid)matrix.clear();
 for(int y=0;y<8;++y)for(int x=0;x<9;++x){
  if(!frameValid||next.pixels[y][x]!=lastFrame.pixels[y][x])pixel(x,y,next.pixels[y][x]?60:0);
 }
 current.matrixOK=matrixResponds();
 frameValid=current.matrixOK;lastFrame=next;
}
void applyOutput(int value){
 matrixTestActive=false;
 int duty=dutyFor(value);
 for(int i=0;i<3;i++) ledcWrite(LED_CH[i],duty);
 matrixDirty=true;
}


using audio::Note;
Note pattern[audio::Capacity];
bool changeAudio=true, changeCueSeen=false;
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
#include "quiet_policy.h"
QuietPolicy::Lease audioPolicy;
#endif
uint32_t lastChangeCue=0;
int soundCount=0, soundIndex=0;
uint32_t soundAt=0;
void silence(){ if(buzzerAvailable)ledcWriteTone(BUZZ_CH,0); digitalWrite(BUZZER_EN,LOW); }
void startNote(){
 if(soundIndex>=soundCount){silence(); soundCount=0; return;}
 Note n=pattern[soundIndex];
 if(n.hz){ if(ledcWriteTone(BUZZ_CH,n.hz)==0){silence();soundCount=0;Serial.println("WARN buzzer tone setup failed");return;} digitalWrite(BUZZER_EN,HIGH); }
 else silence();
 soundAt=millis();
}
void play(const Note* notes,int count){
 if(!buzzerAvailable){Serial.println("WARN buzzer unavailable");return;}
 silence(); soundCount=min(count,audio::Capacity); soundIndex=0;
 for(int i=0;i<soundCount;i++) pattern[i]=notes[i];
 startNote();
}
void serviceSound(){
 if(soundCount && millis()-soundAt>=pattern[soundIndex].duration){
  soundIndex++; startNote();
 }
}

#if DIAL_SONIC_UX
int sonicPriority=0;
Sonic::Rate sonicNavRate,sonicWarnRate;
void sonicStopMusic(){if(soundCount&&sonicPriority==Sonic::Music){silence();soundCount=0;sonicPriority=0;}}
void sonicPlay(const audio::Pattern& p,int priority){
 if(!p.count||!buzzerAvailable)return;
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 auto mode=audioPolicy.get(millis());if(mode==QuietPolicy::Mute)return;
#endif
 if(soundCount&&!Sonic::mayReplace(sonicPriority,priority))return;
 sonicPriority=priority;play(p.notes,p.count);
}
void sonicEvent(Sonic::Cue cue){
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 QuietPolicy::Mode newMode;
 if(QuietPolicy::decode(cue,newMode)){audioPolicy.set(newMode,millis());if(newMode==QuietPolicy::Mute||(newMode==QuietPolicy::Quiet&&sonicPriority==Sonic::Navigation)){silence();soundCount=0;sonicPriority=0;}return;}
 if(audioPolicy.get(millis())==QuietPolicy::Quiet&&(Sonic::transient(cue)||cue==Sonic::Cue::Enter))return;
#endif
 if(cue==Sonic::Cue::Stop){sonicStopMusic();return;}
 #if DIAL_ADAPTIVE_UX
 if(cue!=Sonic::Cue::Secret)sonicStopMusic();
#else
 if(cue!=Sonic::Cue::Trout)sonicStopMusic();
#endif
 if((Sonic::transient(cue)
#if defined(DIAL_STUDIO_UX) && DIAL_STUDIO_UX
 ||(cue>=Sonic::Cue::Note0&&cue<=Sonic::Cue::Note7)
#endif
 )&&!sonicNavRate.allow(millis(),100u))return;
 if(cue==Sonic::Cue::Warning&&!sonicWarnRate.allow(millis(),500u))return;
 sonicPlay(Sonic::cue(cue),Sonic::priority(cue));
}
#endif
void confirmSound(){

 Note n={static_cast<uint16_t>(261+current.value*262/100),180}; play(&n,1);
}
TouchConfirm touchConfirm;
void exactSound(){ const auto p=audio::exact(current.value);
#if DIAL_SONIC_UX
 sonicPlay(p,Sonic::Readback);
#else
 play(p.notes,p.count);
#endif
}
void limitSound(){
#if DIAL_SONIC_UX
 sonicPlay(Sonic::brightness(current.value==0?1:99,current.value),Sonic::Confirmation);
#else
 const auto p=audio::endpoint(current.value); if(p.count)play(p.notes,p.count);
#endif
}
void changeSound(){ const uint32_t now=millis(); if(audio::allowChange(changeAudio,soundCount!=0,changeCueSeen,lastChangeCue,now)){ const auto p=audio::changed(); play(p.notes,p.count); lastChangeCue=now;changeCueSeen=true; } }
void scaleSound(){ const Note notes[]={{261,500},{294,500},{330,500},{349,500},{392,500},{440,500},{494,500},{523,500}}; play(notes,8); }


bool validSource(const char* s){
 if(!s || !*s || strlen(s)>=24 || !strcmp(s,"local") || !strcmp(s,"boot") || !strcmp(s,"light")) return false;
 for(;*s;s++) if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||*s=='_'||*s=='-'))return false;
 return true;
}
void publishError(const char* reason,const char* source="",uint32_t seq=0){

 StaticJsonDocument<256> d;
 d["status"]="rejected"; d["reason"]=reason; d["request_source"]=source; d["seq"]=seq;
 char out[256]; serializeJson(d,out,sizeof(out)); mqtt.publish(TOPIC_ERROR,out,false);
}
void queueError(const char* reason,const Command& c){
 Event e={}; e.epoch=c.epoch; e.error=true; e.seq=c.seq;
 snprintf(e.reason,sizeof(e.reason),"%s",reason);
 snprintf(e.source,sizeof(e.source),"%s",c.source);
 if(xQueueSend(events,&e,0)!=pdTRUE) Serial.println("WARN error queue full");
 Serial.printf("REJECT %s seq=%lu source=%s\n",reason,(unsigned long)c.seq,c.source);
}
void emitState(){
 current.revision++;
 xQueueOverwrite(snapshot,&current);
 Event e={}; e.epoch=connectionEpoch.load(); e.state=current;
 if(networkEnabled && xQueueSend(events,&e,0)!=pdTRUE) Serial.println("WARN ACK queue full; latest state saved");
}
void applyCommand(const Command& c){
 bool changed=c.value!=current.value;
#if DIAL_SONIC_UX
 int oldValue=current.value;sonicStopMusic();
#endif
 applyOutput(c.value);
 current.value=c.value; current.seq=c.seq;
 snprintf(current.requestSource,sizeof(current.requestSource),"%s",c.source);
#if DIAL_SONIC_UX
 if(changed&&changeAudio
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 &&audioPolicy.get(millis())==QuietPolicy::Normal
#endif
 ){if(c.value==0||c.value==100)limitSound();else if(sonicNavRate.allow(millis(),100u))sonicPlay(Sonic::brightness(oldValue,c.value),Sonic::Navigation);}
#else
 if(changed && (c.value==0||c.value==100)) limitSound();
 else if(changed)changeSound();
#endif
 emitState();
 Serial.printf("APPLIED value=%d duty=%d seq=%lu source=%s matrix=%s\n",c.value,dutyFor(c.value),(unsigned long)c.seq,c.source,current.matrixOK?"ok":"missing");
}
void processRemote(const Command& c){
 if(!acceptingRemote.load()||c.epoch!=connectionEpoch.load())return;
 if(guardEpoch!=c.epoch){guardEpoch=c.epoch;sequenceGuard.reset();seen=ReplayCache{};}
#if DIAL_ROTARY_ONLY
 if(rotaryEpoch!=c.epoch){rotaryEpoch=c.epoch;rotaryOwner.clear();rotaryLease.clear();
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 audioPolicy.clear();
#endif
 }
 if(!rotaryOwner.allow(c.source,c.value==-1,millis()))return;
 if(strcmp(lastRotaryOwner,c.source)){

  snprintf(lastRotaryOwner,sizeof(lastRotaryOwner),"%s",c.source);
  sequenceGuard.reset();seen=ReplayCache{};rotaryLease.clear();
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 audioPolicy.clear();
#endif
 }
#endif

 if(c.value==-1){
  Event e={};e.epoch=c.epoch;e.sync=true;e.state=current;e.seq=c.seq;
  snprintf(e.source,sizeof(e.source),"%s",c.source);
  if(xQueueSend(events,&e,0)!=pdTRUE) Serial.println("WARN sync queue full; requester must retry");
  return;
 }

 const auto order=sequenceGuard.check(c.source,c.seq);
 if(order==SequenceResult::Stale){queueError("stale_seq",c);return;}
 if(order==SequenceResult::Full){queueError("sender_capacity",c);return;}
 Replay result=seen.classify(c,millis(),current.value,current.seq,current.requestSource);
 if(result==Replay::Conflict){queueError("seq_conflict",c);return;}
 if(result==Replay::Superseded){queueError("duplicate_superseded",c);return;}
 if(result==Replay::RepeatEvent)return;
 if(order==SequenceResult::Repeat && result==Replay::New){queueError("duplicate_expired",c);return;}
 if(result==Replay::RepeatCurrent){emitState();Serial.println("DUPLICATE ACK");return;}
 sequenceGuard.accept(c.source,c.seq);seen.remember(c,millis());
#if DIAL_ROTARY_ONLY
#if DIAL_SONIC_UX
 Sonic::Cue cue;if(Sonic::decode(c.value,cue)){sonicEvent(cue);return;}
#endif
 int mode=0,level=0;
 if(RotaryWire::decode(c.value,mode,level)){rotaryLease.set(mode,level,millis());rotaryMatrix(mode,level);return;}
#endif

 if(c.value==-2||c.value==-3){
  if(endpointMatches(c.value,current.value)){
#if defined(DIAL_FEATURES_UX) && DIAL_FEATURES_UX
 if(audioPolicy.get(millis())==QuietPolicy::Normal)limitSound();
#else
 limitSound();
#endif
 Serial.println("REMOTE ENDPOINT SOUND");}
  else queueError("endpoint_not_current",c);
  return;
 }
 if(audio::isConfirmation(c.value)){
  if(audio::confirmationMatches(c.value,current.value)){exactSound();Serial.println("REMOTE EXACT READBACK");}
  else queueError("confirm_not_current",c);
  return;
 }
 applyCommand(c);
}
void localSet(int value){
 Command c={value,++localSeq,"local"}; applyCommand(c);
}
void stepLocal(int dir){
 int value=current.value;
 if((value==100 && dir>0)||(value==0 && dir<0)){limitSound(); return;}
 localSet(stepContinuous(value,dir));
}



struct CallbackError { bool pending; char reason[32]; char source[24]; uint32_t seq; };
CallbackError callbackError={};
void deferError(const char* reason,const char* source="",uint32_t seq=0){
 callbackError.pending=true;callbackError.seq=seq;
 snprintf(callbackError.reason,sizeof(callbackError.reason),"%s",reason);
 snprintf(callbackError.source,sizeof(callbackError.source),"%s",source);
}
void onMessage(char* topic, byte* payload, unsigned int length){
 if(!acceptingRemote.load())return;
 const uint32_t epoch=connectionEpoch.load();
 bool query=!strcmp(topic,TOPIC_QUERY);
 bool feedback=!strcmp(topic,TOPIC_FEEDBACK);
 if(!query && !feedback && strcmp(topic,TOPIC_SET)) return;
 if(length==0 || length>350){deferError("invalid_payload_length"); return;}
 if(!singleJsonObject(reinterpret_cast<const char*>(payload),length)){deferError("invalid_payload");return;}
 StaticJsonDocument<384> d;
 if(deserializeJson(d,reinterpret_cast<const char*>(payload),length) || !d.is<JsonObject>()) {deferError("invalid_json");return;}
 const char* source=d["source"].as<const char*>();
 if(!d["source"].is<const char*>() || !validSource(source) || d["source"].as<JsonString>().size()!=strlen(source) || !d["seq"].is<uint32_t>() || d["seq"].is<bool>()){deferError("invalid_identity");return;}
 uint32_t seq=d["seq"].as<uint32_t>();
 if(query){
  Command c={-1,seq,"",epoch};snprintf(c.source,sizeof(c.source),"%s",source);
  if(xQueueSend(commands,&c,0)!=pdTRUE)deferError("receiver_busy",source,seq);
  return;
 }
 const char* token=d["boot"].as<const char*>();
 if(!token||d["boot"].as<JsonString>().size()!=8||strcmp(token,bootId)){deferError("session_mismatch",source,seq);return;}
 if(!d["value"].is<int>() || d["value"].is<bool>()){deferError("invalid_value",source,seq);return;}
 int value=d["value"].as<int>();
#if DIAL_ROTARY_ONLY
 if(feedback && d["event"].as<JsonString>().size()==6 && !strcmp(d["event"]|"","matrix")){
  if(value<0||value>=RotaryWire::Modes*101){deferError("invalid_matrix",source,seq);return;}
  Command c={RotaryWire::encode(value/101,value%101),seq,"",epoch};snprintf(c.source,sizeof(c.source),"%s",source);
  if(xQueueSend(commands,&c,0)!=pdTRUE)deferError("receiver_busy",source,seq);return;
 }
#endif
#if DIAL_ROTARY_ONLY && DIAL_SONIC_UX
 if(feedback && d["event"].as<JsonString>().size()==5 && !strcmp(d["event"]|"","sonic")){
  if(!Sonic::valid(value)){deferError("invalid_sonic",source,seq);return;}
  Command c={Sonic::encode(value),seq,"",epoch};snprintf(c.source,sizeof(c.source),"%s",source);
  if(xQueueSend(commands,&c,0)!=pdTRUE)deferError("receiver_busy",source,seq);return;
 }
#endif
 if(value<0 || value>100){deferError("out_of_range",source,seq);return;}
 if(feedback){
  const char* kind=d["event"]|"";size_t size=d["event"].as<JsonString>().size();
  if(size==8&&!strcmp(kind,"endpoint")&&(value==0||value==100))value=value==0?-2:-3;
  else if(size==7&&!strcmp(kind,"confirm"))value=audio::confirmationCode(value);
  else {deferError("invalid_feedback",source,seq);return;}
 }
 Command c={value,seq,"",epoch}; snprintf(c.source,sizeof(c.source),"%s",source);
 if(xQueueSend(commands,&c,0)!=pdTRUE) deferError("receiver_busy",source,seq);
}
bool sendSync(const Event& e){
 StaticJsonDocument<512> d;
 d["value"]=e.state.value;d["seq"]=e.seq;d["request_source"]=e.source;
 d["status"]="synced";d["source"]="light";
 d["boot"]=bootId;d["revision"]=e.state.revision;d["applied_seq"]=e.state.seq;d["applied_source"]=e.state.requestSource;d["duty"]=dutyFor(e.state.value);
 d["level"]=nearestLevel(e.state.value);d["matrix_ok"]=e.state.matrixOK;
#if defined(DIAL_HANDOVER_UX) && DIAL_HANDOVER_UX
 d["audio_ok"]=buzzerAvailable;d["ambient_enabled"]=AMBIENT_ENABLED;
#endif
 char out[384];size_t n=serializeJson(d,out,sizeof(out));
 return !d.overflowed() && n<sizeof(out) && mqtt.publish(TOPIC_SYNC,out,false);
}
bool sendState(const State& s){
 StaticJsonDocument<512> d;
 d["value"]=s.value; d["seq"]=s.seq; d["status"]="applied"; d["source"]="light";
 d["request_source"]=s.requestSource; d["duty"]=dutyFor(s.value);
 d["level"]=nearestLevel(s.value); d["matrix_ok"]=s.matrixOK;
#if defined(DIAL_HANDOVER_UX) && DIAL_HANDOVER_UX
 d["audio_ok"]=buzzerAvailable;d["ambient_enabled"]=AMBIENT_ENABLED;
#endif
 d["boot"]=bootId; d["revision"]=s.revision;
 char out[384]; size_t n=serializeJson(d,out,sizeof(out));
 if(d.overflowed() || n>=sizeof(out) || !mqtt.publish(TOPIC_STATE,out,true))return false;
 return true;
}
void networkTask(void*){
 if(!WIFI_SSID[0]){ Serial.println("Wi-Fi disabled: Serial test mode"); vTaskDelete(nullptr); return; }
 WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
 mqtt.setServer(MQTT_HOST,MQTT_PORT); mqtt.setCallback(onMessage);
 if(!mqtt.setBufferSize(512)){Serial.println("FATAL MQTT buffer allocation failed");vTaskDelete(nullptr);return;}
 mqtt.setSocketTimeout(2); mqtt.setKeepAlive(15);
 char id[32]; snprintf(id,sizeof(id),"kepler-light-%llx",(unsigned long long)ESP.getEfuseMac());
 uint32_t lastWifi=millis(),lastMqtt=millis()-5000UL;
 bool resync=true; uint32_t sentRevision=0;
 for(;;){
  uint32_t now=millis();
  if(WiFi.status()!=WL_CONNECTED){
   acceptingRemote.store(false);

   if(wifi.connected()) wifi.stop(); resync=true;
   if(now-lastWifi>=10000UL){lastWifi=now; WiFi.reconnect();}
  } else {
   if(!mqtt.connected())acceptingRemote.store(false);
   if(!mqtt.connected() && now-lastMqtt>=5000UL){
    lastMqtt=now;
    bool ok=MQTT_USER[0] ? mqtt.connect(id,MQTT_USER,MQTT_PASSWORD,TOPIC_AVAIL,1,true,"offline")
                        : mqtt.connect(id,TOPIC_AVAIL,1,true,"offline");
    if(ok){
     acceptingRemote.store(false);connectionEpoch.fetch_add(1);
     snprintf(bootId,sizeof(bootId),"%08lx",(unsigned long)esp_random());
     if(!mqtt.subscribe(TOPIC_SET,1) || !mqtt.subscribe(TOPIC_QUERY,1) || !mqtt.subscribe(TOPIC_FEEDBACK,1)){wifi.stop();}
     else { resync=true; Serial.println("MQTT connected"); }
    } else Serial.printf("MQTT connect failed: %d\n",mqtt.state());
   }
   if(mqtt.connected()){
    if(resync){

     Event stale; while(xQueueReceive(events,&stale,0)==pdTRUE){}
     State latest;
     if(xQueuePeek(snapshot,&latest,0)==pdTRUE && sendState(latest) && mqtt.publish(TOPIC_AVAIL,"online",true)){resync=false;sentRevision=latest.revision;acceptingRemote.store(true);}
     else wifi.stop();
    }
    if(mqtt.connected() && !resync){
     if(!mqtt.loop()){acceptingRemote.store(false);resync=true;wifi.stop();vTaskDelay(pdMS_TO_TICKS(20));continue;}
     if(callbackError.pending){publishError(callbackError.reason,callbackError.source,callbackError.seq);callbackError.pending=false;}
     Ambient a;
     if(AMBIENT_ENABLED && xQueueReceive(ambientQueue,&a,0)==pdTRUE){
      const uint32_t age=millis()-a.uptime;
      if(age<=1000u){
       StaticJsonDocument<192> d; d["raw"]=a.raw; d["uptime_ms"]=a.uptime;d["boot"]=bootId;d["age_ms"]=age;
       char buf[192]; size_t n=serializeJson(d,buf,sizeof(buf));
       if(!d.overflowed()&&n<sizeof(buf))mqtt.publish(TOPIC_AMBIENT,buf,false);
      }
     }
     Event e;
     for(int i=0;i<8 && mqtt.connected() && xQueueReceive(events,&e,0)==pdTRUE;i++){
      if(e.epoch!=connectionEpoch.load())continue;
      if(e.sync){if(!sendSync(e)){acceptingRemote.store(false);wifi.stop();resync=true;break;}}
      else if(e.error) publishError(e.reason,e.source,e.seq);
      else if((int32_t)(e.state.revision-sentRevision)>0){
       if(!sendState(e.state)){acceptingRemote.store(false);wifi.stop();resync=true;break;}
       sentRevision=e.state.revision;
      }
     }

     if(mqtt.connected() && uxQueueMessagesWaiting(events)==0){
      State latest; if(xQueuePeek(snapshot,&latest,0)==pdTRUE && (int32_t)(latest.revision-sentRevision)>0){
       if(sendState(latest))sentRevision=latest.revision; else {acceptingRemote.store(false);wifi.stop();resync=true;}
      }
     }
    }
   }
  }
  vTaskDelay(pdMS_TO_TICKS(20));
 }
}


SerialFrame<48> serialFrame;
void handleSerial(char* s){
#if DIAL_ROTARY_ONLY
 if(!strcmp(s,"?")){Serial.printf("CURRENT %d%%\n",current.value);return;}
 Serial.println("ROTARY_ONLY");return;
#endif
 if(!strcmp(s,"+")){stepLocal(1);return;}
 if(!strcmp(s,"-")){stepLocal(-1);return;}
 if(!strcmp(s,"?")){confirmSound();Serial.printf("CURRENT %d%%\n",current.value);return;}
 if(!strcmp(s,"exact")){exactSound();Serial.printf("CURRENT %d%% (Morse digits)\n",current.value);return;}
 if(!strcmp(s,"audio on")){changeAudio=true;Serial.println("Change cues enabled");return;}
 if(!strcmp(s,"audio off")){changeAudio=false;silence();soundCount=0;Serial.println("Change cues disabled; endpoint and explicit readback remain enabled");return;}
 if(!strcmp(s,"scale")){scaleSound();return;}
 if(!strcmp(s,"touch")){Serial.printf("TOUCH left raw=%u enabled=%d\n",(unsigned)touchRead(27),TOUCH_CONFIRM_ENABLED);return;}
 if(!strcmp(s,"adc")){if(AMBIENT_ENABLED)Serial.printf("ADC36 raw=%d\n",analogRead(36));else Serial.println("ADC disabled: enable only with CdS connected");return;}
 if(mxHandle(s))return;
 if(!strcmp(s,"matrix")){if(current.matrixOK){matrix.clear();for(int x=0;x<9;x++)for(int y=0;y<8;y++)pixel(x,y,35);frameValid=false;matrixTestActive=true;matrixTestAt=millis();Serial.println("Matrix 9x8 test (1 second)");}else Serial.println("Matrix missing");return;}
 if(!*s){return;}
 for(char* p=s;*p;p++) if(!isdigit((unsigned char)*p)){Serial.println("INVALID INPUT");return;}
 char* end; long n=strtol(s,&end,10);
 if(*end || n<0 || n>100){Serial.println("INVALID RANGE");return;}
 localSet((int)n);
}
void serviceSerial(){
 for(int budget=0;budget<64 && Serial.available();budget++){
  auto result=serialFrame.feed((char)Serial.read());
  if(result==SerialFrame<48>::Rejected)Serial.println("INVALID INPUT FRAME");
  else if(result==SerialFrame<48>::Complete)handleSerial(serialFrame.line);
 }
}
void setup(){
 Serial.begin(115200);
 snprintf(bootId,sizeof(bootId),"%08lx",(unsigned long)esp_random());
 pinMode(BUZZER_EN,OUTPUT);digitalWrite(BUZZER_EN,LOW);
 for(int i=0;i<3;i++){pinMode(LED_PIN[i],OUTPUT);digitalWrite(LED_PIN[i],LOW);}
 for(int i=0;i<3;i++){
  if(ledcSetup(LED_CH[i],500,8)==0){Serial.println("FATAL RGB PWM initialization failed");while(true)delay(1000);}
  ledcAttachPin(LED_PIN[i],LED_CH[i]);ledcWrite(LED_CH[i],0);
 }
 buzzerAvailable=ledcSetup(BUZZ_CH,2000,8)>0;
 if(buzzerAvailable)ledcAttachPin(BUZZER,BUZZ_CH);else Serial.println("WARN buzzer PWM initialization failed; LED remains available");
 silence();
 wireReady=Wire.begin(SDA_PIN,SCL_PIN);
 if(wireReady){Wire.setTimeOut(50);if(matrixResponds())matrixInitialized=matrix.begin(MATRIX_ADDR);}
 current.matrixOK=matrixInitialized;
 if(current.matrixOK)matrix.setRotation(0);
 if(AMBIENT_ENABLED){pinMode(36,INPUT);analogReadResolution(12);}
 if(!current.matrixOK)Serial.println("WARN matrix missing at 0x74");
 commands=xQueueCreate(24,sizeof(Command));events=xQueueCreate(32,sizeof(Event));snapshot=xQueueCreate(1,sizeof(State));ambientQueue=xQueueCreate(1,sizeof(Ambient));
 if(!commands||!events||!snapshot||!ambientQueue){Serial.println("FATAL queue allocation failed");while(true)delay(1000);}
 networkEnabled=WIFI_SSID[0]!=0;
 applyOutput(current.value);emitState();
 if(networkEnabled){
  if(xTaskCreatePinnedToCore(networkTask,"mqtt",8192,nullptr,1,nullptr,0)!=pdPASS){networkEnabled=false;Serial.println("WARN network task failed");}
 }else Serial.println("Wi-Fi disabled: Serial test mode");
#if defined(DIAL_HANDOVER_UX) && DIAL_HANDOVER_UX
 Serial.println("ROTARY ONLY / ? read-only status");
#else
 Serial.println("READY: 0..100 | + | - | ? | exact | audio on/off | scale | matrix | adc | touch (newline)");
#endif
}
void loop(){
 mxRefresh();

 serviceSerial();

 if(!DIAL_ROTARY_ONLY && TOUCH_CONFIRM_ENABLED && touchConfirm.update(touchRead(27)<TOUCH_CONFIRM_THRESHOLD,millis())){exactSound();Serial.println("TOUCH EXACT READBACK");}
 Command c; for(int i=0;i<8 && xQueueReceive(commands,&c,0)==pdTRUE;i++)processRemote(c);
#if DIAL_ROTARY_ONLY && DIAL_SONIC_UX
 if(!acceptingRemote.load()||!rotaryLease.fresh(millis()))sonicStopMusic();
#endif
 serviceSound();
 if(matrixTestActive && millis()-matrixTestAt>=1000){matrixTestActive=false;matrixDirty=true;}
 if(matrixDirty&&!matrixTestActive&&matrixInitialized&&millis()-lastMatrixDraw>=150){
  bool was=current.matrixOK;lastMatrixDraw=millis();matrixDirty=false;renderMatrix(current.value);
  if(was!=current.matrixOK)emitState();
 }
 if(millis()-lastMatrixCheck>=2000){
  lastMatrixCheck=millis();bool was=current.matrixOK;
  if(!wireReady){wireReady=Wire.begin(SDA_PIN,SCL_PIN);if(wireReady)Wire.setTimeOut(50);}
  bool responds=matrixResponds();
  if(!responds){matrixInitialized=false;current.matrixOK=false;frameValid=false;}
  else if(!matrixInitialized || !was){
   matrixInitialized=matrix.begin(MATRIX_ADDR);current.matrixOK=matrixInitialized;
   if(matrixInitialized){matrix.setRotation(0);frameValid=false;matrixDirty=true;}
  }else if(!current.matrixOK){current.matrixOK=true;matrixDirty=true;}
  if(current.matrixOK!=was)emitState();
 }
 if(AMBIENT_ENABLED && millis()-lastAdc>=1000){lastAdc=millis();uint32_t sum=0;for(int i=0;i<8;i++)sum+=analogRead(36);Ambient a={(uint16_t)(sum/8),lastAdc};xQueueOverwrite(ambientQueue,&a);
        mxRaw = a.raw;
        mxRawAt = lastAdc;
        mxRawSeen = true;

        if(mxMode==MatrixExt::Mode::Ambient)
            matrixDirty=true;
}
 delay(2);
}
