#pragma once
#include "Arduino.h"
inline bool matrixConnected=true;
struct I2C {
  bool begin(int sda,int scl){assert(sda==21&&scl==22);return true;}
  void setTimeOut(unsigned ms){assert(ms==50);}
  void beginTransmission(unsigned addr){assert(addr==0x74);}
  int endTransmission(){return matrixConnected?0:1;}
};
inline I2C Wire;
