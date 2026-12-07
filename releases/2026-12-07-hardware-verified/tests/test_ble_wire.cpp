#include "BleWire.h"
#include <cassert>
#include <cstring>
#include <string>
int main(){
  blewire::Bus wire;uint32_t epoch=wire.connected(),taken=0;char line[blewire::MaxLine];uint8_t bytes[20];
  const std::string data="APP STA";
  wire.feed((const uint8_t*)data.data(),data.size());
  wire.lost();auto next=wire.connected();assert(next!=epoch&&!wire.take(taken,line));
  wire.feed((const uint8_t*)"APP ID\r\n",8);assert(wire.take(taken,line)&&taken==next&&!strcmp(line,"APP ID"));
  assert(!wire.respond(epoch,"OLD\n",4));
  std::string payload(95,'a');payload+='\n';
  assert(wire.respond(next,payload.data(),payload.size()));
  std::string copy;
  while(unsigned n=wire.peek(taken,bytes)){assert(n<=20);copy.append((const char*)bytes,n);wire.delivered(taken,n);}
  assert(copy==payload);
  wire.feed((const uint8_t*)"A\rPP ID\n",8);assert(wire.take(taken,line)&&!strcmp(line,"#"));
  wire.feed((const uint8_t*)"APP ID\nAPP ID\n",14);assert(wire.failure()&&!wire.take(taken,line));
  wire.lost();wire.connected();uint8_t wide[21]{};wire.feed(wide,21);assert(wire.failure());
  puts("PASS GATT packet backpressure, epoch reset, malformed writes and stale queued replies");
}
