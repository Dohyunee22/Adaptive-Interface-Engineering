#pragma once
#include <stdint.h>
// Report 4.2: ESP32-S3 sensor/display profile. No motor output interface.
namespace ReportHardware {
constexpr int SDA=8, SCL=9;
constexpr int LCD_CS=10, LCD_MOSI=11, LCD_SCK=12, LCD_DC=13, LCD_RST=14;
constexpr uint16_t LCD_WIDTH=240, LCD_HEIGHT=240;
constexpr uint8_t ANGLE_ADDRESS=0x36, STATUS_REGISTER=0x0B, RAW_REGISTER=0x0C;
constexpr uint16_t ANGLE_COUNTS=4096;
constexpr bool uniquePins(const int* pins, unsigned n, unsigned i=0, unsigned j=1){
 return i>=n ? true : j>=n ? uniquePins(pins,n,i+1,i+2) : pins[i]!=pins[j] && uniquePins(pins,n,i,j+1);
}
constexpr int pins[]={SDA,SCL,LCD_CS,LCD_MOSI,LCD_SCK,LCD_DC,LCD_RST};
static_assert(uniquePins(pins,7),"Sensor/display pin collision");
enum class SensorHealth { Waiting, ReadFailed, MagnetMissing, MagnetWeak, MagnetStrong, MagnetInvalid, Healthy, Stale };
inline SensorHealth magnetHealth(uint8_t status){
 if(!(status&0x20u))return SensorHealth::MagnetMissing;
 if((status&0x18u)==0x18u)return SensorHealth::MagnetInvalid;
 if(status&0x10u)return SensorHealth::MagnetWeak;
 if(status&0x08u)return SensorHealth::MagnetStrong;
 return SensorHealth::Healthy;
}
inline const char* healthName(SensorHealth h){
 switch(h){
 case SensorHealth::Waiting:return "WAITING";
 case SensorHealth::ReadFailed:return "I2C_ERROR";
 case SensorHealth::MagnetMissing:return "NO_MAGNET";
 case SensorHealth::MagnetWeak:return "MAGNET_WEAK";
 case SensorHealth::MagnetStrong:return "MAGNET_STRONG";
 case SensorHealth::MagnetInvalid:return "MAGNET_INVALID";
 case SensorHealth::Healthy:return "OK";
 case SensorHealth::Stale:return "STALE";
 }
 return "UNKNOWN";
}
}
