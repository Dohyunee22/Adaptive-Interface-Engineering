// Host-only synthetic brightness replay. No device connection or commands.
#include "AccessibleApp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace accessible;
int main(int argc,char**argv){
 if(argc!=4)return 2;
 const int initial=atoi(argv[1]),step=atoi(argv[2]);const bool rev=atoi(argv[3])!=0;
 assert(initial>=0&&initial<=100&&(step==1||step==10||step==25));
 uint32_t t=0;int raw=1000,session=77;begin(t);
 auto tick=[&](int d,uint32_t dt=25,bool valid=true){t+=dt;raw=(raw+(rev?-d:d)+4096)%4096;sample(valid?raw:-1,valid,t,rev);};
 auto ping=[&](int level=-1){assert(receiverCommand(ReceiverCommand::Ping,session,0,level,t));};
 auto drain=[&](){for(int i=0;i<20;i++){auto r=receiverState(t);if(!r.request)return;assert(receiverCommand(ReceiverCommand::Acknowledge,session,r.request,r.target,t));}assert(false);};
 auto enter=[&](){drain();tick(0);assert(selectPage(11,t));tick(0);tick(350);assert(snapshot().page==0);for(int i=0;i<1550;i+=25){tick(0);if(i%500==0)ping();}assert(snapshot().editing);tick(0);assert(snapshot().inputStatus==1||snapshot().inputStatus==2);};
 assert(receiverBleOpen(session,initial,true,t));tick(0);
 if(step!=1){assert(selectPage(3,t));assert(applyOption(3,step==10?1:2,t));assert(snapshot().step==step);}
 enter();assert(snapshot().desired==initial);
 puts("ms,raw,valid,status,step,reverse,editing,link,page,desired,actual,pending,clicks,session,event,reset");
 auto emit=[&](const char* event,bool valid=true,bool reset=false){auto s=snapshot();printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d\n",t,valid?raw:-1,int(valid),s.inputStatus,s.step,int(rev),int(s.editing),int(s.link),s.page,s.desired,s.actual,int(s.pending),s.lastClicks,session,event,int(reset));};
 auto motion=[&](const char* event,int count=12){for(int i=0;i<count;i++){tick((i%4<2?1:-1)*80,25);assert(snapshot().editing&&snapshot().link&&snapshot().inputStatus==2);emit(event);drain();if(i%5==0)ping();}};
 auto reenter=[&](const char* event){enter();emit(event,true,true);motion("RECOVER_TRACK",4);};
 emit("START",true,true);motion("NORMAL");
 // Readback change while actively editing and no outstanding request.
 drain();int change=snapshot().actual==50?70:50;ping(change);tick(0);assert(snapshot().editing&&snapshot().desired==change&&snapshot().inputStatus==1);emit("READBACK",true,true);motion("READBACK_TRACK",4);
 // Valid pending request, wrong-session ACK rejected and matching ACK accepted.
 drain();int sign=snapshot().desired>50?-1:1;tick(sign*180);tick(sign*180);auto pending=receiverState(t);assert(pending.request);assert(!receiverCommand(ReceiverCommand::Acknowledge,session+1,pending.request,pending.target,t));emit("STALE_ACK");assert(receiverCommand(ReceiverCommand::Acknowledge,session,pending.request,pending.target,t));tick(0);emit("ACK");drain();motion("ACK_TRACK",4);
 tick(0,25,false);assert(!snapshot().editing&&snapshot().inputStatus==0);emit("INVALID",false,true);reenter("INVALID_RECOVER");
 tick(0,150);assert(!snapshot().editing&&snapshot().inputStatus==1);emit("GAP",true,true);reenter("GAP_RECOVER");
 int old=session;assert(receiverCommand(ReceiverCommand::Close,session,0,0,t));tick(0);assert(!snapshot().link&&!snapshot().editing);emit("DISCONNECT",true,true);
 ++session;assert(receiverBleOpen(session,50,true,t));assert(!receiverCommand(ReceiverCommand::Acknowledge,old,pending.request,pending.target,t));tick(0);assert(snapshot().link&&!snapshot().editing);emit("RECONNECT",true,true);reenter("RECONNECT_RECOVER");
 // Ensure study captures more than a short initial prefix and mixes cadence.
 for(int i=0;i<120;i++){uint32_t dt=(i%3==0?10:i%3==1?25:50);int d=(i%20<10?1:-1)*int(dt*2);tick(d,dt);assert(snapshot().editing&&snapshot().link);emit("MIXED_CADENCE");drain();if(i%8==0)ping();}
}
