

inline void reconcileWireless(uint32_t now) {
  const uint32_t epoch=blewire::bus.link();
  if(ownerEpoch&&ownerEpoch!=epoch){

    accessible::receiverCommand(accessible::ReceiverCommand::Close,ownerSession,0,0,now);
    ownerEpoch=0;ownerSession=0;sessionRoute=Route::USB;clearReceipt();cache();
  }
  if(roleEpoch!=epoch){roleEpoch=epoch;peerRole=Route::USB;}
}
inline bool parseWirelessInt(const char* s,int64_t low,int64_t high,int64_t& value){
  if(!s||!*s)return false;
  bool neg=*s=='-';if(neg&&!*++s)return false;
  uint64_t n=0;
  for(;*s;++s){if(*s<'0'||*s>'9')return false;n=n*10+unsigned(*s-'0');if(n>UINT32_MAX)return false;}
  value=neg?-int64_t(n):int64_t(n);return value>=low&&value<=high;
}
inline void wirelessWork(uint32_t now) {
  uint32_t epoch=0;char line[blewire::MaxLine];
  if(!blewire::bus.take(epoch,line))return;
  blewire::Sink tx{epoch};
  char* save=nullptr;const char* prefix=strtok_r(line," ",&save);
  const char* cmd=strtok_r(nullptr," ",&save);
  if(!prefix||strcmp(prefix,"APP")||!cmd){tx.enqueue("ERR BLE_APP_ONLY");return;}
  const char* args[4]{};
  for(unsigned i=0;i<4;++i)args[i]=strtok_r(nullptr," ",&save);
  if(strtok_r(nullptr," ",&save)){tx.enqueue("ERR APP_SYNTAX");return;}
  if(!strcmp(cmd,"ROLE")){
    if(!args[0]||args[1]||(strcmp(args[0],"VIRTUAL")&&strcmp(args[0],"KEPLER"))){
      tx.enqueue("ERR APP_ROLE");return;
    }
    const auto role=!strcmp(args[0],"KEPLER")?Route::KeplerBLE:Route::VirtualBLE;
    const auto rx=accessible::receiverState(now);
    if(ownerEpoch==epoch&&rx.linked&&role!=peerRole){tx.enqueue("ERR APP_ROLE_LOCKED");return;}
    roleEpoch=epoch;peerRole=role;tx.enqueue("OK APP ROLE");return;
  }
  if(!strcmp(cmd,"RXSENS")){
    int64_t session=0,raw=0,matrix=0,sound=0;
    const bool ok=ownerEpoch==epoch && parseWirelessInt(args[0],1,INT32_MAX,session)&&
      parseWirelessInt(args[1],-1,4095,raw)&&parseWirelessInt(args[2],0,1,matrix)&&
      parseWirelessInt(args[3],0,1,sound)&&accessible::receiverSensors(int(session),int(raw),int(matrix),int(sound),now);
    if(ok)cache();
    tx.enqueue(ok?"OK APP RX":"ERR APP_RX_STALE_OR_RANGE");return;
  }
  if(args[3]){tx.enqueue("ERR APP_SYNTAX");return;}
  struct Operation {const char* name;Kind kind;unsigned argc;};
  static const Operation ops[]={
    {"DOUBLE",Kind::Double,0},{"HOLD",Kind::Hold,0},{"INPUTMODE",Kind::InputMode,1},{"HAPTIC",Kind::Haptic,0},
    {"CAPS",Kind::Capabilities,0},{"MUSIC",Kind::MusicState,0},{"MUSICPLAY",Kind::MusicPlay,1},
    {"MUSICVOL",Kind::MusicVolume,1},{"MUSICCLICK",Kind::MusicClick,0},{"MUSICSTOP",Kind::MusicStop,0},{"ID",Kind::Id,0},{"ROUTE",Kind::Route,0},{"LASTACK",Kind::LastAck,0},
    {"PIXELS",Kind::Pixels,0},{"RXSTATUS",Kind::RxStatus,0},{"STATUS",Kind::Status,0},
    {"ON",Kind::Power,0},{"OFF",Kind::Power,0},{"PREV",Kind::Previous,0},
    {"NEXT",Kind::Next,0},{"SELECT",Kind::Select,0},{"BACK",Kind::Back,0},
    {"RXOPEN",Kind::RxOpen,2},{"RXPING",Kind::RxPing,2},{"RXCLOSE",Kind::RxClose,1},
    {"RXACK",Kind::RxAck,3},{"NOTES",Kind::Notes,2},{"PAGE",Kind::Page,1},
    {"ACTION",Kind::Action,2},{"TIME",Kind::Time,2},{"MENU",Kind::Menu,2}
  };
  for(const auto& op:ops)if(!strcmp(cmd,op.name)){
    int64_t values[3]{};
    for(unsigned i=0;i<3;++i){
      bool unsigned32=(op.kind==Kind::Notes&&i==0)||(op.kind==Kind::RxAck&&i==1);
      if(i>=op.argc){if(!args[i])continue;}
      else if(parseWirelessInt(args[i],unsigned32?0:INT32_MIN,unsigned32?int64_t(UINT32_MAX):INT32_MAX,values[i]))continue;
      tx.enqueue("ERR APP_SYNTAX");return;
    }
    Event e{op.kind,now,0,int(values[0]),int(values[1])};
    if(op.kind==Kind::Power)e.first=!strcmp(cmd,"ON");
    if(op.kind==Kind::RxAck){e.seq=uint32_t(values[1]);e.second=int(values[2]);}
    if(op.kind==Kind::Notes){e.seq=uint32_t(values[0]);e.first=int(values[1]);}
    processFrom(e,now,tx,epoch);return;
  }
  tx.enqueue("ERR BLE_APP_ONLY");
}
