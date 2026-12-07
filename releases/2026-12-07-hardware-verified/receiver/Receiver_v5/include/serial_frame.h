#pragma once
#include <stddef.h>

template<size_t N> struct SerialFrame {
 char line[N]={};size_t used=0;bool invalid=false,cr=false;
 enum Result { Waiting, Complete, Rejected, Empty };
 Result feed(char c){
  if(c=='\n'){
   Result result=invalid?Rejected:(used?Complete:Empty);
   line[used]='\0';used=0;invalid=false;cr=false;return result;
  }
  if(invalid)return Waiting;
  if(cr||c=='\0'){invalid=true;return Waiting;}
  if(c=='\r'){cr=true;return Waiting;}
  if(used+1>=N){invalid=true;return Waiting;}
  line[used++]=c;return Waiting;
 }
};
