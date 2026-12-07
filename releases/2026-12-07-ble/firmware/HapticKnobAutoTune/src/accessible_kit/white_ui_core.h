
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

#ifndef DIAL_TIME_PAGES
#define DIAL_TIME_PAGES 0
#endif
#ifndef DIAL_BLOCKS_GAME
#define DIAL_BLOCKS_GAME 0
#endif
#if DIAL_BLOCKS_GAME
#include "block_game.h"
#endif
namespace WhiteUI {

enum class State : uint8_t {
    Unavailable, Pending, Confirmed, Simulation
};

enum class Page : uint8_t {
    Light, Environment, Trend, Control,
    Suggestion, Network, Sensor, Accessibility,
    Favorites, Activity, Performance, System,
    Guide,
#if DIAL_TIME_PAGES
    Timer, Stopwatch,
#endif
#if DIAL_BLOCKS_GAME
    BlocksGame,
#endif
    Count
};

enum class Action : uint8_t {
    Next, Previous, Home, Select,
    White, Dark, Contrast, Large,
    AutoHome, Idle, Wake,
    Save, Reset, Capture, Favorite, ClearStats
};

struct Request {
    Action action;
    uint8_t argument;
};

inline bool percentOK(int n) {
    return n >= 0 && n <= 100;
}

inline bool stepOK(int n) {
    return n == 1 || n == 10 || n == 25;
}

inline bool adcOK(int n) {
    return n >= 0 && n <= 4095;
}

inline uint32_t elapsed(uint32_t now, uint32_t then) {
    return uint32_t(now - then);
}

inline void inc(uint32_t& n) {
    if (n != UINT32_MAX) ++n;
}

inline bool sensorHealthy(const char* status) {
    return status && strcmp(status, "OK") == 0;
}

struct Snapshot {
    State state = State::Unavailable;

    int desired = -1;
    int actual = -1;
    int step = 0;
    int recommendation = 0;

    int raw = -1;

    bool ambientValid = false;
    bool classified = false;
    bool dark = false;

    uint32_t sampleId = 0;

    // Producer timestamp: display transport only.
    uint32_t producedAt = 0;
    bool timestamped = false;

    uint32_t ambientAgeAtProduction = 0;

    bool recommendationEnabled = false;

    char sensor[24] = {};
    char boot[9] = {};
};

inline uint16_t crc16(
    const uint8_t* bytes, size_t length
) {
    uint16_t crc = 0xFFFF;

    for (size_t i = 0; i < length; ++i) {
        crc ^= uint16_t(bytes[i]) << 8;

        for (int bit = 0; bit < 8; ++bit) {
            crc = uint16_t(
                (crc << 1)
                ^ ((crc & 0x8000) ? 0x1021 : 0)
            );
        }
    }

    return crc;
}

struct Settings {

    uint8_t theme = 0;
    bool large = true;
    bool autoHome = true;
    bool idle = false;

    uint8_t favorites[3] = {255, 255, 255};

#if DIAL_BLOCKS_GAME
    // Every physical boot starts in the intended White edition; saved non-theme settings remain valid.
    void applyBootTheme(){theme=0;}
#endif
    static constexpr size_t Size = 10;

    void encode(uint8_t* b) const {

        b[0] = 1;
        b[1] = theme;
        b[2] = large ? 1 : 0;
        b[3] = autoHome ? 1 : 0;
        b[4] = idle ? 1 : 0;

        for (int i = 0; i < 3; ++i) {
            b[5+i] = favorites[i];
        }

        uint16_t crc = crc16(b, 8);

        b[8] = uint8_t(crc >> 8);
        b[9] = uint8_t(crc);
    }

    bool decode(const uint8_t* b, size_t length) {

        if (!b || length != Size) return false;

        uint16_t expected =
            uint16_t(uint16_t(b[8]) << 8) | b[9];

        if (crc16(b, 8) != expected) return false;

        if (b[0] != 1 || b[1] > 2 ||
            b[2] > 1 || b[3] > 1 || b[4] > 1) {
            return false;
        }

        for (int i = 5; i < 8; ++i) {
            if (b[i] > 100 && b[i] != 255) {
                return false;
            }
        }

        theme = b[1];
        large = b[2] != 0;
        autoHome = b[3] != 0;
        idle = b[4] != 0;

        for (int i = 0; i < 3; ++i) {
            favorites[i] = b[5+i];
        }

        return true;
    }
};

struct History {

    static constexpr uint8_t Capacity = 24;

    uint16_t values[Capacity] = {};

    uint8_t count = 0;
    uint8_t head = 0;

    bool seen = false;
    uint32_t last = 0;

    void clear() {
        count = 0;
        head = 0;
        seen = false;
    }

    bool observe(int raw, uint32_t id) {

        if (!adcOK(raw)) return false;

        uint32_t delta = id - last;

        if (seen &&
            (delta == 0 || delta >= 0x80000000u)) {
            return false;
        }

        seen = true;
        last = id;

        values[head] = uint16_t(raw);

        head = uint8_t((head + 1) % Capacity);

        if (count < Capacity) ++count;

        return true;
    }

    uint16_t at(unsigned i) const {

        if (i >= count) return 0;

        unsigned start =
            (head + Capacity - count) % Capacity;

        return values[(start + i) % Capacity];
    }
};

struct Analytics {

    uint32_t changes = 0;
    uint64_t sum = 0;

    uint32_t fine = 0;
    uint32_t normal = 0;
    uint32_t quick = 0;

    bool baseline = false;
    int previous = -1;

    bool timing = false;
    int target = -1;
    uint32_t started = 0;

    uint32_t settleCount = 0;
    uint32_t lastSettle = 0;

    void disconnect() {
        baseline = false;
        timing = false;
    }

    void observe(const Snapshot& s, uint32_t now) {

        if (s.state == State::Unavailable ||
            s.state == State::Simulation) {

            disconnect();
            return;
        }

        if (s.state == State::Pending) {

            if (!percentOK(s.desired)) {
                timing = false;
                return;
            }

            if (!timing || target != s.desired) {
                timing = true;
                target = s.desired;
                started = now;
            }

            return;
        }

        if (s.state != State::Confirmed ||
            !percentOK(s.actual) ||
            s.actual != s.desired) {

            disconnect();
            return;
        }

        if (timing) {

            if (target == s.actual) {
                lastSettle = elapsed(now, started);
                inc(settleCount);
            }

            timing = false;
        }

        if (!baseline) {
            baseline = true;
            previous = s.actual;
            return;
        }

        if (previous == s.actual) return;

        previous = s.actual;

        if (changes == UINT32_MAX) return;

        ++changes;
        sum += uint64_t(s.actual);

        if (s.step == 1) inc(fine);
        if (s.step == 10) inc(normal);
        if (s.step == 25) inc(quick);
    }

    int average() const {
        return changes ? int(sum / changes) : -1;
    }
};

class Model {

    bool clockReady = false;
    uint32_t lastClock = 0;

    bool ambientSeen = false;
    bool ambientExpired = false;
    bool hadConfirmed = false;

    uint32_t ambientId = 0;
    uint32_t ambientAt = 0;
    int ambientRaw = -1;

    static void invalidateAmbient(Snapshot& s) {
        s.ambientValid = false;
        s.classified = false;
        s.recommendation = 0;
        s.raw = -1;
    }

    void guardAmbient(Snapshot& s, uint32_t now,
                      bool sessionChanged) {

        if (sessionChanged ||
            s.state == State::Unavailable ||
            s.state == State::Simulation) {

            ambientSeen = false;
            ambientExpired = false;
        }

        if (!s.ambientValid) return;

        const uint32_t sampled =
            s.timestamped
            ? uint32_t(s.producedAt -
                       s.ambientAgeAtProduction)
            : now;

        const uint32_t delta = s.sampleId - ambientId;

        if (!ambientSeen ||
            (delta != 0 && delta < 0x80000000u)) {

            ambientSeen = true;
            ambientExpired = false;
            ambientId = s.sampleId;
            ambientAt = sampled;
            ambientRaw = s.raw;

        } else if (delta != 0 ||
                   s.raw != ambientRaw ||
                   ambientExpired) {

            invalidateAmbient(s);
            return;

        } else {

            // Repeated observations cannot become
            // younger simply because they arrive again.
            if (elapsed(now, sampled) >
                elapsed(now, ambientAt)) {

                ambientAt = sampled;
            }
        }

        if (elapsed(now, ambientAt) > 2500u) {
            ambientExpired = true;
            invalidateAmbient(s);
        }
    }

public:

    Settings settings;
    History history;
    Analytics stats;

    Snapshot current;

    Page page = Page::Light;

    uint8_t favoriteIndex = 0;
#if defined(DIAL_CONTEXT_UX) && DIAL_CONTEXT_UX
    // Semantic data only. Existing renderer, layout and palette are unchanged.
    uint8_t contextKind=0; int contextValue=-1;
#endif

#if DIAL_TIME_PAGES
    bool timeLocked=false; uint32_t timeSeconds=0; uint8_t timeState=0; // 0 ready, 1 running, 2 paused, 3 complete/limit, 4 stopped
    int timeProgress=0;
#endif
#if DIAL_BLOCKS_GAME
    Blocks::Game game;
#endif
    uint64_t uptime = 0;

    uint32_t lastInput = 0;
    uint32_t received = 0;

    bool seen = false;
    bool saveRequested = false;

    const char* notice = "";
    uint32_t noticeAt = 0;

    void message(const char* text, uint32_t now) {

        if (!text) return;

        // An active storage failure takes precedence
        // over ordinary informational notices.
        if (!strcmp(notice, "SAVE FAILED") &&
            elapsed(now, noticeAt) < 2200u &&
            strcmp(text, "SAVE FAILED") != 0 &&
            strcmp(text, "SETTINGS SAVED") != 0 &&
            strcmp(text, "ALREADY SAVED") != 0) {
            return;
        }

        notice = text;
        noticeAt = now;
    }

    bool confirmed() const {

        return current.state == State::Confirmed &&
               percentOK(current.actual) &&
               current.actual == current.desired;
    }

    void tick(uint32_t now) {

        if (!clockReady) {
            clockReady = true;
            uptime = now;
        } else {
            uptime += elapsed(now, lastClock);
        }

        lastClock = now;

        if (notice[0] &&
            elapsed(now, noticeAt) >= 2200u) {
            notice = "";
        }

        if (settings.autoHome &&
#if DIAL_BLOCKS_GAME
            !game.locked() &&
#endif
#if DIAL_TIME_PAGES
            page!=Page::Timer && page!=Page::Stopwatch &&
#endif
            elapsed(now, lastInput) >= 15000u) {
            page = Page::Light;
        }

        if (ambientSeen &&
            elapsed(now, ambientAt) > 2500u) {

            ambientExpired = true;
            invalidateAmbient(current);
        }

        if (seen && elapsed(now, received) > 1200u) {

            if (!strcmp(notice, "MAXIMUM") ||
                !strcmp(notice, "MINIMUM") ||
                !strcmp(notice, "CONNECTION RESTORED")) {
                notice = "";
            }

            seen = false;

            current = Snapshot();
            stats.disconnect();
            history.clear();
        }
    }

    void update(Snapshot s, uint32_t now) {

        if (s.timestamped) {

            const uint32_t age =
                elapsed(now, s.producedAt);

            // Do not treat a delayed queue item as fresh.
            if (age > 1200u) {

                s = Snapshot();

            } else if (s.ambientValid &&
                s.ambientAgeAtProduction > 2500u-age) {

                s.ambientValid = false;
                s.classified = false;
                s.recommendation = 0;
                s.raw = -1;
            }
        }

        s.sensor[sizeof(s.sensor)-1] = '\0';
        s.boot[sizeof(s.boot)-1] = '\0';

        if (unsigned(s.state) >
            unsigned(State::Simulation)) {

            s = Snapshot();
        }

        if (!percentOK(s.actual)) s.actual = -1;
        if (!percentOK(s.desired)) s.desired = -1;
        if (!stepOK(s.step)) s.step = 0;

        if (!s.recommendationEnabled ||
            !stepOK(s.recommendation)) {
            s.recommendation = 0;
        }

        if (!s.ambientValid || !adcOK(s.raw)) {
            s.ambientValid = false;
            s.classified = false;
            s.recommendation = 0;
            s.raw = -1;
        }

        if (s.state == State::Confirmed &&
            (s.actual < 0 || s.actual != s.desired)) {
            s.state = State::Unavailable;
        }

        if (s.state == State::Unavailable ||
            s.state == State::Simulation) {

            s.ambientValid = false;
            s.classified = false;
            s.recommendation = 0;
            s.raw = -1;
        }

        bool sessionChanged =
            strcmp(current.boot, s.boot) != 0;

        // Remove notices that contradict the new state.
        if ((!strcmp(notice, "MAXIMUM") &&
             (sessionChanged ||
              s.state != State::Confirmed ||
              s.actual != 100)) ||

            (!strcmp(notice, "MINIMUM") &&
             (sessionChanged ||
              s.state != State::Confirmed ||
              s.actual != 0)) ||

            (!strcmp(notice, "CONNECTION RESTORED") &&
             (sessionChanged ||
              s.state != State::Confirmed))) {

            notice = "";
        }

        if (sessionChanged) {
            history.clear();
            stats.disconnect();
        }

        guardAmbient(s, now, sessionChanged);

        if (!s.ambientValid ||
            !s.classified ||
            !s.recommendationEnabled) {

            s.recommendation = 0;
        }

        bool recovered =
            (seen || hadConfirmed) &&
            current.state == State::Unavailable &&
            s.state == State::Confirmed;

        if (s.state == State::Confirmed) {
            hadConfirmed = true;
        }

        bool endpoint =
            seen &&
            !sessionChanged &&
            current.actual != s.actual &&
            s.state == State::Confirmed &&
            (s.actual == 0 || s.actual == 100);

        if (!seen ||
            current.state != s.state ||
            current.actual != s.actual ||
            current.desired != s.desired ||
            current.step != s.step ||
            strcmp(current.sensor, s.sensor) != 0) {

            lastInput = now;
        }

        current = s;
        received = s.timestamped ? s.producedAt : now;
        seen = true;

        if (s.state == State::Unavailable ||
            s.state == State::Simulation) {

            history.clear();
        }
        else if (s.ambientValid) {
            history.observe(s.raw, s.sampleId);
        }

        stats.observe(s, now);

        if (recovered) {
            message("CONNECTION RESTORED", now);
        }
        else if (endpoint) {
            message(
                s.actual == 0 ? "MINIMUM" : "MAXIMUM",
                now
            );
        }
    }

    Page visiblePage() const {
#if DIAL_BLOCKS_GAME
        if(game.locked())return Page::BlocksGame;
#endif
#if DIAL_TIME_PAGES
        if(timeLocked&&(page==Page::Timer||page==Page::Stopwatch))return page;
#endif

        if (current.state == State::Unavailable ||
            current.state == State::Pending) {
            return Page::Light;
        }

        if (unsigned(page) >= unsigned(Page::Count)) {
            return Page::Light;
        }

        return page;
    }

    bool blank(uint32_t now) const {

        return settings.idle &&
#if DIAL_BLOCKS_GAME
               !game.locked() &&
#endif
#if DIAL_TIME_PAGES
               page!=Page::Timer && page!=Page::Stopwatch &&
#endif
               confirmed() &&
               !notice[0] &&
               elapsed(now, lastInput) >= 60000u;
    }

    void action(Request r, uint32_t now) {

        lastInput = now;

        switch (r.action) {

        case Action::Next:
            page = Page(
                (unsigned(page)+1)
                % unsigned(Page::Count)
            );
            break;

        case Action::Previous:
            page = Page(
                (unsigned(page)+unsigned(Page::Count)-1)
                % unsigned(Page::Count)
            );
            break;

        case Action::Home:
            page = Page::Light;
            break;

        case Action::Select:
            if (r.argument < unsigned(Page::Count)) {
                page = Page(r.argument);
            }
            break;

        case Action::White:
            settings.theme = 0;
            break;

        case Action::Dark:
            settings.theme = 1;
            break;

        case Action::Contrast:
            settings.theme = 2;
            break;

        case Action::Large:
            settings.large = !settings.large;
            break;

        case Action::AutoHome:
            settings.autoHome = !settings.autoHome;
            break;

        case Action::Idle:
            settings.idle = !settings.idle;
            break;

        case Action::Wake:
            break;

        case Action::Save:
            saveRequested = true;
            break;

        case Action::Reset:
            settings = Settings();
            page = Page::Light;
            favoriteIndex = 0;
            message("DEFAULTS LOADED", now);
            break;

        case Action::Favorite:
            if (r.argument < 3) {
                favoriteIndex = r.argument;
                page = Page::Favorites;
            }
            break;

        case Action::Capture:
            if (r.argument < 3 && confirmed()) {

                settings.favorites[r.argument] =
                    uint8_t(current.actual);

                favoriteIndex = r.argument;
                page = Page::Favorites;

                message("PRESET STORED", now);
            } else {
                message("WAIT FOR CONFIRM", now);
            }
            break;

        case Action::ClearStats:
            stats = Analytics();
            history.clear();
            message("SESSION RESET", now);
            break;
        }
    }
};

struct Frame {

    char heading[32] = {};
    char value[32] = {};
    char subtitle[32] = {};
    char detail[32] = {};
    char footer[32] = {};

    int gauge = -1;

    uint8_t tone = 0;
    bool large = true;

    bool graph = false;
    uint8_t count = 0;

    uint16_t samples[24] = {};
};

inline void put(char* target, const char* value) {

    snprintf(target, 32, "%s", value ? value : "--");
}

inline void pct(char* target, int value) {

    if (!percentOK(value)) put(target, "--");
    else snprintf(target, 32, "%d%%", value);
}

inline Frame makeFrame(const Model& m) {

    Frame f;

    const Snapshot& s = m.current;

    f.large = m.settings.large;

    switch (m.visiblePage()) {

    case Page::Light:

        put(f.heading, "LIGHT");

        pct(f.value,
            s.state == State::Unavailable
            ? -1 : s.actual);

        if (s.state == State::Unavailable) {

            put(f.subtitle, "NO CURRENT STATE");
            put(f.detail, "CHECK SYSTEM");
            f.tone = 2;

        } else if (s.state == State::Pending) {

            put(f.subtitle, "LAST REPORTED");

            if (percentOK(s.desired)) {
                snprintf(f.detail, 32,
                         "REQUEST %d%%", s.desired);
            } else {
                put(f.detail, "REQUEST --");
            }

            f.gauge = s.actual;
            f.tone = 1;

        } else {

            put(f.subtitle,
                s.state == State::Simulation
                ? "SIMULATED VALUE"
                : "APPLIED BRIGHTNESS");

            if (stepOK(s.step)) {
                snprintf(f.detail,32,
                         "STEP %d%%",s.step);
            } else {
                put(f.detail,"STEP --");
            }

            f.gauge = s.actual;
        }
        break;

    case Page::Environment:

        put(f.heading, "ENVIRONMENT");

        if (s.ambientValid) {
            snprintf(f.value, 32, "%d", s.raw);
        } else {
            put(f.value, "--");
        }

        put(f.subtitle, "RELATIVE ADC - NOT LUX");

        put(f.detail,
            !s.ambientValid ? "NO FRESH SAMPLE" :
            !s.classified ? "UNCALIBRATED" :
            s.dark ? "DARK ENVIRONMENT" :
            "BRIGHT ENVIRONMENT");
        break;

    case Page::Trend:

        put(f.heading, "AMBIENT TREND");
        put(f.subtitle, "RECENT ADC SAMPLES");

        put(f.detail,
            s.ambientValid
            ? "SESSION HISTORY"
            : "HISTORY - NOT LIVE");

        f.graph = true;
        f.count = m.history.count;

        for (unsigned i=0; i<f.count; ++i) {
            f.samples[i] = m.history.at(i);
        }
        break;

    case Page::Control:

        put(f.heading, "CONTROL MODE");

        pct(f.value, stepOK(s.step) ? s.step : -1);

        put(f.subtitle,
            s.step == 1 ? "PRECISION" :
            s.step == 10 ? "NORMAL" :
            s.step == 25 ? "QUICK" :
            "UNAVAILABLE");

        put(f.detail, "ADJUSTMENT STEP");
        break;

    case Page::Suggestion:

        put(f.heading, "SUGGESTION");

        pct(f.value, stepOK(s.recommendation)
                     ? s.recommendation : -1);

        put(f.subtitle, "RECOMMENDED STEP");

        put(f.detail,
            stepOK(s.recommendation)
            ? "APPROVAL REQUIRED"
            : "NO FRESH RECOMMENDATION");

        f.tone = 1;
        break;

    case Page::Network:

        put(f.heading, "NETWORK");

        put(f.value,
            s.state == State::Simulation
            ? "SIM" : "SYNCED");

        put(f.subtitle,
            s.state == State::Simulation
            ? "OFFLINE SIMULATION"
            : "STATE SYNCHRONIZED");

        put(f.detail, "CONNECTION STATUS");
        break;

    case Page::Sensor:

        put(f.heading, "SENSOR HEALTH");
        put(f.value, s.sensor[0] ? s.sensor : "UNKNOWN");
        put(f.subtitle, "ANGLE SENSOR STATUS");
        put(f.detail, "DIAGNOSTICS");
        break;

    case Page::Accessibility:

        put(f.heading, "ACCESSIBILITY");
        put(f.value, "AUDIO");
        put(f.subtitle, "SOUND READBACK GUIDE");
        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.detail, "STOP THEN ROTATE");
#else
        put(f.detail, "USE CONFIRM REQUEST");
#endif
        break;

    case Page::Favorites:

        put(f.heading, "FAVORITES");

        pct(f.value,
            m.settings.favorites[
                m.favoriteIndex < 3 ? m.favoriteIndex : 0
            ]);

        snprintf(f.subtitle,32,
                 "SAVED PRESET %u",
                 unsigned(m.favoriteIndex)+1);

        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.detail,"STOP THEN ROTATE");
#else
        put(f.detail,"VIEW ONLY");
#endif
        break;

#if DIAL_TIME_PAGES
    case Page::Timer: case Page::Stopwatch: {
        const bool timer=m.visiblePage()==Page::Timer;
        put(f.heading,timer?"TIMER":"STOPWATCH");
        unsigned n=m.timeSeconds; if(n>5999u)n=5999u;
        unsigned mm=n/60u,ss=n%60u;
        char digits[]={char('0'+mm/10),char('0'+mm%10),':',char('0'+ss/10),char('0'+ss%10),0};
        put(f.value,digits);
        const char* states[]={"READY","RUNNING","PAUSED","COMPLETE","STOPPED"};
        put(f.subtitle, m.timeState==3&&!timer?"LIMIT REACHED":states[m.timeState<=4?m.timeState:0]);
        put(f.detail,timer?"COUNTDOWN / MIN:SEC":"ELAPSED / MIN:SEC");
        put(f.footer,m.timeLocked?(m.timeState==1||m.timeState==2?"TURN L/R TO STOP":"TURN TO BROWSE"):"ROTATE TO BROWSE");
        break;
    }
#endif
#if DIAL_BLOCKS_GAME
    case Page::BlocksGame:
        put(f.heading,"BLOCKS");put(f.value,"PLAY");put(f.subtitle,"FALLING BLOCKS");put(f.detail,"ROTATE / STOP TO ENTER");break;
#endif
    case Page::Activity:

        put(f.heading, "ACTIVITY");

        snprintf(f.value,32,"%lu",
                 (unsigned long)m.stats.changes);

        put(f.subtitle,"OBSERVED CHANGES");

        if (m.stats.average() < 0) {
            put(f.detail,"AVERAGE --");
        } else {
            snprintf(f.detail,32,"AVERAGE %d%%",
                     m.stats.average());
        }
        break;

    case Page::Performance:

        put(f.heading,"PERFORMANCE");

        if (m.stats.settleCount) {

            snprintf(f.value,32,"%lums",
                     (unsigned long)m.stats.lastSettle);

        } else {
            put(f.value,"--");
        }

        put(f.subtitle,"OBSERVED UI SETTLE");
        put(f.detail,"NOT MQTT RTT");
        break;

    case Page::System: {

        put(f.heading,"ACCESSIBLE DIAL");
        put(f.value,"AD");

        put(f.subtitle,
            m.settings.theme == 1 ? "DARK EDITION" :
            m.settings.theme == 2 ? "HIGH CONTRAST" :
            "WHITE EDITION");

        uint64_t minutes = m.uptime / 60000ULL;

        snprintf(f.detail,32,"UP %lluh %llum",
                 (unsigned long long)(minutes/60),
                 (unsigned long long)(minutes%60));
        break;
    }

    case Page::Guide:

        put(f.heading,"GUIDE");
        put(f.value,"HELP");
        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.subtitle,"ROTATE TO BROWSE");
        #if defined(DIAL_CALM_UX) && DIAL_CALM_UX
        put(f.detail,"STOP 1.5S TO ENTER");
#else
        put(f.detail,"STOP 1.2S TO ENTER");
#endif
#else
        put(f.subtitle,"UI NEXT / PREV / HOME");
        put(f.detail,"CONFIRM FOR READBACK");
#endif
        break;

    default:
        break;
    }

#if defined(DIAL_CONTEXT_UX) && DIAL_CONTEXT_UX
    if((s.state==State::Confirmed||s.state==State::Simulation)&&m.contextValue>=0&&m.contextValue<=100){
        if(m.contextKind==1&&m.visiblePage()==Page::Favorites){pct(f.value,m.contextValue);put(f.subtitle,"SCENE PREVIEW");put(f.detail,"STOP TO APPLY");}
        else if(m.contextKind==2&&m.visiblePage()==Page::Suggestion){pct(f.value,m.contextValue);put(f.subtitle,"TAUGHT PREFERENCE");put(f.detail,"APPROVAL REQUIRED");}
        else if(m.contextKind==3&&m.visiblePage()==Page::Activity){snprintf(f.value,32,"%d MIN",m.contextValue);put(f.subtitle,"FOCUS REMAINING");put(f.detail,"COUNTDOWN");}
        else if(m.contextKind==4&&m.visiblePage()==Page::Activity){snprintf(f.value,32,"%d MIN",m.contextValue);put(f.subtitle,"STOPWATCH ELAPSED");put(f.detail,"SESSION TIME");}
        else if(m.contextKind==5&&(m.visiblePage()==Page::Favorites||m.visiblePage()==Page::Suggestion)){pct(f.value,m.contextValue);put(f.subtitle,s.state==State::Simulation?"SIMULATED VALUE":"APPLIED BRIGHTNESS");put(f.detail,"CURRENT VALUE");}
#if defined(DIAL_STUDIO_UX) && DIAL_STUDIO_UX
        else if(m.contextKind==6&&m.visiblePage()==Page::Favorites){pct(f.value,m.contextValue);put(f.subtitle,"PROFILE PREVIEW");put(f.detail,"STOP TO RESTORE");}
        else if(m.contextKind==7&&m.visiblePage()==Page::Trend){pct(f.value,m.contextValue);put(f.subtitle,"AMBIENT RHYTHM");put(f.detail,"ADC RANGE / FULL SCALE");}
        else if(m.contextKind==8&&m.visiblePage()==Page::Guide&&m.contextValue>=1&&m.contextValue<=8){const char* const notes[]={"C5","D5","E5","F5","G5","A5","B5","C6"};put(f.value,notes[m.contextValue-1]);put(f.subtitle,"SOUND SCULPTURE");put(f.detail,"NOTE 1-8 / STOP TO EXIT");}
        else if(m.contextKind==9&&(m.visiblePage()==Page::Performance||m.visiblePage()==Page::Control)){pct(f.value,m.contextValue);put(f.subtitle,"RAPID INPUT SHARE");put(f.detail,"SESSION / DIAL DNA");}
        else if(m.contextKind==10&&m.visiblePage()==Page::Activity){snprintf(f.value,32,"%d MIN",m.contextValue);put(f.subtitle,"FOCUS PAUSED");put(f.detail,"PAUSE / RESUME MENU");}
        else if(m.contextKind==11&&m.visiblePage()==Page::Trend){pct(f.value,m.contextValue);put(f.subtitle,"CONTEXT ECHO");put(f.detail,"ADC DELTA / FULL SCALE");}
#endif
    }
#endif

    switch (s.state) {

    case State::Unavailable:
        put(f.footer,"UNAVAILABLE");
        f.tone = 2;
        break;

    case State::Pending:
        put(f.footer,"PENDING");
        f.tone = 1;
        break;

    case State::Simulation:
        #if defined(DIAL_ROTARY_ONLY) && DIAL_ROTARY_ONLY
        put(f.footer,m.notice[0]?m.notice:"SIMULATION");
#else
        put(f.footer,"SIMULATION");
#endif
        f.tone = 1;
        break;

    default:
        put(f.footer,
            m.notice[0] ? m.notice : "CONFIRMED");
        break;
    }

    return f;
}

} // namespace WhiteUI
