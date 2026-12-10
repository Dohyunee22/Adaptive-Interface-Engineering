#include "../firmware/HapticKnobAutoTune/AccessibleApp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace accessible;
struct Fixture {
    uint32_t t=0; int raw=1000; int session=77; bool reversed=false;
    void sampleDelta(int delta=0,uint32_t dt=25){t+=dt;raw=(raw+delta+4096)%4096;sample(raw,true,t,reversed);}
    void ping(int level=-1){assert(receiverCommand(ReceiverCommand::Ping,session,0,level,t));}
    void hold(int ms){for(int i=0;i<ms;i+=25){sampleDelta();if(i%500==0)ping();}}
    Fixture(int initial,int step=1,bool rev=false):reversed(rev){
        begin(t);assert(receiverBleOpen(session,initial,true,t));sampleDelta();
        if(step!=1){assert(selectPage(3,t));assert(applyOption(3,step==10?1:2,t));assert(snapshot().step==step);}
        assert(selectPage(11,t));sampleDelta();sampleDelta(reversed?-350:350);
        assert(snapshot().page==0);hold(1550);assert(snapshot().editing);sampleDelta();
        assert(snapshot().desired==initial&&snapshot().actual==initial);
    }
    void ack(int level){auto r=receiverState(t);assert(r.request&&r.target==level);assert(receiverCommand(ReceiverCommand::Acknowledge,session,r.request,level,t));}
};
static void limits(int initial,int step,bool reversed){
 Fixture f(initial,step,reversed);const int sign=(initial==100?1:-1)*(reversed?-1:1);
 const int outward=step==1?125:200, inward=step==1?148:350;
 f.sampleDelta(sign*outward);assert(snapshot().desired==initial&&!snapshot().pending);
 f.sampleDelta();f.ping(initial);f.sampleDelta(-sign*inward);
 int expected=initial==100?100-step:step;
 assert(snapshot().lastClicks==(initial==100?-1:1));
 assert(snapshot().desired==expected&&snapshot().actual==initial&&snapshot().pending);
 f.ack(expected);assert(snapshot().actual==expected&&!snapshot().pending);
}
static void pending(){
 Fixture f(98);f.sampleDelta(320);assert(snapshot().desired==100&&snapshot().actual==98);
 const auto r=receiverState(f.t);assert(r.target==100&&r.request);
 f.sampleDelta(125);f.sampleDelta(-148);assert(snapshot().desired==99&&snapshot().actual==98);
 assert(!receiverCommand(ReceiverCommand::Acknowledge,78,r.request,100,f.t));
 assert(!receiverCommand(ReceiverCommand::Acknowledge,77,r.request,99,f.t));
 f.ack(100);assert(snapshot().actual==100&&snapshot().desired==99&&snapshot().pending);
 assert(!receiverCommand(ReceiverCommand::Acknowledge,77,r.request,100,f.t));
 f.ack(99);assert(snapshot().actual==99&&!snapshot().pending);
}
static void ackPreserve(){
 Fixture f(100);f.sampleDelta(-145);assert(snapshot().desired==99);
 f.sampleDelta(-65);f.ack(99);f.sampleDelta(-65);assert(snapshot().desired==98);f.ack(98);
}
static void rebase(){
 Fixture f(100);f.sampleDelta(125);f.ping(50);f.sampleDelta(-150);assert(snapshot().inputStatus==1&&snapshot().desired==50);
 f.sampleDelta(-148);assert(snapshot().desired==49);f.ack(49);
 f.sampleDelta(-80);f.sampleDelta(-150,101);assert(snapshot().inputStatus==1&&snapshot().desired==49);
 assert(!snapshot().editing);f.sampleDelta(-148);assert(snapshot().desired==49);
 sample(-1,false,f.t+=25);f.sampleDelta(-200);assert(snapshot().inputStatus==1&&snapshot().desired==49);
}
static void still(){
 Fixture f(100);f.sampleDelta(200);f.sampleDelta();f.sampleDelta(150);
 assert(snapshot().lastClicks==1&&!snapshot().pending&&snapshot().desired==100);
 f.sampleDelta(-148);assert(snapshot().desired==99);f.ack(99);
}
static void reconnect(){
 Fixture f(100);f.sampleDelta(125);assert(receiverCommand(ReceiverCommand::Close,f.session,0,0,f.t));
 f.sampleDelta(-400);assert(!snapshot().link&&snapshot().lastClicks==0);
 ++f.session;assert(receiverBleOpen(f.session,100,true,f.t));f.sampleDelta(400);
 assert(snapshot().inputStatus==1&&snapshot().lastClicks==0&&snapshot().desired==100);
}
int main(int argc,char**argv){assert(argc>=2);
 if(!strcmp(argv[1],"limit")){assert(argc==5);limits(atoi(argv[2]),atoi(argv[3]),atoi(argv[4]));}
 else if(!strcmp(argv[1],"pending"))pending();else if(!strcmp(argv[1],"ack"))ackPreserve();
 else if(!strcmp(argv[1],"rebase"))rebase();else if(!strcmp(argv[1],"still"))still();else if(!strcmp(argv[1],"reconnect"))reconnect();else return 2;
 for(int i=1;i<argc;++i)printf("%s ",argv[i]);puts("PASS");
}
