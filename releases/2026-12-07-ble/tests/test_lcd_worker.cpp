// Native LCD task regression. No physical motor, SPI, or display is used.
#define ARDUINO 10819
#include "RoundLCD.h"
#include <array>
#include <cstring>
#include <cstdio>
#include <cassert>
struct Done{};
using Pixels=std::array<uint16_t,240*240>;
static Pixels boot, fault, normal, nextFrame, game, resumed;
static roundlcd::Frame normalFrame{},gameFrame{},next{};
static unsigned stage=0;
static Pixels draw(const roundlcd::Frame& f){
  Adafruit_GC9A01A lcd(10,13,14); accessible_ui::AppPanel panel;
  panel.show(lcd,roundlcd::displayFrame(f));
  Pixels p;std::memcpy(p.data(),screen,sizeof(screen));return p;
}
static void same(const Pixels& p){assert(std::memcmp(p.data(),screen,sizeof(screen))==0);}
static void poll(unsigned){
  switch(stage++){
    case 0: same(boot); testMicros=100000; {auto f=normalFrame; f.state=3; roundlcd::publish(f);} break;
    case 1: same(fault); testMicros=200000; roundlcd::publish(normalFrame); break;
    case 2: same(fault); testMicros=901000; break;
    case 3: same(normal); roundlcd::setOn(false); roundlcd::publish(gameFrame); roundlcd::publish(next); break;
    case 4: same(normal); roundlcd::setOn(true); break;
    case 5: same(nextFrame); roundlcd::publish(gameFrame); break;
    case 6: same(game); roundlcd::publish(normalFrame); break;
    case 7: same(normal); roundlcd::setOn(false); break;
    case 8: same(normal); roundlcd::setOn(true); break;
    case 9: same(normal); throw Done{};
    default: assert(false);
  }
}
int main(){
  normalFrame.app.active=true; normalFrame.app.sensorHealthy=true;
  std::strcpy(normalFrame.app.heading,"LIGHT");std::strcpy(normalFrame.app.value,"50%");
  normalFrame.app.gauge=50;normalFrame.app.ring=true;
  next=normalFrame;next.app.gauge=75;std::strcpy(next.app.value,"75%");next.app.dark=true;
  gameFrame=normalFrame;gameFrame.app.gameVisible=true;gameFrame.app.gamePhase=1;gameFrame.app.game[5][2]=1;
  auto f=normalFrame;f.state=3;fault=draw(f);normal=draw(normalFrame);nextFrame=draw(next);game=draw(gameFrame);
  assert(fault!=normal&&normal!=nextFrame&&game!=nextFrame);
  Adafruit_GC9A01A lcd(10,13,14);accessible_ui::AppPanel p;p.boot(lcd);std::memcpy(boot.data(),screen,sizeof(screen));
  assert(roundlcd::begin());assert(roundlcd::status()==1);delayHook=poll;
  try{workerEntry(nullptr);}catch(Done&){}
  assert(stage==10&&roundlcd::status()==2);
  puts("PASS LCD task: boot fault recovery, deferred snapshot, off/on latest frame, game entry/exit, redraw without new snapshot");
}
