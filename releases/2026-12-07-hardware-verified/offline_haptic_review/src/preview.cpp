#include "virtual_dial.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// Strict one-command-per-line synthetic scenario format.
static bool execute(preview::VirtualDial& d, const std::string& line, preview::Observation& o) {
    std::istringstream in(line);
    std::string cmd, extra;
    if (!(in >> cmd)) return false;
    if (cmd == "status" || cmd == "apply") {
        if (in >> extra) return false;
        o = cmd == "status" ? d.status() : d.apply();
    } else if (cmd == "angle") {
        double a;
        if (!(in >> a) || (in >> extra)) return false;
        o = d.angle(a);
    } else if (cmd == "profile" || cmd == "rotate" || cmd == "sync" || cmd == "link" || cmd == "sensor") {
        int n;
        if (!(in >> n) || (in >> extra)) return false;
        if ((cmd == "link" || cmd == "sensor") && n != 0 && n != 1) return false;
        if (cmd == "profile") o = d.profile(n);
        else if (cmd == "rotate") o = d.rotate(n);
        else if (cmd == "sync") o = d.sync(n);
        else if (cmd == "link") o = d.link(n != 0);
        else o = d.sensor(n != 0);
    } else return false;
    return true;
}
int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "Usage: dial_preview <synthetic-scenario.txt>\n"; return 2; }
    std::ifstream input(argv[1]);
    if (!input) { std::cerr << "Cannot open scenario\n"; return 2; }
    preview::VirtualDial dial;
    std::cout << "line,label,desired,synthetic_applied,profile,link,sensor,synchronized\n";
    std::string line; unsigned long number = 0; bool invalid = false;
    while (std::getline(input, line)) {
        ++number;
        if (line.find_first_not_of(" \t\r") == std::string::npos || line[line.find_first_not_of(" \t\r")] == '#') continue;
        auto o = dial.status();
        if (line.size() > 128 || !execute(dial, line, o)) { std::cerr << "Invalid scenario line " << number << '\n'; invalid = true; continue; }
        std::cout << number << ',' << o.label << ',' << o.desired << ',' << o.applied << ',' << o.profile << ',' << o.link << ',' << o.sensor << ',' << o.synchronized << '\n';
    }
    return (input.bad() || !std::cout || invalid) ? 1 : 0;
}
