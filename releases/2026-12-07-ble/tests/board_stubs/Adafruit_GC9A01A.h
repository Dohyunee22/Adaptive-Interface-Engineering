#pragma once
#include "Arduino.h"
#include "Adafruit_GFX.h"
static uint16_t screen[240*240];
static int tileWrites = 0, transferWrites=0;
static int rectangleWrites=0, bitmapWrites=0;

struct Adafruit_GC9A01A : Adafruit_GFX {
  Adafruit_GC9A01A(int8_t cs, int8_t dc, int8_t rst=-1):Adafruit_GFX(240,240){assert(cs==10&&dc==13&&rst==14);}
  void begin(uint32_t hz){assert(hz==10000000u||hz==20000000u);} void setRotation(uint8_t r) override {assert(r==0);}
  void sendCommand(uint8_t) {}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override {
    if(x>=0 && x<240 && y>=0 && y<240)screen[y*240+x]=c;
  }
  void fillScreen(uint16_t c) override {for(auto &p:screen)p=c;labels.clear();}
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t color) override {
    ++rectangleWrites;
    for(int row=0;row<h;++row)for(int col=0;col<w;++col)
      if(x+col>=0 && x+col<240 && y+row>=0 && y+row<240)screen[(y+row)*240+x+col]=color;
  }
  void drawBitmap(int16_t x,int16_t y,const uint8_t* data,int16_t w,int16_t h,uint16_t color){
    ++bitmapWrites;
    for(int row=0;row<h;++row)for(int col=0;col<w;++col)
      if(data[row*((w+7)/8)+col/8]&(0x80>>(col%8)))screen[(y+row)*240+x+col]=color;
  }
  void drawRGBBitmap(int16_t x,int16_t y,uint16_t *p,int16_t w,int16_t h){
    assert(w>0 && w%16==0 && h==16 && x%16==0 && y%16==0 && x>=0 && x+w<=240 && y>=0 && y+h<=240);
    ++transferWrites; tileWrites+=w/16; for(int dy=0;dy<h;++dy)std::memcpy(screen+(dy+y)*240+x,p+dy*w,w*2);
  }
};
