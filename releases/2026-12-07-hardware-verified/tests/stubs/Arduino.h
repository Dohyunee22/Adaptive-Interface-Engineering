#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <deque>
#include <algorithm>
#include <cassert>
#define CONFIG_IDF_TARGET_ESP32S3 1
#define ARDUINO_USB_CDC_ON_BOOT 1
#define PI 3.1415926535897932384626433832795
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
inline uint32_t testMicros=0;
inline int pins[64]={};
inline uint32_t micros(){return testMicros;}
inline void delay(unsigned long){}
inline uint32_t millis(){return testMicros/1000;}
inline void pinMode(int p,int m){if(m==INPUT_PULLUP)pins[p]=HIGH;}
inline void digitalWrite(int p,int v){if(p>=0)pins[p]=v;}
inline int digitalRead(int p){return pins[p];}
struct FakeSerial{
 std::deque<char> in;std::string out;
 int writeWindow=4096,writeCeiling=4096;
 size_t maxWriteRequest=0,writeCalls=0;
 void begin(int){} void setTxTimeoutMs(int){} void setTxBufferSize(int){}
 int available(){return (int)in.size();} int availableForWrite(){return writeWindow;}
 int read(){if(in.empty())return -1;char c=in.front();in.pop_front();return c;}
 size_t write(uint8_t b){return write(&b,1);}
 size_t write(const uint8_t*b,size_t n){
  assert(writeWindow>0 && n<=size_t(writeWindow));
  ++writeCalls;maxWriteRequest=std::max(maxWriteRequest,n);
  size_t accepted=std::min(n,size_t(writeCeiling));out.append((const char*)b,accepted);return accepted;
 }
 void input(const std::string&s){for(char c:s)in.push_back(c);}
};inline FakeSerial Serial;
