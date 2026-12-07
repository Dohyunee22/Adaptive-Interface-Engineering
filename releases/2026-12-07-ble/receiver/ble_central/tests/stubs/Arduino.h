#pragma once
#define ledcWriteTone prepMockLedcWriteTone
#define ledcWrite prepMockLedcWrite
#define ledcRead prepMockLedcRead
#define pinMode prepMockPinMode
#include "../../../exact_output/tests/stubs/Arduino.h"
#undef pinMode
#undef ledcRead
#undef ledcWrite
#undef ledcWriteTone
inline bool failTone=false;
inline unsigned pitchSets=0,ungatedPitchSets=0;
inline void ledcWrite(unsigned ch,unsigned duty){
  if(ch!=4){prepMockLedcWrite(ch,duty);return;}
  assert(duty<=1023);dutyReg[4]=duty;
}
inline unsigned ledcWriteTone(unsigned ch,unsigned hz){
  assert(ch==4);if(hz){++pitchSets;if(pinValue[2])++ungatedPitchSets;if(failTone)return 0;}
  dutyReg[4]=hz?511:0;return prepMockLedcWriteTone(ch,hz);
}
inline bool badRgbRead=false;
inline unsigned ledcRead(unsigned i){return prepMockLedcRead(i)^unsigned(badRgbRead&&i==2);}
inline void pinMode(unsigned pin,int mode){if(mode==0){assert(pin==36);return;}prepMockPinMode(pin,mode);}
#include "freertos/FreeRTOS.h"
#define INPUT 0
inline unsigned mockADC=943;
inline unsigned analogRead(unsigned pin){assert(pin==36);return mockADC;}
inline void analogReadResolution(unsigned bits){assert(bits==12);}
