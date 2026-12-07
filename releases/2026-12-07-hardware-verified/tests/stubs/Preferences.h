#pragma once
#include <map>
#include <vector>
#include <cstring>
#include <string>
inline std::map<std::string,std::vector<unsigned char>> mockNvs;
struct Preferences {bool begin(const char*,bool){return true;} size_t getBytesLength(const char* k){return mockNvs[k].size();} size_t getBytes(const char*k,void*d,size_t n){if(n!=mockNvs[k].size())return 0;std::memcpy(d,mockNvs[k].data(),n);return n;}size_t putBytes(const char*k,const void*s,size_t n){auto p=(const unsigned char*)s;mockNvs[k].assign(p,p+n);return n;} bool remove(const char*k){return mockNvs.erase(k)>0;}};
