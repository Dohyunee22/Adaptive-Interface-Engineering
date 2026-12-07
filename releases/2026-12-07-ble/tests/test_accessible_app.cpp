#include "../firmware/HapticKnobAutoTune/AccessibleApp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace accessible;


static int compare(const char* path){
  std::ifstream input(path);assert(input);
  std::string line;
  std::getline(input,line);
  size_t rows=0;
  begin(0); assert(setInputMode(false,0));
  while(std::getline(input,line)){
    if(line.empty())continue;
    std::stringstream cells(line);
    std::string field;
    std::vector<std::string> f;
    while(std::getline(cells,field,','))f.push_back(field);
    assert(f.size()==13);
    sample(std::stoi(f[1]),std::stoi(f[2]),uint32_t(std::stoul(f[0])));
    auto s=snapshot();
    const char* names[]={"invalid","baseline","tracking"};
    assert(f[3]==names[s.inputStatus]);
    assert(std::stoi(f[4])==s.lastClicks&&std::stoi(f[5])==s.motion);
    assert(f[6]==pageName(s.page)&&std::stoi(f[7])==s.editing);
    assert(std::stoi(f[8])==s.desired&&std::stoi(f[9])==s.actual);
    assert(std::stoi(f[10])==s.timerRunning&&std::stoi(f[11])==s.stopwatchRunning);
    assert(std::stoi(f[12])==s.gamePhase);
    rows++;
  }
  assert(rows>0);
  std::printf("PASS %zu kit WASM reference rows from %s\n",rows,path);
  return 0;
}
int main(int argc,char** argv){
  if(argc==2)return compare(argv[1]);
  uint32_t t=0;int raw=1000;
  auto read=[&](uint32_t dt=25){t+=dt;sample(raw,true,t);};
  auto hold=[&](uint32_t ms){for(uint32_t i=0;i<ms;i+=25)read();};
  begin(t);assert(!snapshot().sensorHealthy&&!press(Button::Next,t));
  read();
  int total=0;
  for(int p=0;p<16;p++){
    assert(selectPage(p,t));
    auto s=snapshot();assert(s.page==p&&s.view.page==p&&s.view.heading[0]);
    total+=menuCount(p);
    for(int o=0;o<menuCount(p);o++)assert(menuLabel(p,o)[0]);
    assert(!menuLabel(p,menuCount(p))[0]);
  }
  assert(total==90 && !std::strcmp(menuLabel(7,11),"CLICK / DWELL INPUT"));
  assert(selectPage(0,t)&&press(Button::Select,t));assert(snapshot().editing);
  raw+=145;read();
  raw+=145;read();
  auto s=snapshot();assert(s.pending&&s.actual==75&&s.desired==76);
  hold(225);s=snapshot();assert(!s.pending&&s.actual==76&&s.desired==76);
  assert(press(Button::Back,t));
  puts("PASS all 16 pages / 89 original options; fine angle input, true pending virtual acknowledgement, copied snapshots");

  assert(selectPage(9,t)&&applyOption(9,2,t));s=snapshot();
  assert(s.timerRunning&&s.page==13&&s.timerRemainingMs==300000);
  suspend(t);assert(!snapshot().view.active);
  assert(!press(Button::Select,t));read(1000);
  assert(snapshot().timerRemainingMs==299000&&snapshot().inputStatus==1);
  assert(press(Button::Select,t));assert(!snapshot().timerRunning);
  hold(750);assert(press(Button::Select,t));assert(press(Button::Next,t));assert(snapshot().page==14);
  assert(applyOption(14,1,t));hold(1250);assert(snapshot().stopwatchMs>=1250);
  assert(timeAction(1,0,t));assert(snapshot().stopwatchMs==0);
  puts("PASS Activity, Timer and Stopwatch use one shared clock and survive screen suspension");

  assert(selectPage(15,t)&&applyOption(15,1,t));s=snapshot();
  assert(s.gamePhase==1&&s.view.gameVisible);
  int lit=0;for(int y=0;y<12;y++)for(int x=0;x<6;x++){assert(gameCell(x,y)==s.view.game[y][x]);lit+=gameCell(x,y)>0;}
  assert(lit==4&&press(Button::Select,t));
  assert(press(Button::Back,t)&&snapshot().gamePhase==0);
  assert(applyOption(15,1,t));sample(-1,false,t+=25);s=snapshot();assert(s.gamePhase==2&&s.gameReason==3&&!s.sensorHealthy);
  read();hold(750);assert(press(Button::Select,t));assert(!snapshot().view.gameVisible);
  assert(!virtualInput(3,1,t));assert(virtualInput(1,1,t)&&virtualInput(2,905,t));
  assert(snapshot().ambient&&snapshot().ambientRaw==905);
  assert(virtualInput(4,0,t)&&!snapshot().view.matrixVisible&&virtualInput(4,1,t));
  hold(2800);assert(selectPage(12,t)&&applyOption(12,2,t));s=snapshot();assert(s.audioNotes==96);
  assert(noteHz(0)>0&&noteMs(0)>0&&noteHz(s.audioNotes)==0&&noteMs(s.audioNotes)==0);
  for(int i=0;i<72;i++)assert(bool(matrixPixel(i))==bool(s.view.matrixRows[i/9]&(1u<<(i%9))));
  puts("PASS compiled 6x12 game board, sensor-loss finish, MCU virtual ambient, exact 72-pixel frame and 96-note source sequence");

  assert(selectPage(7,t)&&applyOption(7,3,t));assert(snapshot().view.contrast);
  assert(applyOption(7,7,t));uint8_t bytes[10];assert(settingsRevision()&&readSettings(bytes));
  assert(loadSettings(bytes));bytes[3]^=0x80;assert(!loadSettings(bytes));
  assert(selectPage(13,t));assert(press(Button::Select,t));assert(press(Button::Next,t));
  assert(snapshot().editing);
  suspend(t);read(2100);
  assert(!snapshot().editing&&!snapshot().timerRunning&&snapshot().inputStatus==1);
  read(200);assert(!press(Button::Select,t+101));assert(!selectPage(8,t+101));
  puts("PASS saved-settings CRC, high-contrast edition, suspended dwell cancellation and stale button guards");

  for(int option=0;option<menuCount(9);option++){
    assert(selectPage(9,t)&&press(Button::Select,t));
    for(int i=0;i<option;i++){hold(125);assert(press(Button::Next,t));}
    s=snapshot();assert(s.editing && s.option==option && !std::strcmp(s.optionLabel,menuLabel(9,option)));
    assert(press(Button::Select,t));
    s=snapshot();
    if(option==2||option==3||option==6||option==7){
      const int minutes=option==2?5:option==3?25:option==6?15:45;
      assert(s.timerRunning && s.page==13 && s.timerRemainingMs==unsigned(minutes*60000));
      assert(timeAction(4,0,t));
    }else if(option==8){
      assert(s.stopwatchRunning && s.page==14);assert(timeAction(1,0,t));
    }else if(option==11){
      assert(!s.timerRunning && !std::strcmp(s.notice,"NO RUNNING FOCUS"));
    }
  }
  for(int bound : {INT_MIN,INT_MAX}){
    assert(!selectPage(bound,t) && !applyOption(9,bound,t) && !menuCount(bound));
    assert(!menuLabel(9,bound)[0] && !pageName(bound)[0]);
    assert(!timeAction(bound,5,t) && !timeAction(2,bound,t));
    assert(!virtualInput(bound,1,t) && !virtualInput(2,bound,t));
    assert(!press(static_cast<Button>(bound),t));
    assert(noteHz(bound)==0 && noteMs(bound)==0 && matrixPixel(bound)==0 && gameCell(bound,bound)==0);
  }
  sample(-1,false,t+=25);
  assert(virtualInput(0,0,t)&&virtualInput(0,1,t)&&virtualInput(1,1,t)&&virtualInput(2,4095,t));
  assert(!virtualInput(3,1,t) && !snapshot().sensorHealthy && snapshot().inputStatus==0);
  assert(!press(Button::Select,t)&&!applyOption(9,2,t)&&!timeAction(2,5,t));
  puts("PASS all 12 Activity options from physical Select, bounded extremes, virtual I/O cannot falsify encoder health");
}
