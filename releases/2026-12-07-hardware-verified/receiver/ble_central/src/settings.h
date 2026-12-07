#pragma once

constexpr const char* DialAddress="";
constexpr const char* DialName="HapticDial-V2";
constexpr const char* ServiceUUID="6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr const char* CommandUUID="6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr const char* ResponseUUID="6e400003-b5a3-f393-e0a9-e50e24dcca9e";


#ifndef KEPLER_CDS_ENABLED
#define KEPLER_CDS_ENABLED 0
#endif
constexpr bool KeplerCdS=KEPLER_CDS_ENABLED!=0;

// Electrical polarity must match the actual LED circuit. Default preserves original.
#ifndef KEPLER_RGB_ACTIVE_LOW
#define KEPLER_RGB_ACTIVE_LOW 0
#endif
constexpr bool KeplerRgbActiveLow=KEPLER_RGB_ACTIVE_LOW!=0;
inline unsigned keplerDuty(int level){
  const unsigned duty=(unsigned(level)*255u+50u)/100u;
  return KeplerRgbActiveLow?255u-duty:duty;
}
// Offset is a cyclic physical-column correction, preserving all 72 pixels.
inline int keplerMatrixX(int x,int shift){return (x+shift+9)%9;}
