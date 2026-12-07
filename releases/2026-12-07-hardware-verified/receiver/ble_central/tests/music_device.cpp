#include "../src/board.h"
#include "../src/session.h"
#include <cassert>
#include <cstdio>
static bool valid(const char* text){char temp[110];snprintf(temp,sizeof temp,"%s",text);kepler::MusicReport r;return kepler::parseMusic(temp,r);}
int main(){
  assert(kepler::hasMusicCap("APPCAPS,USBV1,MUSIC1,CLICK1"));
  assert(!kepler::hasMusicCap("APPCAPS,MUSIC10"));
  assert(valid("APPMUSIC,-1,0,40,0,4294967295")&&valid("APPMUSIC,0,1,100,15,42"));
  for(const char* s:{"APPMUSIC,-1,0,40,1,0","APPMUSIC,1,0,40,-1,3","APPMUSIC,2,0,40,2000,0",
      "APPMUSIC,0,0,40,0,-1","APPMUSIC,0,0,40,0,4294967296","APPMUSIC,0,0,101,0,0"})assert(!valid(s));
  KeplerBoard board;board.begin();board.touch();
  board.music(0,false,1,0);board.service();assert(toneHz==330&&dutyReg[4]==1&&pinValue[2]);
  board.music(0,false,80,990);board.service();assert(toneHz==349&&dutyReg[4]==327&&ungatedPitchSets==0);
  board.music(-1,false,80,0);const exact::Note feedback[]={{659,150},{0,50}};
  board.play(feedback,2);board.service();assert(toneHz==659&&dutyReg[4]==511);
  board.music(0,false,80,0);board.service();assert(toneHz==330);
  board.release();board.touch();board.music(0,false,80,0);board.service();
  assert(toneHz==330&&dutyReg[4]==327&&pinValue[2]);
  board.release();board.music(1,false,100,0);board.touch();board.service();
  assert(toneHz==0&&dutyReg[4]==0&&!pinValue[2]);
  puts("PASS validated music frame, exact capability, gated pitch, 1% PWM, retained first normal note and fresh owner");
}
