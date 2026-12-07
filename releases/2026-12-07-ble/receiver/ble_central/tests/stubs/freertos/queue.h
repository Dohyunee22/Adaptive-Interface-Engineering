#pragma once
#include "FreeRTOS.h"
#include <deque>
#include <vector>
#include <cstring>
#include <cstdint>
struct FakeQueue {size_t capacity,item;std::deque<std::vector<uint8_t>> data;};
using QueueHandle_t=FakeQueue*;
inline QueueHandle_t xQueueCreate(unsigned cap,unsigned item){return new FakeQueue{cap,item,{}};}
inline int xQueueSend(QueueHandle_t q,const void* value,unsigned){
  if(q->data.size()>=q->capacity)return 0;
  const auto* p=static_cast<const uint8_t*>(value);q->data.emplace_back(p,p+q->item);return 1;
}
inline int xQueueReceive(QueueHandle_t q,void* value,unsigned wait){
  if(q->data.empty()){simMs+=wait;return 0;}
  memcpy(value,q->data.front().data(),q->item);q->data.pop_front();return 1;
}
inline void xQueueOverwrite(QueueHandle_t q,const void* p){q->data.clear();xQueueSend(q,p,0);}
inline void xQueueReset(QueueHandle_t q){q->data.clear();}
