#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <cassert>
#if defined(CONFIG_NIMBLE_ENABLED)
struct ble_gap_conn_desc {uint16_t conn_handle;};
using FixtureEvent=ble_gap_conn_desc;
#else
struct esp_ble_gatts_cb_param_t {struct Link {uint16_t conn_id;}; Link connect{},disconnect{},write{};};
using FixtureEvent=esp_ble_gatts_cb_param_t;
#endif
struct BLEUUID {std::string id;explicit BLEUUID(const char* s):id(s){}};
struct BLEAdvertisementData {
  int flags=0;std::string name,uuid;
  void setFlags(int x){flags=x;}void setCompleteServices(BLEUUID s){uuid=s.id;}void setName(const char* s){name=s;}
};
struct BLEAdvertising {
  BLEAdvertisementData primary,scan;
  void setAdvertisementData(BLEAdvertisementData& d){primary=d;}
  void setScanResponseData(BLEAdvertisementData& d){scan=d;}
  void setScanResponse(bool b){assert(b);}
};
struct BLEServer;struct BLECharacteristic;
struct BLEServerCallbacks {
  virtual void onConnect(BLEServer*,FixtureEvent*){}
  virtual void onDisconnect(BLEServer*,FixtureEvent*){}
};
struct BLECharacteristicCallbacks {
  enum Status {SUCCESS_NOTIFY,ERROR_GATT};
  virtual void onWrite(BLECharacteristic*,FixtureEvent*){}
#if defined(CONFIG_NIMBLE_ENABLED)
  virtual void onSubscribe(BLECharacteristic*,ble_gap_conn_desc*,uint16_t){}
#endif
  virtual void onStatus(BLECharacteristic*,Status,uint32_t){}
};
struct BLE2902 {
  bool enabled=false;
  bool getNotifications(){return enabled;}void setNotifications(bool e){enabled=e;}
};
struct BLECharacteristic {
  static constexpr unsigned PROPERTY_WRITE=2,PROPERTY_NOTIFY=8;
  std::vector<uint8_t> data;std::vector<std::string> delivered;bool failOnce=false;BLE2902* descriptor=nullptr;BLECharacteristicCallbacks* cb=nullptr;
  void setCallbacks(BLECharacteristicCallbacks* callbacks){cb=callbacks;}
  uint8_t* getData(){return data.data();}size_t getLength()const{return data.size();}
  void setValue(uint8_t* p,size_t n){data.assign(p,p+n);}
  void addDescriptor(BLE2902* d){descriptor=d;}
  void notify(){
    #if !defined(CONFIG_NIMBLE_ENABLED)
    assert(descriptor&&descriptor->enabled);
#else
    assert(!descriptor);
#endif
    assert(data.size()<=20);
    if(failOnce){failOnce=false;cb->onStatus(this,BLECharacteristicCallbacks::ERROR_GATT,1);return;}
    delivered.emplace_back(data.begin(),data.end());cb->onStatus(this,BLECharacteristicCallbacks::SUCCESS_NOTIFY,0);
  }
};
struct BLEService {
  BLECharacteristic rx,tx;
  BLECharacteristic* createCharacteristic(const char* uuid,unsigned flags){
    if(flags==BLECharacteristic::PROPERTY_WRITE){assert(std::string(uuid).substr(4,4)=="0002");return &rx;}
    assert(flags==BLECharacteristic::PROPERTY_NOTIFY&&std::string(uuid).substr(4,4)=="0003");return &tx;
  }
  void start(){}
};
struct BLEServer {
  BLEServerCallbacks* cb=nullptr;BLEService service;int rejected=-1;
  void setCallbacks(BLEServerCallbacks* c){cb=c;}
  BLEService* createService(const char* uuid){assert(std::string(uuid).substr(4,4)=="0001");return &service;}
  void disconnect(uint16_t id){rejected=id;}
};
struct BLEDevice {
  static inline BLEServer server;static inline BLEAdvertising advertising;static inline int starts=0;
  static void init(const char* name){assert(std::string(name)=="HapticDial-V2");}
  static bool getInitialized(){return true;}
  static BLEServer* createServer(){return &server;}static BLEAdvertising* getAdvertising(){return &advertising;}
  static void startAdvertising(){++starts;}
};
