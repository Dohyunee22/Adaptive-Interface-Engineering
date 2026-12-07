#pragma once
#include <cassert>
struct FakeSPI{void begin(int sck, int miso, int mosi, int cs){assert(sck==12&&miso==-1&&mosi==11&&cs==10);}};
static FakeSPI SPI;
