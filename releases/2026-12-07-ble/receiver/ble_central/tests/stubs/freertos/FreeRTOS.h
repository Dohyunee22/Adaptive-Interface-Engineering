#pragma once
#include <cstddef>
constexpr int pdPASS=1,pdTRUE=1;
inline unsigned pdMS_TO_TICKS(unsigned ms){return ms;}
inline int xTaskCreate(void(*)(void*),const char*,unsigned,void*,unsigned,void*){return pdPASS;}
inline void vTaskDelete(void*){}
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(portMUX_TYPE*){}
inline void portEXIT_CRITICAL(portMUX_TYPE*){}
