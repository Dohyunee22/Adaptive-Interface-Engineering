

#include "../firmware/HapticKnobAutoTune/AccessibleApp.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>

int main(int argc,char** argv){
  assert(argc==3);
  const int page=std::atoi(argv[1]),option=std::atoi(argv[2]);
  uint32_t t=0;
  auto wait=[&](unsigned ms){while(ms){unsigned delta=ms>25?25:ms;t+=delta;ms-=delta;accessible::sample(1000,true,t);}};
  accessible::begin(0);wait(25);
  assert(accessible::selectPage(page,t));
  assert(accessible::press(accessible::Button::Select,t));
  auto s=accessible::snapshot();assert(s.editing);
  const int count=s.optionCount,steps=(option-s.option+count)%count;
  for(int i=0;i<steps;++i){wait(175);assert(accessible::press(accessible::Button::Next,t));}
  wait(2250);s=accessible::snapshot();
  assert(s.editing&&s.option==option&&s.gamePhase==0&&!s.stopwatchRunning&&!s.timerRunning);
  assert(accessible::press(accessible::Button::Select,t));
  wait(200);s=accessible::snapshot();
  std::printf("%d %d %d %d %d %d %d %d %d %d %u %u %d %d %d %d %d %d %u %u ",
              s.page,s.option,int(s.editing),int(s.armed),s.actual,s.desired,s.step,s.audioNotes,
              int(s.timerRunning),int(s.stopwatchRunning),unsigned(s.timerRemainingMs),unsigned(s.stopwatchMs),
              s.gamePhase,s.gameScore,s.gameLines,int(s.view.clickMode),s.matrixMode,s.matrixValue,
              unsigned(s.view.gameNext),s.audioRevision);
  for(int i=0;i<72;++i)std::printf("%02x",accessible::matrixPixel(i));
  std::printf("\n");
}
