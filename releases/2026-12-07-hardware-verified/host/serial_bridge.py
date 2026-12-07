#!/usr/bin/env python3
"""Run the supplied dial and an optional Kepler esp32dev diagnostic receiver over USB."""
import argparse
import array
import contextlib
from dataclasses import dataclass
import json
import math
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import wave

MODES = 'bar light number ambient geometry circle diagonal night status left right notice standby diagnostic off'.split()
CURRENT = re.compile(r'CURRENT (\d{1,3})%')
APPLIED = re.compile(r'APPLIED value=(\d+) duty=(\d+) seq=(\d+) source=local matrix=(ok|missing)')
FATAL = re.compile(r'\brst:0x|Guru Meditation|Brownout|abort\(\)|^READY:')
MAX32 = 2**32-1


class ProtocolError(RuntimeError):
    pass


class StaleNotes(ProtocolError):
    pass


class Endpoint:
    def __init__(self, port, serial):
        options = dict(port=None, baudrate=115200, timeout=0.025, write_timeout=.35)
        if os.name == 'posix':
            options['exclusive'] = True
        self.io = serial.Serial(**options)
        self.io.port = port
        self.io.dtr = self.io.rts = False
        self.io.open()
        self.left = bytearray()
        self.write_lock = threading.Lock()
        self.observe = None

    def close(self):
        self.io.close()

    def settle(self):
        self.io.reset_input_buffer()
        self.left.clear()

    def transmit(self, command):
        data = (command+'\n').encode('ascii')
        with self.write_lock:
            if self.io.write(data) != len(data):
                raise ProtocolError(f'Incomplete USB write on {self.io.port}')

    def request(self, command, receive, timeout=.65):
        self.transmit(command)
        return self.receive(command, receive, timeout)

    def receive(self, command, receive, timeout=.65, accept_error=False):
        """A single reader owns UART framing, including interleaved RAW and telemetry."""
        deadline = time.monotonic()+timeout
        while time.monotonic() < deadline:
            i = self.left.find(b'\n')
            if i < 0:
                self.left.extend(self.io.read(min(self.io.in_waiting or 1, 1024)))
                if len(self.left) > 16384:
                    raise ProtocolError('Overlong serial response')
                continue
            line = bytes(self.left[:i]).decode('ascii', errors='replace').rstrip('\r')
            del self.left[:i+1]
            if self.observe:
                self.observe(line)
            if line.startswith('APPLIED ') and not command.isdigit():
                raise ProtocolError('Receiver changed outside the current bridge transaction')
            if FATAL.search(line):
                raise ProtocolError(f'{self.io.port} restarted during session')
            if accept_error and line.startswith(('ERR ', 'INVALID')):
                return False
            if line == 'ERR APP_NOTES_STALE_OR_RANGE':
                raise StaleNotes(line)
            if line.startswith(('ERR ', 'INVALID', 'WARN')):
                raise ProtocolError(f'{self.io.port}: {line}')
            result = receive(line)
            if result is not None:
                return result
        raise ProtocolError(f'Timeout on {self.io.port} while requesting {command.split()[0]}')


def expected(text):
    return lambda line: True if line == text else None


def parse_percent(line):
    m = CURRENT.fullmatch(line)
    if not m:
        return None
    value = int(m.group(1))
    if not 0 <= value <= 100:
        raise ProtocolError('Receiver reported an out-of-range level')
    return value


@dataclass(frozen=True)
class State:
    session: int
    linked: int
    request: int
    target: int
    mode: int
    value: int
    active: int
    revision: int
    count: int
    needs_readback: int

    @classmethod
    def parse(cls, line):
        if not line.startswith('APPRX,'):
            return None
        fields = line.split(',')[1:]
        if len(fields) != 10 or any(not re.fullmatch(r'-?\d{1,10}', f) for f in fields):
            raise ProtocolError('Invalid sender receiver-status frame')
        s = cls(*map(int, fields))
        if (not 0 <= s.session <= 2**31-1 or s.linked not in (0, 1) or
                not 0 <= s.request <= MAX32 or not 0 <= s.revision <= MAX32 or
                not 0 <= s.count <= 128 or s.active not in (0, 1) or s.needs_readback not in (0, 1) or
                not 0 <= s.mode < len(MODES) or not 0 <= s.value <= 100 or
                not (-1 <= s.target <= 100 and bool(s.request) == (s.target >= 0))):
            raise ProtocolError('Sender receiver-status fields out of range')
        return s


def probe_matrix(port):
    listed = set()
    exact = False
    def add(line):
        nonlocal exact
        if line == 'EXACT OUTPUT 1':
            exact = True
        if line in MODES:
            listed.add(line)
        return exact if len(listed) == len(MODES) else None
    return port.request('mx list', add)


def discover_receiver(port, require_exact=False):
    supported = probe_matrix(port)
    if require_exact and not supported:
        raise ProtocolError('Receiver does not advertise the exact-output USB firmware')
    return port.request('?', parse_percent)


def read_chunk(line, revision, offset, total):
    if not line.startswith('APPNOTES,'):
        return None
    parts = line.split(',')
    if parts[1:4] != list(map(str, (revision, offset, total))):
        raise StaleNotes('Audio revision changed')
    out = []
    for part in parts[4:]:
        if not re.fullmatch(r'\d{1,4}:\d{1,4}', part):
            raise ProtocolError('Invalid note frame')
        hz, ms = map(int, part.split(':'))
        if not (0 <= hz <= 4000 and 0 < ms <= 2000):
            raise ProtocolError('Invalid note range')
        out.append((hz, ms))
    if len(out) != min(total-offset, 10):
        raise ProtocolError('Incomplete audio chunk')
    return out


class Speaker:
    """Asynchronous system sound playback. The library defines frequencies, spacing and length."""
    rate = 22050

    def __init__(self):
        self.system = sys.platform
        self.command = None
        self.proc = None
        self.tmp = tempfile.TemporaryDirectory(prefix='dial-cues-')
        self.wav = Path(self.tmp.name)/'cue.wav'
        if self.system != 'win32':
            names = ['afplay'] if self.system == 'darwin' else ['aplay', 'paplay']
            self.command = next((shutil.which(n) for n in names if shutil.which(n)), None)
            if not self.command:
                self.tmp.cleanup()
                raise ProtocolError('Install aplay/paplay or afplay for --audio')

    def stop(self):
        if self.system == 'win32':
            import winsound
            winsound.PlaySound(None, 0)
        elif self.proc is not None:
            if self.proc.poll() is None:
                self.proc.terminate()
            try:
                self.proc.wait(timeout=.25)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
            self.proc = None

    def play(self, notes):
        self.stop()
        if not notes:
            return
        with wave.open(str(self.wav), 'wb') as out:
            out.setparams((1, 2, self.rate, 0, 'NONE', ''))
            pcm = array.array('h')

            cache = {}
            for hz, ms in notes:
                key = (hz, ms)
                if key not in cache:
                    n = round(ms*self.rate/1000)
                    cache[key] = array.array('h', (round(4300*min(1., i/45, (n-1-i)/45)*
                        math.sin(2*math.pi*hz*i/self.rate)) for i in range(n)))
                pcm.extend(cache[key])
            if sys.byteorder != 'little':
                pcm.byteswap()
            out.writeframes(pcm.tobytes())
        if self.system == 'win32':
            import winsound
            winsound.PlaySound(str(self.wav), winsound.SND_FILENAME|winsound.SND_ASYNC)
        else:
            self.proc = subprocess.Popen([self.command, str(self.wav)], stdout=subprocess.DEVNULL)

    def close(self):
        self.stop()
        self.tmp.cleanup()


class Bridge:
    def __init__(self, sender, receiver=None, emit=None, speaker=None, matrix=True, clock=time.monotonic, exact=None):
        self.sender, self.receiver = sender, receiver
        self.emit = emit or (lambda event: print(json.dumps(event, ensure_ascii=False), flush=True))
        self.speaker = speaker
        self.matrix = matrix
        self.clock = clock
        self.exact = exact
        self.exact_open = False
        self.session, self.seq, self.mode, self.revision = 0, None, None, None
        self.next_ping = 0.

    def start(self, token=None, allow_disabled=False):
        s = self.sender.request('APP RXSTATUS', State.parse)
        self.revision = s.revision
        if not s.active:
            if allow_disabled:
                return
            raise ProtocolError('Enable the dial application with APP ON and retry')
        if self.receiver is None:
            self.emit(dict(event='monitor', source='local_simulation' if not s.session else 'receiver_session',
                           linked=bool(s.linked)))
            return
        if s.session and s.linked:
            raise ProtocolError('Receiver session already active')
        level = discover_receiver(self.receiver, require_exact=self.exact is not None)
        token = token if token is not None else secrets.randbelow(2**31-1)+1
        if self.exact:
            self.exact.open(token, s.revision)
            self.exact_open = True
        try:
            self.sender.request(f'APP RXOPEN {token} {level}', expected('OK APP RX'))
        except BaseException:
            self.release_exact()
            raise
        self.session = token
        self.seq, self.mode = None, None
        self.next_ping = self.clock()+.45
        self.emit(dict(event='connected', source='receiver_usb', reported_percent=level))

    def release_exact(self):
        if self.exact_open:
            self.exact_open = False
            self.exact.close()

    def end(self):
        try:
            if self.session:
                token, self.session = self.session, 0
                self.sender.request(f'APP RXCLOSE {token}', expected('OK APP RX'))
                self.emit(dict(event='disconnected', source='receiver_usb'))
        finally:
            self.release_exact()

    def physical_set(self, state):
        target = state.target
        def select(line):
            m = APPLIED.fullmatch(line)
            if not m:
                return None
            value, duty, seq = map(int, m.groups()[:3])
            if (value != target or duty != (target*255+50)//100 or seq > MAX32 or
                    (self.seq is not None and seq != ((self.seq+1)&MAX32))):
                raise ProtocolError(f'Unconfirmed physical setting: {line}')
            return (duty, seq, m.group(4))
        duty, seq, matrix = self.receiver.request(str(target), select)
        level = self.receiver.request('?', parse_percent)
        if level != target:
            raise ProtocolError('Receiver readback disagrees with the requested setting')
        self.sender.request(f'APP RXACK {self.session} {state.request} {level}', expected('OK APP RX'))
        self.seq = seq
        self.next_ping = self.clock()+.45
        self.emit(dict(event='applied', source='receiver_usb', request=state.request,
                       receiver_seq=seq, reported_percent=level, reported_duty8=duty, matrix_status=matrix))

    def process(self, resume_suspended=False):
        state = self.sender.request('APP RXSTATUS', State.parse)
        if self.receiver:
            if resume_suspended and not self.session:
                if state.active:
                    self.start()
                return
            if resume_suspended and state.session==self.session and not state.linked:
                self.release_exact()


                if state.active:
                    self.start()
                return
            if state.session != self.session or not state.linked or not state.active:
                raise ProtocolError('Sender went offline, restarted, or changed receiver session')
            if state.request:
                self.physical_set(state)
            elif state.needs_readback or self.clock() >= self.next_ping:
                if state.needs_readback:
                    level = self.receiver.request('?', parse_percent)
                else:


                    probe_matrix(self.receiver)
                    level = -1
                self.sender.request(f'APP RXPING {self.session} {level}', expected('OK APP RX'))
                self.next_ping = self.clock()+.45
            if self.exact_open:
                self.exact.service(state, matrix=self.matrix)
            elif self.matrix and self.mode != state.mode:
                mode = MODES[state.mode]
                self.receiver.request('mx '+mode, expected('MATRIX MODE: '+mode))
                self.mode = state.mode
                self.emit(dict(event='matrix_mode', source='receiver_usb', mode=mode,
                               ui_value=state.value))
        if self.speaker:
            if not state.active:
                self.speaker.stop()
                self.revision = state.revision
            elif state.revision != self.revision:
                self.revision = state.revision
                notes = []

                self.speaker.stop()
                try:
                    while len(notes) < state.count:
                        offset = len(notes)
                        notes.extend(self.sender.request(f'APP NOTES {state.revision} {offset}',
                            lambda line: read_chunk(line, state.revision, offset, state.count)))
                    latest = self.sender.request('APP RXSTATUS', State.parse)
                    if latest.active and latest.revision == state.revision:
                        self.speaker.play(notes)
                except StaleNotes:
                    pass


def service(bridge, console=None):
    if console:
        for _ in range(4):
            if not console.dispatch(bridge.sender):
                break
    try:
        bridge.process(resume_suspended=bool(console))
    except ProtocolError as error:

        if not console or 'APP_RX_STALE_OR_RANGE' not in str(error):
            raise
        state = bridge.sender.request('APP RXSTATUS', State.parse)
        if state.session!=bridge.session or state.linked:
            raise


def main(argv=None):
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--list', action='store_true', help='list detected serial ports')
    cli.add_argument('--sender', help='R4 haptic dial serial port')
    cli.add_argument('--receiver', help='optional Kepler board running the V2-documented esp32dev diagnostics')
    cli.add_argument('--exact-output', action='store_true', help='require the optional exact-output Kepler firmware and send full matrix and notes')
    cli.add_argument('--console', action='store_true', help='serve the existing web console on a private loopback URL')
    cli.add_argument('--audio', action='store_true', help='play the dial’s note stream on this computer')
    cli.add_argument('--no-matrix', action='store_true', help='keep the physical matrix in its current mode')
    cli.add_argument('--resume-local', action='store_true', help='explicitly return the dial to its local virtual receiver')
    opts = cli.parse_args(argv)
    try:
        import serial
        import serial.tools.list_ports
    except ImportError:
        cli.error('Install the USB dependency: python -m pip install pyserial')
    if opts.list:
        for p in serial.tools.list_ports.comports():
            print(p.device, p.description)
        return 0
    if not opts.sender or (opts.receiver and os.path.realpath(opts.sender) == os.path.realpath(opts.receiver)):
        cli.error('Select the sender and optionally a separate receiver port')
    if opts.exact_output and not opts.receiver:
        cli.error('--exact-output requires --receiver')
    if opts.resume_local and (opts.receiver or opts.console):
        cli.error('Use --resume-local without --receiver')
    try:
        with contextlib.ExitStack() as stack:
            sender = stack.enter_context(contextlib.closing(Endpoint(opts.sender, serial)))
            receiver = stack.enter_context(contextlib.closing(Endpoint(opts.receiver, serial))) if opts.receiver else None
            speaker = stack.enter_context(contextlib.closing(Speaker())) if opts.audio else None
            time.sleep(1.5)
            sender.settle()
            if receiver:
                receiver.settle()
            if opts.resume_local:
                sender.request('APP RXLOCAL', expected('OK APP RX'))
                print('Local virtual receiver selected.')
                return 0
            exact = None
            if opts.exact_output:
                from exact_output import ExactOutput
                exact = ExactOutput(sender,receiver,ProtocolError,StaleNotes,read_chunk,State.parse)
            bridge = Bridge(sender, receiver, speaker=speaker, matrix=not opts.no_matrix, exact=exact)
            try:
                bridge.start(allow_disabled=opts.console)
                console = None
                if opts.console:
                    from local_console import Console
                    console = stack.enter_context(Console(Path(__file__).resolve().parents[1],
                                                          lambda: sender.transmit('STOP')))
                    sender.observe = console.push
                    print('USB console: '+console.url, flush=True)
                while True:
                    service(bridge,console)
                    time.sleep(.02 if console else .08)
            finally:
                try:
                    bridge.end()
                except (OSError, ProtocolError) as e:
                    print(f'Close receipt unavailable ({e}); sender lease expires after 2.2 s.', file=sys.stderr)
        return 0
    except KeyboardInterrupt:
        return 0
    except (OSError, ProtocolError) as e:
        print(f'Bridge stopped: {e}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
