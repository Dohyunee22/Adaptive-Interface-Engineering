#pragma once
// Input-only adapter for recorded angle samples. No IO or actuator API.
#include "angle_input.h"
namespace AnglePort {
enum class Status { Invalid=0, Baseline=1, Tracking=2 };
struct Event { Status status; int clicks; bool motion; };
class Adapter {
    AngleInput source; DialLogic dial;
    bool tracking=false, bright=false, reversed=false;
    int profile=10; uint32_t last=0; uint16_t motionRef=0;
public:
    void reset(){ source.reset(dial); tracking=false; }
    Event sample(int raw, uint32_t ms, bool valid, bool brightness=false,
                 int step=1, bool reverse=false){
        if(!valid || raw<0 || raw>=4096 || (step!=1&&step!=10&&step!=25)){
            reset();return {Status::Invalid,0,false};
        }
        const int nextProfile=brightness?step:10;
        const bool baseline=!tracking || uint32_t(ms-last)>100u ||
            bright!=brightness || profile!=nextProfile || reversed!=reverse;
        if(baseline){reset();motionRef=uint16_t(raw);}
        bright=brightness;profile=nextProfile;reversed=reverse;
        dial.value=50;dial.step=profile;
        int clicks=0;
        if(!source.update(dial,uint16_t(raw),ms,true,reverse,clicks)){
            reset();return {Status::Invalid,0,false};
        }
        tracking=true;last=ms;
        if(baseline)return {Status::Baseline,0,false};
        int d=raw-int(motionRef);if(d>2048)d-=4096;if(d< -2048)d+=4096;
        bool moved=(d>=6||d<=-6);if(moved)motionRef=uint16_t(raw);
        return {Status::Tracking,clicks,moved};
    }
};
}
