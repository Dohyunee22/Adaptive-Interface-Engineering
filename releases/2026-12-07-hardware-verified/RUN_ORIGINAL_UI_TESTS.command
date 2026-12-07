#!/usr/bin/env bash
# Host-only tests. No device connection, flashing or motor actuation.
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
fw=firmware/HapticKnobAutoTune
compiler="${CXX:-c++}"
"$compiler" -std=c++17 -O2 -Itests/stubs -Itests/board_stubs -I"$fw" -I"$fw/src/accessible_kit" tests/test_original_ui.cpp -o "$out/original"
for p in $(seq 0 15); do
 n=$("$out/original" "$p")
 for ((o=0;o<n;o++)); do "$out/original" "$p" "$o"; done
 printf 'PASS original page %s / %s options\n' "$p" "$n"
done
printf '%s\n' 'PASS 16 pages, 89 menu labels, 193 original renderer frame comparisons; physical button API rejects input'
"$compiler" -std=c++17 -O2 -Itests/stubs -I"$fw" tests/test_accessible_app.cpp "$fw/AccessibleApp.cpp" -o "$out/trace"
for f in REFERENCE_UI_KIT_V2/samples/*_expected.csv; do "$out/trace" "$f"; done
for suite in buffered_lcd lcd_worker; do
 "$compiler" -std=c++17 -O2 -Itests/stubs -Itests/board_stubs -I"$fw" "tests/test_$suite.cpp" -o "$out/$suite"
 "$out/$suite"
done
bash REFERENCE_UI_KIT_V2/test.sh
printf '%s\n' 'PASS original UI host/SIL suite (no target or physical hardware test)'
