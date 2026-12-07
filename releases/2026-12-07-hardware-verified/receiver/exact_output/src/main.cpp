#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_IS31FL3731.h>
#include "protocol.h"
#include "../../Receiver_v5/include/config.h"
#include "../../Receiver_v5/include/logic.h"
#include "../../Receiver_v5/include/serial_frame.h"
#include "../../Receiver_v5/include/matrix_extended.h"
#include "../../Receiver_v5/include/matrix_frame.h"

namespace {
constexpr int pins[]={12,13,14};
constexpr int buzzer=25,buzzerEnable=2,buzzerChannel=4;
constexpr uint8_t matrixAddress=0x74;
struct Board {
  Adafruit_IS31FL3731 matrix;
  bool wireOK=false,matrixOK=false,soundOK=false,rgbOK=false;
  void reply(const char* s){Serial.println(s);}
  bool readySound()const{return soundOK;}
  bool tone(unsigned hz) {
    if(!hz){digitalWrite(buzzerEnable,LOW);if(soundOK)ledcWriteTone(buzzerChannel,0);return true;}
    if(!soundOK||!ledcWriteTone(buzzerChannel,hz)){digitalWrite(buzzerEnable,LOW);return false;}
    digitalWrite(buzzerEnable,HIGH);return true;
  }
  bool responds() {
    if(!wireOK)return false;
    Wire.beginTransmission(matrixAddress);
    return Wire.endTransmission()==0;
  }
  bool ensureMatrix() {
    if(!responds()){matrixOK=false;return false;}
    if(matrixOK)return true;
    matrixOK=matrix.begin(matrixAddress);
    if(matrixOK)matrix.setRotation(0);
    return matrixOK;
  }
  bool pixels(const uint8_t* values);
  void blank(){if(ensureMatrix())matrix.clear();}
} board;
exact::Controller<Board> exactPort(board);
bool Board::pixels(const uint8_t* values) {
  if(!ensureMatrix())return false;
  for(int row=0;row<8;++row) {
    if(!responds()){matrixOK=false;return false;}
    for(int col=0;col<9;++col){

      const int x=MATRIX_ROTATION==2?8-col:col, y=MATRIX_ROTATION==2?7-row:row;
      matrix.drawPixel(x,y,values[9*row+col]);
      exactPort.serviceAudio(millis());
    }
  }
  matrixOK=responds();
  return matrixOK;
}

uint32_t sequence=0;
int level=0;
MatrixExt::Mode mode=MatrixExt::Mode::Bar;
bool readDuty() {
  if(!board.rgbOK)return false;
  const uint32_t target=dutyFor(level);
  for(unsigned i=0;i<3;++i) {
    const auto duty=ledcRead(i);
    if(duty!=target && !(target==255&&duty==256))return false;
  }
  return true;
}
void legacyMatrix() {
  if(!board.ensureMatrix())return;
  auto frame=MatrixExt::build(mode,level);
  if(mode==MatrixExt::Mode::Bar){
    const auto value=brightnessFrame(level);
    for(int y=0;y<8;++y)for(int x=0;x<9;++x)frame.pixels[y][x]=value.pixels[y][x]?60:0;
  }
  uint8_t pixels[72];memcpy(pixels,frame.pixels,sizeof(pixels));
  board.pixels(pixels);
}
void command(char* s) {
  if(!strncmp(s,"X ",2)){exactPort.process(s,millis());return;}
  if(!strcmp(s,"mx list")||!strcmp(s,"mx")){
    Serial.println("EXACT OUTPUT 1");
    Serial.println("MATRIX EXTENDED MODES:");
    for(int i=0;i<int(MatrixExt::Mode::Count);++i)Serial.println(MatrixExt::name(MatrixExt::Mode(i)));
    Serial.printf("CURRENT MODE: %s\n",MatrixExt::name(mode));return;
  }
  if(!strcmp(s,"?")){
    if(!readDuty()){Serial.println("ERR EXACT RGB_READ");return;}
    Serial.printf("CURRENT %d%%\n",level);return;
  }
  if(!strncmp(s,"mx ",3)){
    MatrixExt::Mode wanted;
    if(exactPort.owned()||!MatrixExt::parse(s+3,wanted)){Serial.println("ERR EXACT MODE");return;}
    mode=wanted;legacyMatrix();Serial.printf("MATRIX MODE: %s\n",MatrixExt::name(mode));return;
  }
  uint32_t value=0;
  if(!exact::number(s,value)||value>100){Serial.println("ERR EXACT COMMAND");return;}
  if(!board.rgbOK){Serial.println("ERR EXACT RGB_INIT");return;}
  level=int(value);
  const int duty=dutyFor(level);
  for(unsigned i=0;i<3;++i)ledcWrite(i,duty);


  const uint32_t wroteAt=millis();
  while(!readDuty()&&uint32_t(millis()-wroteAt)<6u){exactPort.serviceAudio(millis());delay(1);}
  if(!readDuty()){Serial.println("ERR EXACT RGB_READ");return;}
  if(!exactPort.owned())legacyMatrix();
  Serial.printf("APPLIED value=%d duty=%d seq=%lu source=local matrix=%s\n",
                level,duty,(unsigned long)++sequence,board.responds()?"ok":"missing");
}
}
void setup() {
  Serial.begin(115200);
  pinMode(buzzerEnable,OUTPUT);digitalWrite(buzzerEnable,LOW);
  board.rgbOK=true;
  for(unsigned i=0;i<3;++i){
    pinMode(pins[i],OUTPUT);digitalWrite(pins[i],LOW);
    if(!ledcSetup(i,500,8)){board.rgbOK=false;continue;}
    ledcAttachPin(pins[i],i);ledcWrite(i,0);
  }
  board.soundOK=ledcSetup(buzzerChannel,2000,8)>0;
  if(board.soundOK)ledcAttachPin(buzzer,buzzerChannel);
  board.tone(0);
  board.wireOK=Wire.begin(21,22);
  if(board.wireOK)Wire.setTimeOut(50);
  board.blank();
  Serial.println("READY: KEPLER EXACT OUTPUT 1");
}
void loop() {
  static SerialFrame<200> input;
  exactPort.tick(millis());
  for(unsigned budget=0;budget<48&&Serial.available();++budget){
    const int byte=Serial.read();
    if(byte<0)break;
    if((byte<32&&byte!='\r'&&byte!='\n')||byte>126)input.invalid=true;
    const auto result=input.feed(char(byte));
    if(result==SerialFrame<200>::Rejected)Serial.println("ERR EXACT LINE");
    else if(result==SerialFrame<200>::Complete)command(input.line);
  }
  delay(1);
}
