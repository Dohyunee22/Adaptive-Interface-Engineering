#include "feedback_event.h"
#include <fstream>
#include <iostream>
#include <map>

// Reads saved logs only. Does not connect to a board or network.
int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "Usage: feedback_review <saved-log.txt>\n"; return 2; }
    std::ifstream input(argv[1]);
    if (!input) { std::cerr << "Cannot open input log\n"; return 2; }
    std::cout << "OFFLINE REVIEW - no physical feedback or hardware test\n";
    std::cout << "line\tevent\tcategory\tmeaning\n";
    std::string line, event;
    std::map<std::string, unsigned long> counts;
    unsigned long n = 0, ignored = 0;
    while (std::getline(input, line)) {
        ++n;
        if (!feedback::parse(line, event)) { ++ignored; continue; }
        const auto* info = feedback::lookup(event);
        const char* category = info ? info->category : "unknown";
        ++counts[category];
        std::cout << n << '\t' << event << '\t' << category << '\t'
                  << (info ? info->meaning : "Unrecognized event; review source") << '\n';
    }
    if (input.bad()) { std::cerr << "Log read error\n"; return 1; }
    std::cout << "SUMMARY (event occurrences, not trial success rate)\n";
    for (const auto& p : counts) std::cout << p.first << ": " << p.second << '\n';
    std::cout << "ignored lines: " << ignored << '\n';
    return std::cout ? 0 : 1;
}
