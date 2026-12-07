#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_feedback.cpp -o build/test_feedback
./build/test_feedback
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude src/main.cpp -o build/feedback_review
./build/feedback_review "${1:-examples/demo_log.txt}"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_virtual_dial.cpp -o build/test_virtual_dial
./build/test_virtual_dial
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude src/preview.cpp -o build/dial_preview
./build/dial_preview examples/virtual_scenario.txt
if command -v python3 >/dev/null 2>&1; then
  python3 tests/test_preview_cli.py
else
  printf '%s\n' 'SKIP: optional Python CLI test (python3 unavailable)'
fi
