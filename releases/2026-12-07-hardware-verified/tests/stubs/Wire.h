#pragma once
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <deque>
inline float simAngle=0;
inline bool simBusError=false;
inline uint8_t simStatus=0x20;
inline uint16_t simConf=0x20B3;
inline bool simIgnoreConfWrite=false;
struct FakeWire{
 uint8_t reg=0;std::deque<uint8_t> q;std::deque<uint8_t> tx;
 void begin(int,int){}void setClock(int){}void setTimeOut(int){}
 void beginTransmission(int){tx.clear();}void write(uint8_t r){tx.push_back(r);}
 int endTransmission(bool){if(simBusError)return 1;if(tx.empty())return 1;reg=tx[0];if(reg==7&&tx.size()==3&&!simIgnoreConfWrite)simConf=(uint16_t(tx[1])<<8)|tx[2];return 0;}
 size_t requestFrom(uint8_t,size_t n){q.clear();if(simBusError)return 0;
 if(reg==0x07&&n==2){q.push_back(simConf>>8);q.push_back(simConf&255);}
 else if(reg==0x0B&&n==1)q.push_back(simStatus);
 else if(reg==0x0C&&n==2){int raw=(int)std::round(simAngle*4096/(2*PI))%4096;if(raw<0)raw+=4096;q.push_back(raw>>8);q.push_back(raw&255);}
 return q.size();}
 int read(){if(q.empty())return -1;int x=q.front();q.pop_front();return x;}
};inline FakeWire Wire;
