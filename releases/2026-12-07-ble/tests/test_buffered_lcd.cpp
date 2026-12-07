#include "BufferedLCDPanel.h"
#include "Adafruit_GC9A01A.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <chrono>
#include <cstring>
using Pixels=std::array<uint16_t,240*240>;
static buffered_lcd::Panel panel;
static Pixels expected;
static Adafruit_GC9A01A lcd(10,13,14);
static void check(const accessible_ui::Snapshot& f){
  accessible_ui::AppPanel fresh;fresh.show(lcd,f);
  std::memcpy(expected.data(),screen,sizeof(screen));
}
int main(){
  accessible_ui::AppPanel fresh;fresh.boot(lcd);std::memcpy(expected.data(),screen,sizeof(screen));
  int bootTransfers=transferWrites;panel.boot(lcd);assert(transferWrites-bootTransfers==15);assert(std::memcmp(screen,expected.data(),sizeof(screen))==0);
  accessible_ui::Snapshot f{};f.active=true;f.sensorHealthy=true;f.ring=true;f.glyph=1;
  std::strcpy(f.heading,"LIGHT");std::strcpy(f.subtitle,"SETTING APPLIED");std::strcpy(f.detail,"STEP 1%");std::strcpy(f.footer,"WAIT FOR CONFIRMATION");
  Pixels prev;std::memcpy(prev.data(),screen,sizeof(screen));
  unsigned total=0;int maxTiles=0;unsigned runs=0,tiles=0;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<260;i++){
    f.gauge=i<101?i:i<202?201-i:(i*7)%101;
    std::snprintf(f.value,sizeof(f.value),"%d%%",int(f.gauge));
    if(i>=202){f.dark=i%3==1;f.contrast=i%3==2;f.large=i%2;f.ring=i%5!=0;f.glyph=i%15;f.tone=i%5;f.ringTone=(i+2)%5;f.footerTone=(i+1)%5;f.bars=i%6;f.graph=i%7==0;f.graphCount=5;for(int k=0;k<5;k++)f.samples[k]=(i*23+k*577)%4096;f.blank=i%13==0;f.gameVisible=i>=250&&i<255;f.gamePhase=1;f.game[i%12][i%6]=1+i%7;}
    check(f);std::memcpy(screen,prev.data(),sizeof(screen));
    const int oldTransfers=transferWrites;const int oldTiles=tileWrites,oldRects=rectangleWrites,oldBitmaps=bitmapWrites;
    panel.show(lcd,f);
    assert(std::memcmp(screen,expected.data(),sizeof(screen))==0);
    assert(rectangleWrites==oldRects&&bitmapWrites==oldBitmaps);
    int sent=tileWrites-oldTiles;int transfers=transferWrites-oldTransfers;assert(transfers<=sent);runs+=transfers;tiles+=sent;assert(sent<=225);if(sent>maxTiles)maxTiles=sent;
    if(i>0&&i<101)assert(sent<225);
    const int after=tileWrites,afterTransfers=transferWrites;panel.show(lcd,f);assert(tileWrites==after&&transferWrites==afterTransfers);
    std::memcpy(prev.data(),screen,sizeof(screen));total++;
  }
  auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
  printf("PASS full boot uses 15 transfers instead of 225; aggregate %u transfers for %u changed tiles\n",runs,tiles);
  printf("PASS %u buffered RGB565 frames match fresh reference; duplicate frames transmit 0 tiles; no direct erase primitives; max %d/225 tiles; host %lld ms\n",total,maxTiles,(long long)ms);
}
