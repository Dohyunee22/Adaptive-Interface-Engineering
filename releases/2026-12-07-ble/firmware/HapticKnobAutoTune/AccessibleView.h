#pragma once
#include <stdint.h>
#include <type_traits>

namespace accessible_ui {

struct Snapshot {
  bool active = false, dark = false, large = true, editing = false;
  bool matrixVisible = false, gameVisible = false, graph = false;
  bool contrast = false, blank = false;
  uint8_t page = 0, tone = 0, graphCount = 0;
  uint8_t glyph=0, footerTone=0, ringTone=0, bars=1, state=0;
  bool ring=false, sensorHealthy=false;
  uint8_t gamePhase=0, gameReason=0, gameNext=0, gameStatus=0;
  uint16_t gameLines=0;
  bool clickMode=false,arcadePaused=false;
  uint8_t ghost[12]{},activePiece[12]{},charge=100,combo=0,shipColumn=2,pulseColumn=255,pulseRow=255,pulseLife=0;
  uint32_t arcadeEvent=0;
  uint32_t gameScore=0;
  int16_t gauge = -1;
  char heading[32]{}, value[32]{}, subtitle[32]{}, detail[32]{}, footer[32]{};
  uint16_t matrixRows[8]{}, samples[24]{};
  uint8_t game[12][6]{};
};
static_assert(std::is_trivially_copyable<Snapshot>::value, "LCD queue copies snapshots by value");
}
