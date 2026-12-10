// Host-only observational replay. No research code linked into baseline.
#include "AccessibleApp.h"
#include <cstdio>
#include <cstdint>
using namespace accessible;
static uint32_t rng=20261210;
static unsigned next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(){
 puts("ms,raw,valid,label,status,clicks,motion,page,editing,desired,actual,pending,link");
 uint32_t t=0; int raw=1000; begin(t); setInputMode(false,t);
 for(int i=0;i<6000;++i){
   const int block=(i/50)%4; int d=0;
   if(block==0)d=int(next()%5)-2;
   if(block==1)d=12+int(next()%12);
   if(block==2)d=120+int(next()%80);
   if(block==3)d=(i%2?1:-1)*(40+int(next()%20));
   bool valid=i%173!=0; t+=i%211==0?150:25;
   raw=(raw+d+4096)%4096;
   sample(valid?raw:-1,valid,t); auto s=snapshot();
   printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",t,valid?raw:-1,int(valid),block,s.inputStatus,s.lastClicks,int(s.motion),s.page,int(s.editing),s.desired,s.actual,int(s.pending),int(s.link));
 }
}
