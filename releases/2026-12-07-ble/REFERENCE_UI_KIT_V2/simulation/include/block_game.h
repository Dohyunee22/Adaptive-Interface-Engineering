#pragma once
#include <stdint.h>
#include <string.h>
namespace Blocks {
// Pure bounded falling-block game. No GPIO, MQTT, dynamic allocation or motor API.
struct Game {
 static constexpr int W=6,H=12;
 static constexpr uint32_t RotateMs=650,ExitMs=8000,QuietMs=700;
 enum Phase:uint8_t {Idle,Running,Finished};
 enum Reason:uint8_t {None,StackFull,IdleExit,SensorLost};
 uint8_t board[H][W]={};
 uint8_t kind=0,orientation=0,next=0,bag[7]={};
 uint8_t bagIndex=7; int8_t x=0,y=0;
 Phase phase=Idle;Reason reason=None;
 uint16_t lines=0;uint32_t score=0,rng=1,fallAt=0,inputAt=0,quietAt=0;bool rotatePending=false;
 bool locked()const{return phase!=Idle;}
 bool running()const{return phase==Running;}
 static uint16_t shape(unsigned k,unsigned r){
  const uint16_t base[]={0x000f,0x0033,0x0072,0x0036,0x0063,0x0071,0x0074};
  if(k>=7)return 0;
  uint16_t s=base[k]; if(k==1)return s;
  for(unsigned n=0;n<(r&3u);++n){uint16_t t=0;for(int j=0;j<4;++j)for(int i=0;i<4;++i)if(s&(1u<<(j*4+i)))t|=uint16_t(1u<<(i*4+3-j));s=t;}
  while((s&0x1111u)==0)s>>=1;
  while((s&0x000fu)==0)s>>=4;
  return s;
 }
 bool fits(int px,int py,unsigned r)const{uint16_t s=shape(kind,r);if(!s)return false;for(int j=0;j<4;++j)for(int i=0;i<4;++i)if(s&(1u<<(j*4+i))){int a=px+i,b=py+j;if(a<0||a>=W||b<0||b>=H||board[b][a])return false;}return true;}
 uint32_t random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
 uint8_t take(){if(bagIndex>=7){for(uint8_t i=0;i<7;++i)bag[i]=i;for(int i=6;i>0;--i){int j=int(random()%unsigned(i+1));uint8_t v=bag[i];bag[i]=bag[j];bag[j]=v;}bagIndex=0;}return bag[bagIndex++];}
 void finish(Reason why,uint32_t now){phase=Finished;reason=why;quietAt=now;rotatePending=false;}
 void spawn(uint32_t now){kind=next;next=take();orientation=0;x=1;y=0;fallAt=now;if(!fits(x,y,orientation))finish(StackFull,now);}
 void start(uint32_t now){*this=Game{};rng=now?now:1;phase=Running;inputAt=now;next=take();spawn(now);}
 bool move(int d){if(!running()||!d)return false;int nx=x+(d>0?1:-1);if(!fits(nx,y,orientation))return false;x=int8_t(nx);return true;}
 bool rotatePiece(){if(!running()||kind==1)return false;unsigned r=(orientation+1u)&3u;const int kick[]={0,-1,1,-2,2};for(int d:kick)if(fits(x+d,y,r)){x=int8_t(x+d);orientation=uint8_t(r);return true;}return false;}
 unsigned clearRows(){unsigned cleared=0;for(int j=H-1;j>=0;){bool full=true;for(int i=0;i<W;++i)if(!board[j][i])full=false;if(!full){--j;continue;}++cleared;for(int k=j;k>0;--k)memcpy(board[k],board[k-1],W);memset(board[0],0,W);}lines=uint16_t(unsigned(lines)+cleared>9999u?9999u:unsigned(lines)+cleared);uint32_t bonus=100u*cleared*cleared;score=score>999999u-bonus?999999u:score+bonus;return cleared;}
 void drop(uint32_t now){if(!running())return;if(fits(x,y+1,orientation)){++y;return;}uint16_t s=shape(kind,orientation);if(!fits(x,y,orientation)){finish(StackFull,now);return;}for(int j=0;j<4;++j)for(int i=0;i<4;++i)if(s&(1u<<(j*4+i)))board[y+j][x+i]=uint8_t(kind+1);clearRows();spawn(now);}
 uint32_t interval()const{unsigned n=lines/4;return n>=5?350u:850u-100u*n;}
 void motion(uint32_t now){if(running())inputAt=now;else if(phase==Finished)quietAt=now;}
 void tick(uint32_t now,bool healthy){if(!running())return;if(!healthy){finish(SensorLost,now);return;}if(uint32_t(now-inputAt)>=ExitMs){finish(IdleExit,now);return;}if(rotatePending&&uint32_t(now-inputAt)>=RotateMs){rotatePending=false;rotatePiece();}if(uint32_t(now-fallAt)>=interval()){fallAt=now;drop(now);}}
 // One direction moves exactly one column, not an IoT action. Result stays until a fresh click after quiet.
 bool turn(int clicks,uint32_t now,bool mayBrowse){if(!locked()||!clicks)return false;if(phase==Finished){uint32_t age=now-quietAt;quietAt=now;if(age>=QuietMs&&mayBrowse){phase=Idle;return false;}return true;}inputAt=now;rotatePending=true;move(clicks);return true;}
 uint8_t cell(int i,int j)const{if(i<0||i>=W||j<0||j>=H)return 0;if(running()&&i>=x&&i<x+4&&j>=y&&j<y+4&&(shape(kind,orientation)&(1u<<((j-y)*4+i-x))))return uint8_t(kind+1);return board[j][i];}
};
}
