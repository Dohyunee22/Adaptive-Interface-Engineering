#pragma once


#include <stdint.h>
#include "HapticEngine.h"
#include "AccessibleView.h"

namespace roundlcd {
struct Frame {
  hk::Params p;
  accessible_ui::Snapshot app{};
  int mode=2, bin=0, state=0, pending=0;
  float angle=0, vel=0, uq=0, cap=.9f, gain=100;
  bool enabled=false, valid=false, coast=false, event=false, waiting=false;
  uint32_t events=0;
  char reason[32]{};
};
}

#if defined(ARDUINO) && !defined(HK_LCD_HOST_TEST)
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <atomic>
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GC9A01A.h>
#include "BufferedLCDPanel.h"

namespace roundlcd {
static QueueHandle_t mailbox = nullptr;
static std::atomic<bool> show{true}, ready{false}, failed{false};
static TaskHandle_t taskHandle = nullptr;

inline accessible_ui::Snapshot displayFrame(const Frame& f){
  if(f.app.active&&f.state!=3)return f.app;
        WhiteUI::Model m{};m.current.state=WhiteUI::State::Unavailable;
        m.settings.theme=f.app.contrast?2:f.app.dark?1:0;
        const auto v=WhiteUI::makeView(m);
        accessible_ui::Snapshot fallback{};
        fallback.dark=f.app.dark;fallback.contrast=f.app.contrast;fallback.large=v.frame.large;
        fallback.glyph=uint8_t(v.glyph);fallback.tone=uint8_t(v.tone);fallback.footerTone=uint8_t(v.footerTone);fallback.ringTone=uint8_t(v.ringTone);fallback.ring=v.ring;fallback.gauge=v.gauge;fallback.bars=v.bars;
        WhiteUI::put(fallback.heading,v.frame.heading);WhiteUI::put(fallback.value,v.frame.value);WhiteUI::put(fallback.subtitle,v.frame.subtitle);WhiteUI::put(fallback.detail,v.frame.detail);WhiteUI::put(fallback.footer,v.frame.footer);
  return fallback;
}

static void worker(void*) {

  constexpr int cs=10, mosi=11, sck=12, dc=13, reset=14;
  Adafruit_GC9A01A lcd(cs,dc,reset);
  SPI.begin(sck,-1,mosi,cs);
  #ifndef DIAL_LCD_SPI_HZ
  #define DIAL_LCD_SPI_HZ 10000000u
  #endif
  lcd.begin(DIAL_LCD_SPI_HZ);
  lcd.setRotation(0);
  lcd.setTextWrap(false);
  static buffered_lcd::Panel panel;
  panel.invalidate();
  panel.boot(lcd);
  const uint32_t bootAt=millis();
  ready=true;
  bool wasOn=true, seen=false, redraw=true;
  Frame f{};
  for (;;) {
    const bool isOn=show.load();
    if (isOn!=wasOn) {
      lcd.sendCommand(isOn?0x29:0x28);
      panel.invalidate();
      wasOn=isOn;
      redraw=true;
    }
    if (!isOn) {
      vTaskDelay(pdMS_TO_TICKS(100)+1);
      continue;
    }
    const bool got=xQueueReceive(mailbox,&f,pdMS_TO_TICKS(100)+1)==pdTRUE;
    seen=seen||got;
    // A snapshot received during the logo interval remains pending until drawn.
    // The mailbox can be empty after the interval; do not lose that update.
    if (got) redraw=true;

    if (seen && redraw && (uint32_t(millis()-bootAt)>=900u||f.state==3)) {
      panel.show(lcd,displayFrame(f));
      redraw=false;
    }
    vTaskDelay(1);
  }
}
inline bool begin() {
  if (mailbox) return true;
  mailbox = xQueueCreate(1, sizeof(Frame));
  if (!mailbox) { failed = true; return false; }
  if (xTaskCreatePinnedToCore(worker, "round_lcd", 6144, nullptr, 1, &taskHandle, 0) != pdPASS) {
    vQueueDelete(mailbox);
    mailbox = nullptr;
    failed = true;
    return false;
  }
  return true;
}
inline void publish(const Frame& f) { if (mailbox) xQueueOverwrite(mailbox, &f); }
inline void setOn(bool b) { show = b; }
inline int status() { return failed.load() ? -1 : !show.load() ? 0 : ready.load() ? 2 : 1; }
}
#else
namespace roundlcd {
static Frame lastFrame;
static bool on = true;
inline bool begin() { return true; }
inline void publish(const Frame& f) { lastFrame = f; }
inline void setOn(bool b) { on = b; }
inline int status() { return on ? 2 : 0; }
}
#endif
