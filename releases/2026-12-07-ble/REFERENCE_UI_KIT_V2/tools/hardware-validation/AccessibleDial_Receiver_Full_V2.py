#!/usr/bin/env python3
"""USB-only Kepler-ESP-A Receiver v5 diagnostics (esp32dev, not rotary_handover).
Does not flash firmware, modify source files, or connect to network/motor.
"""
import argparse
import csv
import datetime as dt
import re
import sys
import time
from pathlib import Path

MODES = 'bar light number ambient geometry circle diagonal night status left right notice standby diagnostic off'.split()
APPLIED = re.compile(r'APPLIED value=(\d+) duty=(\d+) seq=(\d+) source=local matrix=(ok|missing)')
CURRENT = re.compile(r'CURRENT (\d+)%')
TOUCH = re.compile(r'TOUCH left raw=(\d+) enabled=([01])')


def applied_result(lines, value, prev_seq=None):
    matches = [APPLIED.fullmatch(line) for line in lines]
    matches = [m for m in matches if m]
    if len(matches) != 1:
        return False, None, 'missing or multiple APPLIED replies'
    v, duty, seq, matrix = matches[0].groups()
    v, duty, seq = int(v), int(duty), int(seq)
    okay = (v == value and duty == (value * 255 + 50) // 100
            and (prev_seq is None or seq == (prev_seq + 1) % (2**32)))
    return okay, seq, f'value={v}, duty={duty}, seq={seq}, matrix={matrix}'


def self_test():
    for v in range(101):
        d = (v * 255 + 50) // 100
        assert applied_result([f'APPLIED value={v} duty={d} seq=2 source=local matrix=ok'], v, 1)[0]
    assert not applied_result(['APPLIED value=50 duty=127 seq=2 source=local matrix=ok'], 50, 1)[0]
    assert not applied_result(['APPLIED value=50 duty=128 seq=3 source=local matrix=ok'], 50, 1)[0]
    assert not applied_result([], 50)[0]
    assert not applied_result(['APPLIED value=50 duty=128 seq=2 source=local matrix=ok']*2, 50)[0]
    assert group_counts([('repeat 01/50','PASS',''),('repeat final state','PASS','')])[1] == ('repeat',1,1,50)
    assert group_counts([('matrix mode bar','PASS',''),('matrix visual bar','OBS_PASS','')])[2] == ('matrix mode',1,1,15)
    print('Harness response parser and exact group counts self-test PASS (synthetic data only)')


def group_counts(rows):
    groups = [(r'PWM sweep \d{3}',101,'PWM sweep'),
              (r'repeat \d{2}/50',50,'repeat'),
              (r'matrix mode (?:'+'|'.join(MODES)+r')',15,'matrix mode')]
    out=[]
    for pattern, total, label in groups:
        items=[r for r in rows if re.fullmatch(pattern,r[0])]
        passed=sum(r[1]=='PASS' for r in items)
        out.append((label,passed,len(items),total))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--port', default='/dev/cu.usbserial-A903YN03')
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--visual-modes', action='store_true', help='Ask for a visual observation of each matrix mode')
    p.add_argument('--soak-seconds', type=int, default=60, choices=range(0,301), metavar='0..300')
    args = p.parse_args()
    if args.self_test:
        self_test()
        return 0
    import serial
    dest = Path.home() / 'Desktop' / ('AccessibleDial_Receiver_Full_V2_' + dt.datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
    dest.mkdir(parents=True)
    rows = []
    seq = None
    matrix_replies = []
    resets = []
    warnings = []
    pending = bytearray()
    completed = False
    ser = serial.Serial(port=None, baudrate=115200, timeout=0.05, write_timeout=2, exclusive=True)
    ser.port = args.port
    ser.dtr = False
    ser.rts = False
    print('USB-only board; no external power, motor or driver. Use only the installed esp32dev diagnostic firmware.')
    print('Evidence directory:', dest)
    with (dest/'serial.txt').open('w', encoding='utf-8', buffering=1) as log:
        def record(name, status, detail=''):
            rows.append((name, status, detail))
            print(f'{status:12} {name}: {detail}', flush=True)
            log.write(f'[{status}] {name}: {detail}\n')

        def collect(seconds, watch=True):
            until = time.monotonic() + seconds
            while time.monotonic() < until:
                pending.extend(ser.read(min(4096,ser.in_waiting or 1)))
                if len(pending)>65536:
                    raise RuntimeError('Excessive serial data')
            frames = pending.split(b'\n')
            pending[:] = frames.pop()
            lines = [x.decode('utf-8',errors='replace').strip() for x in frames if x.strip()]
            for line in lines:
                log.write(f'RX {line}\n')
                if watch and ('READY:' in line or 'ROTARY ONLY /' in line or re.search(r'\brst:0x|Guru Meditation|Brownout|FATAL|abort\(\)', line, re.I)):
                    resets.append(line)
                if 'WARN' in line:
                    warnings.append(line)
            return lines

        def tx(command, seconds=0.30):
            data = command.encode('ascii') if isinstance(command, str) else command
            log.write(f'TX {data!r}\n')
            ser.write(data)
            ser.flush()
            return collect(seconds)

        def send(cmd, seconds=0.30):
            return tx(cmd+'\n', seconds)

        def check(name, okay, detail=''):
            record(name, 'PASS' if okay else 'FAIL', detail)

        def readback(value, name=None):
            lines = send('?')
            check(name or f'readback {value}', f'CURRENT {value}%' in lines, ' | '.join(lines))

        def setval(value, command=None, name=None):
            nonlocal seq
            lines = send(str(value) if command is None else command)
            ok, received, detail = applied_result(lines, value, seq)
            if received is not None:
                seq = received
            matrix_replies.extend(m.group(4) for line in lines if (m := APPLIED.fullmatch(line)))
            check(name or f'set {value}', ok, detail + ' | ' + ' | '.join(lines))

        def reject(cmd, expected, name):
            lines = tx(cmd)
            check(name, expected in lines and not any(APPLIED.fullmatch(x) for x in lines), ' | '.join(lines))
            readback(50, name+' state unchanged')

        def observe(name, instructions):
            print('\nOBSERVE:', instructions, flush=True)
            while True:
                try:
                    answer = input('Observed result [p=pass/f=fail/s=skip]: ').strip().lower()
                except EOFError:
                    answer = 's'
                if answer in ('p','f','s'):
                    break
                print('Enter p, f, or s only.')
            record(name, {'p':'OBS_PASS','f':'OBS_FAIL','s':'NOT_TESTED'}[answer], 'Manual observation, not instrument measurement')
            collect(0.1)

        opened = False
        diagnostic = False
        try:
            ser.open()
            opened = True
            collect(1.5, watch=False)
            tx(b'\n')
            lines = send('?')
            if not any(CURRENT.fullmatch(x) for x in lines):
                record('serial handshake', 'FAIL', ' | '.join(lines) or 'No response')
                return 1
            lines = send('audio off')
            diagnostic = any(x.startswith('Change cues disabled') for x in lines)
            check('diagnostic mode / change cues off', diagnostic, ' | '.join(lines))
            if not diagnostic:
                record('remaining tests', 'NOT_TESTED', 'Wrong firmware or no diagnostic response; stopped')
                return 1
            # Normal and exhaustive numeric values (firmware reports, not measured light).
            lines=send('mx bar')
            if 'MATRIX MODE: bar' not in lines:
                record('initial matrix mode','FAIL',' | '.join(lines))
                return 1
            for v in range(101):
                setval(v, name=f'PWM sweep {v:03d}')
            readback(100)
            lines = send('+')
            check('upper clamp no new APPLIED', not any(APPLIED.fullmatch(x) for x in lines), ' | '.join(lines) or 'no APPLIED')
            readback(100, 'upper clamp readback')
            setval(99, '-', 'decrement from 100')
            setval(0)
            lines = send('-')
            check('lower clamp no new APPLIED', not any(APPLIED.fullmatch(x) for x in lines), ' | '.join(lines) or 'no APPLIED')
            readback(0, 'lower clamp readback')
            setval(1, '+', 'increment from 0')
            setval(50)
            for cmd, expected, name in [
                (b'101\n','INVALID RANGE','range 101'),
                (b'999\n','INVALID RANGE','range 999'),
                (b'-1\n','INVALID INPUT','negative'),
                (b'abc\n','INVALID INPUT','alphabetic'),
                (b'12.5\n','INVALID INPUT','decimal'),
                (b'50x\n','INVALID INPUT','mixed characters'),
                (b'1'*48+b'\n','INVALID INPUT FRAME','overlong frame'),
                (b'2\x005\n','INVALID INPUT FRAME','NUL frame'),
                (b'2\r5\n','INVALID INPUT FRAME','embedded CR'),
            ]:
                reject(cmd, expected, name)
            lines = tx(b'\n')
            check('empty frame ignored', not any(APPLIED.fullmatch(x) or x.startswith('INVALID') for x in lines), ' | '.join(lines) or 'no reply')
            readback(50, 'empty frame state unchanged')
            setval(25, '25\r', 'CRLF support')
            setval(50)
            # Repeat 50 independent valid changes, not a timing/latency benchmark.
            for i in range(50):
                v = 10 + (i*17) % 81
                setval(v, name=f'repeat {i+1:02d}/50')
            readback(10 + (49*17) % 81, 'repeat final state')
            setval(50)
            check('matrix status during numeric commands', bool(matrix_replies) and all(x=='ok' for x in matrix_replies), f'{matrix_replies.count("ok")}/{len(matrix_replies)} reported ok')
            lines = send('mx list', 0.5)
            check('matrix list 15 modes', all(m in lines for m in MODES), ' | '.join(lines))
            descriptions = dict(zip(MODES, [
                'half-level bar indicator','all 72 pixels','number 50','three-dot missing-sample indicator (CdS disabled)',
                'two diagonal 4x4 blocks','ring','diagonal stripe pattern','five dim bottom pixels','local-link status symbol',
                'left arrow','right arrow','exclamation symbol','one dim pixel','checkerboard','blank matrix']))
            for mode in MODES:
                lines = send('mx '+mode, 0.4)
                check('matrix mode '+mode, 'MATRIX MODE: '+mode in lines, ' | '.join(lines))
                if args.visual_modes:
                    observe('matrix visual '+mode, f'Inspect {mode} at 50%: {descriptions[mode]}. Mark pass only if observed (or skip).')
            lines = send('mx unknown')
            check('invalid matrix mode', 'INVALID MATRIX MODE' in lines, ' | '.join(lines))
            lines = send('mx list')
            check('invalid matrix mode preserves off', 'CURRENT MODE: off' in lines, ' | '.join(lines))
            send('mx bar')
            # Sensor availability; no external sensor required or enabled by this script.
            lines = send('touch')
            check('touch raw readback', any(TOUCH.fullmatch(x) for x in lines), ' | '.join(lines))
            def sample_touch():
                values=[]
                for _ in range(3):
                    ls=send('touch')
                    values.extend(int(m.group(1)) for x in ls if (m:=TOUCH.fullmatch(x)))
                return values
            print('Touch test: use only the designated onboard touch pad; do not touch exposed circuitry.')
            try:
                choice=input('Press Enter for touch comparison, or s to skip: ').strip().lower()
                if choice=='s':
                    record('touch response','NOT_TESTED','Skipped')
                else:
                    input('Leave the touch pad untouched; press Enter: ')
                    released=sample_touch()
                    input('Hold the designated touch pad and press Enter: ')
                    pressed=sample_touch()
                    if len(released)==len(pressed)==3:
                        record('touch sample comparison','INFO',f'untouched={released}, touched={pressed}; no universal threshold assumed')
                        observe('touch response','Did the touch values change consistently between the two conditions?')
                    else:
                        record('touch sample comparison','FAIL',f'untouched={released}, touched={pressed}')
            except EOFError:
                record('touch response','NOT_TESTED','No interactive input')
            lines = send('adc')
            check('ADC disabled as planned', 'ADC disabled: enable only with CdS connected' in lines, ' | '.join(lines))
            record('CdS physical measurement','NOT_TESTED','Not connected; planned later')
            # User-visible observations, optional. No automatic physical PASS.
            setval(0, name='visual zero level')
            observe('RGB zero response','Is the controlled RGB LED off (ignore the independent power indicator)?')
            setval(10, name='visual low level')
            print('Observe RGB at 10%, then compare to 50%.')
            time.sleep(1)
            setval(50, name='visual mid level')
            observe('RGB visual response', 'Did the built-in RGB LED visibly change brightness from 10% to 50%?')
            print('Observe the LED matrix now: a one-second full-pixel test will start.', flush=True)
            lines = send('matrix', 1.5)
            check('matrix pixel test command', 'Matrix 9x8 test (1 second)' in lines, ' | '.join(lines))
            observe('matrix optical response', 'Did all 72 intended pixels illuminate and then return to the previous display?')
            print('Listen to one short eight-note scale; keep the board away from your ears.', flush=True)
            lines = send('scale', 4.5)
            record('scale command', 'DISPATCHED' if not any('WARN' in x or 'INVALID' in x for x in lines) else 'FAIL', ' | '.join(lines) or 'No explicit ACK in source')
            observe('buzzer audible scale', 'Did the built-in buzzer play the ascending scale?')
            lines = send('exact', 0.5)
            check('exact numeric readback', 'CURRENT 50% (Morse digits)' in lines, ' | '.join(lines))
            time.sleep(3)
            observe('buzzer exact pattern', 'Did you hear the numeric cue? This is audible presence only, not frequency measurement.')
            time.sleep(2)
            lines = send('audio on')
            check('change cues enabled', 'Change cues enabled' in lines, ' | '.join(lines))
            setval(51)
            observe('change cue audible', 'Did you hear a setting-change cue?')
            lines = send('audio off')
            check('change cues disabled again', any(x.startswith('Change cues disabled') for x in lines), ' | '.join(lines))
            if args.soak_seconds:
                setval(25,name='soak initial level')
                print(f'Passive observation for {args.soak_seconds} seconds (no repeated audio commands).',flush=True)
                collect(args.soak_seconds)
                readback(25,'soak final state')
            else:
                record('short soak','NOT_TESTED','Disabled by option')
            collect(1)
            check('no reset/panic observed in monitored windows', not resets, ' | '.join(resets) or 'No reset/panic markers seen')
            record('warnings observed', 'FAIL' if warnings else 'INFO', ' | '.join(warnings) or 'None')
            if not args.visual_modes:
                record('15 matrix modes individually visually observed', 'NOT_TESTED', 'Run with --visual-modes')
            for name in ('touch calibration and confirmation feature','RGB optical linearity and measured PWM','buzzer frequency accuracy','MQTT and Node-RED','Sender and rotary sensor integration','motor/haptics','long-duration soak and power-loss recovery'):
                record(name, 'NOT_TESTED', 'Separate equipment or test environment required')
            completed = True
        except KeyboardInterrupt:
            record('run interrupted', 'NOT_TESTED', 'User stopped the run')
        except Exception as e:
            record('run error', 'FAIL', repr(e))
        finally:
            if opened:
                try:
                    if diagnostic:
                        send('audio off')
                        send('mx bar')
                        send('0')
                        lines = send('?')
                        check('cleanup state 0%', 'CURRENT 0%' in lines, ' | '.join(lines))
                except Exception as e:
                    record('cleanup', 'FAIL', repr(e))
                try:
                    ser.close()
                except Exception as e:
                    record('serial close','FAIL',repr(e))
            with (dest/'results.csv').open('w', encoding='utf-8-sig', newline='') as f:
                w = csv.writer(f, lineterminator="\n"); w.writerow(['test','status','evidence']); w.writerows(rows)
            counts = {s:sum(r[1]==s for r in rows) for s in sorted(set(r[1] for r in rows))}
            groups = group_counts(rows)
            complete_groups = all(passed==attempted==total for _,passed,attempted,total in groups)
            auto_failed = any(r[1]=='FAIL' for r in rows)
            obs_failed = any(r[1]=='OBS_FAIL' for r in rows)
            obs_skipped = any(r[1]=='NOT_TESTED' and (r[0].startswith('matrix visual ') or r[0] in ('RGB zero response','RGB visual response','matrix optical response','buzzer audible scale','buzzer exact pattern','change cue audible','touch response')) for r in rows)
            status = 'FAIL' if auto_failed or obs_failed else ('INCOMPLETE' if not completed or not complete_groups or obs_skipped or not args.visual_modes else 'PASS_WITHIN_TESTED_SCOPE')
            summary = '\n'.join([f'RUN STATUS: {status}']+[f'{label}: {passed}/{total} PASS ({attempted} attempted)' for label,passed,attempted,total in groups]+[f'{k}: {v}' for k,v in counts.items()])
            (dest/'summary.txt').write_text(summary+'\nPhysical outputs and full system are not proven by serial responses.\n', encoding='utf-8')
            print('\n'+summary+'\nSaved:', dest)
    return 1 if status=='FAIL' else (2 if status=='INCOMPLETE' else 0)

if __name__ == '__main__':
    sys.exit(main())
