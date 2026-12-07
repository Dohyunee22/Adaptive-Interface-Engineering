
#include "HapticKnobAutoTune.ino"
#include <iostream>
#include <string>
static void step(unsigned ms){while(ms--){testMicros+=1000;loop();}}
int main(){
  setup();Serial.input("STOP\n");step(150);
  for(std::string line;std::getline(std::cin,line);){
    Serial.out.clear();
    if(line=="link"){blewire::bus.connected();step(1);}
    else if(line=="lost"){blewire::bus.lost();step(1);}
    else if(line.rfind("w ",0)==0){
      uint8_t b[20];unsigned n=0;
      for(size_t i=2;i+1<line.size();i+=2){assert(n<20);b[n++]=std::stoi(line.substr(i,2),nullptr,16);}
      blewire::bus.feed(b,n);step(5);
      for(;;){uint32_t epoch=0;uint8_t bytes[20];auto count=blewire::bus.peek(epoch,bytes);if(!count)break;
        printf("NOTIFY ");for(unsigned i=0;i<count;++i)printf("%02x",bytes[i]);puts("");
        blewire::bus.delivered(epoch,count);
      }
    }else if(line.rfind("knob ",0)==0){
      const int counts=std::stoi(line.substr(5));assert(std::abs(counts)<=4096);
      for(int i=0;i<std::abs(counts);++i){simAngle+=(counts>0?1:-1)*(hk::kTau/4096.f);step(1);}step(25);
    }else if(line.rfind("wait ",0)==0)step(std::stoul(line.substr(5)));
    else{Serial.input(line+"\n");step(40);std::cout<<Serial.out;}
    puts("@DONE");std::cout.flush();
  }
}
