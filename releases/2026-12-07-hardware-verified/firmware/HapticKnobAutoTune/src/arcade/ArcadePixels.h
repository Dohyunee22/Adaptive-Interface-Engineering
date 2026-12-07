#pragma once
#include <stdint.h>



namespace arcade_pixels {
constexpr int Size=240, X=66, Y=41, CW=18, CH=14;
constexpr uint16_t rgb(unsigned r,unsigned g,unsigned b) {
  return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));
}
constexpr uint16_t cold=rgb(105,229,239), ice=rgb(213,246,241), gold=rgb(255,203,100);
constexpr uint16_t muted=rgb(112,145,161), rail=rgb(39,67,86), white=rgb(243,248,232);
constexpr uint16_t coral=rgb(255,98,117), shadow=rgb(9,24,40), well=rgb(11,25,40);
constexpr uint16_t bodies[]={0,rgb(28,153,187),rgb(219,154,44),rgb(186,82,160),rgb(57,173,126),rgb(211,85,82),rgb(74,117,194),rgb(209,127,65)};
constexpr uint16_t lights[]={0,rgb(126,241,243),rgb(255,225,129),rgb(246,160,233),rgb(158,243,187),rgb(254,156,137),rgb(158,209,255),rgb(255,194,131)};
constexpr uint16_t edges[]={0,rgb(21,82,105),rgb(100,71,35),rgb(85,48,83),rgb(30,86,77),rgb(99,47,53),rgb(38,63,114),rgb(99,58,43)};
constexpr uint16_t shapes[]={0x000f,0x0033,0x0072,0x0036,0x0063,0x0071,0x0074};
inline int low(int a,int b) {return a<b?a:b;}
inline int high(int a,int b) {return a>b?a:b;}

struct Surface {
  uint16_t* data;int x,y,w,h;
  bool touches(int px,int py,int pw,int ph)const{return px<x+w&&py<y+h&&px+pw>x&&py+ph>y;}
  void rect(int px,int py,int pw,int ph,uint16_t color){
    const int left=high(x,px),right=low(x+w,px+pw),top=high(y,py),bottom=low(y+h,py+ph);
    if(left>=right||top>=bottom)return;
    for(int row=top;row<bottom;row++){
      uint16_t* dest=data+(row-y)*w+(left-x);
      for(int col=left;col<right;col++)*dest++=color;
    }
  }
};
struct Frame {
  uint8_t game[12][6]{}, ghost[12]{},activePiece[12]{};
  uint8_t gamePhase=0,gameReason=0,gameStatus=0,gameNext=0;
  uint16_t gameLines=0;uint32_t gameScore=0;
  uint8_t charge=100,combo=0,shipColumn=2,pulseColumn=255,pulseRow=255,pulseLife=0;
  bool arcadePaused=false;
};

inline const uint8_t* glyph(char c){
  static constexpr uint8_t set[][5]={
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
    {2,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},{7,4,6,4,7},
    {7,4,6,4,4},{7,4,5,5,7},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,7},
    {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{7,5,5,5,7},
    {7,5,7,4,4},{7,5,5,7,1},{6,5,6,5,5},{7,4,7,1,7},{7,2,2,2,2},
    {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},
    {7,1,2,4,7},{0,2,7,2,0},{0,0,7,0,0},{0,0,0,0,0}};
  if(c>='0'&&c<='9')return set[c-'0'];
  if(c>='A'&&c<='Z')return set[10+c-'A'];
  return set[c=='+'?36:c=='-'?37:38];
}
inline void text(Surface& s,const char* str,int cx,int y,int scale,uint16_t color){
  int length=0;while(str[length])++length;
  const int width=length?(length*4-1)*scale:0;
  int x=cx-width/2;if(!s.touches(x,y,width,scale*5))return;
  for(int i=0;i<length;i++,x+=scale*4){
    const auto* bits=glyph(str[i]);
    for(int j=0;j<5;j++)for(int k=0;k<3;k++)if(bits[j]&(4>>k))s.rect(x+k*scale,y+j*scale,scale,scale,color);
  }
}
inline void number(Surface& s,uint32_t v,int digits,int cx,int y,int scale,uint16_t ink){
  char str[7]{};digits=low(6,high(1,digits));
  for(int i=digits-1;i>=0;i--){str[i]=char('0'+v%10);v/=10;}
  text(s,str,cx,y,scale,ink);
}
inline void background(Surface& s){

  s.rect(0,0,Size,Size,rgb(8,15,30));
  s.rect(0,58,Size,113,rgb(9,18,34));
  for(unsigned i=0;i<82;i++){
    const int x=int((i*103u+57u+i*i*17u)%240u),y=int((i*71u+11u+i*i*5u)%240u);
    if(x>X-9&&x<X+CW*6+9&&y>Y-4&&y<Y+CH*12+4)continue;
    const auto c=(i%5)?rgb(41,63,83):rgb(112,146,156);
    s.rect(x,y,(i%8==0)?2:1,1,c);
    if(i%17==0){s.rect(x-1,y,3,1,c);s.rect(x,y-1,1,3,c);}
  }
  s.rect(X-3,Y-3,CW*6+6,CH*12+6,rgb(17,36,53));
  s.rect(X-1,Y-1,CW*6+2,CH*12+2,rail);
  s.rect(X,Y,CW*6,CH*12,well);

  for(int row=0;row<=12;row+=3){
    for(int side=0;side<2;side++){
      const int xp=side?X+CW*6+1:X-4;
      s.rect(xp,Y+row*CH,3,1,rgb(78,115,129));
    }
  }
  for(int row=0;row<12;row++)for(int col=0;col<6;col++)
    s.rect(X+col*CW+CW/2,Y+row*CH+CH/2,1,1,rgb(36,58,72));
  text(s,"NEXT",194,80,1,muted);
  text(s,"PWR",45,80,1,muted);
  text(s,"LINES",120,216,1,muted);
  s.rect(81,15,8,1,rail);s.rect(151,15,8,1,rail);
}
inline void cell(Surface& s,int col,int row,uint8_t kind,bool active,bool ghost){
  const int x=X+col*CW,y=Y+row*CH;
  if(!s.touches(x,y,CW,CH))return;
  if(kind>7)kind=0;
  if(!kind){
    if(ghost){
      const auto c=rgb(56,113,128);
      s.rect(x+2,y+2,4,1,c);s.rect(x+2,y+2,1,3,c);
      s.rect(x+CW-6,y+CH-3,4,1,c);s.rect(x+CW-3,y+CH-5,1,3,c);
    }
    return;
  }
  const auto b=bodies[kind],l=lights[kind],d=edges[kind];
  s.rect(x+3,y+1,CW-6,CH-2,d);s.rect(x+1,y+3,CW-2,CH-6,d);
  s.rect(x+3,y+2,CW-6,CH-4,b);s.rect(x+2,y+4,CW-4,CH-8,b);
  s.rect(x+4,y+2,CW-8,1,l);s.rect(x+3,y+3,2,2,l);
  s.rect(x+CW-6,y+CH-4,3,1,d);
  if(active){

    s.rect(x+5,y+5,8,3,d);s.rect(x+6,y+5,6,2,white);
    s.rect(x+3,y+8,3,1,l);s.rect(x+CW-6,y+8,3,1,l);
  }else{
    s.rect(x+5,y+6,7,1,d);s.rect(x+5,y+7,3,1,b);
  }
}
inline void ship(Surface& s,int column){
  const int x=X+high(0,low(5,column))*CW+CW/2-8,y=26;
  if(!s.touches(x,y,17,14))return;

  s.rect(x+3,y,2,3,gold);s.rect(x+12,y,2,3,gold);
  s.rect(x+2,y+3,4,4,rgb(59,134,173));s.rect(x+11,y+3,4,4,rgb(59,134,173));
  s.rect(x,y+5,6,3,cold);s.rect(x+11,y+5,6,3,cold);
  s.rect(x+3,y+7,11,2,rgb(100,183,203));s.rect(x+6,y+2,5,8,ice);
  s.rect(x+7,y+3,3,4,rgb(39,100,142));s.rect(x+7,y+8,3,4,ice);
  s.rect(x+8,y+12,1,2,white);
}
inline void nextShape(Surface& s,uint8_t n){
  if(n>6)return;
  const uint16_t mask=shapes[n];int maxX=0,maxY=0;
  for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(mask&(1u<<(j*4+i))){maxX=high(i,maxX);maxY=high(j,maxY);}
  const int left=194-((maxX+1)*5-1)/2,top=98-((maxY+1)*5-1)/2;
  for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(mask&(1u<<(j*4+i))){
    s.rect(left+i*5,top+j*5,4,4,bodies[n+1]);s.rect(left+i*5,top+j*5,4,1,lights[n+1]);
  }
}
inline int meterSteps(uint8_t charge){return low(8,(int(charge)*8)/100);}
inline int beamSteps(uint8_t life){return life?1+low(4,int(life-1)/20):0;}
inline void pulse(Surface& s,const Frame& f){
  if(f.pulseColumn>=6||f.pulseRow>=12||!f.pulseLife)return;
  const int stage=beamSteps(f.pulseLife),x=X+f.pulseColumn*CW+CW/2,y=Y+f.pulseRow*CH+CH/2;
  s.rect(x,39,1,high(0,y-39),stage>2?gold:rgb(129,99,61));
  if(stage>2){s.rect(x-1,41,1,high(0,y-41),rgb(154,75,60));s.rect(x+1,41,1,high(0,y-41),rgb(154,75,60));}
  const int radius=7-stage;
  s.rect(x-radius-2,y,3,1,gold);s.rect(x+radius,y,3,1,gold);
  s.rect(x,y-radius,1,2,ice);s.rect(x,y+radius,1,2,ice);
}
inline void status(Surface& s,const Frame& f){
  if(!f.arcadePaused&&f.gamePhase==1)return;
  s.rect(46,97,148,43,rgb(5,13,23));s.rect(46,97,148,1,rail);s.rect(46,139,148,1,rail);
  const char* title=f.arcadePaused?"PAUSED":f.gameReason==1?"GAME OVER":f.gameReason==3?"SENSOR":"FINISHED";
  text(s,title,120,105,2,f.arcadePaused?gold:coral);
  text(s,f.arcadePaused?"CLICK TO RESUME":"CLICK TO RETURN",120,125,1,ice);
}
inline void draw(Surface& s,const Frame& f){
  background(s);
  for(int row=0;row<12;row++)for(int col=0;col<6;col++)
    cell(s,col,row,f.game[row][col],(f.activePiece[row]>>col)&1u,(f.ghost[row]>>col)&1u);
  number(s,f.gameScore,6,120,10,2,white);
  number(s,f.gameLines,f.gameLines>=10000?5:f.gameLines>=1000?4:3,120,225,1,ice);
  ship(s,f.shipColumn);nextShape(s,f.gameNext);
  const int levels=meterSteps(f.charge);
  for(int i=0;i<8;i++)s.rect(42,93+(7-i)*4,7,2,i<levels?(levels==8?cold:gold):rail);
  if(f.combo>1){text(s,"COMBO",194,138,1,muted);number(s,f.combo,2,194,148,2,gold);}
  pulse(s,f);
  if(f.gameStatus)text(s,f.gameStatus==2?"SENSOR":"LINK",45,145,1,coral);
  status(s,f);
}
}
