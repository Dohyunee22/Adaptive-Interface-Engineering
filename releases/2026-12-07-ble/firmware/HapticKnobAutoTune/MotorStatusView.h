#pragma once

#include "AccessibleEdition.h"
#include "AccessibleView.h"
#include "DialReading.h"
#include "src/accessible_kit/white_ui_view.h"

namespace roundlcd {


template<class Frame> accessible_ui::Snapshot motorView(const Frame& motor) {
  static const char* const names[]={
    "FREE ROTATE","MECHANICAL","INDEX WHEEL","VARIABLE GEAR",
    "RATCHET","SELECTOR","END STOPS","BALANCE","SPRING","TOGGLE",
    "DAMPER","FRICTION","BUMP TRACK","TEXTURE","PULSE LAB","STEP CUE"
  };
  accessible_ui::Snapshot view{};
  view.active=true;
  view.dark=motor.app.dark;
  view.contrast=motor.app.contrast;
  view.large=motor.app.large;
  view.page=uint8_t(WhiteUI::Page::System);
  const auto reading=dial::toReading(motor,101);
  const bool live=reading.status==dial::Status::live;
  const bool fault=reading.status==dial::Status::fault||reading.status==dial::Status::badProfile;
  const bool protectedState=reading.status==dial::Status::recovering||reading.status==dial::Status::sensorWait;
  const auto tone=fault?WhiteUI::Tone::Red:protectedState?WhiteUI::Tone::Gold:WhiteUI::Tone::Blue;
  view.glyph=uint8_t(fault||protectedState?WhiteUI::Glyph::Warning:WhiteUI::Glyph::Sliders);
  view.tone=view.footerTone=view.ringTone=uint8_t(tone);
  view.sensorHealthy=motor.valid;
  view.ring=live;
  view.gauge=live?int16_t(reading.frame):-1;
  WhiteUI::put(view.heading,"MOTOR");
  WhiteUI::put(view.value,live?reading.text:dial::statusText(reading.status));
  WhiteUI::put(view.subtitle,reading.mode?names[reading.mode-1]:"PROFILE UNKNOWN");
  if (motor.reason[0]) WhiteUI::put(view.detail,motor.reason);
  else std::snprintf(view.detail,sizeof(view.detail),"MODE %02u / 16",unsigned(reading.mode));
  WhiteUI::put(view.footer,fault?"CHECK DRIVE":motor.enabled?"DRIVE ON":"DRIVE OFF");
  return view;
}
}
