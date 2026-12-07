#pragma once
inline int dutyFor(int value){return (value*255+50)/100;}

inline int nearestLevel(int value){return (value+12)/25+1;}
inline int stepContinuous(int value,int dir){int t=value+(dir>0?1:dir<0?-1:0);return t<0?0:t>100?100:t;}

#include <stddef.h>

inline bool jsonSpace(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
inline bool singleJsonObject(const char* s,size_t n){
 size_t i=0;while(i<n&&jsonSpace(s[i]))++i;if(i==n||s[i]!='{')return false;
 unsigned depth=0;bool quoted=false,escaped=false;
 for(;i<n;++i){char c=s[i];if(!c)return false;
  if(quoted){if(escaped){escaped=false;continue;}if(c=='\\')escaped=true;else if(c=='"')quoted=false;continue;}
  if(c=='"'){quoted=true;continue;}if(c=='{')++depth;else if(c=='}'){if(!depth)return false;if(--depth==0){++i;while(i<n&&jsonSpace(s[i]))++i;return i==n;}}
 }return false;
}
