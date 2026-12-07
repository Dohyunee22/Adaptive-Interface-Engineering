#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec python3 tools/open_studio.py accessible
