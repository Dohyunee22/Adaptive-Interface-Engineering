
#include "HapticKnobAutoTune.ino"
#include <iostream>
#include <string>
static void advanceMs(unsigned n){while(n--){testMicros+=1000;loop();}}
int main(){
  setup();Serial.input("STOP\n");advanceMs(150);
  std::string s;
  while(std::getline(std::cin,s)){
    Serial.out.clear();
    if(s=="@connect"){blewire::bus.connected();advanceMs(1);}
    else if(s=="@disconnect"){blewire::bus.lost();advanceMs(1);}
    else if(s.rfind("@wait ",0)==0)advanceMs(std::stoul(s.substr(6)));
    else if(s.rfind("@usb ",0)==0){Serial.input(s.substr(5)+"\n");advanceMs(40);std::cout<<Serial.out;}
    else {
      s+='\n';
      for(unsigned i=0;i<s.size();i+=20){unsigned n=std::min<size_t>(20,s.size()-i);blewire::bus.feed((const uint8_t*)s.data()+i,n);}
      advanceMs(2);
      uint8_t chunk[blewire::Chunk];uint32_t epoch=0;
      while(unsigned n=blewire::bus.peek(epoch,chunk)){std::cout.write((const char*)chunk,n);blewire::bus.delivered(epoch,n);}
    }
    std::cout<<"\n@DONE\n"<<std::flush;
  }
}
