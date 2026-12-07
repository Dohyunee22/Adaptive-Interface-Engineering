#pragma once
#include "reference/dial_logic.h"
#include <cmath>
#include <string>

// PC-only interaction model. No hardware, timing guarantees, or actuator output.
// Explicit synthetic confirmations intentionally simplify the real MQTT protocol.
namespace preview {
struct Observation {
    std::string label;
    int desired, applied, profile;
    bool link, sensor, synchronized;
};
class VirtualDial {
    DialLogic dial_;
    int applied_ = 0;
    bool link_ = true, sensor_ = true, synced_ = true;
    bool ready() const { return link_ && sensor_ && synced_; }
    void resetReference() { dial_.sync(applied_); }
    Observation result(const char* label) const {
        return {label, dial_.value, synced_ ? applied_ : -1, dial_.step,
                link_, sensor_, synced_};
    }
public:
    Observation status() const { return result("PREVIEW_STATUS"); }
    Observation profile(int step) {
        if (!ready() || dial_.value != applied_) return result("PREVIEW_PROFILE_BLOCKED");
        return result(dial_.profile(step) ? "PREVIEW_PROFILE_CHANGED" : "PREVIEW_INVALID_PROFILE");
    }
    Observation rotate(int clicks) {
        if (!ready()) return result("PREVIEW_INPUT_BLOCKED");
        if (!clicks) return result("PREVIEW_NO_CHANGE");
        const int next = dial_.move(clicks);
        if (next == dial_.value) return result("PREVIEW_LOGICAL_LIMIT");
        dial_.value = next;
        if ((next == 100 && dial_.residual > 0) || (next == 0 && dial_.residual < 0)) dial_.residual = 0;
        return result("PREVIEW_REQUEST_CHANGED");
    }
    Observation angle(double a) {
        if (!ready()) return result("PREVIEW_INPUT_BLOCKED");
        int clicks = 0;
        if (!dial_.angle(a, clicks)) {
            dial_.initialized = false; dial_.residual = 0; dial_.endpointResidual = 0;
            return result("PREVIEW_INVALID_ANGLE");
        }
        return rotate(clicks);
    }
    Observation apply() {
        if (!ready()) return result("PREVIEW_APPLY_BLOCKED");
        if (applied_ == dial_.value) return result("PREVIEW_NO_PENDING_CHANGE");
        applied_ = dial_.value;
        return result("PREVIEW_SYNTHETIC_APPLIED");
    }
    Observation link(bool on) {
        if (link_ == on) return result("PREVIEW_NO_CHANGE");
        link_ = on; synced_ = false; resetReference();
        return result(on ? "PREVIEW_SYNC_REQUIRED" : "PREVIEW_LINK_LOST");
    }
    Observation sensor(bool on) {
        if (sensor_ == on) return result("PREVIEW_NO_CHANGE");
        sensor_ = on; resetReference();
        return result(on ? "PREVIEW_SENSOR_RESTORED" : "PREVIEW_SENSOR_LOST");
    }
    Observation sync(int value) {
        if (value < 0 || value > 100) return result("PREVIEW_INVALID_VALUE");
        if (!link_) return result("PREVIEW_SYNC_BLOCKED");
        applied_ = value; synced_ = true; resetReference();
        return result("PREVIEW_SYNTHETIC_SYNC");
    }
};
}
