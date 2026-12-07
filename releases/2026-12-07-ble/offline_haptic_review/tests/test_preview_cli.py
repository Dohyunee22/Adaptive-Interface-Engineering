#!/usr/bin/env python3
"""Black-box verification of the offline scenario runner."""
import csv
import io
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
exe = root / 'build/dial_preview'

def run_scenario(contents):
    with tempfile.TemporaryDirectory() as tmp:
        path = pathlib.Path(tmp) / 'scenario.txt'
        path.write_text(contents)
        return subprocess.run([str(exe), str(path)], capture_output=True, text=True)

result = run_scenario('# example\nprofile 25\nrotate 1\napply\nlink 0\nrotate 1\nlink 1\nsync 50\n')
assert result.returncode == 0, result.stderr
rows = list(csv.DictReader(io.StringIO(result.stdout)))
assert len(rows) == 7
assert rows[1]['desired'] == '25' and rows[1]['synthetic_applied'] == '0'
assert rows[2]['synthetic_applied'] == '25'
assert rows[3]['synthetic_applied'] == '-1'
assert rows[4]['label'] == 'PREVIEW_INPUT_BLOCKED'
assert rows[-1]['synthetic_applied'] == '50'
for invalid in ('link 2', 'rotate 1 extra', 'profile 1.5', 'angle xyz', 'apply extra', 'unknown', 'x'*129):
    result = run_scenario(invalid + '\nstatus\n')
    assert result.returncode != 0 and 'Invalid scenario line 1' in result.stderr
    rows = list(csv.DictReader(io.StringIO(result.stdout)))
    assert len(rows) == 1 and rows[0]['desired'] == '0'
print('PASS: CSV output and 7 malformed scenario input cases')
