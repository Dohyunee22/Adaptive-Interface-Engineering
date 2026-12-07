#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="$HOME/.platformio/penv/bin:$PATH"
command -v pio >/dev/null || { echo 'PlatformIO CLI not found'; exit 1; }
pio run -d firmware -e dial_s3_ble
pio run -d receiver/ble_central -e kepler_ble_central
printf '%s\n' 'Build completed; no firmware uploaded.'
