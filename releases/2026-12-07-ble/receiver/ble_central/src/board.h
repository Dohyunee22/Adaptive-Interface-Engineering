#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_IS31FL3731.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <atomic>
#include "settings.h"
#include "../../Receiver_v5/include/config.h"
#include "../../Receiver_v5/include/logic.h"
#include "../../exact_output/src/protocol.h"

#include "MusicScores.h"
class KeplerBoard {
  static constexpr unsigned SoundChannel=4;
  static constexpr uint8_t MatrixAddress=0x74;
  struct Plan {uint32_t generation=0;unsigned count=0;exact::Note notes[exact::Capacity]{};};
  QueueHandle_t sounds=nullptr;
  SemaphoreHandle_t displayLock=nullptr;
  Adafruit_IS31FL3731 matrix;
  bool wireReady=false,rgbReady=false;
  std::atomic<bool> soundReady{false},matrixReady{false};
  portMUX_TYPE leaseLock=portMUX_INITIALIZER_UNLOCKED;
  bool owned=false;
  uint32_t seen=0,generation=0,audioGeneration=0;
  std::atomic<int> setting{0}, columnShift{0};
  struct Music {int track=-1,volume=0;bool paused=false;uint32_t position=0,at=0;} musicState;
  bool musicAudio=false;int musicHz=-1,musicLevel=-1;
  Plan active{};
  unsigned index=0;
  uint32_t started=0;

  bool responds(){
    if(!wireReady)return false;
    Wire.beginTransmission(MatrixAddress);return Wire.endTransmission()==0;
  }
  void silence(){digitalWrite(2,LOW);if(soundReady)ledcWriteTone(SoundChannel,0);}
  void soundFailure(){digitalWrite(2,LOW);ledcWrite(SoundChannel,0);soundReady=false;}
  void tone(unsigned hz){
    if(!hz||!soundReady){silence();return;}
    if(!ledcWriteTone(SoundChannel,hz)){soundFailure();return;}
    digitalWrite(2,HIGH);
  }
  void volumeTone(int hz,int level){
    if(!hz||!level||!soundReady){silence();return;}
    if(hz!=musicHz){


      digitalWrite(2,LOW);
      if(!ledcWriteTone(SoundChannel,unsigned(hz))){soundFailure();return;}
    }
    const unsigned duty=unsigned(level*level*511+5000)/10000;
    ledcWrite(SoundChannel,duty?duty:1);digitalWrite(2,HIGH);
  }
  void blank(bool onlyWhenUnowned=false){
    if(displayLock&&xSemaphoreTake(displayLock,pdMS_TO_TICKS(90))==pdTRUE){
      portENTER_CRITICAL(&leaseLock);const bool clear=!onlyWhenUnowned||!owned;portEXIT_CRITICAL(&leaseLock);
      if(clear&&matrixReady&&responds())matrix.clear();
      xSemaphoreGive(displayLock);
    }
  }
 public:
  void begin(){
    if(KeplerCdS){pinMode(36,INPUT);analogReadResolution(12);}
    displayLock=xSemaphoreCreateMutex();
    sounds=xQueueCreate(1,sizeof(Plan));
    pinMode(2,OUTPUT);digitalWrite(2,LOW);
    rgbReady=true;
    const uint8_t pins[]={12,13,14};
    for(unsigned i=0;i<3;++i){
      pinMode(pins[i],OUTPUT);digitalWrite(pins[i],KeplerRgbActiveLow?HIGH:LOW);
      if(!ledcSetup(i,500,8)){rgbReady=false;continue;}
      ledcAttachPin(pins[i],i);ledcWrite(i,keplerDuty(0));
    }
    soundReady=sounds&&ledcSetup(SoundChannel,2000,8)>0;
    if(soundReady)ledcAttachPin(25,SoundChannel);
    tone(0);
    wireReady=Wire.begin(21,22);
    if(wireReady)Wire.setTimeOut(50);
    if(responds()&&matrix.begin(MatrixAddress)){matrix.setRotation(0);matrixReady=true;blank();}
  }
  int ambient()const{return KeplerCdS?int(analogRead(36)):-1;}
  bool soundAvailable()const{return soundReady;}
  bool matrixAvailable()const{return matrixReady;}
  int read()const{
    if(!rgbReady)return -1;
    const int level=setting.load();
    const unsigned duty=keplerDuty(level);
    for(unsigned i=0;i<3;++i){
      const auto actual=ledcRead(i);
      if(actual!=duty&&!(duty==255&&actual==256))return -1;
    }
    return level;
  }
  bool apply(int value){
    if(!rgbReady||value<0||value>100)return false;
    for(unsigned i=0;i<3;++i)ledcWrite(i,keplerDuty(value));
    setting=value;
    const uint32_t start=millis();
    while(read()<0&&uint32_t(millis()-start)<6)delay(1);
    return read()==value;
  }
  int matrixShift()const{return columnShift.load();}
  bool setMatrixShift(int shift){
    if(shift< -2||shift>2)return false;
    columnShift=shift;return true;
  }
  unsigned pwm(unsigned channel)const{return ledcRead(channel);}
  bool pixels(const uint8_t* frame){
    if(!displayLock||xSemaphoreTake(displayLock,pdMS_TO_TICKS(90))!=pdTRUE)return false;
    bool ok=responds();
    if(ok&&!matrixReady){ok=matrix.begin(MatrixAddress);if(ok)matrix.setRotation(0);}
    const int shift=columnShift.load();
    for(unsigned y=0;y<8&&ok;++y){
      ok=responds();
      if(ok)for(unsigned x=0;x<9;++x){
        matrix.drawPixel(keplerMatrixX(MATRIX_ROTATION==2?8-int(x):int(x),shift),
                         MATRIX_ROTATION==2?7-y:y,frame[9*y+x]);
      }
    }
    matrixReady=ok&&responds();
    xSemaphoreGive(displayLock);
    return matrixReady;
  }
  void play(const exact::Note* notes,unsigned count){
    if(!sounds||count>exact::Capacity)return;
    Plan next;next.count=count;
    portENTER_CRITICAL(&leaseLock);
    next.generation=generation;const bool accepted=owned&&musicState.track<0;
    portEXIT_CRITICAL(&leaseLock);
    if(!accepted)return;
    if(count)memcpy(next.notes,notes,sizeof(exact::Note)*count);
    xQueueOverwrite(sounds,&next);
  }
  void music(int track,bool paused,int volume,uint32_t position){
    portENTER_CRITICAL(&leaseLock);
    if(owned){
      if(track!=musicState.track)++generation;
      musicState.track=track;musicState.paused=paused;musicState.volume=volume;musicState.position=position;musicState.at=millis();
    }
    portEXIT_CRITICAL(&leaseLock);
  }
  void stop(){play(nullptr,0);}
  void touch(){
    portENTER_CRITICAL(&leaseLock);seen=millis();owned=true;portEXIT_CRITICAL(&leaseLock);
  }
  void release(){
    portENTER_CRITICAL(&leaseLock);
    const bool hadOwner=owned;if(owned){owned=false;++generation;musicState.track=-1;}
    portEXIT_CRITICAL(&leaseLock);
    if(hadOwner)blank(true);
  }

  void service(){
    portENTER_CRITICAL(&leaseLock);
    const bool expired=owned&&uint32_t(millis()-seen)>=exact::Lease;
    if(expired){owned=false;++generation;musicState.track=-1;}
    const bool live=owned;const Music music=musicState;
    const uint32_t epoch=generation;
    portEXIT_CRITICAL(&leaseLock);
    if(audioGeneration!=epoch){
      active.count=0;index=0;tone(0);musicAudio=false;musicHz=musicLevel=-1;audioGeneration=epoch;
    }
    if(expired)blank(true);
    if(!sounds)return;
    if(live&&music.track>=0&&soundReady){
      if(!musicAudio){active.count=0;index=0;musicAudio=true;}
      const int hz=music.paused||!music.volume?0:dial_score::frequency(music.track,music.position+uint32_t(millis()-music.at));
      if(hz!=musicHz||music.volume!=musicLevel){
        volumeTone(hz,music.volume);
        musicHz=hz;musicLevel=music.volume;
      }
      return;
    }
    if(musicAudio){tone(0);musicAudio=false;musicHz=musicLevel=-1;}
    Plan next;
    if(xQueueReceive(sounds,&next,0)==pdTRUE&&next.generation==epoch){
      active=next;index=0;started=millis();
      tone(live&&active.count?active.notes[0].hz:0);
    }
    if(!live||index>=active.count)return;
    const uint32_t now=millis();
    if(uint32_t(now-started)<active.notes[index].ms)return;
    do{started+=active.notes[index++].ms;}
    while(index<active.count&&uint32_t(now-started)>=active.notes[index].ms);
    tone(index<active.count?active.notes[index].hz:0);
  }
};
