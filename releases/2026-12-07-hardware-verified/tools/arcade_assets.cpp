
#include "src/arcade/ArcadePixels.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace arcade_pixels;
template<class Draw> void emit(const std::string& name,int x,int y,int w,int h,Draw render) {
  std::vector<uint16_t> p(w*h);
  Surface target{p.data(),x,y,w,h};render(target);
  std::printf("%s %d %d ",name.c_str(),w,h);

  for(unsigned i=0;i<p.size();){
    unsigned j=i+1;while(j<p.size()&&p[j]==p[i])++j;
    if(p[i])std::printf("%04x%04x%04x",unsigned(i),j-i,unsigned(p[i]));
    i=j;
  }
  std::puts("");
}
int main(){
  emit("bg",0,0,240,240,[](Surface& s){ background(s); });
  emit("ship",X,26,CW,14,[](Surface& s){ship(s,0);});
  for(int k=0;k<8;k++)for(int mode=0;mode<2;mode++){
    emit("cell"+std::to_string(k)+"_"+std::to_string(mode),X,Y,CW,CH,[&](Surface& s){cell(s,0,0,k,mode!=0,mode!=0);});
  }
  for(int n=0;n<7;n++)emit("next"+std::to_string(n),182,86,26,25,[&](Surface& s){nextShape(s,n);});
  emit("tagCombo",181,136,27,11,[](Surface& s){text(s,"COMBO",194,138,1,muted);});
  for(int st=1;st<=2;st++)emit("warn"+std::to_string(st),30,144,30,9,[&](Surface& s){text(s,st==2?"SENSOR":"LINK",45,145,1,coral);});
  for(int reason=0;reason<4;reason++)emit("result"+std::to_string(reason),46,97,148,43,[&](Surface& s){Frame f;f.gamePhase=2;f.gameReason=reason;status(s,f);});
  emit("paused",46,97,148,43,[](Surface& s){Frame f;f.arcadePaused=true;status(s,f);});
  for(int i=0;i<10;i++)emit("digit"+std::to_string(i),0,0,3,5,[&](Surface& s){char str[]={char('0'+i),0};text(s,str,1,0,1,white);});
  for(int row=0;row<12;row++)for(int stage=1;stage<=5;stage++){
    emit("pulse"+std::to_string(row)+"_"+std::to_string(stage),X,38,CW,Y+(row+1)*CH-38+2,[&](Surface& s){Frame f;f.pulseColumn=0;f.pulseRow=row;f.pulseLife=uint8_t((stage-1)*20+1);pulse(s,f);});
  }
}
