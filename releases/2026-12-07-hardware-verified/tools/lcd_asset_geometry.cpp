
#include <fstream>
#include <string>
#include "inspect-render.h"
#include "Adafruit_GC9A01A.h"
using namespace WhiteUI;
static void dump(const std::string& name){
  std::ofstream f("atlas/"+name, std::ios::binary);
  f.write(reinterpret_cast<const char*>(screen),sizeof(screen));
}
int main(){
 Adafruit_GC9A01A lcd(10,13,14);
 Renderer r;r.boot(lcd);dump("boot");
 Palette p{0,1,2,3,4,5,6,7};
 for(int glyph=0;glyph<=14;++glyph){
  for(int bars=0;bars<=(glyph==4?5:0);++bars){
   lcd.fillScreen(0);
   View v;v.glyph=Glyph(glyph);v.bars=bars;v.tone=Tone::Blue;
   Renderer::drawGlyph(lcd,v,p);dump("glyph"+std::to_string(glyph)+"_"+std::to_string(bars));
  }
 }
 for(int i=0;i<100;++i){ lcd.fillScreen(0);Renderer::segment(lcd,i,1);dump("seg"+std::to_string(i)); }
 lcd.fillScreen(0);lcd.fillCircle(120,184,3,1);dump("dot");
}
