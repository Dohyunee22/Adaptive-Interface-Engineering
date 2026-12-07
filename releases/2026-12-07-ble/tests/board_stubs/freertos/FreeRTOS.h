#pragma once
#include <cassert>
#define pdMS_TO_TICKS(v) (v)
#define pdTRUE 1
#define pdPASS 1
#include <cstdint>
struct portMUX_TYPE {bool locked=false;};
#define portMUX_INITIALIZER_UNLOCKED {}
inline void portENTER_CRITICAL(portMUX_TYPE* m){assert(!m->locked);m->locked=true;}
inline void portEXIT_CRITICAL(portMUX_TYPE* m){assert(m->locked);m->locked=false;}
struct StaticTask_t{};
using StackType_t=uint8_t;
