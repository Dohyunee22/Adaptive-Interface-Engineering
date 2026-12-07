#!/usr/bin/env bash
# Host/SIL verification only. No firmware upload or physical device access.
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
compiler="${CXX:-c++}"
fw=firmware/HapticKnobAutoTune
bash BASELINE_RUN_TESTS.command
"$compiler" -std=c++17 -O2 -Itests/stubs -Itests/board_stubs -I"$fw" tests/test_lcd_worker.cpp -o "$out/lcd-worker"
"$out/lcd-worker"
"$compiler" -std=c++17 -O2 -Itests/stubs -Itests/board_stubs -I"$fw" tests/test_buffered_lcd.cpp -o "$out/buffered-lcd"
"$out/buffered-lcd"
node tests/test_lcd_pixels.cjs
bash porting_kit/test.sh
python3 receiver/ble_central/tests/test_central.py
python3 receiver/exact_output/tests/test_exact.py
python3 host/tests/test_bridge.py
printf '%s\n' 'PASS host/SIL integration suite. Physical hardware and actual motor behavior are outside this test.'
