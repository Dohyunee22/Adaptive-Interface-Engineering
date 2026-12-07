
bool inputFresh(uint32_t now){
 return seen&&webHealthy()&&uint32_t(now-lastSample)<=100u;
}
bool inputConfirmed(){
 return link&&!pending&&!queryPending&&!studioJournal.active&&actual==dial.value;
}
bool setInputMode(int on,uint32_t now){
 if(on!=0&&on!=1)return false;
 if(rotaryModel.game.locked()||timeSession.locked()||studioJournal.active)return false;
 clickMode=on!=0;rotary.cancel();rotaryModel.lastInput=now;
 rotaryModel.message(clickMode?"CLICK TO SELECT":"DWELL TO SELECT",now);advance(now);return true;
}
bool enterClicked(uint32_t now){
 const Page page=rotaryModel.page;
 if(menuCount(int(page))<=0)return webSelect(int(Page::Light),now)!=0;
 rotary.cancel();rotary.switchEntered=true;rotary.target=page;rotary.armed=true;
 rotary.at=now-RotaryUI::Controller::Dwell;rotaryModel.lastInput=now;

 applyRotary(rotary.tick(rotaryModel,now,true,true));advance(now);
 return rotary.editing;
}
bool timeClick(uint32_t now){
 if(!timeSession.locked())return false;
 if(timeSession.result){
  if(!clickMode&&uint32_t(now-timeSession.quietAt)<TimeUI::Session::Quiet)return true;
  timeSession.owner=TimeUI::Session::None;timeSession.result=false;rotaryModel.timeLocked=false;
  rotary.cancel();rotaryModel.lastInput=now;rotaryModel.message("ROTATE TO BROWSE",now);
 }else{
  bool stopped=false;
  timeSession.turn(rotaryModel,rotary,focus,studioPause,stopwatch,alerts,now,inputConfirmed(),stopped);
  if(stopped){sonicEvent(Sonic::Cue::Cancel);rotaryModel.message("TIME STOPPED",now);}
 }
 advance(now);return true;
}
bool clickButton(int code,uint32_t now){
 if(code<0||code>5||!inputFresh(now))return false;
 advance(now);
 auto& game=rotaryModel.game;
 if(game.locked()&&game.arcade){
  if(code<=1){turn(code?1:-1,now);return true;}
  if(code==3||(code==5&&game.paused)||game.phase==Blocks::Game::Finished){
   if(code==4&&game.phase==Blocks::Game::Finished)return false;
   game.phase=Blocks::Game::Idle;game.paused=false;rotary.cancel();
   rotaryModel.lastInput=now;rotaryModel.message("GAME CLOSED",now);
  }else if(code==5)game.pauseAt(now,true);
  else if(code==4){if(!game.pulse(now))return false;}
  else if(game.paused)game.pauseAt(now,false);
  else {game.motion(now);game.rotatePiece();}
  advance(now);return true;
 }
 if(studioJournal.active||(!inputConfirmed()&&!timeSession.locked()&&!game.locked()))return false;
 if(code<=1){turn(code?1:-1,now);return true;}
 if(code==4)return false;
 if(studioArt.active)return webArtExit(now)!=0;
 if(timeSession.locked())return timeClick(now);
 if(game.running()){
  if(code==3||code==5){game.phase=Blocks::Game::Idle;rotary.cancel();rotaryModel.message("GAME CLOSED",now);}
  else{game.motion(now);game.rotatePending=false;game.rotatePiece();}
  advance(now);return true;
 }
 if(game.locked()){turn(1,now);return true;}
 if(rotaryModel.blank(now)){rotaryModel.lastInput=now;rotary.cancel();advance(now);return true;}
 if(code==3||code==5){
  if(rotary.editing||rotary.armed){rotary.cancel();rotaryModel.lastInput=now;rotaryModel.message("ROTATE TO BROWSE",now);advance(now);return true;}
  return webSelect(int(Page::Light),now)!=0;
 }
 if(!rotary.editing)return enterClicked(now);
 if(rotary.brightnessMode()){rotary.cancel();rotaryModel.lastInput=now;rotaryModel.message("ROTATE TO BROWSE",now);advance(now);return true;}
 return webAction(int(rotaryModel.page),rotary.option,now)!=0;
}
int arcadeInfo(int field){
 auto& g=rotaryModel.game;
 switch(field){case 0:return g.paused;case 1:return g.charge(clockNow);case 2:return g.combo;
 case 3:return g.ship();case 4:return g.pulseColumn;case 5:return g.pulseRow;
 case 6:return g.pulseLife(clockNow);case 7:return int(g.eventSerial);case 8:return clickMode;default:return 0;}
}
int arcadeRow(int row,int active){
 if(row<0||row>=Blocks::Game::H)return 0;
 auto& g=rotaryModel.game;return g.rowMask(row,active?g.y:g.ghostTop());
}
