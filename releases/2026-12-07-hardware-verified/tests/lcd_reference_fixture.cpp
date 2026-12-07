
#include "AccessiblePanel.h"
#include "Adafruit_GC9A01A.h"
#include <cstdio>
#include <cstring>
int main(int argc, char** argv) {
  const bool incremental=argc==2 && std::strcmp(argv[1], "--incremental")==0;
  Adafruit_GC9A01A lcd(10,13,14);
  accessible_ui::AppPanel panel;
  const auto emit=[](){ std::fwrite(screen,sizeof(screen),1,stdout); };
  panel.boot(lcd); emit();
  for(int i=0;i<90;++i) {
    accessible_ui::Snapshot f;
    f.dark=i%3==1; f.contrast=i%3==2; f.large=i%2;
    f.ring=true; f.gauge=i*7%101; f.glyph=i%15;
    f.bars=i%6; f.tone=i%5; f.footerTone=(i+1)%5; f.ringTone=(i+2)%5;
    f.graph=i%7==0; f.graphCount=(i%2)?5:0;
    const uint16_t samples[]={1530,4095,1840,120,3000};
    std::memcpy(f.samples,samples,sizeof(samples));
    f.gameVisible=i>=86; f.gamePhase=i==89?2:1; f.gameReason=1; f.gameStatus=i%3;
    f.gameLines=i; f.gameScore=i*100; f.gameNext=i%7;
    f.game[i%12][i%6]=1+(i%7);
    std::strcpy(f.heading,"LIGHT"); std::strcpy(f.value, i%4==0?"100%":i%4==1?"7%":i%4==2?"04:59":"SYNCHRONIZED");
    std::strcpy(f.subtitle,"SETTING APPLIED");std::strcpy(f.detail,"STEP 10%");
    std::strcpy(f.footer,"WAIT FOR CONFIRMATION");
    if(!incremental)panel.invalidate();
    panel.show(lcd,f);emit();
  }
}
