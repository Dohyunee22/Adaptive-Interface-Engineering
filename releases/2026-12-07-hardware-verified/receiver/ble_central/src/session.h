#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../exact_output/src/protocol.h"
#include "MusicScores.h"

namespace kepler {
struct State {
  uint32_t session=0,request=0,revision=0,count=0;
  int target=-1;
  bool linked=false,active=false,query=false;
};


inline bool parseState(char* line, State& result) {
  const char prefix[]="APPRX,";
  if(strncmp(line,prefix,sizeof(prefix)-1))return false;
  char* field=line+sizeof(prefix)-1;
  uint32_t values[10]{};
  bool absent=false;
  for(int i=0;i<10;++i){
    char* next=strchr(field,',');
    if((next!=nullptr)!=(i<9))return false;
    if(next)*next=0;
    if(i==3&&!strcmp(field,"-1"))absent=true;
    else if(!exact::number(field,values[i]))return false;
    if(next)field=next+1;
  }
  if(values[0]>0x7fffffffu||values[1]>1||absent!=(values[2]==0)||values[3]>100||
     values[4]>14||values[5]>100||values[6]>1||values[8]>exact::Capacity||values[9]>1)return false;
  result.session=values[0];result.linked=values[1];result.request=values[2];
  result.target=absent?-1:int(values[3]);result.active=values[6];result.revision=values[7];
  result.count=values[8];result.query=values[9];return true;
}

inline bool parseNotes(char* line, uint32_t rev, unsigned offset, unsigned total, exact::Note* notes) {
  char prefix[64];snprintf(prefix,sizeof(prefix),"APPNOTES,%lu,%u,%u,",(unsigned long)rev,offset,total);
  const size_t len=strlen(prefix);
  if(strncmp(line,prefix,len)||offset>=total||total>exact::Capacity)return false;
  char* field=line+len;
  unsigned stop=(total-offset>exact::Chunk)?offset+exact::Chunk:total;
  for(unsigned i=offset;i<stop;++i){
    char* next=strchr(field,',');
    if((next!=nullptr)!=(i+1<stop))return false;
    if(next)*next=0;
    char* sep=strchr(field,':');
    if(!sep)return false;
    *sep++=0;
    uint32_t hz=0,ms=0;
    if(!exact::number(field,hz)||hz>4000||!exact::number(sep,ms)||!ms||ms>2000)return false;
    notes[i]={uint16_t(hz),uint16_t(ms)};
    if(next)field=next+1;
  }
  return true;
}

struct MusicReport {int track=-1;bool paused=false;int volume=0;uint32_t position=0;};
inline bool parseMusic(char* line,MusicReport& result){
  if(strncmp(line,"APPMUSIC,",9))return false;
  char* field=line+9;uint32_t values[5]{};bool idle=false;
  for(unsigned i=0;i<5;++i){
    char* comma=strchr(field,',');if((comma!=nullptr)!=(i<4))return false;
    if(comma)*comma=0;
    if(i==0&&!strcmp(field,"-1"))idle=true;
    else if(!exact::number(field,values[i]))return false;
    if(comma)field=comma+1;
  }
  if(values[0]>2||values[1]>1||values[2]>100)return false;
  if(idle?(values[1]||values[3]):values[3]>=dial_score::Tracks[values[0]].duration)return false;
  result.track=idle?-1:int(values[0]);result.paused=values[1];
  result.volume=int(values[2]);result.position=values[3];return true;
}
inline bool hasMusicCap(const char* data){
  while((data=strchr(data,','))!=nullptr){
    ++data;if(!strncmp(data,"MUSIC1",6)&&(data[6]==0||data[6]==','))return true;
  }
  return false;
}


template<class Radio,class Board> class Session {
  Radio& radio;
  Board& board;
  uint32_t owner=0,lastPing=0,lastFrame=0,lastRev=0,lastRefresh=0,lastCaps=0;
  uint8_t frame[exact::Pixels]{};
  bool frameValid=false,musicCap=false;uint32_t lastMusic=0;
  char reply[204]{};
  exact::Note notes[exact::Capacity]{};

  bool is(const char* cmd,const char* response){
    return radio.ask(cmd,reply,sizeof(reply))&&!strcmp(reply,response);
  }
  bool status(State& state){
    return radio.ask("APP RXSTATUS",reply,sizeof(reply))&&parseState(reply,state);
  }
  bool valid(const State& s)const{return s.session==owner&&s.linked&&s.active;}
  bool ping(bool force=false){
    if(!force&&uint32_t(radio.now()-lastPing)<375u)return true;
    const int current=board.read();
    if(current<0)return false;
    char cmd[64];snprintf(cmd,sizeof(cmd),"APP RXPING %lu %d",(unsigned long)owner,current);
    if(!is(cmd,"OK APP RX"))return false;
    board.touch();lastPing=radio.now();return true;
  }
  bool sensors(bool force){
    const uint32_t now=radio.now();
    if(!force&&uint32_t(now-lastCaps)<650u)return true;
    char cmd[75];const int raw=board.ambient();
    if(raw< -1||raw>4095)return false;
    snprintf(cmd,sizeof(cmd),"APP RXSENS %lu %d %u %u",(unsigned long)owner,raw,
             unsigned(board.matrixAvailable()),unsigned(board.soundAvailable()));
    if(!is(cmd,"OK APP RX"))return false;
    lastCaps=radio.now();return true;
  }
  bool sound(const State& state){
    if(state.revision==lastRev)return true;
    board.stop();
    lastRev=state.revision;
    if(!state.count||!board.soundAvailable())return true;
    for(unsigned offset=0;offset<state.count;offset+=exact::Chunk){
      if(!ping()||!sensors(false))return false;
      char cmd[64];snprintf(cmd,sizeof(cmd),"APP NOTES %lu %u",(unsigned long)state.revision,offset);
      if(!radio.ask(cmd,reply,sizeof(reply)))return false;
      if(!strcmp(reply,"ERR APP_NOTES_STALE_OR_RANGE"))return true;
      if(!parseNotes(reply,state.revision,offset,state.count,notes))return false;
    }
    State check;
    if(!ping()||!status(check)||!valid(check))return false;
    if(check.revision==state.revision&&check.count==state.count)board.play(notes,state.count);
    return true;
  }
  bool music(){
    if(!musicCap||uint32_t(radio.now()-lastMusic)<135)return true;
    lastMusic=radio.now();
    if(!radio.ask("APP MUSIC",reply,sizeof(reply)))return false;
    MusicReport music;
    if(!parseMusic(reply,music))return false;
    board.music(music.track,music.paused,music.volume,music.position);return true;
  }
  bool pixels(){
    const uint32_t t=radio.now();
    if(frameValid&&uint32_t(t-lastFrame)<140u)return true;
    if(!frameValid&&uint32_t(t-lastFrame)<140u&&lastFrame)return true;
    lastFrame=t;
    if(!radio.ask("APP PIXELS",reply,sizeof(reply))||strncmp(reply,"APPPIX,",7))return false;
    uint8_t next[exact::Pixels];
    if(!exact::decodePixels(reply+7,next))return false;
    if(!frameValid||memcmp(frame,next,sizeof(next))||uint32_t(t-lastRefresh)>=1000u){
      frameValid=board.pixels(next);
      if(frameValid){memcpy(frame,next,sizeof(frame));lastRefresh=t;}
    }
    return true;
  }
 public:
  Session(Radio& transport,Board& output):radio(transport),board(output){}
  bool open(uint32_t token){
    State state;
    if(!token||token>0x7fffffffu||!is("APP ID","APPID,WHITEUI-V2,BLE1")||
       !is("APP ROLE KEPLER","OK APP ROLE")||!status(state)||!state.active||
       (state.session&&state.linked))return false;
    const int actual=board.read();
    if(actual<0)return false;
    char cmd[64];snprintf(cmd,sizeof(cmd),"APP RXOPEN %lu %d",(unsigned long)token,actual);
    if(!is(cmd,"OK APP RX"))return false;
    owner=token;lastPing=radio.now();lastRev=state.revision;lastFrame=0;frameValid=false;
    if(!radio.ask("APP CAPS",reply,sizeof(reply)))return false;
    const bool advertised=!strncmp(reply,"APPCAPS,",8);
    if(!advertised&&strncmp(reply,"ERR ",4))return false;
    musicCap=advertised&&hasMusicCap(reply);lastMusic=radio.now()-135u;
    board.touch();return sensors(true);
  }
  bool service(){
    State state;
    if(!owner||!ping()||!status(state)||!valid(state))return false;
    if(state.request){
      if(!board.apply(state.target)||board.read()!=state.target)return false;
      char cmd[72];snprintf(cmd,sizeof(cmd),"APP RXACK %lu %lu %d",(unsigned long)owner,
                            (unsigned long)state.request,state.target);
      if(!is(cmd,"OK APP RX"))return false;
      board.touch();lastPing=radio.now();
    }else if(state.query&&!ping(true))return false;
    return sensors(false)&&music()&&sound(state)&&pixels()&&ping();
  }
  void close(bool connected){

    board.release();
    if(owner&&connected){
      char cmd[50];snprintf(cmd,sizeof(cmd),"APP RXCLOSE %lu",(unsigned long)owner);
      (void)is(cmd,"OK APP RX");
    }
    owner=0;
    frameValid=false;
  }
};
}
