#!/usr/bin/env python3
"""Compare reference algorithm and event names against the existing source tree."""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parents[1]
if len(sys.argv) != 2:
    sys.exit('Usage: python3 tools/compare_source.py /path/to/AccessibleDial')
sender = pathlib.Path(sys.argv[1]) / 'Sender_v3'
reference = sender / 'include/dial_logic.h'
source = sender / 'src/main.cpp'
try:
    same = reference.read_bytes() == (root / 'include/reference/dial_logic.h').read_bytes()
    names = set(re.findall(r'\b(?:feedback|invalidate)\s*\(\s*"([A-Z][A-Z0-9_]*)"', source.read_text()))
    expected = set((root / 'EVENT_CONTRACT.txt').read_text().splitlines()[1:])
    mapped = set(re.findall(r'\{"([A-Z][A-Z0-9_]*)",', (root / 'include/feedback_event.h').read_text()))
except OSError as exc:
    sys.exit(str(exc))
print('Reference dial_logic.h:', 'MATCH' if same else 'DIFFERENT')
print('Event names:', len(names), 'contract:', len(expected), 'map:', len(mapped))
print('Missing from map:', sorted(names - mapped))
print('Extra in map:', sorted(mapped - names))
if not same or names != expected or names != mapped:
    sys.exit(1)
print('PASS: reference source and event contract parity')
