#include <cassert>
#include <cstdio>
#include <cstring>
#include "logic.h"
int main(){
 for(int i=0;i<5;i++)assert(nearestLevel(i*25)==i+1);
 for(int n=0;n<=100;n++){assert(stepContinuous(n,1)==(n<100?n+1:100));assert(stepContinuous(n,-1)==(n>0?n-1:0));assert(dutyFor(n)>=0&&dutyFor(n)<=255);assert(nearestLevel(n)>=1&&nearestLevel(n)<=5);if(n)assert(dutyFor(n)>=dutyFor(n-1));}
 assert(dutyFor(0)==0&&dutyFor(50)==128&&dutyFor(100)==255);const char* ok[]={"{}"," {\"value\":50} ","{\"a\":{\"b\":1}}","{\"a\":\"}\"}"};
 for(auto x:ok)assert(singleJsonObject(x,strlen(x)));
 const char* bad[]={"","[]","{}{}","{}x","{","{\"a\":\"}"};
 for(auto x:bad)assert(!singleJsonObject(x,strlen(x)));
 const char nul[]={'{','}',0,'x'};assert(!singleJsonObject(nul,sizeof(nul)));
 puts("PASS: JSON framing 11 cases");puts("PASS: 101 brightness values, level metadata, boundary and duty tests");}
