// Offline host replay only. The existing AccessibleApp is the sole baseline.
#include "AccessibleApp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
using namespace accessible;
int main(int argc,char**argv){
 if(argc!=4)return 2;
 int initial=std::atoi(argv[1]), step=std::atoi(argv[2]); bool reverse=std::atoi(argv[3])!=0;
 assert(initial>=0&&initial<=100&&(step==1||step==10||step==25));
 uint32_t t=0; int raw=1000, session=77; begin(t);
 auto tick=[&](int d,uint32_t dt=25,bool valid=true){t+=dt;raw=(raw+d+4096)%4096;sample(valid?raw:-1,valid,t,reverse);};
 auto ping=[&](int v=-1){assert(receiverCommand(ReceiverCommand::Ping,session,0,v,t));};
 assert(receiverBleOpen(session,initial,true,t));tick(0);
 if(step!=1){assert(selectPage(3,t));assert(applyOption(3,step==10?1:2,t));assert(snapshot().step==step);}
 assert(selectPage(11,t));tick(0);tick(reverse?-350:350);assert(snapshot().page==0);
 for(int i=0;i<1550;i+=25){tick(0);if(i%500==0)ping();}
 assert(snapshot().editing);tick(0);assert(snapshot().desired==initial);
 puts("ms,raw,valid,status,step,reverse,editing,link,page,desired,actual,pending,clicks,session,label,reset");
 auto emit=[&](bool valid,int label,bool reset){auto s=snapshot();printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",t,valid?raw:-1,int(valid),s.inputStatus,s.step,int(reverse),int(s.editing),int(s.link),s.page,s.desired,s.actual,int(s.pending),s.lastClicks,session,label,int(reset));};
 emit(true,0,true);
 uint32_t rng=20261210; auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
 for(int i=0;i<320;i++){
   int label=(i/40)%4;int d=0;
   if(label==0)d=int(next()%5)-2;
   else if(label==1)d=12+int(next()%12);
   else if(label==2)d=120+int(next()%80);
   else d=(i%2?1:-1)*(40+int(next()%20));
   if(initial==100||((i/160)%2))d=-d;
   bool valid=i!=149;bool reset=false;
   if(i==200){ping(50);reset=true;}
   if(i==270){assert(receiverCommand(ReceiverCommand::Close,session,0,0,t));++session;assert(receiverBleOpen(session,50,true,t));reset=true;}
   tick(reverse?-d:d,i==220?150:25,valid);
   emit(valid,label,reset);
   if(i%3==0){auto r=receiverState(t);if(r.request&&r.linked)receiverCommand(ReceiverCommand::Acknowledge,session,r.request,r.target,t);}
   if(i%10==0&&snapshot().link)ping();
 }
}
