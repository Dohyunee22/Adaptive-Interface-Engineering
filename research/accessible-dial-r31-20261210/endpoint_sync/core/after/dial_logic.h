#pragma once
#include <cmath>
#include <algorithm>
#include <stdint.h>
#include "calm_input.h"
struct DialLogic {
    int value=0, step=1;
    double previous=0, residual=0, endpointResidual=0;
    bool initialized=false;
    uint32_t syncRevision=0; // Changes only on authoritative rebase/profile reset.
    void sync(int actual){ ++syncRevision; value=actual; residual=0; endpointResidual=0; initialized=false; }
    // A routine read of the same applied value must not reset angle accumulation.
    void observe(int oldActual,int newActual,bool sameSession){if(!sameSession||oldActual!=newActual)sync(newActual);}
    bool profile(int s){ if(s!=1 && s!=10 && s!=25) return false; ++syncRevision; step=s; residual=0; endpointResidual=0; initialized=false; return true; }
    // Target changes caused by local clicks preserve inward fractional travel.
    // A saturated target discards outward travel, including overshoot from the last sample.
    void observeTarget(int target){
        if(value!=target)endpointResidual=0;
        value=target;
        if((value==100&&residual>0)||(value==0&&residual<0))residual=0;
    }
    int move(int clicks) const {
        int v=value;
        for(int i=0;i<std::min(100, std::abs(std::max(-100, std::min(100, clicks))));++i){
            v=clicks>0?std::min(100,(v/step+1)*step):std::max(0,((v+step-1)/step-1)*step);
        }
        return v;
    }
    double anglePerIncrement() const { return step==1 ? CalmInput::FineDegrees : CalmInput::MenuDegrees; }
    // Serial angle samples only. No physical force or motor outputs.
    bool angle(double a,int &clicks){
        clicks=0;
        if(!std::isfinite(a)||a<0||a>=360)return false;
        if(!initialized){previous=a;initialized=true;return true;}
        double d=a-previous; previous=a;
        if(d>180)d-=360;
        if(d< -180)d+=360;
        if(std::abs(d)==180){residual=0;endpointResidual=0;return false;}
        if(d==0)return true; // Still samples must not discard end-stop accumulation.
        if((value==100&&d>0)||(value==0&&d<0)){
            residual=0;endpointResidual+=d;
            clicks=static_cast<int>(endpointResidual/30.0);
            endpointResidual-=clicks*30.0;return true;
        }
        // Outward end-stop travel must never delay a reversal.
        endpointResidual=0;
        residual+=d;
        const double unit=anglePerIncrement();
        // Small epsilon absorbs binary rounding at exact increment boundaries.
        clicks=static_cast<int>((residual+(residual>=0?1e-9:-1e-9))/unit);
        residual-=clicks*unit;
        if(std::abs(residual)<1e-9)residual=0;

        return true;
    }
};
