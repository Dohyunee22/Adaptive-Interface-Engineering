#pragma once
#include <assert.h>
#include <stdint.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <string>
#include <deque>
#include <vector>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
inline uint32_t simMs=0;
inline unsigned dutyReg[8]{},pinValue[64]{};
inline unsigned toneHz=0;
struct ToneChange {uint32_t at;unsigned hz;};
inline std::vector<ToneChange> tones;
inline uint32_t millis(){return simMs;}
inline void delay(unsigned n){simMs+=n;}
inline void pinMode(unsigned pin,int mode){assert(pin<64&&mode==OUTPUT);}
inline void digitalWrite(unsigned pin,unsigned v){pinValue[pin]=v;}
inline void ledcAttachPin(unsigned pin,unsigned ch){assert((ch<3&&pin==12+ch)||(ch==4&&pin==25));}
inline unsigned ledcSetup(unsigned ch,unsigned hz,unsigned bits){assert(bits==8&&((ch<3&&hz==500)||(ch==4&&hz==2000)));return hz;}
inline void ledcWrite(unsigned ch,unsigned duty){assert(ch<3&&duty<=255);dutyReg[ch]=duty==255?256:duty;}
inline unsigned ledcRead(unsigned ch){return dutyReg[ch];}
inline unsigned ledcWriteTone(unsigned ch,unsigned hz){assert(ch==4);toneHz=hz;tones.push_back({simMs,hz});return hz;}
struct UART {
  std::string out;std::deque<char> in;
  void begin(int hz){assert(hz==115200);}
  int available(){return int(in.size());}
  int read(){char c=in.front();in.pop_front();return c;}
  void println(const char* s){out+=s;out+='\n';}
  void printf(const char* f,...){char str[256];va_list a;va_start(a,f);vsnprintf(str,sizeof(str),f,a);va_end(a);out+=str;}
  void input(const std::string& s){for(char c:s)in.push_back(c);}
};
inline UART Serial;
