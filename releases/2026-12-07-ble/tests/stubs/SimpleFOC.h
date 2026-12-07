#pragma once
#include "Arduino.h"
#include "Wire.h"
#include <cmath>

enum Direction { CW = 1, CCW = -1, UNKNOWN = 0 };
inline bool followField=false;
inline int simPP=7,simDir=1;
inline float simElec=0,lastSimPhase=0,simPhaseDistortion=0;
struct BLDCDriver3PWM{
 int e;float voltage_power_supply=0,voltage_limit=0,pwm_frequency=0;
 float a=0,b=0,c=0;bool enabled=false;
 BLDCDriver3PWM(int,int,int,int en):e(en){}
 int init(){return 1;}void enable(){enabled=true;digitalWrite(e,HIGH);}void disable(){enabled=false;digitalWrite(e,LOW);a=b=c=0;}
 void setPwm(float A,float B,float C){a=A;b=B;c=C;if(enabled&&followField){float al=(2*A-B-C)/3,be=(B-C)/std::sqrt(3.f);if(std::hypot(al,be)>0.015f){float phi=std::atan2(be,al);simElec+=std::remainder(phi-lastSimPhase,float(2*PI));lastSimPhase=phi;simAngle=simDir*(simElec+simPhaseDistortion*std::sin(simElec))/simPP;}}}
};
