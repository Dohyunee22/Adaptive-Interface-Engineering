#pragma once
#include "Wire.h"
inline uint8_t physicalPixels[72]{};
struct Adafruit_IS31FL3731 {
  bool begin(unsigned addr){assert(addr==0x74);return matrixConnected;}
  void setRotation(unsigned rotation){assert(rotation==0);}
  void clear(){memset(physicalPixels,0,sizeof(physicalPixels));}
  void drawPixel(int x,int y,int value){
    assert(x>=0&&x<9&&y>=0&&y<8&&value>=0&&value<=60);
    physicalPixels[y*9+x]=uint8_t(value);
  }
};
