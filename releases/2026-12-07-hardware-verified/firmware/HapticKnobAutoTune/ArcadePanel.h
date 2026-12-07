#pragma once
#include "AccessibleView.h"
#include "src/arcade/ArcadePixels.h"
#include <string.h>

namespace arcade_panel {
using namespace arcade_pixels;

inline Frame capture(const accessible_ui::Snapshot& s){
  Frame f{};
  memcpy(f.game,s.game,sizeof(f.game));
  memcpy(f.ghost,s.ghost,sizeof(f.ghost));
  memcpy(f.activePiece,s.activePiece,sizeof(f.activePiece));
  f.gamePhase=s.gamePhase;f.gameReason=s.gameReason;f.gameStatus=s.gameStatus;
  f.gameNext=s.gameNext;f.gameLines=s.gameLines;f.gameScore=s.gameScore;
  f.arcadePaused=s.arcadePaused;f.charge=s.charge;f.combo=s.combo;
  f.shipColumn=s.shipColumn;f.pulseColumn=s.pulseColumn;f.pulseRow=s.pulseRow;f.pulseLife=s.pulseLife;
  return f;
}

class Panel {
  bool drawn_=false;
  Frame before_{};
  uint16_t rows_[15]{},tile_[16*16]{};

  void mark(int x,int y,int width,int height){
    const int x0=high(0,x/16),x1=low(14,(x+width-1)/16);
    const int y0=high(0,y/16),y1=low(14,(y+height-1)/16);
    const uint16_t mask=uint16_t(((1u<<(x1-x0+1))-1u)<<x0);
    for(int i=y0;i<=y1;++i)rows_[i]|=mask;
  }
  void markBeam(const Frame& f){
    if(f.pulseLife&&f.pulseColumn<6&&f.pulseRow<12)
      mark(X+f.pulseColumn*arcade_pixels::CW,38,arcade_pixels::CW,Y+f.pulseRow*CH+CH-38+2);
  }
  void changes(const Frame& f){
    if(!drawn_){for(auto& row:rows_)row=0x7fff;return;}
    memset(rows_,0,sizeof(rows_));
    for(int y=0;y<12;++y)for(int x=0;x<6;++x){
      const uint8_t bit=uint8_t(1u<<x);
      if(f.game[y][x]!=before_.game[y][x]||((f.activePiece[y]^before_.activePiece[y])&bit)||
         ((f.ghost[y]^before_.ghost[y])&bit))mark(X+x*arcade_pixels::CW,Y+y*CH,arcade_pixels::CW,CH);
    }
    if(f.gameScore!=before_.gameScore)mark(92,10,56,10);
    if(f.gameLines!=before_.gameLines)mark(108,225,24,5);
    if(f.gameNext!=before_.gameNext)mark(182,86,25,24);
    if(meterSteps(f.charge)!=meterSteps(before_.charge))mark(42,93,7,30);
    if(f.combo!=before_.combo)mark(181,137,27,23);
    if(f.shipColumn!=before_.shipColumn){
      mark(X+low(5,int(before_.shipColumn))*arcade_pixels::CW,26,arcade_pixels::CW,14);
      mark(X+low(5,int(f.shipColumn))*arcade_pixels::CW,26,arcade_pixels::CW,14);
    }
    if(f.gameStatus!=before_.gameStatus)mark(31,145,30,5);
    if(f.arcadePaused!=before_.arcadePaused||f.gamePhase!=before_.gamePhase||f.gameReason!=before_.gameReason)
      mark(46,97,148,43);
    if(beamSteps(f.pulseLife)!=beamSteps(before_.pulseLife)||f.pulseColumn!=before_.pulseColumn||f.pulseRow!=before_.pulseRow){
      markBeam(before_);markBeam(f);
    }
  }
 public:
  void invalidate(){drawn_=false;}
  template<class Display> void show(Display& lcd,const accessible_ui::Snapshot& snap){
    const Frame f=capture(snap);
    changes(f);
    for(int y=0;y<15;y++)for(int x=0;x<15;x++)if(rows_[y]&(1u<<x)){
      Surface tile{tile_,x*16,y*16,16,16};draw(tile,f);

      lcd.drawRGBBitmap(tile.x,tile.y,tile_,16,16);
    }
    before_=f;drawn_=true;
  }
};
}
