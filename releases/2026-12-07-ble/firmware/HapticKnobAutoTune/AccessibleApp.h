#pragma once
#include <stdint.h>
#include "AccessibleView.h"
#include "src/accessible_kit/report_hardware.h"

namespace accessible {
enum class Button { Previous, Next, Select, Back, Double, Hold };
struct Snapshot {
  accessible_ui::Snapshot view{};
  uint32_t timerSpanMs=0, stamp=0;bool quiet=false;
  int page=0, option=0, optionCount=0, actual=-1, desired=-1, step=1;
  int timeState=0, gamePhase=0, gameReason=0, gameScore=0, gameLines=0;
  int matrixMode=0, matrixValue=0, audioHz=0, audioNotes=0;
  int lastClicks=0, inputStatus=0;
  bool editing=false, armed=false, sensorHealthy=false, pending=false, motion=false;
  bool timerRunning=false, stopwatchRunning=false, link=false, ambient=false;
  bool matrixAvailable=false, audioAvailable=false, audioEnabled=false, blank=false;
  int ambientRaw=-1;
  uint32_t timerRemainingMs=0, stopwatchMs=0, audioRevision=0;
  char optionLabel[32]{}, notice[64]{};
};

void begin(uint32_t ms);
void sample(int raw,bool valid,uint32_t ms,bool reverse=false,
            ReportHardware::SensorHealth reason=ReportHardware::SensorHealth::Stale);
void suspend(uint32_t ms);
bool press(Button button,uint32_t ms);
bool setInputMode(bool click,uint32_t ms);
void resetAngleBaseline();
bool musicModalAvailable();
void musicFocus(uint32_t ms);
void musicSample(int raw,bool valid,uint32_t ms,bool reverse,ReportHardware::SensorHealth reason);
void stopTimeByHand(uint32_t ms);
bool selectPage(int page,uint32_t ms);
bool applyOption(int page,int option,uint32_t ms);
bool timeAction(int action,int minutes,uint32_t ms);
bool virtualInput(int channel,int value,uint32_t ms);
Snapshot snapshot();
enum class ReceiverCommand { Open, Ping, Acknowledge, Close, Local };
struct ReceiverState { int session; bool linked; uint32_t request; int target, mode, value; uint32_t audioRevision; int audioCount; bool needsReadback; };
bool receiverCommand(ReceiverCommand command,int session,uint32_t request,int level,uint32_t ms);
ReceiverState receiverState(uint32_t ms);
bool receiverVirtualUsbOpen(int session,int level,uint32_t ms);
bool receiverVirtualUsbSensors(int session,int raw,int matrix,int sound,uint32_t ms);
bool receiverBleOpen(int session,int level,bool virtualBoard,uint32_t ms);
bool receiverSensors(int session,int ambientRaw,int matrix,int sound,uint32_t ms);
int menuCount(int page);
const char* menuLabel(int page,int option);
const char* pageName(int page);
int noteHz(int index);
int noteMs(int index);
int matrixPixel(int index);
int gameCell(int x,int y);
uint32_t settingsRevision();
bool readSettings(uint8_t bytes[10]);
bool loadSettings(const uint8_t bytes[10]);
void settingsSaved(bool ok);
}
