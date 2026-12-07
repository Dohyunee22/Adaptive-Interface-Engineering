#!/bin/sh

set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tempdir=$(mktemp -d)
trap 'rm -rf "$tempdir"' EXIT
"${CXX_WASM:-clang++}" --target=wasm32-unknown-unknown -std=c++11 -O2 -nostdlib \
  -ffreestanding -fno-builtin -fno-exceptions -fno-rtti \
  -I"$root/porting_kit/simulation/freestanding" -I"$root/firmware/HapticKnobAutoTune" \
  "$root/tools/click_core.cpp" -Wl,--no-entry,--export-all,-z,stack-size=262144 -o "$tempdir/click.wasm"
python3 - "$tempdir/click.wasm" "$root/lab/click-core.js" <<'PY'
from base64 import b64encode
from pathlib import Path
import sys
Path(sys.argv[2]).write_text("globalThis.DialClickWasm='"+b64encode(Path(sys.argv[1]).read_bytes()).decode()+"';\n")
PY
