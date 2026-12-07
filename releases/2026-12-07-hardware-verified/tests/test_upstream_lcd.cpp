

#include "AccessibleApp.cpp"
#include "AccessiblePanel.h"
#include "Adafruit_GC9A01A.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>

namespace ReferenceUI {
using WhiteUI::View; using WhiteUI::Model; using WhiteUI::Frame; using WhiteUI::State;
using WhiteUI::Glyph; using WhiteUI::Tone; using WhiteUI::sensorHealthy; using WhiteUI::makeView;
}
#define WhiteUI ReferenceUI
#include "../docs/upstream/white_ui_render.h"
#undef WhiteUI

static std::array<uint16_t,240*240> referencePixels{},devicePixels{};
static Adafruit_GC9A01A sourceLcd(10,13,14), deviceLcd(10,13,14);
static ReferenceUI::Renderer source;
static accessible_ui::AppPanel adapted;
static int total=0;
static const char* outputDir=nullptr;
static void compare(const char* name=nullptr,bool boot=false) {
  std::memcpy(screen,referencePixels.data(),sizeof(screen));
  if(boot)source.boot(sourceLcd); else source.draw(sourceLcd,kit::rotaryModel,kit::clockNow);
  std::memcpy(referencePixels.data(),screen,sizeof(screen));
  std::memcpy(screen,devicePixels.data(),sizeof(screen));
  if(boot)adapted.boot(deviceLcd); else adapted.show(deviceLcd,accessible::snapshot().view);
  std::memcpy(devicePixels.data(),screen,sizeof(screen));
  if(referencePixels!=devicePixels){
    std::fprintf(stderr,"Original LCD mismatch at frame %d (%s), page %d\n",total,name?name:"",accessible::snapshot().page);
    assert(referencePixels==devicePixels);
  }
  ++total;
  if(name && outputDir){
    std::ofstream out(std::string(outputDir)+"/"+name+".rgb565",std::ios::binary);
    out.write(reinterpret_cast<const char*>(screen),sizeof(screen));assert(out.good());
  }
}
int main(int argc,char** argv) {
  outputDir=argc>1?argv[1]:nullptr;
  compare("boot",true);
  uint32_t t=0;
  accessible::begin(t);accessible::sample(800,true,++t);accessible::sample(800,true,++t);
  assert(accessible::setInputMode(false,t));
  auto advance=[&](int ms){while(ms>0){int step=std::min(ms,25);t+=step;accessible::sample(800,true,t);ms-=step;}};
  compare("light");
  assert(accessible::virtualInput(1,1,t));
  for(int raw:{800,2400,1950,4090,1000}){assert(accessible::virtualInput(2,raw,t));advance(550);}
  for(int theme=0;theme<3;theme++) {
    kit::rotaryModel.settings.theme=theme;kit::outputs();
    for(int id=0;id<int(WhiteUI::Page::Count);id++) {
      assert(accessible::selectPage(id,t));
      compare(theme==0&&id==2?"trend":theme==2&&id==7?"contrast":nullptr);
    }
  }
  kit::rotaryModel.settings.theme=0;
  assert(accessible::selectPage(3,t));assert(accessible::press(accessible::Button::Select,t));compare("menu");
  assert(accessible::selectPage(13,t));assert(accessible::applyOption(13,2,t));advance(1200);compare("timer");
  assert(accessible::press(accessible::Button::Next,t));advance(850);assert(accessible::press(accessible::Button::Next,t));compare();
  accessible::sample(800,false,++t);compare("sensor");
  std::printf("PASS original pinned LCD vs device snapshot: %d full/incremental RGB565 frames including boot, 16 pages, 3 themes, menu, timer and sensor loss\n",total);
}
