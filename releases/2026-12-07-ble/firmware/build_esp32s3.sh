#!/usr/bin/env bash


set -eu
sketch="$(cd "$(dirname "$0")" && pwd)/HapticKnobAutoTune"
fqbn="${FQBN:-esp32:esp32:esp32s3:CDCOnBoot=cdc}"
cli="${ARDUINO_CLI:-arduino-cli}"
if ! command -v "$cli" >/dev/null; then
  echo 'Arduino CLI or the ARDUINO_CLI executable path is required.' >&2
  exit 2
fi
"$cli" compile --fqbn "$fqbn" "$sketch" "$@"
