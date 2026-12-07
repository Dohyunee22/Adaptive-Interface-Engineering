#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_ORIGINAL_UI_TESTS.command
python3 receiver/ble_central/tests/test_central.py
bash offline_haptic_review/run.sh
printf '%s\n' 'PASS release host checks (no device or motor test)'
