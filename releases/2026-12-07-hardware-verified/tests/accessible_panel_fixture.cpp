

#include "stubs/Arduino.h"
#include "../firmware/HapticKnobAutoTune/AccessibleRuntime.hpp"
#include <cassert>
#include <cstdio>

static hk::SerialOutput tx;
static uint32_t deviceMs=0;
static void drain() {
  for(int n=0;n<40;++n)tx.pump(Serial);
  std::fputs(Serial.out.c_str(),stdout);
  Serial.out.clear();
}
static void command(const char* s) {
  assert(app_runtime::command(s,deviceMs));app_runtime::work(deviceMs);drain();
}
static void step(unsigned ticks,int raw=512,bool valid=true) {
  for(unsigned n=0;n<ticks;n++){
    deviceMs+=20;app_runtime::publishAngle(deviceMs,raw,valid,true);
    app_runtime::work(deviceMs);drain();
  }
}
static void status(const char* name) {
  std::printf("#%s\n",name);command("APP STATUS");
}
int main() {
  app_runtime::begin(tx,deviceMs,nullptr);step(3);
  status("initial");
  command("APP ACTION 0 0");command("APP NEXT");status("pending");step(10);status("applied");
  command("APP PAGE 7");command("APP ACTION 7 0");status("note");
  auto snapshot=accessible::snapshot();
  for(int n=0;n<snapshot.audioNotes;n+=10){
    char line[64];std::snprintf(line,sizeof line,"APP NOTES %lu %d",(unsigned long)snapshot.audioRevision,n);command(line);
  }
  command("APP PAGE 15");command("APP ACTION 15 1");status("game");command("APP BACK");
  std::puts("#raw");command("APP RAW 1");step(2);step(1,513,false);step(1,514);command("APP RAW 0");
  command("APP LAB 0 0");status("lost");
  command("APP OFF");status("off");return 0;
}
