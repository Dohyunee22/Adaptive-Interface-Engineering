#!/usr/bin/env bash
set -euo pipefail
unset PYTHONOPTIMIZE
export PYTHONDONTWRITEBYTECODE=1
cd "$(dirname "$0")"
(cd research/rotary_consensus && python3 -B -m unittest discover -s tests -v)
PYTHONPATH="$PWD/research/qintent/src" python3 -B -c 'from analyze import verify; verify()'
python3 -B research/r31/test_r31.py
printf '\nPASS independent models only; no device, C++ replay or web tests\n'
