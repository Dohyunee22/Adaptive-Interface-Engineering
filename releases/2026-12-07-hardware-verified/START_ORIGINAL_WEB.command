#!/usr/bin/env bash
# Local SIL only. No serial, BLE or hardware connection.
set -euo pipefail
cd "$(dirname "$0")"
printf 'Original White Studio (SIL only): http://127.0.0.1:8000/\n'
exec python3 -m http.server 8000 --bind 127.0.0.1 --directory .
