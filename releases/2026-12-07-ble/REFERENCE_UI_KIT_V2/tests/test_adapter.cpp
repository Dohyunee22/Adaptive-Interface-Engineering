#include "angle_port.h"
#include <cassert>
#include <iostream>
using AnglePort::Status;
int main(){
 AnglePort::Adapter a;
 auto s=[&](int raw,uint32_t t,bool ok=true,bool bright=false,int step=1,bool rev=false){return a.sample(raw,t,ok,bright,step,rev);};
 assert(s(4000,0).status==Status::Baseline);assert(s(250,50).clicks==1); // wrap +346
 assert(s(4000,100).clicks==-1); // reverse wrap
 assert(s(100,201).status==Status::Baseline);assert(s(450,250).clicks==1);
 assert(s(-1,260).status==Status::Invalid);assert(s(3000,270).status==Status::Baseline);
 assert(s(952,280).status==Status::Invalid); // exactly half a revolution
 assert(s(100,290).status==Status::Baseline);assert(s(100,300).clicks==0);
 assert(s(100,310,false).status==Status::Invalid);assert(s(400,320).status==Status::Baseline);
 assert(s(400,330,true,true).status==Status::Baseline);assert(s(537,350,true,true).clicks==1);
 assert(s(540,360,true,true,10).status==Status::Baseline);assert(s(890,380,true,true,10).clicks==1);
 assert(s(890,390,true,false,1,true).status==Status::Baseline);assert(s(1240,410,true,false,1,true).clicks==-1);
 assert(s(4096,420).status==Status::Invalid);assert(s(0,430,true,false,7).status==Status::Invalid);
 a.reset();assert(s(0,UINT32_MAX-20).status==Status::Baseline);assert(s(350,10).clicks==1);
 for(int i=0;i<1000;++i){a.reset();assert(s(i,0).clicks==0);assert(s(i+350,50).clicks==1);assert(s(i,100).clicks==-1);}
 std::cout<<"PASS: wrap, reverse, gap, invalid, half-turn, mode/profile reset, rollover, 1000 bidirectional trials\n";
}
