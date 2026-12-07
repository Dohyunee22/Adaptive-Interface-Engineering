#pragma once
#include <stdint.h>
// Pure logical 9x8 frame; hardware mapping still requires board validation.
struct MatrixFrame {bool pixels[8][9]={};};
inline MatrixFrame brightnessFrame(int v){
 MatrixFrame f;
 if(v<0||v>100)return f;
 static const uint8_t digits[10][5]={
  {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
  {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
 auto digit=[&](int x,int d){for(int y=0;y<5;++y)for(int i=0;i<3;++i)f.pixels[y][x+i]=(digits[d][y]&(1<<(2-i)))!=0;};
 if(v==100){for(int y=0;y<5;++y)f.pixels[y][0]=true;digit(2,0);digit(6,0);}
 else if(v>=10){digit(1,v/10);digit(5,v%10);}else digit(3,v);
 int bars=(v*9+99)/100;for(int x=0;x<bars;++x)f.pixels[7][x]=true;
 return f;
}
