#pragma once
#include <string>

namespace feedback {
// Offline diagnostic labels, not actuator commands or safety interlocks.
struct EventInfo { const char* name; const char* category; const char* meaning; };
inline const EventInfo* table(unsigned& count) {
    static const EventInfo entries[] = {
        {"VALUE_CHANGED", "request", "Requested setting changed"},
        {"QUEUED_LATEST", "request", "Latest request buffered"},
        {"ENDPOINT", "limit", "Logical setting limit reached"},
        {"ACK_APPLIED", "reported_applied", "Receiver reports PWM setting applied"},
        {"SIM_APPLIED", "simulation", "Simulated application only"},
        {"SYNCED", "sync", "State query synchronized"},
        {"SENSOR_READY", "recovery", "Sensor reports ready"},
        {"PROFILE_ACCEPTED", "configuration", "Recommendation accepted"},
        {"MANUAL_SYNC", "sync_required", "Manual synchronization requested"},
        {"RECEIVER_ONLINE_SYNC_REQUIRED", "sync_required", "Online; synchronization required"},
        {"RECEIVER_REBOOT_SYNC_REQUIRED", "fault", "Receiver session changed"},
        {"LINK_LOST", "fault", "Connection lost"},
        {"RECEIVER_OFFLINE", "fault", "Receiver offline"},
        {"ACK_TIMEOUT_SYNC_REQUIRED", "fault", "Application response timeout"},
        {"ACK_VALUE_MISMATCH", "fault", "Application value mismatch"},
        {"REJECTED_SYNC_REQUIRED", "fault", "Request rejected"},
        {"PUBLISH_FAILED", "fault", "Publish failed"},
        {"QUERY_FAILED", "fault", "Query failed"},
        {"SYNC_TIMEOUT", "fault", "Synchronization timeout"},
        {"LATE_ACK", "fault", "Late application response"},
        {"LATE_SYNC", "fault", "Late synchronization response"},
        {"STALE_SYNC", "fault", "Stale synchronization response"},
        {"CONCURRENT_STATE_SYNC_REQUIRED", "fault", "Concurrent state change"},
        {"SUBSCRIBE_FAILED", "fault", "Subscription failed"},
        {"MQTT_BUFFER_FAILED", "fault", "MQTT buffer setup failed"},
        {"SENSOR_TASK_FAILED", "fault", "Sensor task creation failed"},
        {"DISPLAY_TASK_FAILED", "fault", "Display task creation failed"},
        {"SENSOR_LOST", "fault", "Sensor lost"},
        {"SENSOR_SAMPLE_TIMEOUT", "fault", "Sensor sample expired"},
        {"SAMPLE_GAP_REBASE", "fault", "Sample gap; reference reset"},
        {"ENDPOINT_TX_FAILED", "fault", "Endpoint message failed"},
        {"NOT_READY", "blocked", "Input not ready"},
        {"WAIT_ACK", "blocked", "Awaiting application response"},
        {"WAIT_FOR_CONFIRMED_STATE", "blocked", "Awaiting confirmed state"},
        {"NO_FRESH_RECOMMENDATION", "blocked", "Recommendation unavailable"},
        {"SERIAL_ANGLE_DISABLED_IN_SENSOR_MODE", "invalid_input", "Virtual angle disabled"},
        {"INVALID_ANGLE", "invalid_input", "Invalid angle"},
        {"INVALID_COMMAND", "invalid_input", "Invalid command"},
        {"LINE_TOO_LONG_OR_INVALID", "invalid_input", "Invalid serial frame"}
    };
    count = sizeof(entries) / sizeof(entries[0]);
    return entries;
}
inline const EventInfo* lookup(const std::string& name) {
    unsigned count = 0;
    const EventInfo* entries = table(count);
    for (unsigned i = 0; i < count; ++i) if (name == entries[i].name) return entries + i;
    return nullptr;
}
inline bool parse(const std::string& line, std::string& event) {
    event.clear();
    std::size_t end = line.size();
    if (end && line[end - 1] == '\r') --end;
    if (end < 7 || end > 70 || line.compare(0, 6, "EVENT ") != 0) return false;
    for (std::size_t i = 6; i < end; ++i) {
        const char c = line[i];
        if (!(c >= 'A' && c <= 'Z') && (i == 6 || !((c >= '0' && c <= '9') || c == '_'))) return false;
    }
    event = line.substr(6, end - 6);
    return true;
}
}
