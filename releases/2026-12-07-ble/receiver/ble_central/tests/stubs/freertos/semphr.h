#pragma once
using SemaphoreHandle_t=bool*;
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return new bool(true);}
inline int xSemaphoreTake(SemaphoreHandle_t s,unsigned){if(!*s)return 0;*s=false;return 1;}
inline void xSemaphoreGive(SemaphoreHandle_t s){*s=true;}
