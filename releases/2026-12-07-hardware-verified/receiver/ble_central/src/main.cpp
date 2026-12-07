#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_system.h>
#include <atomic>
#include "settings.h"
#include "board.h"
#include "session.h"
#include "../../Receiver_v5/include/serial_frame.h"

namespace {
std::atomic<bool> paused{false}, pauseReceipt{false}, paired{false}, stopped{false};
std::atomic<NimBLERemoteCharacteristic*> notificationSource{nullptr};
std::atomic<bool> overflow{false};
QueueHandle_t ingress=nullptr;
KeplerBoard outputs;

void notified(NimBLERemoteCharacteristic* source,uint8_t* bytes,size_t length,bool){
  if(source!=notificationSource.load()||!ingress)return;
  for(size_t i=0;i<length;++i){
    if(xQueueSend(ingress,bytes+i,0)!=pdTRUE){overflow=true;return;}
  }
}

class Radio {
  NimBLEClient* client=nullptr;
  NimBLERemoteCharacteristic* writeChar=nullptr;
 public:
  uint32_t now()const{return millis();}
  bool connected()const{return client&&client->isConnected();}
  bool begin(){
    ingress=xQueueCreate(768,sizeof(uint8_t));
    if(!ingress)return false;
    NimBLEDevice::init("Kepler-Dial");
    NimBLEDevice::setMTU(185);
    client=NimBLEDevice::createClient();
    if(!client)return false;
    client->setConnectTimeout(4);
    client->setConnectionParams(12,24,0,180);
    auto scan=NimBLEDevice::getScan();scan->setActiveScan(true);scan->setMaxResults(48);
    return true;
  }
  bool discover(){
    if(paused)return false;
    auto scan=NimBLEDevice::getScan();
    auto results=scan->start(1,false);
    int selected=-1;
    for(int i=0;i<results.getCount();++i){
      auto dev=results.getDevice(i);
      if(!dev.isAdvertisingService(NimBLEUUID(ServiceUUID))||!dev.haveName()||dev.getName()!=DialName)continue;
      if(*DialAddress&&dev.getAddress().toString()!=DialAddress)continue;
      if(selected>=0){selected=-2;break;}
      selected=i;
    }
    bool ok=false;
    if(!paused&&selected>=0){
      auto dev=results.getDevice(selected);
      ok=client->connect(&dev,true);
    }
    scan->clearResults();
    if(!ok||paused)return false;
    auto service=client->getService(ServiceUUID);
    if(!service)return false;
    auto notifyChar=service->getCharacteristic(ResponseUUID);
    writeChar=service->getCharacteristic(CommandUUID);
    if(!notifyChar||!notifyChar->canNotify()||!writeChar||!writeChar->canWrite())return false;
    overflow=false;xQueueReset(ingress);notificationSource=notifyChar;
    return notifyChar->subscribe(true,notified,true);
  }
  bool disconnect(){
    notificationSource=nullptr;writeChar=nullptr;
    if(connected())client->disconnect();
    const uint32_t start=millis();
    while(connected()&&uint32_t(millis()-start)<350u)delay(5);
    overflow=false;if(ingress)xQueueReset(ingress);
    return !connected();
  }
  bool ask(const char* request,char* reply,size_t capacity){
    const bool closing=!strncmp(request,"APP RXCLOSE ",12);
    if(!connected()||!writeChar||overflow||(paused&&!closing))return false;
    char line[98];const int size=snprintf(line,sizeof(line),"%s\n",request);
    if(size<1||size>=int(sizeof(line)))return false;
    for(int sent=0;sent<size;){
      const int n=(size-sent>20)?20:size-sent;
      if(!writeChar->writeValue((const uint8_t*)line+sent,n,true))return false;
      sent+=n;
    }
    size_t used=0;const uint32_t start=millis();
    while(connected()&&!overflow&&(!paused||closing)&&uint32_t(millis()-start)<950u){
      uint8_t byte=0;
      if(xQueueReceive(ingress,&byte,pdMS_TO_TICKS(8))!=pdTRUE)continue;
      if(byte=='\n'){reply[used]=0;return used>0;}
      if(byte=='\r')continue;
      if(byte<32||byte>126||used+1>=capacity)return false;
      reply[used++]=char(byte);
    }
    return false;
  }
} radio;
kepler::Session<Radio,KeplerBoard> application(radio,outputs);

void centralTask(void*){
  if(!radio.begin()){
    Serial.println("ERR KEPLER BLE_INIT");stopped=true;vTaskDelete(nullptr);return;
  }
  bool detached=true,reported=false;
  for(;;){
    if(!detached){
      detached=radio.disconnect();
      if(!detached){
        if(!reported){Serial.println("ERR KEPLER DISCONNECT");reported=true;}
        delay(250);continue;
      }
      reported=false;
    }
    if(paused){
      stopped=true;
      delay(20);continue;
    }
    stopped=false;
    bool ok=radio.discover();
    const uint32_t token=1u+esp_random()%0x7ffffffeu;
    if(ok&&!paused)ok=application.open(token);
    paired=ok&&!paused;
    while(paired&&!paused&&radio.connected()){
      if(!application.service())break;
      delay(32);
    }


    application.close(paused&&radio.connected());
    detached=radio.disconnect();paired=false;
    if(paused&&detached)stopped=true;
    for(unsigned n=0;n<35&&!paused;++n)delay(20);
  }
}
void serialCommand(const char* line){
  if(!strcmp(line,"STATUS")){
    const char* state=paused&&stopped?"PAUSED":paired?"CONNECTED":"SCANNING";
    Serial.printf("KEPLER STATUS %s level=%d matrix=%d buzzer=%d\n",state,outputs.read(),
                  int(outputs.matrixAvailable()),int(outputs.soundAvailable()));
  }else if(!strcmp(line,"DIAG")){
    Serial.printf("KEPLER DIAG level=%d pwm=%u,%u,%u active_low=%d adc=%d mxshift=%d\n",
                  outputs.read(),outputs.pwm(0),outputs.pwm(1),outputs.pwm(2),
                  int(KeplerRgbActiveLow),outputs.ambient(),outputs.matrixShift());
  }else if(!strcmp(line,"ADC")){
    Serial.printf("KEPLER ADC %d\n",outputs.ambient());
  }else if(!strncmp(line,"MXSHIFT ",8)){
    int shift=0;char extra=0;
    if(sscanf(line+8,"%d %c",&shift,&extra)==1&&outputs.setMatrixShift(shift))
      Serial.printf("OK KEPLER MXSHIFT %d\n",shift);
    else Serial.println("ERR KEPLER MXSHIFT_RANGE");
  }else if(!strcmp(line,"PAUSE")){
    paused=true;pauseReceipt=true;
  }else if(!strcmp(line,"RESUME")){
    pauseReceipt=false;paused=false;Serial.println("OK KEPLER RESUME");
  }else Serial.println("ERR KEPLER COMMAND");
}
}

void setup(){
  Serial.begin(115200);outputs.begin();
  if(xTaskCreate(centralTask,"dial_ble",10240,nullptr,2,nullptr)!=pdPASS){
    stopped=paused=true;Serial.println("ERR KEPLER TASK_INIT");
  }
}
void loop(){
  outputs.service();
  static SerialFrame<32> input;
  for(unsigned n=0;n<32&&Serial.available();++n){
    const int c=Serial.read();if(c<0)break;
    auto event=input.feed(char(c));
    if(event==SerialFrame<32>::Complete)serialCommand(input.line);
    else if(event==SerialFrame<32>::Rejected)Serial.println("ERR KEPLER FRAME");
  }
  if(paused&&stopped&&pauseReceipt.exchange(false))Serial.println("OK KEPLER PAUSE");
  delay(1);
}
