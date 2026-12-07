#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace exact {
constexpr unsigned Capacity=128, Pixels=72, Chunk=10;
constexpr uint32_t Lease=2200;
struct Note {uint16_t hz,ms;};
inline bool number(const char* p,uint32_t& value) {
  if(!p||!*p)return false;
  value=0;
  while(*p) {
    if(*p<'0'||*p>'9')return false;
    const unsigned digit=unsigned(*p++-'0');
    if(value>(UINT32_MAX-digit)/10u)return false;
    value=value*10u+digit;
  }
  return true;
}
inline int hex(char c) {
  if(c>='0'&&c<='9')return c-'0';
  if(c>='a'&&c<='f')return 10+c-'a';
  if(c>='A'&&c<='F')return 10+c-'A';
  return -1;
}
inline bool decodePixels(const char* p,uint8_t (&pixels)[Pixels]) {
  if(!p||strlen(p)!=Pixels*2)return false;
  for(unsigned i=0;i<Pixels;++i){
    const int a=hex(*p++), b=hex(*p++);
    if(a<0||b<0||16*a+b>60)return false;
    pixels[i]=uint8_t(16*a+b);
  }
  return true;
}



template<class Hardware> class Controller {
  Hardware& hw;
  Note staged[Capacity]{},playing[Capacity]{};
  uint32_t session=0,touched=0,revision=0,at=0;
  unsigned expected=0,received=0,count=0,index=0;
  bool revisionSeen=false,staging=false,ownsMatrix=false;
  bool fail(const char* reason) {char s[64];snprintf(s,sizeof(s),"ERR EXACT %s",reason);hw.reply(s);return false;}
  void receipt(const char* verb,uint32_t id) {
    char s[52];snprintf(s,sizeof(s),"XOK %s %lu",verb,(unsigned long)id);hw.reply(s);
  }
  void stopAudio() {
    count=index=received=expected=0; staging=false;
    hw.tone(0);
  }
  void release() {
    session=0;revisionSeen=false;
    stopAudio();
    if(ownsMatrix){ownsMatrix=false;hw.blank();}
  }
 public:
  explicit Controller(Hardware& hardware):hw(hardware){}
  bool owned()const{return session!=0;}
  void tick(uint32_t now) {
    if(session&&uint32_t(now-touched)>=Lease){release();return;}
    serviceAudio(now);
  }
  void serviceAudio(uint32_t now) {
    if(index>=count||uint32_t(now-at)<playing[index].ms)return;
    do {at+=playing[index++].ms;}
    while(index<count&&uint32_t(now-at)>=playing[index].ms);
    if(index==count){hw.tone(0);return;}
    if(!hw.tone(playing[index].hz)){stopAudio();fail("BUZZER");}
  }

  bool process(char* line,uint32_t now) {
    tick(now);
    char* save=nullptr;
    const char* prefix=strtok_r(line," ",&save);
    const char* cmd=strtok_r(nullptr," ",&save);
    auto nextToken=[&](){return strtok_r(nullptr," ",&save);};
    uint32_t owner=0,key=0;
    if(!prefix||strcmp(prefix,"X")||!cmd||!number(nextToken(),owner)||!owner)return fail("FORMAT");
    if(!strcmp(cmd,"OPEN")){
      if(nextToken()||(session&&owner!=session))return fail("OWNER");
      if(!session){stopAudio();revisionSeen=false;}
      session=owner;touched=now;receipt("OPEN",owner);return true;
    }
    if(!session||session!=owner)return fail("OWNER");
    if(!strcmp(cmd,"CLOSE")||!strcmp(cmd,"PING")){
      if(nextToken())return fail("FORMAT");
      if(!strcmp(cmd,"CLOSE"))release();else touched=now;
      receipt(cmd,owner);return true;
    }
    if(!number(nextToken(),key))return fail("FORMAT");
    if(!strcmp(cmd,"PIX")){
      uint8_t pixels[Pixels];
      if(!decodePixels(nextToken(),pixels)||nextToken())return fail("PIXELS");
      if(!hw.pixels(pixels))return fail("MATRIX_BUS");
      ownsMatrix=true;touched=now;receipt("PIX",key);return true;
    }
    if(!strcmp(cmd,"STOP")){
      if(nextToken() || (revisionSeen&&key!=revision&&uint32_t(key-revision)>=0x80000000u))return fail("REVISION");
      stopAudio();revisionSeen=true;revision=key;touched=now;receipt("STOP",key);return true;
    }
    if(!revisionSeen||revision!=key)return fail("REVISION");
    if(!strcmp(cmd,"BEGIN")){
      uint32_t n=0;
      if(!number(nextToken(),n)||nextToken()||n==0||n>Capacity)return fail("COUNT");
      if(!hw.readySound())return fail("BUZZER");

      staging=true;received=0;expected=n;
    } else if(!strcmp(cmd,"PART")){
      uint32_t offset=0;unsigned n=0;Note chunk[Chunk];
      if(!staging||!number(nextToken(),offset)||offset!=received)return fail("OFFSET");
      while(char* pair=nextToken()){
        char* separator=strchr(pair,':');uint32_t hz=0,ms=0;
        if(!separator||n==Chunk||received+n>=expected)return fail("CHUNK");
        *separator=0;
        if(!number(pair,hz)||!number(separator+1,ms)||hz>4000||!ms||ms>2000)return fail("NOTE");
        chunk[n++]={uint16_t(hz),uint16_t(ms)};
      }
      if(!n)return fail("CHUNK");
      memcpy(staged+received,chunk,n*sizeof(Note));received+=n;touched=now;
      char s[52];snprintf(s,sizeof(s),"XOK PART %lu %lu",(unsigned long)key,(unsigned long)offset);hw.reply(s);return true;
    } else if(!strcmp(cmd,"PLAY")){
      if(nextToken()||!staging||received!=expected)return fail("INCOMPLETE");
      memcpy(playing,staged,expected*sizeof(Note));count=expected;index=0;at=now;staging=false;
      if(!hw.tone(playing[0].hz)){stopAudio();return fail("BUZZER");}
    } else return fail("COMMAND");
    touched=now;receipt(cmd,key);return true;
  }
};
}
