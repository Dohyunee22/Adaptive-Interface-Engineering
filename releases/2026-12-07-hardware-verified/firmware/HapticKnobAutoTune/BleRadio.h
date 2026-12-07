#pragma once
#include "BleWire.h"


#if defined(ARDUINO_ARCH_ESP32) && (defined(ESP_PLATFORM) || defined(ESP32) || defined(HAPTIC_BLE_BOARD_TEST))
#include <BLEDevice.h>

#if defined(CONFIG_NIMBLE_ENABLED) && !defined(CONFIG_BLUEDROID_ENABLED)
#define HAPTIC_RADIO_NIMBLE 1
#else
#include <BLE2902.h>
#endif
#include <atomic>
namespace bleradio {
constexpr char Service[]="6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char Rx[]="6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char Tx[]="6e400003-b5a3-f393-e0a9-e50e24dcca9e";
static std::atomic<int> peer{-1};
static std::atomic<bool> advertise{false},accepted{false};
static std::atomic<int> phase{0};
inline const char* status(){int p=phase.load();return p<0?"ERROR":peer.load()>=0?"CONNECTED":p==1?"ADVERTISING":"STARTING";}
inline void failed(){phase=-1;vTaskDelete(nullptr);}
static BLEServer* server=nullptr;
static BLECharacteristic* tx=nullptr;
#if defined(HAPTIC_RADIO_NIMBLE)
using RadioEvent = ble_gap_conn_desc;
inline int connectId(const RadioEvent& event){return event.conn_handle;}
inline int disconnectId(const RadioEvent& event){return event.conn_handle;}
inline int writerId(const RadioEvent& event){return event.conn_handle;}
static std::atomic<bool> subscribed{false};
inline bool notifications(){return subscribed.load();}
inline void resetSubscription(){subscribed=false;}
#else
using RadioEvent = esp_ble_gatts_cb_param_t;
inline int connectId(const RadioEvent& event){return event.connect.conn_id;}
inline int disconnectId(const RadioEvent& event){return event.disconnect.conn_id;}
inline int writerId(const RadioEvent& event){return event.write.conn_id;}
static BLE2902* descriptor=nullptr;
inline bool notifications(){return descriptor->getNotifications();}
inline void resetSubscription(){descriptor->setNotifications(false);}
#endif
struct Connections : BLEServerCallbacks {
  void onConnect(BLEServer* server,RadioEvent* event) override {
    const int id=connectId(*event);
    int expected=-1;
    if(!peer.compare_exchange_strong(expected,id)){server->disconnect(id);return;}
    resetSubscription();
    blewire::bus.connected();
  }
  void onDisconnect(BLEServer*,RadioEvent* event) override {
    int id=disconnectId(*event);
    if(peer.compare_exchange_strong(id,-1)){resetSubscription();blewire::bus.lost();advertise=true;}
  }
};
struct Input : BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c,RadioEvent* event) override {
    if(peer.load()==writerId(*event) && notifications())
      blewire::bus.feed(c->getData(),c->getLength());
  }
};
struct Output : BLECharacteristicCallbacks {
#if defined(HAPTIC_RADIO_NIMBLE)
  void onSubscribe(BLECharacteristic*,ble_gap_conn_desc* connection,uint16_t value) override {
    if(peer.load()==connection->conn_handle)subscribed=(value&1u)!=0;
  }
#endif
  void onStatus(BLECharacteristic*,Status status,uint32_t) override {accepted=(status==SUCCESS_NOTIFY);}
};
inline void worker(void*){
  BLEDevice::init("HapticDial-V2");
  if(!BLEDevice::getInitialized()){failed();return;}
  server=BLEDevice::createServer();
  static Connections connections;static Input input;static Output output;
  if(!server){failed();return;}
  server->setCallbacks(&connections);
  auto svc=server->createService(Service);
  if(!svc){failed();return;}
  auto rx=svc->createCharacteristic(Rx,BLECharacteristic::PROPERTY_WRITE);
  tx=svc->createCharacteristic(Tx,BLECharacteristic::PROPERTY_NOTIFY);
  if(!rx||!tx){failed();return;}
#if !defined(HAPTIC_RADIO_NIMBLE)
  descriptor=new BLE2902();
  tx->addDescriptor(descriptor);
#endif
  rx->setCallbacks(&input);tx->setCallbacks(&output);
  svc->start();
  auto advertising=BLEDevice::getAdvertising();


  BLEAdvertisementData primary, scanResponse;
  primary.setFlags(0x06);primary.setCompleteServices(BLEUUID(Service));
  scanResponse.setName("HapticDial-V2");
  advertising->setAdvertisementData(primary);
  advertising->setScanResponseData(scanResponse);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();phase=1;
  unsigned failures=0;
  for(;;){
    if(advertise.exchange(false)&&peer.load()<0){failures=0;BLEDevice::startAdvertising();}
    uint32_t epoch=0;uint8_t bytes[blewire::Chunk];
    const unsigned n=blewire::bus.peek(epoch,bytes);
    if(n){
      accepted=false;tx->setValue(bytes,n);tx->notify();
      if(accepted.load()){blewire::bus.delivered(epoch,n);failures=0;}
      else ++failures;
    }
    if((blewire::bus.failure()||failures>=50)&&peer.load()>=0){
      server->disconnect(uint16_t(peer.load()));failures=0;
    }
    vTaskDelay(pdMS_TO_TICKS(5)+1);
  }
}
inline bool begin(){
  TaskHandle_t handle=nullptr;
  bool ok=xTaskCreatePinnedToCore(worker,"haptic_ble",7168,nullptr,1,&handle,0)==pdPASS;
  if(!ok)phase=-1;return ok;
}
}
#else
namespace bleradio {inline bool begin(){return true;}inline const char* status(){return "HOST";}}
#endif
