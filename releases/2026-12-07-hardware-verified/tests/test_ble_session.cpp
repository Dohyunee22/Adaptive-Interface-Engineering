#include "HapticKnobAutoTune.ino"
#include <cassert>
#include <string>
#include <cstdio>
static void tick(unsigned n){while(n--){testMicros+=1000;loop();}}
static std::string ask(const std::string& line,unsigned fragment=7){
  const std::string s=line+"\n";
  for(unsigned p=0;p<s.size();p+=fragment){
    unsigned n=std::min<size_t>(fragment,s.size()-p);
    blewire::bus.feed((const uint8_t*)s.data()+p,n);
  }
  tick(2);
  std::string result;uint32_t e=0;uint8_t bytes[blewire::Chunk];
  while(unsigned n=blewire::bus.peek(e,bytes)){assert(n<=20);result.append((char*)bytes,n);blewire::bus.delivered(e,n);}
  return result;
}
static std::string usb(const std::string& s){Serial.out.clear();Serial.input(s+"\n");tick(40);return Serial.out;}
static bool has(const std::string& s,const std::string& x){return s.find(x)!=std::string::npos;}
int main(){
  setup();Serial.input("STOP\n");tick(100);assert(!driveOn&&pins[PIN_EN]==LOW);
  blewire::bus.connected();tick(2);
  assert(ask("APP ID",1)=="APPID,WHITEUI-V2,BLE1\n"&&ask("APP ROUTE")=="APPROUTE,LOCAL\n");
  assert(ask("ARM")=="ERR BLE_APP_ONLY\n"&&ask("APP VOLT 1.8")=="ERR BLE_APP_ONLY\n"&&!driveOn);
  assert(has(ask("APP RXOPEN 45 66"),"ERR")&&has(ask("APP ROLE KEPLER"),"OK"));
  assert(has(ask("APP RXOPEN 45 66"),"OK")&&has(ask("APP ROUTE"),"BLE_KEPLER"));
  assert(has(ask("APP ROLE VIRTUAL"),"LOCKED"));
  assert(has(usb("APP RXLOCAL"),"ERR")&&has(usb("APP RXCLOSE 45"),"ERR"));
  assert(has(ask("APP RXSENS 45 2000 1 1"),"OK"));
  assert(ask("APP PIXELS").size()==7+144+1);
  assert(has(ask("APP STATUS"),",1,1,2000,1,1,1\nAPPEND,"));
  assert(has(ask("APP PAGE 8"),"OK")&&has(ask("APP ACTION 8 6"),"OK"));
  auto rx=accessible::receiverState(millis());assert(rx.request&&rx.target==25);
  const auto receipt=std::to_string(rx.request);
  assert(has(usb("APP RXACK 45 "+receipt+" 25"),"ERR"));
  assert(has(ask("APP RXACK 45 "+receipt+" 21"),"ERR"));
  assert(ask("APP LASTACK")=="APPLASTACK,0,0,-1\n");
  assert(has(ask("APP RXACK 45 "+receipt+" 25"),"OK"));
  assert(has(usb("APP LASTACK"),"APPLASTACK,45,"+receipt+",25"));
  for(int i=0;i<3;++i){tick(900);assert(has(ask("APP RXPING 45 -1"),"OK"));}
  assert(!accessible::snapshot().ambient);
  blewire::bus.lost();tick(2);
  assert(has(usb("APP ROUTE"),"APPROUTE,IDLE")&&has(usb("APP LASTACK"),"APPLASTACK,0,0,-1"));
  assert(!accessible::snapshot().audioAvailable&&!accessible::snapshot().matrixAvailable);
  blewire::bus.connected();tick(1);
  assert(has(ask("APP RXOPEN 46 45"),"ERR")&&ask("APP ROLE VIRTUAL")=="OK APP ROLE\n");
  assert(has(ask("APP RXOPEN 46 50"),"OK")&&has(usb("APP ROUTE"),"BLE_VIRTUAL"));
  assert(has(ask("APP RXSENS 45 99 1 1"),"ERR")&&has(ask("APP RXSENS 46 4096 1 1"),"ERR"));
  assert(has(ask("APP RXSENS 46 900 1 1"),"OK"));
  tick(2250);
  assert(has(ask("APP ROUTE"),"IDLE")&&!accessible::snapshot().ambient);
  assert(has(usb("APP RXLOCAL"),"OK")&&has(usb("APP ROUTE"),"LOCAL"));
  assert(has(usb("APP RXOPEN 47 30"),"OK")&&has(ask("APP ROUTE"),"APPROUTE,USB"));
  assert(has(ask("APP RXCLOSE 47"),"ERR")&&has(ask("APP RXSENS 47 500 1 1"),"ERR"));
  blewire::bus.lost();tick(1);
  assert(has(usb("APP ROUTE"),"APPROUTE,USB")&&!driveOn);
  puts("PASS GATT app-only RPC, 20-byte fragments, 2 roles+USB/SIL, ownership/isolation, validated ACK, independent ambient TTL, role resets, no motor write");
}
