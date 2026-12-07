#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
exec bash RUN_ORIGINAL_UI_TESTS.command
