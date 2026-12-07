#pragma once
#include <string>
#include <cassert>
#include <vector>
#include <cstdint>
struct NimBLEUUID {std::string s;explicit NimBLEUUID(const char* id):s(id){}};
struct NimBLEAddress {std::string toString(){return "ab:cd:ef:00:00:01";}};
inline unsigned mockDials=1;
struct NimBLEAdvertisedDevice {
  bool isAdvertisingService(const NimBLEUUID& u){return u.s=="6e400001-b5a3-f393-e0a9-e50e24dcca9e";}
  bool haveName(){return true;}
  std::string getName(){return "HapticDial-V2";}
  NimBLEAddress getAddress(){return {};}
};
struct NimBLEScanResults {
  int getCount(){return int(mockDials);}
  NimBLEAdvertisedDevice getDevice(unsigned){return {};}
};
struct NimBLEScan {
  void setActiveScan(bool x){assert(x);}
  void setMaxResults(uint8_t){}
  NimBLEScanResults start(uint32_t,bool){return {};}
  void clearResults(){}
};
struct NimBLERemoteCharacteristic;
using Callback=void(*)(NimBLERemoteCharacteristic*,uint8_t*,size_t,bool);
inline Callback callback=nullptr;
inline NimBLERemoteCharacteristic* notifies=nullptr;
bool mockWrite(const uint8_t*,size_t);
struct NimBLERemoteCharacteristic {
  bool rx;
  bool canWrite(){return rx;}
  bool canNotify(){return !rx;}
  bool subscribe(bool n,Callback cb,bool withResponse){assert(n&&withResponse&&!rx);callback=cb;notifies=this;return true;}
  bool writeValue(const uint8_t* bytes,size_t n,bool withResponse){assert(rx&&withResponse&&n<=20);return mockWrite(bytes,n);}
};
struct NimBLERemoteService {
  NimBLERemoteCharacteristic rx{true},tx{false};
  NimBLERemoteCharacteristic* getCharacteristic(const char* id){
    if(std::string(id)=="6e400002-b5a3-f393-e0a9-e50e24dcca9e")return &rx;
    if(std::string(id)=="6e400003-b5a3-f393-e0a9-e50e24dcca9e")return &tx;
    return nullptr;
  }
};
struct NimBLEClient {
  bool online=false;NimBLERemoteService service;
  void setConnectTimeout(uint8_t){}
  void setConnectionParams(uint16_t,uint16_t,uint16_t,uint16_t){}
  bool connect(NimBLEAdvertisedDevice*,bool){online=true;return true;}
  bool isConnected(){return online;}
  int disconnect(){online=false;return 0;}
  NimBLERemoteService* getService(const char* id){return std::string(id)=="6e400001-b5a3-f393-e0a9-e50e24dcca9e"?&service:nullptr;}
};
struct NimBLEDevice {
  static void init(const char*){}
  static void setMTU(uint16_t){}
  static NimBLEClient* createClient(){static NimBLEClient c;return &c;}
  static NimBLEScan* getScan(){static NimBLEScan s;return &s;}
};
