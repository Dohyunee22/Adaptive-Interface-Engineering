#include "session_guard.h"
#include "replay.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <type_traits>
int main(){
 static_assert(std::is_trivially_copyable<Command>::value,"FreeRTOS queue item must be trivially copyable");
 SessionGuard g;
 assert(g.check("dial",0xfffffffeu)==SequenceResult::New);
 g.accept("dial",0xfffffffeu);
 assert(g.check("dial",0xfffffffeu)==SequenceResult::Repeat);
 assert(g.check("dial",0xffffffffu)==SequenceResult::New);
 g.accept("dial",0xffffffffu);assert(g.check("dial",0)==SequenceResult::New);
 g.accept("dial",0);assert(g.check("dial",0xffffffffu)==SequenceResult::Stale);
 assert(g.check("dial",0x80000000u)==SequenceResult::Stale);
 for(uint32_t i=1;i<100001;++i){assert(g.check("dial",i)==SequenceResult::New);g.accept("dial",i);assert(g.check("dial",i-1)==SequenceResult::Stale);}
 for(int i=0;i<15;++i){char src[24];snprintf(src,sizeof(src),"other%d",i);assert(g.check(src,7)==SequenceResult::New);g.accept(src,7);}
 assert(g.check("new",1)==SequenceResult::Full);assert(g.check("dial",100001)==SequenceResult::New);
 g.reset();assert(g.check("new",1)==SequenceResult::New);assert(g.check("dial",1)==SequenceResult::New);
 std::cout<<"PASS: session high-water 100000 forward+stale pairs, uint32 wrap, half-range, 16-source capacity, reset, queue copyability\n";
}
