#pragma once
#include <cassert>
#include <vector>
#include <cstring>
using QueueHandle_t=void*;
static bool queued=false,failQueue=false,queueDeleted=false;
static std::vector<uint8_t> mailboxBuffer;
inline QueueHandle_t xQueueCreate(unsigned capacity,size_t element){assert(capacity==1);mailboxBuffer.resize(element);return failQueue?nullptr:&mailboxBuffer;}
inline int xQueueReceive(QueueHandle_t handle,void*out,unsigned){assert(handle==&mailboxBuffer);if(!queued)return 0;std::memcpy(out,mailboxBuffer.data(),mailboxBuffer.size());queued=false;return 1;}
inline int xQueueOverwrite(QueueHandle_t handle,const void*in){assert(handle==&mailboxBuffer);std::memcpy(mailboxBuffer.data(),in,mailboxBuffer.size());queued=true;return 1;}
inline void vQueueDelete(QueueHandle_t){queueDeleted=true;}
