#include "feedback_event.h"
#include <cassert>
#include <iostream>
#include <set>
int main() {
    unsigned count = 0;
    const auto* entries = feedback::table(count);
    std::set<std::string> names;
    std::string event;
    for (unsigned i = 0; i < count; ++i) {
        assert(names.insert(entries[i].name).second);
        assert(feedback::parse(std::string("EVENT ") + entries[i].name + "\r", event));
        assert(feedback::lookup(event) == entries + i);
    }
    for (const auto* bad : {"EVENT", "EVENT ", "EVENT  X", "EVENT X y", "EVENT x", "EVENT 1X", "TX ACK_APPLIED", "EVENT ENDPOINT\rX", "EVENT ENDPOINT\t"}) {
        assert(!feedback::parse(bad, event));
        assert(event.empty());
    }
    assert(!feedback::parse(std::string("EVENT A\0B", 9), event));
    assert(!feedback::parse("EVENT " + std::string(65, 'A'), event));
    assert(feedback::parse("EVENT UNKNOWN", event));
    assert(!feedback::lookup(event));
    assert(std::string(feedback::lookup("VALUE_CHANGED")->category) == "request");
    assert(std::string(feedback::lookup("ACK_APPLIED")->category) == "reported_applied");
    assert(std::string(feedback::lookup("SIM_APPLIED")->category) == "simulation");
    assert(std::string(feedback::lookup("ENDPOINT")->category) == "limit");
    assert(std::string(feedback::lookup("SYNCED")->category) == "sync");
    std::cout << "PASS: " << count << " event mappings, malformed input, unknown event, distinct confirmation categories\n";
}
