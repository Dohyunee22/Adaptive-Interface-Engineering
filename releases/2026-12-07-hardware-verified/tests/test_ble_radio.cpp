#include <Arduino.h>
#include "BleRadio.h"
#include <cassert>
#include <string>
struct Done{};
static unsigned stage=0;
static std::string transmitted;
static FixtureEvent eventFor(uint16_t id){
  FixtureEvent event{};
#if defined(CONFIG_NIMBLE_ENABLED)
  event.conn_handle=id;
#else
  event.connect.conn_id=event.write.conn_id=event.disconnect.conn_id=id;
#endif
  return event;
}
static void poll(unsigned) {
  auto& s=BLEDevice::server;auto& r=s.service.rx;auto& tx=s.service.tx;
  auto event=eventFor(3);
  if(stage==0){
    assert(BLEDevice::starts==1&&BLEDevice::advertising.primary.uuid==bleradio::Service);
    assert(BLEDevice::advertising.scan.name=="HapticDial-V2"&&BLEDevice::advertising.primary.flags==6);
    s.cb->onConnect(&s,&event);assert(blewire::bus.link());
    r.data={'A','P','P',' ','I','D','\n'};r.cb->onWrite(&r,&event);
    uint32_t e;char line[blewire::MaxLine];assert(!blewire::bus.take(e,line));
    #if defined(CONFIG_NIMBLE_ENABLED)
    auto foreign=eventFor(4);tx.cb->onSubscribe(&tx,&foreign,1);
    r.cb->onWrite(&r,&event);assert(!blewire::bus.take(e,line));
    tx.cb->onSubscribe(&tx,&event,1);
#else
    tx.descriptor->setNotifications(true);
#endif
    r.cb->onWrite(&r,&event);
    assert(blewire::bus.take(e,line)&&std::string(line)=="APP ID");
    transmitted=std::string(42,'a')+"\n";blewire::bus.respond(e,transmitted.data(),transmitted.size());
    tx.failOnce=true;
  }else if(stage==1){assert(tx.delivered.empty());}
  else if(stage==4){
    std::string all;for(auto& piece:tx.delivered)all+=piece;
    assert(all==transmitted&&tx.delivered.size()==3);
    auto other=eventFor(4);
    s.cb->onConnect(&s,&other);assert(s.rejected==4);
    r.cb->onWrite(&r,&other);
    uint32_t e;char line[blewire::MaxLine];assert(!blewire::bus.take(e,line));
    s.cb->onDisconnect(&s,&other);assert(blewire::bus.link());
    s.cb->onDisconnect(&s,&event);assert(!blewire::bus.link());
  }else if(stage==5){assert(BLEDevice::starts==2);throw Done{};}
  ++stage;
}
int main(){delayHook=poll;try{bleradio::worker(nullptr);}catch(Done&){}
 assert(stage==5);puts("PASS radio adapter advertising/scanning payloads, CCCD requirement, callbacks, single peer and disconnect, congestion retry and LF fragmentation");}
