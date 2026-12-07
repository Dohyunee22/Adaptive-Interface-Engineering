"""Optional binary-accurate V2 matrix and buzzer bridge over ASCII USB frames."""
import re
import time


class ExactOutput:
    def __init__(self, sender, receiver, protocol_error, stale_notes, read_chunk, parse_state, clock=time.monotonic):
        self.sender, self.receiver = sender, receiver
        self.error, self.stale_notes = protocol_error, stale_notes
        self.read_chunk, self.parse_state, self.clock = read_chunk, parse_state, clock
        self.session = 0
        self.revision = None
        self.frame = None
        self.frame_id = 0
        self.poll_at = self.refresh_at = self.ping_at = 0.

    def write(self, verb, payload='', receipt=None):
        command = f'X {verb} {self.session}' + (' ' + payload if payload else '')
        line = f'XOK {verb} {self.session if receipt is None else receipt}'
        return self.receiver.request(command, lambda s: True if s == line else None)

    def open(self, token, initial_revision):
        self.session, self.revision = token, initial_revision
        self.frame = None
        self.poll_at = self.refresh_at = 0.
        self.write('OPEN')
        self.ping_at = self.clock() + .45

    def close(self):
        if self.session:
            try:
                self.write('CLOSE')
            finally:
                self.session = 0
                self.frame = None

    def pixels(self):
        sequence, game, result = None, False, None

        def collect(line):
            nonlocal sequence, game, result
            if line.startswith('APPSTATE,'):
                columns = line.split(',')
                if len(columns) != 24 or not columns[1].isdigit():
                    raise self.error('Malformed APPSTATE for physical matrix')
                sequence, game, result = columns[1], columns[3] == '15', None
            if sequence is None:
                return None
            parts = line.split(',', 2)
            if len(parts) != 3 or parts[1] != sequence:
                return None
            if parts[0] == 'APPMATRIX':
                if not re.fullmatch(r'[0-9A-Fa-f]{144}', parts[2]) or max(bytes.fromhex(parts[2])) > 60:
                    raise self.error('Invalid 9×8 matrix intensity')
                result = parts[2].upper()
            if parts[0] == ('APPGAME' if game else 'APPCTX'):
                if result is None:
                    raise self.error('Snapshot has no matching matrix frame')
                return result
            return None

        return self.sender.request('APP STATUS', collect)

    def send_notes(self, state):
        rev = str(state.revision)
        self.write('STOP', rev, rev)
        self.revision = state.revision
        if not state.count:
            return
        self.write('BEGIN', f'{rev} {state.count}', rev)
        offset = 0
        try:
            while offset < state.count:
                notes = self.sender.request(f'APP NOTES {rev} {offset}',
                    lambda s: self.read_chunk(s, state.revision, offset, state.count))
                values = ' '.join(f'{hz}:{ms}' for hz, ms in notes)
                self.write('PART', f'{rev} {offset} {values}', f'{rev} {offset}')
                offset += len(notes)

            latest = self.sender.request('APP RXSTATUS', self.parse_state)
            if latest.session == self.session and latest.active and latest.linked and latest.revision == state.revision:
                self.write('PLAY', rev, rev)
        except self.stale_notes:

            return

    def service(self, state, matrix=True):
        if not self.session or self.session != state.session or not state.active or not state.linked:
            raise self.error('Exact-output owner lost')
        now = self.clock()
        if now >= self.ping_at:
            self.write('PING')
            self.ping_at = now + .45
        if state.revision != self.revision:
            self.send_notes(state)
        if matrix and now >= self.poll_at:
            self.poll_at = now + .12
            pixels = self.pixels()
            if pixels != self.frame or now >= self.refresh_at:
                self.frame_id = (self.frame_id + 1) & 0xffffffff
                self.write('PIX', f'{self.frame_id} {pixels}', str(self.frame_id))
                self.frame = pixels
                self.refresh_at = now + 1.
