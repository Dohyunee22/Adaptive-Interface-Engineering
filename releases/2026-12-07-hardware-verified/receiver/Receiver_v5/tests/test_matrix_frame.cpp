#include "matrix_frame.h"
#include <cassert>
#include <iostream>
int main(){
 for(int v=0;v<=100;++v){auto f=brightnessFrame(v);int bars=0,n=0;for(int x=0;x<9;++x){bars+=f.pixels[7][x];assert(!f.pixels[5][x]&&!f.pixels[6][x]);for(int y=0;y<5;++y)n+=f.pixels[y][x];}assert(bars==(v*9+99)/100);assert(n>0);}
 auto max=brightnessFrame(100);for(int y=0;y<5;++y)assert(max.pixels[y][0]);for(int x=0;x<9;++x)assert(max.pixels[7][x]);
 for(int v:{-1,101}){auto f=brightnessFrame(v);for(auto& row:f.pixels)for(bool pixel:row)assert(!pixel);}
 std::cout<<"PASS: 101 logical matrix frames, bar boundaries, blank rows, invalid inputs\n";
}
