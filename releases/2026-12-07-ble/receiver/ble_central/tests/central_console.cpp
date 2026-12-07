
#include "../src/main.cpp"
#include <iostream>
#include <string>
bool mockWrite(const uint8_t* b,size_t n){
  std::cout<<"WRITE ";for(unsigned i=0;i<n;++i)printf("%02x",b[i]);std::cout<<std::endl;
  for(std::string cmd;std::getline(std::cin,cmd);){
    if(cmd==".")return true;
    assert(cmd.rfind("NOTIFY ",0)==0);uint8_t bytes[20];unsigned used=0;
    for(size_t i=7;i+1<cmd.size();i+=2){assert(used<20);bytes[used++]=std::stoi(cmd.substr(i,2),nullptr,16);}
    callback(notifies,bytes,used,true);
  }
  return false;
}
int main(){
  setup();assert(radio.begin());
  for(std::string s;std::getline(std::cin,s);){
    Serial.out.clear();
    if(s=="boot"){assert(radio.discover());paired=application.open(98543);std::cout<<"OPEN "<<paired.load()<<'\n';}
    else if(s=="multiple"){mockDials=2;std::cout<<"DIALS "<<radio.discover()<<'\n';mockDials=1;}
    else if(s=="run"){std::cout.flush();bool ok=application.service();std::cout<<"SERVICE "<<ok<<'\n';outputs.service();}
    else if(s=="close"){application.close(true);paired=false;radio.disconnect();outputs.service();}
    else if(s.rfind("wait ",0)==0){unsigned n=std::stoul(s.substr(5));while(n--){delay(1);outputs.service();}}
    else if(s.rfind("adc ",0)==0)mockADC=std::stoul(s.substr(4));
    else if(s=="badpitch")failTone=true;
    else if(s=="audio")std::cout<<"AUDIO "<<toneHz<<' '<<dutyReg[4]<<' '<<pinValue[2]<<' '<<outputs.soundAvailable()<<' '<<pitchSets<<'\n';
    else if(s=="badread")badRgbRead=true;
    else if(s=="matrixoff")matrixConnected=false;
    else if(s=="matrixon")matrixConnected=true;
    else if(s=="pixels"){
      std::cout<<"PIX ";for(int y=0;y<8;++y)for(int x=0;x<9;++x)printf("%02X",physicalPixels[y*9+x]);std::cout<<'\n';
    }
    else if(s=="peek"){std::cout<<"OUT "<<outputs.read()<<" "<<dutyReg[0]<<" "<<dutyReg[1]<<" "<<dutyReg[2]<<" "<<toneHz<<'\n';}
    else if(s=="tones"){for(auto change:tones)std::cout<<change.at<<':'<<change.hz<<'\n';tones.clear();}
    else{Serial.input(s+"\n");loop();std::cout<<Serial.out;}
    puts("@DONE");std::cout.flush();
  }
}
