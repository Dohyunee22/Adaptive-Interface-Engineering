#pragma once
#include <stdint.h>
#include "dial_logic.h"
#include "report_hardware.h"
// Pure sensor input decoder; deliberately no motor control.
inline bool decodeAngle(uint8_t status, uint8_t hi, uint8_t lo, uint16_t &raw){
    if(ReportHardware::magnetHealth(status)!=ReportHardware::SensorHealth::Healthy) return false; // magnet detected, neither too weak nor too strong
    raw=(uint16_t(hi & 0x0fu)<<8)|lo;
    return true;
}
struct AngleInput {
    bool valid=false;
    uint32_t last=0;
    void reset(DialLogic &dial){valid=false;dial.initialized=false;dial.residual=0;dial.endpointResidual=0;}
    // Never infer travel across a failed sample, a long sample gap or an unavailable link.
    bool update(DialLogic &dial,uint16_t raw,uint32_t now,bool ready,bool reverse,int &clicks){
        clicks=0;
        if(raw>=ReportHardware::ANGLE_COUNTS || !ready){reset(dial);return false;}
        if(!valid || uint32_t(now-last)>100u) reset(dial);
        valid=true;last=now;
        double a=double(raw)*360.0/ReportHardware::ANGLE_COUNTS;
        if(reverse && raw!=0)a=360.0-a;
        if(!dial.angle(a,clicks)){reset(dial);return false;}
        return true;
    }
};
