#include "serial_frame.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
 using F=SerialFrame<5>;F f;
 assert(f.feed('1')==F::Waiting);assert(f.feed('0')==F::Waiting);assert(f.feed('\r')==F::Waiting);assert(f.feed('\n')==F::Complete);assert(!strcmp(f.line,"10"));
 f.feed('1');f.feed('\r');f.feed('0');assert(f.feed('\n')==F::Rejected);
 f.feed('1');f.feed('\0');assert(f.feed('\n')==F::Rejected);
 for(char c:std::string("12345")){f.feed(c); }assert(f.feed('\n')==F::Rejected);
 assert(f.feed('\n')==F::Empty);f.feed('5');assert(f.feed('\n')==F::Complete);assert(!strcmp(f.line,"5"));
 for(char c:std::string("1234")){f.feed(c); }assert(f.feed('\n')==F::Complete);assert(!strcmp(f.line,"1234"));
 f.feed('\r');f.feed('\r');assert(f.feed('\n')==F::Rejected);
 std::cout<<"PASS: LF/CRLF, embedded CR/NUL, overflow, exact buffer limit and recovery\n";
}
