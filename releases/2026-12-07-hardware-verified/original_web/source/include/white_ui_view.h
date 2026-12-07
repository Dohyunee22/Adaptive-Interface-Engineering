
#pragma once

#include "white_ui_core.h"

namespace WhiteUI {

enum class Glyph : uint8_t {
    None,
    Check,
    Sun,
    Moon,
    Bars,
    Wifi,
    Warning,
    Wave,
    Clock,
    Star,
    Trend,
    Sensor,
    Info,
    Logo,
    Sliders
};

enum class Tone : uint8_t {
    Blue,
    Gold,
    Red,
    Green,
    Gray
};

struct View {
    Frame frame;

    Glyph glyph = Glyph::None;

    Tone tone = Tone::Blue;
    Tone footerTone = Tone::Blue;
    Tone ringTone = Tone::Blue;

    bool ring = false;

    int gauge = -1;

    uint8_t bars = 1;
};

inline bool sensorWaiting(const char* status) {
    return strcmp(status, "WAITING") == 0;
}

inline bool sensorUnknown(const char* status) {
    return !status[0] || strcmp(status, "UNKNOWN") == 0;
}

inline Tone sensorTone(const char* status) {

    if (sensorHealthy(status)) return Tone::Green;

    if (sensorWaiting(status) ||
        !strcmp(status, "MAGNET_WEAK") ||
        !strcmp(status, "MAGNET_STRONG")) {
        return Tone::Gold;
    }

    if (sensorUnknown(status)) return Tone::Gray;

    return Tone::Red;
}

inline const char* sensorDetail(const char* status) {

    if (sensorHealthy(status)) return "NORMAL";
    if (sensorWaiting(status)) return "INITIALIZING";

    if (!strcmp(status, "I2C_ERROR")) return "I2C ERROR";
    if (!strcmp(status, "NO_MAGNET")) return "NO MAGNET";
    if (!strcmp(status, "MAGNET_WEAK")) return "WEAK SIGNAL";
    if (!strcmp(status, "MAGNET_STRONG")) return "STRONG SIGNAL";
    if (!strcmp(status, "MAGNET_INVALID")) return "INVALID SIGNAL";
    if (!strcmp(status, "STALE")) return "NO FRESH DATA";

    return "UNKNOWN STATUS";
}

inline View makeView(const Model& m) {

    View v;

    v.frame = makeFrame(m);

    Frame& f = v.frame;
    const Snapshot& s = m.current;

#if DIAL_TIME_PAGES
    if(m.timeLocked&&(m.page==Page::Timer||m.page==Page::Stopwatch)){
        const bool timer=m.page==Page::Timer;
        v.glyph=Glyph::Clock;v.tone=timer?Tone::Gold:Tone::Blue;
        v.ringTone=v.tone;v.ring=true;v.gauge=percentOK(m.timeProgress)?m.timeProgress:0;
        v.footerTone=m.timeState==3?Tone::Green:m.timeState==4?Tone::Red:v.tone;
        const bool healthy=sensorHealthy(s.sensor);
        if(!healthy){put(f.detail,"SENSOR CHECK / LOCAL TIME");v.footerTone=Tone::Red;}
        else if(s.state==State::Unavailable)put(f.detail,"LOCAL TIME / LINK LOST");
        else if(s.state==State::Pending)put(f.detail,"LOCAL TIME / SYNC WAIT");
        else if(s.state==State::Simulation)put(f.detail,"LOCAL TIME / SIMULATION");
        put(f.footer,m.timeState==1||m.timeState==2?"TURN L/R TO STOP":"TURN TO BROWSE");
        f.graph=false;return v;
    }
#endif
    // Unavailable state overrides all other pages.
    if (s.state == State::Unavailable) {

        put(f.heading,"SYSTEM");
        put(f.value,"NOT READY");
        put(f.subtitle,"CONTROL UNAVAILABLE");
        put(f.detail,"CHECK SYSTEM");
        put(f.footer,"UNAVAILABLE");

        f.graph = false;

        v.glyph = Glyph::Warning;
        v.tone = Tone::Red;
        v.footerTone = Tone::Red;

        return v;
    }

    // Pending state never displays an unconfirmed
    // request as an applied setting.
    if (s.state == State::Pending) {

        put(f.heading,"LIGHT");

        pct(f.value,s.actual);

        put(f.subtitle,"LAST REPORTED");

        if (percentOK(s.desired)) {
            snprintf(f.detail,32,
                     "REQUEST %d%%",s.desired);
        } else {
            put(f.detail,"REQUEST --");
        }

        put(f.footer,"PENDING");

        v.glyph = Glyph::Clock;

        v.tone = Tone::Gold;
        v.footerTone = Tone::Gold;
        v.ringTone = Tone::Gold;

        v.ring = percentOK(s.actual);
        v.gauge = s.actual;

        if (!sensorHealthy(s.sensor)) {

            v.glyph = Glyph::Warning;
            v.tone = sensorTone(s.sensor);
            v.footerTone = v.tone;

            put(f.footer, "PENDING / SENSOR");
        }

        return v;
    }

    switch (m.visiblePage()) {

    case Page::Light:

        v.ring = percentOK(s.actual);
        v.gauge = s.actual;

        if (s.actual == 0 || s.actual == 100) {

            v.glyph = Glyph::Sun;
            v.tone = Tone::Gold;
            v.ringTone = Tone::Gold;

            put(f.subtitle,
                s.actual == 100
                ? "UPPER LIMIT"
                : "LOWER LIMIT");

            put(f.detail,
                s.actual == 100
                ? "MAXIMUM BRIGHTNESS"
                : "MINIMUM BRIGHTNESS");

            put(f.footer,"LIMIT REACHED");

        } else {

            v.glyph = Glyph::Check;
            v.tone = Tone::Green;
            v.ringTone = Tone::Blue;

            put(f.subtitle,"SETTING APPLIED");

            if (stepOK(s.step)) {
                snprintf(f.detail,32,
                         "STEP %d%%",s.step);
            } else {
                put(f.detail,"STEP --");
            }

            put(f.footer,"CONFIRMED");
        }
        break;

    case Page::Environment:

        put(f.heading,"ENVIRONMENT");

        if (!s.ambientValid) {

            put(f.value,"--");
            put(f.subtitle,"NO FRESH DATA");
            put(f.detail,"AMBIENT SENSOR");

            v.glyph = Glyph::Info;
            v.tone = Tone::Gray;

        } else if (!s.classified) {

            snprintf(f.value,32,"%d",s.raw);

            put(f.subtitle,"RELATIVE ADC");
            put(f.detail,"UNCALIBRATED");

            v.glyph = Glyph::Sun;
            v.tone = Tone::Gray;

        } else {

            put(f.value,s.dark ? "DARK" : "BRIGHT");

            put(f.subtitle,
                s.dark ? "LOW AMBIENT LIGHT"
                       : "HIGH AMBIENT LIGHT");

            snprintf(f.detail,32,"ADC %d",s.raw);

            v.glyph =
                s.dark ? Glyph::Moon : Glyph::Sun;

            v.tone = Tone::Gold;
        }

        put(f.footer,"ENVIRONMENT");
        break;

    case Page::Trend:

        v.glyph = Glyph::Trend;

        put(f.subtitle,"RECENT ADC SAMPLES");

        put(f.footer,"SESSION HISTORY");
        break;

    case Page::Control:

        v.glyph = Glyph::Bars;

        v.bars = s.step == 1 ? 1 :
                 s.step == 10 ? 3 :
                 s.step == 25 ? 5 : 0;

        if (!stepOK(s.step)) {
            v.tone = Tone::Gray;
        }

        put(f.subtitle,
            s.step == 1 ? "PRECISION MODE" :
            s.step == 10 ? "NORMAL MODE" :
            s.step == 25 ? "QUICK MODE" :
            "UNAVAILABLE");

        put(f.detail,
            s.step == 1 ? "FINE ADJUSTMENT" :
            s.step == 10 ? "NORMAL ADJUSTMENT" :
            s.step == 25 ? "LARGE ADJUSTMENT" :
            "NO VALID STEP");

        put(f.footer,"CONTROL MODE");
        break;

    case Page::Suggestion:

        v.glyph = Glyph::Sliders;

        v.tone = stepOK(s.recommendation)
                 ? Tone::Gold : Tone::Gray;

        put(f.heading,"RECOMMEND");

        put(f.subtitle,
            s.recommendation == 1 ? "PRECISION MODE" :
            s.recommendation == 10 ? "NORMAL MODE" :
            s.recommendation == 25 ? "QUICK MODE" :
            "NO RECOMMENDATION");

        put(f.detail,
            stepOK(s.recommendation)
            ? "APPROVAL REQUIRED"
            : "NO FRESH SUGGESTION");

        put(f.footer,"SUGGESTED STEP");

        if (!s.recommendationEnabled) {

            put(f.value, "--");
            v.tone = Tone::Gray;

            put(f.subtitle, "MODE DISABLED");
            put(f.detail, "RECOMMENDATION OFF");
        }
        break;

    case Page::Network:

        v.glyph = Glyph::Wifi;

        put(f.heading,"CONNECTION");
        put(f.value,"SYNCED");
        put(f.subtitle,"STATE SYNCHRONIZED");
        put(f.detail,"RECEIVER STATE");
        put(f.footer,"CONNECTED");
        break;

    case Page::Sensor:

        put(f.heading, "SENSOR HEALTH");
        put(f.subtitle, "ANGLE SENSOR");
        put(f.detail, sensorDetail(s.sensor));

        v.tone = sensorTone(s.sensor);

        if (sensorHealthy(s.sensor)) {

            v.glyph = Glyph::Check;
            put(f.value, "READY");
            put(f.footer, "SENSOR OK");

        } else if (sensorWaiting(s.sensor)) {

            v.glyph = Glyph::Clock;
            put(f.value, "WAITING");
            put(f.footer, "INITIALIZING");

        } else if (sensorUnknown(s.sensor)) {

            v.glyph = Glyph::Info;
            put(f.value, "UNKNOWN");
            put(f.footer, "CHECK SENSOR");

        } else {

            v.glyph = Glyph::Warning;
            put(f.value, "CHECK");
            put(f.footer, "CHECK SENSOR");
        }
        break;

    case Page::Accessibility:

        v.glyph = Glyph::Wave;

        put(f.heading,"AUDIO");
        put(f.value,"GUIDE");
        put(f.subtitle,"SOUND READBACK");
        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.detail,"STOP THEN ROTATE");
#else
        put(f.detail,"CONFIRM REQUEST");
#endif
        put(f.footer,"ACCESSIBILITY");
        break;

    case Page::Favorites:

        v.glyph = Glyph::Star;

        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.detail,"STOP THEN ROTATE");
#else
        put(f.detail,"VIEW ONLY");
#endif
        put(f.footer,"SAVED PRESET");
        break;

#if DIAL_TIME_PAGES
    case Page::Timer: case Page::Stopwatch:
        v.glyph=Glyph::Clock;
        v.tone=m.visiblePage()==Page::Timer?Tone::Gold:Tone::Blue;
        v.ringTone=v.tone;v.ring=true;v.gauge=percentOK(m.timeProgress)?m.timeProgress:0;
        put(f.footer,"ROTATE TO BROWSE");
        break;
#endif
#if DIAL_BLOCKS_GAME
    case Page::BlocksGame:
        v.glyph=Glyph::Bars;v.bars=3;v.tone=Tone::Blue;put(f.footer,"STOP TO ENTER");break;
#endif
    case Page::Activity:

        v.glyph = Glyph::Bars;
        v.bars = 3;

        put(f.footer,"SESSION ACTIVITY");
        break;

    case Page::Performance:

        v.glyph = Glyph::Clock;

        put(f.footer,"UI OBSERVATION");

        if (!m.stats.settleCount) {
            v.tone = Tone::Gray;
        }
        break;

    case Page::System:

        v.glyph = Glyph::Logo;

        put(f.footer,"SYSTEM INFO");
        break;

    case Page::Guide:

        v.glyph = Glyph::Info;

        put(f.footer,"USER GUIDE");
        break;

    default:
        break;
    }

    v.footerTone = v.tone;

#if defined(DIAL_HANDOVER_UX) && DIAL_HANDOVER_UX
    // Page-specific defaults must not overwrite the common semantic projection.
    if(m.contextKind>=1&&m.contextKind<=11&&m.contextValue>=0&&m.contextValue<=100&&
       (s.state==State::Confirmed||s.state==State::Simulation)){
        const Frame semantic=makeFrame(m);
        put(f.value,semantic.value);put(f.subtitle,semantic.subtitle);put(f.detail,semantic.detail);
        if(m.contextKind==7||m.contextKind==11)f.graph=false;
    }
#endif

    // Simulation cannot imply a live connection
    // or confirmed physical output.
    if (s.state == State::Simulation) {

        v.glyph = Glyph::Info;
        v.tone = Tone::Gray;
        v.ringTone = Tone::Gray;
        v.footerTone = Tone::Gold;

#if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.footer,m.notice[0]?m.notice:"SIMULATION");
#else
        put(f.footer,"SIMULATION");
#endif

        if (m.visiblePage() == Page::Light) {

            put(f.subtitle,"SIMULATED VALUE");
            put(f.detail,"NO PHYSICAL OUTPUT");

        } else if (
            m.visiblePage() == Page::Network
        ) {

            put(f.value,"SIM");
            put(f.subtitle,"OFFLINE SIMULATION");
            put(f.detail,"NO LIVE CONNECTION");

        } else if (m.visiblePage() == Page::Sensor) {

            put(f.value, "SIM");
            put(f.subtitle, "NO SENSOR CHECK");
            put(f.detail, "NO LIVE STATUS");
        }

        return v;
    }

    // Confirmed light output does not establish
    // that the angle sensor is healthy.
    if (s.state == State::Confirmed &&
        !sensorHealthy(s.sensor)) {

        v.footerTone = sensorTone(s.sensor);

        put(f.footer, "CHECK SENSOR");

        if (m.visiblePage() == Page::Light) {

            v.glyph = sensorWaiting(s.sensor)
                ? Glyph::Clock : Glyph::Warning;

            v.tone = sensorTone(s.sensor);
            v.ringTone = Tone::Blue;

            put(f.subtitle, "REPORTED SETTING");
            put(f.detail, sensorDetail(s.sensor));
        }

        // Preserve sensor diagnostics on its own page.
        if (m.visiblePage() == Page::Sensor &&
            sensorWaiting(s.sensor)) {

            put(f.footer, "INITIALIZING");
        }

        return v;
    }

    // Auxiliary notices cannot replace
    // pending or unavailable states.
    const bool limitNotice =
        !strcmp(m.notice, "MAXIMUM") ||
        !strcmp(m.notice, "MINIMUM");

    if (m.notice[0] &&
        (!limitNotice || m.visiblePage() == Page::Light)) {

        put(f.footer,m.notice);

        if (!strcmp(m.notice,"SAVE FAILED")) {
            v.footerTone = Tone::Red;
        }
        else if (
            !strcmp(m.notice,"SAVE LATER") ||
            !strcmp(m.notice,"WAIT FOR CONFIRM") ||
            !strcmp(m.notice,"MAXIMUM") ||
            !strcmp(m.notice,"MINIMUM")
        ) {
            v.footerTone = Tone::Gold;
        }
        else {
            v.footerTone = Tone::Green;
        }
    }

    return v;
}

} // namespace WhiteUI
