#include "../firmware/HapticKnobAutoTune/AccessibleApp.cpp"
#include "BufferedLCDPanel.h"
#include "Adafruit_GC9A01A.h"
#include "reference/white_ui_render_reference.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
static Adafruit_GC9A01A lcd(10,13,14);
static buffered_lcd::Panel panel;
static unsigned frames=0;
static void compare(){
  auto s=accessible::snapshot();
  OriginalUI::Renderer original;original.draw(lcd,kit::rotaryModel,kit::clockNow);
  std::array<uint16_t,240*240> expected;std::memcpy(expected.data(),screen,sizeof(screen));
  panel.invalidate();panel.show(lcd,s.view);
  if(std::memcmp(expected.data(),screen,sizeof(screen))){std::fprintf(stderr,"mismatch page %d %s %s\n",s.page,s.view.heading,s.view.value);std::abort();}
  assert(!s.view.clickMode);
  const char* texts[]={s.view.heading,s.view.value,s.view.subtitle,s.view.detail,s.view.footer};
  for(auto t:texts){assert(!std::strstr(t,"PRESS TO ENTER")&&!std::strstr(t,"CLICK TO SELECT")&&!std::strstr(t,"CLICK / DWELL"));}
  ++frames;
}
int main(int argc,char** argv){
  unsigned count=0;for(int p=0;p<16;++p)count+=accessible::menuCount(p);assert(count==89);
  assert(argc>=2);int p=std::atoi(argv[1]);assert(p>=0&&p<16);
  accessible::begin(0);accessible::sample(1000,true,0);assert(accessible::selectPage(p,0));compare();
  for(int o=0;o<accessible::menuCount(p);++o)assert(!std::strstr(accessible::menuLabel(p,o),"CLICK"));
  if(argc>=3){int o=std::atoi(argv[2]);assert(o>=0&&o<accessible::menuCount(p));if(p>0){assert(accessible::applyOption(p,o,0));compare();}}
  assert(!accessible::setInputMode(true,0));assert(!accessible::press(accessible::Button::Select,0));
  if(argc==2)std::printf("%d\n",accessible::menuCount(p));
}
