#pragma once
#include <stdint.h>
#include <string.h>


enum class SequenceResult { New, Repeat, Stale, Full };
struct SessionGuard {
 struct Entry { char source[24]; uint32_t seq; bool used; };
 Entry entries[16]={};
 void reset(){for(auto &e:entries)e.used=false;}
 SequenceResult check(const char* source,uint32_t seq) const {
  bool free=false;
  for(const auto &e:entries){
   if(!e.used){free=true;continue;}
   if(strcmp(e.source,source))continue;
   uint32_t delta=seq-e.seq;
   if(!delta)return SequenceResult::Repeat;
   return delta<0x80000000u?SequenceResult::New:SequenceResult::Stale;
  }
  return free?SequenceResult::New:SequenceResult::Full;
 }
 void accept(const char* source,uint32_t seq){
  for(auto &e:entries)if(e.used&&!strcmp(e.source,source)){e.seq=seq;return;}
  for(auto &e:entries)if(!e.used){strncpy(e.source,source,sizeof(e.source)-1);e.source[sizeof(e.source)-1]=0;e.seq=seq;e.used=true;return;}
 }
};
