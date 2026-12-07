#pragma once
#include <cassert>
#include <cstring>
using TaskHandle_t=void*;
static void(*workerEntry)(void*)=nullptr;
static void(*delayHook)(unsigned)=nullptr;
static bool failTask=false;
inline void vTaskDelete(void*){assert(false);}
inline int xTaskCreatePinnedToCore(void(*w)(void*),const char*name,unsigned bytes,void*arg,unsigned prio,TaskHandle_t* handle,int core){
  assert(std::strcmp(name,"round_lcd")==0 && bytes==6144 && arg==nullptr && prio==1 && handle && core==0);
  workerEntry=w;
  return !failTask;
}
inline void vTaskDelay(unsigned d){if(delayHook)delayHook(d);}
static void(*appTestEntry)(void*)=nullptr;
static void(*serialTestEntry)(void*)=nullptr;
inline TaskHandle_t xTaskCreateStaticPinnedToCore(void(*fn)(void*),const char* name,unsigned bytes,void* arg,unsigned priority,StackType_t* stack,StaticTask_t* storage,int core){
  assert(bytes>=2048 && arg==nullptr && priority==1 && stack && storage && core==0);
  if(!std::strcmp(name,"haptic_tx"))serialTestEntry=fn;
  else {assert(!std::strcmp(name,"access_app"));appTestEntry=fn;}
  return storage;
}
