#include "replay.h"
#include <cassert>
#include <iostream>
int main(){
 ReplayCache cache;Command a={50,7,"dial"};
 assert(cache.classify(a,10,0,0,"boot")==Replay::New);cache.remember(a,10);
 assert(cache.classify(a,11,50,7,"dial")==Replay::RepeatCurrent);
 assert(cache.classify(a,11,75,8,"dashboard")==Replay::Superseded);
 Command b={75,7,"dial"};assert(cache.classify(b,12,50,7,"dial")==Replay::Conflict);
 Command c={75,7,"other"};assert(cache.classify(c,12,50,7,"dial")==Replay::New);
 assert(cache.classify(a,60011,50,7,"dial")==Replay::New);
 Command e={-3,8,"dial"};cache.remember(e,20);
 assert(cache.classify(e,21,100,9,"dial")==Replay::RepeatEvent);
 assert(endpointMatches(-3,100)&&endpointMatches(-2,0));assert(!endpointMatches(-3,75)&&!endpointMatches(-2,25));
 ReplayCache wrap;wrap.remember(a,0xfffffff0u);assert(wrap.classify(a,10,50,7,"dial")==Replay::RepeatCurrent);
 ReplayCache bounded;bounded.remember(a,0);for(uint32_t i=8;i<=39;i++){Command x={50,i,"dial"};bounded.remember(x,i);}assert(bounded.classify(a,40,50,7,"dial")==Replay::New);
 std::cout<<"PASS: replay identity, conflict, superseded, endpoint match, duplicate event, expiry, eviction, millis wrap\n";
}
