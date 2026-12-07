#include "HapticKnobAutoTune.ino"
#include <cassert>
#include <cstdio>
#include <string>
void tick(unsigned n){while(n--){testMicros+=1000;loop();}}
int main(){
 setup();tick(200);assert(valid);assert(pins[PIN_EN]==LOW);
 for(const char* cmd:{"START","ARM","CAL","TUNE","PRECISION","COGSCAN","FIRE","VOLT 1.8","GAIN 100","STOP"}){
  Serial.out.clear();Serial.input(std::string(cmd)+"\n");tick(50);
  assert(pins[PIN_EN]==LOW&&pins[PIN_A]==LOW&&pins[PIN_B]==LOW&&pins[PIN_C]==LOW);
 }
 auto p=hk::defaults(9);assert(hk::referenceForce(9,p,.4f,0)<0);assert(hk::referenceForce(9,p,-.4f,0)>0);
 assert(hk::referenceForce(1,p,.4f,0)==0);assert(hk::referenceForce(2,p,.1f,0)!=0);
 Serial.out.clear();Serial.input("APP ID\n");tick(50);assert(Serial.out.find("APPID,WHITEUI-V2,BLE1")!=std::string::npos);
 simBusError=true;tick(100);assert(!valid&&pins[PIN_EN]==LOW);
 puts("PASS reference force, USB identity, I2C failure and disabled motor pins");
}
