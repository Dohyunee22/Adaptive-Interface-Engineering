#include "audio_feedback.h"
#include <cassert>
#include <set>
#include <string>
#include <iostream>
int main(){
 std::set<std::string> unique;
 for(int i=0;i<=100;i++){
  auto p=audio::exact(i);assert(p.count>0&&p.count<=audio::Capacity);
  std::string key;for(int j=0;j<p.count;j++){assert(p.notes[j].duration>0);key+=std::to_string(p.notes[j].hz)+":"+std::to_string(p.notes[j].duration)+",";}
  assert(unique.insert(key).second);
 }
 assert(audio::exact(-1).count==0&&audio::exact(101).count==0);
 assert(audio::exact(100).count==29);
 for(int value=0;value<=100;value++){int code=audio::confirmationCode(value);assert(audio::isConfirmation(code));for(int j=0;j<=100;j++)assert(audio::confirmationMatches(code,j)==(j==value));}
 assert(!audio::isConfirmation(-2)&&!audio::isConfirmation(-3)&&!audio::isConfirmation(-1101));
 auto one=audio::exact(1);assert(one.notes[0].duration==100&&one.notes[2].duration==300);
 auto six=audio::exact(6);assert(six.notes[0].duration==300&&six.notes[2].duration==100);
 assert(audio::endpoint(0).notes[0].hz!=audio::endpoint(100).notes[0].hz);
 assert(audio::endpoint(50).count==0);
 assert(audio::allowChange(true,false,false,0,0));
 assert(!audio::allowChange(true,true,false,0,0));
 assert(!audio::allowChange(false,false,false,0,0));
 assert(!audio::allowChange(true,false,true,100,249));
 assert(audio::allowChange(true,false,true,100,250));
 assert(audio::allowChange(true,false,true,0xfffffff0u,134u));
 std::cout<<"PASS: 101 distinct audio codes, bounds, endpoint distinction, rate and wrap\n";
}
