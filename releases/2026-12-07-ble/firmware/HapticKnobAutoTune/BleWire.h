#pragma once
#include "SerialOutput.h"
#include <cstdio>
#include <cstring>
namespace blewire {
constexpr unsigned Chunk=20, MaxLine=96, MaxReply=1216;
struct Bus {
  hk::OutputLock lock;
  uint32_t epoch=0;
  bool online=false,ready=false,invalid=false,cr=false,reset=false;
  char line[MaxLine]{},pending[MaxLine]{},reply[MaxReply]{};
  unsigned length=0,size=0,sent=0;
  void clear(){length=size=sent=0;ready=invalid=cr=reset=false;}
  uint32_t connected(){hk::OutputGuard g(lock);clear();online=true;if(!++epoch)++epoch;return epoch;}
  void lost(){hk::OutputGuard g(lock);online=false;clear();}
  uint32_t link(){hk::OutputGuard g(lock);return online&&!reset?epoch:0;}
  bool failure(){hk::OutputGuard g(lock);return reset;}
  void feed(const uint8_t* data,unsigned n){
    hk::OutputGuard g(lock);
    if(!online||reset)return;
    if(!data||!n||n>Chunk){reset=true;return;}
    for(unsigned i=0;i<n;++i){
      const char c=char(data[i]);
      if(ready){reset=true;return;}
      if(c=='\n'){
        if(!length&&!invalid){cr=false;continue;}
        line[length]=0;
        if(invalid)std::strcpy(pending,"#");
        else std::memcpy(pending,line,length+1);
        ready=true;length=0;invalid=cr=false;
      }else if(cr||c==0||c<32||c>126){
        if(c=='\r'&&!cr)cr=true;else invalid=true;
      }else if(length+1>=MaxLine)invalid=true;
      else line[length++]=c;
    }
  }
  bool take(uint32_t& e,char (&out)[MaxLine]){
    hk::OutputGuard g(lock);
    if(!online||reset||!ready||size)return false;
    e=epoch;std::memcpy(out,pending,sizeof(pending));ready=false;return true;
  }
  bool respond(uint32_t e,const char* data,unsigned n){
    hk::OutputGuard g(lock);
    if(!online||reset||epoch!=e||size)return false;
    if(!n||n>MaxReply||data[n-1]!='\n'){reset=true;return false;}
    std::memcpy(reply,data,n);size=n;sent=0;return true;
  }
  unsigned peek(uint32_t& e,uint8_t (&dst)[Chunk]){
    hk::OutputGuard g(lock);
    if(!online||reset||!size)return 0;
    e=epoch;unsigned n=size-sent;if(n>Chunk)n=Chunk;
    std::memcpy(dst,reply+sent,n);return n;
  }
  void delivered(uint32_t e,unsigned n){
    hk::OutputGuard g(lock);
    if(!online||epoch!=e||!n||n>size-sent)return;
    sent+=n;if(sent==size)sent=size=0;
  }
};
static Bus bus;
struct Sink {
  uint32_t epoch;
  bool enqueuePacket(const char* data,size_t n){return bus.respond(epoch,data,n);}
  bool enqueue(const char* line){
    char s[200];int n=snprintf(s,sizeof s,"%s\n",line);
    return n>0&&unsigned(n)<sizeof s&&enqueuePacket(s,unsigned(n));
  }
};
}
