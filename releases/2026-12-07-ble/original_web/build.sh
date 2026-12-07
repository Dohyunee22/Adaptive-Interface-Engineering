#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p site
${CXX:-clang++} --target=wasm32 -O2 -std=c++11 -fno-exceptions -fno-rtti -fno-builtin -nostdlib -Isource/freestanding -Isource/include -DDIAL_ROTARY_ONLY=1 -DDIAL_SONIC_UX=1 -DDIAL_ADAPTIVE_UX=1 -DDIAL_CONTEXT_UX=1 -DDIAL_STUDIO_UX=1 -DDIAL_CALM_UX=1 -DDIAL_FEATURES_UX=1 -DDIAL_TIME_PAGES=1 -DDIAL_BLOCKS_GAME=1 -DDIAL_HANDOVER_UX=1 -Wl,--no-entry -Wl,--export-all -Wl,--strip-all -o site/core.wasm source/bridge.cpp

cp source/index.template.html site/index.html
printf 'Built site/index.html and site/core.wasm (external assets).\n'
