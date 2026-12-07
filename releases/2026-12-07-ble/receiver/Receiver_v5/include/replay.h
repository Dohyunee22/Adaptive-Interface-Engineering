#pragma once
#include <stdint.h>
#include <string.h>
struct Command { int value; uint32_t seq; char source[24]; uint32_t epoch; Command(int v=0,uint32_t n=0,const char* src="",uint32_t e=0):value(v),seq(n),source{},epoch(e){if(src){strncpy(source,src,sizeof(source)-1);}} };
enum class Replay { New, RepeatCurrent, Superseded, Conflict, RepeatEvent };
struct ReplayCache {
 struct Entry { Command command; uint32_t time; bool used; };
 Entry entries[32]={}; unsigned next=0;
 Replay classify(const Command& c, uint32_t now, int currentValue, uint32_t currentSeq, const char* currentSource) const {
  for(const auto& s:entries){
   if(!s.used || uint32_t(now-s.time)>60000UL || s.command.seq!=c.seq || strcmp(s.command.source,c.source))continue;
   if(s.command.value!=c.value)return Replay::Conflict;
   if(c.value<0)return Replay::RepeatEvent;
   if(currentValue!=c.value || currentSeq!=c.seq || strcmp(currentSource,c.source))return Replay::Superseded;
   return Replay::RepeatCurrent;
  }
  return Replay::New;
 }
 void remember(const Command& c,uint32_t now){entries[next]={c,now,true};next=(next+1)%32;}
};
inline bool endpointMatches(int commandValue,int currentValue){return (commandValue==-2&&currentValue==0)||(commandValue==-3&&currentValue==100);}
