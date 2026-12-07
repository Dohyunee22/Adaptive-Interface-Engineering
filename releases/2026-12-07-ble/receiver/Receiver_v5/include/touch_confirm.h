#pragma once
#include <stdint.h>


struct TouchConfirm {
 bool initialized=false, candidate=false, stable=false, armed=false;
 uint32_t changedAt=0;
 bool update(bool pressed,uint32_t now){
  if(!initialized){initialized=true;candidate=pressed;changedAt=now;return false;}
  if(pressed!=candidate){candidate=pressed;changedAt=now;return false;}
  if(uint32_t(now-changedAt)<50u)return false;
  if(!candidate){stable=false;armed=true;return false;}
  if(stable)return false;
  stable=true;
  if(!armed)return false;
  armed=false;return true;
 }
};
