#pragma once
#include <stdint.h>
#include <string.h>
namespace RotaryWire {
constexpr int Modes=15;
constexpr uint32_t LeaseMs=2500u;
inline int encode(int mode,int value){return mode>=0&&mode<Modes&&value>=0&&value<=100 ? -2000-mode*101-value : 0;}
inline bool decode(int code,int& mode,int& value){if(code>-2000||code<-(2000+Modes*101-1))return false;int n=-code-2000;mode=n/101;value=n%101;return true;}
// Ownership is an application-level interlock, not authentication.
struct Owner {
 char source[24]={}; uint32_t at=0;
 void clear(){source[0]=0;}
 bool expire(uint32_t now){if(source[0]&&uint32_t(now-at)>=5000u){clear();return true;}return false;}
 bool allow(const char* who,bool query,uint32_t now){
  expire(now);
  if(!who||strncmp(who,"dial_",5)||strlen(who)<6||strlen(who)>=sizeof(source))return false;
  if(!source[0]&&query){memcpy(source,who,strlen(who)+1);at=now;}
  if(!source[0]||strcmp(source,who))return false;
  at=now;return true;
 }
};
struct Lease {
 bool active=false; uint32_t at=0; int mode=8,value=100;
 void set(int m,int v,uint32_t now){mode=m;value=v;at=now;active=true;}
 void clear(){active=false;}
 bool fresh(uint32_t now) const{return active&&uint32_t(now-at)<LeaseMs;}
};
}
