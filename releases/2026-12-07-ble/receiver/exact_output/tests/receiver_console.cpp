

#include "../src/main.cpp"
#include <iostream>
int main(){
  setup();std::string s;
  while(std::getline(std::cin,s)){
    Serial.out.clear();
    if(s.rfind("@wait ",0)==0){unsigned ms=std::stoul(s.substr(6));while(ms--)loop();}
    else if(s=="@peek"){
      Serial.printf("RGB %u %u %u, TONE %u EN %u\n",dutyReg[0],dutyReg[1],dutyReg[2],toneHz,pinValue[2]);
      std::string hex;
      for(uint8_t value:physicalPixels){char h[3];snprintf(h,sizeof(h),"%02X",value);hex+=h;}
      Serial.println(hex.c_str());
    } else if(s=="@tones"){
      for(auto t:tones)Serial.printf("%lu:%u\n",(unsigned long)t.at,t.hz);
      tones.clear();
    } else if(s=="@matrixoff")matrixConnected=false;
    else if(s=="@matrixon")matrixConnected=true;
    else {Serial.input(s+"\n");while(Serial.available())loop();}
    std::cout<<Serial.out<<"\n@DONE\n"<<std::flush;
  }
}
