#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "HapticEngine.h"
#include "RoundLCD.h"
#include "AccessibleRuntime.hpp"
#include "BleRadio.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "ESP32-S3 required"
#endif
constexpr int PIN_A=4,PIN_B=5,PIN_C=6,PIN_EN=7,PIN_SDA=8,PIN_SCL=9;
constexpr int BTN_PREV=15,BTN_NEXT=16,BTN_ACTION=17;
hk::SerialOutput serialOutput;
hk::Params params=hk::defaults(2);
context_haptic::Status contextStatus;
int mode=2,raw=0,previousRaw=0;
float angle=0,center=0,velocity=0,gain=1,limit=.9f;
bool valid=false,anchored=false,monitor=false;
constexpr bool driveOn=false;
uint32_t lastRead=0,lastFrame=0;
char inputLine[100];size_t inputSize=0;bool overflow=false;
void motorOff(){digitalWrite(PIN_EN,LOW);digitalWrite(PIN_A,LOW);digitalWrite(PIN_B,LOW);digitalWrite(PIN_C,LOW);}
void reply(const char*s){serialOutput.enqueue(s);}
bool readReg(uint8_t reg,uint8_t* data,uint8_t n){
 Wire.beginTransmission(0x36);Wire.write(reg);
 bool ok=Wire.endTransmission(false)==0&&Wire.requestFrom((uint8_t)0x36,(size_t)n)==(size_t)n;
 if(ok)for(int i=0;i<n;++i){int b=Wire.read();if(b<0){ok=false;break;}data[i]=uint8_t(b);}
 app_runtime::encoderBus.record(reg,ok);return ok;
}
void sampleAngle(uint32_t now){
 if(now-lastRead<20)return;
 float dt=(now-lastRead)*.001f;lastRead=now;
 uint8_t status=0,bytes[2]{};
 valid=readReg(0x0B,&status,1)&&readReg(0x0C,bytes,2)&&(status&0x38)==0x20;
 if(valid){raw=((int(bytes[0])&15)<<8)|bytes[1];
  if(anchored){int delta=raw-previousRaw;if(delta>2048)delta-=4096;if(delta< -2048)delta+=4096;float step=delta*hk::kTau/4096.f;angle+=step;velocity=step/dt;}
  else{anchored=true;velocity=0;}
  previousRaw=raw;
 }else{anchored=false;velocity=0;}
 app_runtime::publishAngle(now,raw,valid,true,app_runtime::encoderBus.diagnosis(valid,status));
}
void command(const char*s){
 if(app_runtime::command(s,millis()))return;
 if(!strcmp(s,"HELLO")){reply("HK TEAM_SHARE LCD BLE MOTOR_DISABLED WHITEUI-V2");return;}
 if(!strcmp(s,"PING"))return;
 if(!strcmp(s,"STOP")||!strcmp(s,"X")||!strcmp(s,"RESET")){motorOff();reply("OK STOP MOTOR_DISABLED");return;}
 if(!strcmp(s,"START")||!strcmp(s,"ARM")||!strcmp(s,"CAL")||!strcmp(s,"TUNE")||!strcmp(s,"PRECISION")||!strcmp(s,"COGSCAN")||!strcmp(s,"RECAL")||!strcmp(s,"FIRE")){reply("ERR TEAM_SHARE_MOTOR_DISABLED");return;}
 if(!strcmp(s,"CENTER")){center=angle;reply("OK CENTER");return;}
 if(!strcmp(s,"CTX ON")||!strcmp(s,"CTX OFF")){contextStatus.automatic=!strcmp(s,"CTX ON");reply(contextStatus.automatic?"OK CTX ON":"OK CTX OFF");return;}
 if(!strcmp(s,"CTX STATUS")){char b[160];context_haptic::publishStatus(contextStatus);context_haptic::formatStatus(b,sizeof b);reply(b);return;}
 if(!strcmp(s,"BLE STATUS")){char b[80];snprintf(b,sizeof b,"BLE,%s",bleradio::status());reply(b);return;}
 if(!strcmp(s,"LCD 0")||!strcmp(s,"LCD 1")){roundlcd::setOn(s[4]=='1');reply(s[4]=='1'?"OK LCD ON":"OK LCD OFF");return;}
 if(!strcmp(s,"LCD")){char b[64];snprintf(b,sizeof b,"LCD status=%d",roundlcd::status());reply(b);return;}
 if(!strcmp(s,"MONITOR 1")||!strcmp(s,"MONITOR 0")){monitor=s[8]=='1';reply("OK MONITOR");return;}
 if(!strcmp(s,"STATUS")){reply("IDLE EN=0 cap=0.000V Uq=0.000V gain=0% pp=0 dir=0 TEAM_SHARE");return;}
 if(!strcmp(s,"HELP")){reply("APP commands | MODE 1..16 | GAIN | VOLT | CENTER | STATUS | STOP | LCD | BLE STATUS");return;}
 int m;float g;char extra;
 if(!strcmp(s,"NEXT")||!strcmp(s,"PREV")){mode=1+(mode-1+(!strcmp(s,"NEXT")?1:15))%16;params=hk::defaults(mode);center=angle;reply("OK MODE");return;}
 if(sscanf(s,"MODE %d %c",&m,&extra)==1||sscanf(s,"%d %c",&m,&extra)==1){if(m<1||m>16){reply("ERR MODE_RANGE");return;}mode=m;params=hk::defaults(m);center=angle;reply("OK MODE");return;}
 hk::Params p;
 if(sscanf(s,"PARAM %d %d %d %d %d %c",&p.steps,&p.half,&p.style,&p.dir,&p.cue,&extra)==5){if(!hk::validParams(mode,p)){reply("ERR PARAM_RANGE");return;}params=p;center=angle;reply("OK PARAM");return;}
 if(sscanf(s,"GAIN %f %c",&g,&extra)==1&&std::isfinite(g)&&g>=0&&g<=100){gain=g*.01f;reply("OK GAIN REFERENCE_ONLY");return;}
 if(sscanf(s,"VOLT %f %c",&g,&extra)==1&&std::isfinite(g)&&g>=.3f&&g<=1.8f){limit=g;reply("OK VOLT REFERENCE_ONLY");return;}
 reply("ERR TEAM_SHARE_UNAVAILABLE_OR_UNKNOWN_CMD");
}
void serialRx(){for(int i=0;i<160&&Serial.available();++i){char c=Serial.read();if(c=='\r')continue;if(c=='\n'){if(!overflow&&inputSize){inputLine[inputSize]=0;command(inputLine);}inputSize=0;overflow=false;}else if(!overflow){if(inputSize<sizeof(inputLine)-1)inputLine[inputSize++]=c;else overflow=true;}}}
void buttons(uint32_t now){static const int pin[]={BTN_PREV,BTN_NEXT,BTN_ACTION};static bool last[3]{},stable[3]{};static uint32_t changed[3]{};for(int i=0;i<3;++i){bool p=digitalRead(pin[i])==LOW;if(p!=last[i]){last[i]=p;changed[i]=now;}if(p!=stable[i]&&now-changed[i]>=30){stable[i]=p;if(!p)app_runtime::sendCommand(i==0?app_runtime::Kind::Previous:i==1?app_runtime::Kind::Next:app_runtime::Kind::Select,now);}}}
void setup(){
 pinMode(PIN_EN,OUTPUT);digitalWrite(PIN_EN,LOW);
 pinMode(PIN_A,OUTPUT);pinMode(PIN_B,OUTPUT);pinMode(PIN_C,OUTPUT);motorOff();
 pinMode(BTN_PREV,INPUT_PULLUP);pinMode(BTN_NEXT,INPUT_PULLUP);pinMode(BTN_ACTION,INPUT_PULLUP);
 Serial.begin(115200);Wire.begin(PIN_SDA,PIN_SCL);Wire.setClock(100000);Wire.setTimeOut(3);
 app_runtime::begin(serialOutput,millis(),nullptr);roundlcd::begin();bleradio::begin();
 reply("HK TEAM_SHARE MOTOR_DISABLED");
}
void loop(){
 motorOff();uint32_t now=millis();serialRx();sampleAngle(now);buttons(now);
#if !defined(ARDUINO_ARCH_ESP32)
 app_runtime::work(now);
#endif
 app_runtime::Save request{};static uint32_t saved=0;if(app_runtime::nextSave(saved,request)){saved=request.revision;app_runtime::saved(saved,false);}
 if(now-lastFrame>=100){lastFrame=now;
  roundlcd::Frame f;f.p=params;f.mode=mode;f.angle=angle-center;f.vel=velocity;f.valid=valid;f.cap=0;f.gain=gain*100;f.app=app_runtime::displayView();std::strncpy(f.reason,"TEAM SHARE - DRIVE OFF",sizeof f.reason-1);roundlcd::publish(f);
  char b[192];int n=snprintf(b,sizeof b,"T,IDLE,%d,%.2f,%.2f,0.000,%d,%d,0,0,50,0,0,0,%.0f,%d,%d,%d,%d,%d,0,0,0,0,0,0,0,0",mode,(angle-center)*180/hk::kPi,velocity,raw,int(valid),100*gain,params.steps,params.half,params.style,params.dir,params.cue);
  if(n>0&&size_t(n)<sizeof b)serialOutput.setLive(b,size_t(n));
  contextStatus.engaged=false;contextStatus.volts=0;contextStatus.output={};context_haptic::publishStatus(contextStatus);
 }
 serialOutput.pump(Serial);
}
