#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
fw=firmware/HapticKnobAutoTune
compiler="${CXX:-c++}"
for suite in team_share accessible_app ble_session ble_wire; do
 "$compiler" -std=c++17 -O2 -Itests/stubs -I"$fw" "tests/test_$suite.cpp" "$fw/AccessibleApp.cpp" -o "$out/$suite"
 "$out/$suite"
done
"$compiler" -std=c++17 -O2 -Itests/stubs -I"$fw" tests/accessible_panel_fixture.cpp "$fw/AccessibleApp.cpp" -o "$out/fixture"
"$out/fixture" > "$out/wire.txt"
node tests/test_accessible_web.cjs "$out/wire.txt" "$PWD/porting_kit/replay.cjs"
node tests/test_arcade_pixels.cjs
node tests/test_menu_labels.cjs
