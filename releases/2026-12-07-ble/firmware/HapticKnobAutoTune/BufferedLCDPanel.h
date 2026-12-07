#pragma once
#include "AccessiblePanel.h"
#include <cstring>

// Display-only compositor. No sensor, communication or actuator changes.
// Two 240x16 RGB565 strips: 15,360 bytes. Adjacent dirty tiles share one transfer.
namespace buffered_lcd {
class Strip : public Adafruit_GFX {
  uint16_t* pixels_;
  int16_t top_;
public:
  Strip(uint16_t* pixels, int16_t top):Adafruit_GFX(240,240),pixels_(pixels),top_(top){}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override {
    if(x>=0 && x<240 && y>=top_ && y<top_+16) pixels_[(y-top_)*240+x]=c;
  }
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c) override {
    int x0=x<0?0:x, x1=int(x)+w<240?int(x)+w:240;
    int y0=y<top_?top_:y, y1=int(y)+h<top_+16?int(y)+h:top_+16;
    if(x1<=x0||y1<=y0)return;
    for(int yy=y0;yy<y1;++yy)for(int xx=x0;xx<x1;++xx) pixels_[(yy-top_)*240+xx]=c;
  }
  void fillScreen(uint16_t c) override {fillRect(0,0,240,240,c);}
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c) override {fillRect(x,y,w,1,c);}
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c) override {fillRect(x,y,1,h,c);}
};
inline bool equalNormal(const accessible_ui::Snapshot& a,const accessible_ui::Snapshot& b){
  if(a.gameVisible!=b.gameVisible)return false;
  if(a.gameVisible)return a.dark==b.dark&&a.contrast==b.contrast&&a.gamePhase==b.gamePhase&&a.gameReason==b.gameReason&&a.gameNext==b.gameNext&&a.gameStatus==b.gameStatus&&a.gameLines==b.gameLines&&a.gameScore==b.gameScore&&std::memcmp(a.game,b.game,sizeof(a.game))==0;
  return a.dark==b.dark&&a.contrast==b.contrast&&a.blank==b.blank&&a.sensorHealthy==b.sensorHealthy&&
    a.large==b.large&&a.ring==b.ring&&a.gauge==b.gauge&&a.glyph==b.glyph&&a.tone==b.tone&&
    a.ringTone==b.ringTone&&a.footerTone==b.footerTone&&a.bars==b.bars&&a.graph==b.graph&&
    a.graphCount==b.graphCount&&std::memcmp(a.samples,b.samples,sizeof(a.samples))==0&&
    std::strcmp(a.heading,b.heading)==0&&std::strcmp(a.value,b.value)==0&&
    std::strcmp(a.subtitle,b.subtitle)==0&&std::strcmp(a.detail,b.detail)==0&&std::strcmp(a.footer,b.footer)==0;
}
class Panel {
  uint16_t next_[240*16]{},prev_[240*16]{};
  accessible_ui::Snapshot previous_{};
  bool valid_=false;
  static void render(uint16_t* dest,int y,const accessible_ui::Snapshot& s,bool boot){
    Strip strip(dest,y);
    WhiteUI::Renderer renderer;
    if(boot) renderer.boot(strip); else renderer.draw(strip,s);
  }
  template<class Display> void compose(Display& lcd,const accessible_ui::Snapshot& s,bool boot){
    if(!boot&&valid_&&equalNormal(s,previous_))return;
    for(int y=0;y<240;y+=16){
      render(next_,y,s,boot);
      if(valid_&&!boot)render(prev_,y,previous_,false);
      bool dirty[15]{};
      for(int t=0;t<15;++t){
        dirty[t]=!valid_||boot;
        for(int row=0;row<16&&!dirty[t];++row)
          dirty[t]=std::memcmp(next_+row*240+t*16,prev_+row*240+t*16,16*sizeof(uint16_t))!=0;
      }
      // All comparisons are complete: reuse prev_ as contiguous transfer scratch.
      for(int t=0;t<15;){
        if(!dirty[t]){++t;continue;}
        const int begin=t;
        while(t<15&&dirty[t])++t;
        const int x=begin*16,w=(t-begin)*16;
        if(w==240)lcd.drawRGBBitmap(0,y,next_,240,16);
        else {
          for(int row=0;row<16;++row)std::memcpy(prev_+row*w,next_+row*240+x,w*sizeof(uint16_t));
          lcd.drawRGBBitmap(x,y,prev_,w,16);
        }
      }
    }
    previous_=s;valid_=!boot;
  }
public:
  void invalidate(){valid_=false;}
  template<class Display> void boot(Display& lcd){invalidate();compose(lcd,accessible_ui::Snapshot{},true);}
  template<class Display> void show(Display& lcd,const accessible_ui::Snapshot& s){
    compose(lcd,s,false);
  }
};
}
