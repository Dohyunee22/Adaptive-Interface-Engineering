

#include "HapticKnobAutoTune.ino"
#include <iostream>
#include <string>

static void advanceMs(unsigned count) {
  for (unsigned i = 0; i < count; ++i) {
    testMicros += 1000;
    loop();
  }
}

int main() {
  setup();
  Serial.input("STOP\n");
  advanceMs(150);
  std::string cmd;
  while (std::getline(std::cin, cmd)) {
    Serial.out.clear();
    if (cmd.rfind("@wait ", 0) == 0) {
      advanceMs(std::stoul(cmd.substr(6)));
    } else {
      Serial.input(cmd + "\n");
      advanceMs(25);
    }
    std::cout << Serial.out << "\n@DONE\n" << std::flush;
  }
}
