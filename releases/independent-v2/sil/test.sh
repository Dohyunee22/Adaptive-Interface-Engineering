#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
node tests/test_replay.cjs
if command -v "${HOST_CXX:-c++}" >/dev/null 2>&1; then
    TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
    "${HOST_CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -DDIAL_CALM_UX=1 -Iinclude tests/test_adapter.cpp -o "$TMP/test_adapter"
    "$TMP/test_adapter"
else
    printf '%s\n' 'SKIP: native C++ compiler unavailable; WASM replay passed separately.'
fi
UP="$(mktemp -d)"
trap 'rm -rf "$UP" "${TMP:-}"' EXIT
mkdir -p "$UP/site" "$UP/tests"
cp simulation/angle_replay.wasm "$UP/site/core.wasm"
cp tests/upstream/*.cjs "$UP/tests/"
for t in "$UP/tests/"*.cjs; do node "$t"; done
node replay.cjs samples/synthetic_timer_raw12.csv raw12 normal > "$UP/timer.csv"
diff -u samples/synthetic_timer_expected.csv "$UP/timer.csv"
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal > "$UP/wrap.csv"
diff -u samples/synthetic_wrap_expected.csv "$UP/wrap.csv"
printf '%s\n' 'PASS: both sample replay CSV outputs match expected files exactly'
