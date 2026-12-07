#include "ArcadePanel.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <iostream>

struct Display {
  std::array<uint16_t,240*240> screen{};
  int writes=0;
  void drawRGBBitmap(int x,int y,uint16_t* tile,int w,int h){
    assert(x>=0 && y>=0 && x+w<=240 && y+h<=240 && w==16 && h==16);
    for(int row=0;row<h;++row)std::copy(tile+row*w,tile+(row+1)*w,screen.begin()+(y+row)*240+x);
    ++writes;
  }
};
template<class T> void take(T& field){uint32_t n;std::cin>>n;assert(std::cin.good());field=static_cast<T>(n);}
int main(){
  Display lcd;arcade_panel::Panel panel;std::array<uint16_t,240*240> reference{};
  int total=0,frames=0,maxUpdate=0,firstUpdate=0;
  std::cin>>total;
  for(int i=0;i<total;++i){
    accessible_ui::Snapshot f{};f.gameVisible=true;
    take(f.gamePhase);take(f.gameReason);take(f.gameStatus);take(f.gameNext);take(f.gameLines);take(f.gameScore);
    take(f.arcadePaused);take(f.charge);take(f.combo);take(f.shipColumn);take(f.pulseColumn);take(f.pulseRow);take(f.pulseLife);
    for(auto& row:f.game)for(auto& v:row)take(v);
    for(auto& v:f.ghost)take(v);
    for(auto& v:f.activePiece)take(v);
    lcd.writes=0;panel.show(lcd,f);
    if(i==0)assert(lcd.writes==225);
    if(i==1)firstUpdate=lcd.writes;
    if(i>0)maxUpdate=std::max(maxUpdate,lcd.writes);
    arcade_pixels::Surface whole{reference.data(),0,0,240,240};
    arcade_pixels::draw(whole,arcade_panel::capture(f));
    if(reference!=lcd.screen){std::fprintf(stderr,"Native dirty tile mismatch in frame %d\n",i);return 2;}
    lcd.writes=0;panel.show(lcd,f);assert(lcd.writes==0);
    std::fwrite(lcd.screen.data(),sizeof(uint16_t),lcd.screen.size(),stdout);++frames;
  }
  assert(firstUpdate<=8&&firstUpdate>0);
  std::fprintf(stderr,"Native: %d complete RGB565 frames, unchanged=0, first local update=%d/225 tiles, max per scripted transition=%d/225\n",frames,firstUpdate,maxUpdate);
}
