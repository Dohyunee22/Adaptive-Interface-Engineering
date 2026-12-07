"""Real native sketch + host bridge + a deterministic diagnostic receiver fixture."""
import contextlib
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'host'))
from serial_bridge import Bridge, Endpoint, MODES, ProtocolError, State, StaleNotes, parse_percent, read_chunk
from exact_output import ExactOutput


class Sender:
    def __init__(self, executable):
        self.proc = subprocess.Popen([executable], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

    def lines(self, cmd):
        self.proc.stdin.write(cmd+'\n')
        self.proc.stdin.flush()
        out = []
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise AssertionError('Native sketch unexpectedly stopped')
            if line.rstrip() == '@DONE':
                return out
            out.append(line.rstrip())

    def request(self, cmd, match, timeout=None):
        for line in self.lines(cmd):
            if line.startswith('ERR '):
                raise ProtocolError(line)
            obj = match(line)
            if obj is not None:
                return obj
        raise ProtocolError('Native sketch did not answer '+cmd)

    def close(self):
        self.proc.stdin.close()
        self.proc.wait(timeout=3)
        self.proc.stdout.close()


class Diagnostic:
    def __init__(self):
        self.level, self.seq = 36, 29
        self.commands = []
        self.bad_duty = False
        self.readback_offset = 0
    def request(self, command, check, timeout=None):
        self.commands.append(command)
        if command == '?':
            lines = [f'CURRENT {self.level+self.readback_offset}%']
        elif command == 'mx list':
            lines = list(MODES)
        elif command.startswith('mx '):
            lines = ['MATRIX MODE: '+command[3:]]
        else:
            self.level = int(command)
            self.seq = (self.seq+1)&0xffffffff
            duty = (self.level*255+50)//100 + int(self.bad_duty)
            lines = [f'APPLIED value={self.level} duty={duty} seq={self.seq} source=local matrix=ok']
        for line in lines:
            result = check(line)
            if result is not None:
                return result
        raise ProtocolError('No matching fixture response')


class ExactDiagnostic(Diagnostic):
    """Independent receipt fixture for normal bridge-to-peripheral integration."""
    def __init__(self):
        super().__init__()
        self.pixels = None
        self.tones = []
        self.pattern = []
        self.owner = 0
    def request(self, command, check, timeout=None):
        if command == 'mx list':
            check('EXACT OUTPUT 1')
        if not command.startswith('X '):
            return super().request(command, check, timeout)
        self.commands.append(command)
        _,verb,token,*fields=command.split()
        token=int(token)
        if verb=='OPEN':
            assert not self.owner or self.owner==token
            self.owner=token
        assert self.owner==token
        if verb=='CLOSE':
            self.owner=0
        if verb=='PIX':
            self.pixels=bytes.fromhex(fields[1])
            assert len(self.pixels)==72
        if verb=='BEGIN':
            self.pattern=[]
        if verb=='PART':
            assert len(self.pattern)==int(fields[1])
            self.pattern.extend(tuple(map(int,entry.split(':'))) for entry in fields[2:])
        if verb=='PLAY':
            self.tones=self.pattern[:]
        elif verb=='STOP':
            self.tones=[]
        identifier=' '.join(fields[:2] if verb=='PART' else fields[:1]) if fields else str(token)
        response=check('XOK '+verb+' '+identifier)
        if response is None: raise ProtocolError('Expected receipt mismatch')
        return response


class SketchTrace(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.exe = Path(cls.temp.name)/'sender'
        fw = ROOT/'firmware'/'HapticKnobAutoTune'
        cxx = os.environ.get('CXX', 'c++')
        subprocess.run([cxx, '-std=c++17','-O1', '-I'+str(ROOT/'tests'/'stubs'), '-I'+str(fw),
                        str(Path(__file__).parent/'sender_console.cpp'), str(fw/'AccessibleApp.cpp'),
                        '-o', str(cls.exe)], check=True)
    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def setUp(self):
        self.sender = Sender(self.exe)
        self.addCleanup(self.sender.close)
        self.diag = Diagnostic()
        self.log = []
        self.host = Bridge(self.sender, self.diag, self.log.append)
        self.host.start(1489321)

    def scene(self, option=6):
        for line in ['APP PAGE 8', f'APP ACTION 8 {option}']:
            self.assertIn('OK APP APPLIED', self.sender.lines(line))

    def state(self):
        return self.sender.request('APP RXSTATUS', State.parse)

    def test_real_pending_then_device_ack_sequence_and_matrix(self):

        self.scene()
        self.sender.lines('@wait 400')
        s = self.state()
        self.assertEqual(s.target, 25)
        for invalid in [f'APP RXACK 22 {s.request} 25', f'APP RXACK {s.session} 99 25',
                        f'APP RXACK {s.session} {s.request} 26', 'APP LAB 0 0',
                        'APP LAB 1 1', 'APP LAB 2 900']:
            self.assertTrue(any(line.startswith('ERR ') for line in self.sender.lines(invalid)))
        self.assertEqual(self.state().request, s.request)
        self.host.process()
        self.assertEqual(self.state().request, 0)
        self.assertEqual(self.diag.level, 25)
        self.assertEqual(self.log[1]['reported_duty8'], 64)
        self.assertIn('mx notice', self.diag.commands)
        self.scene(7)
        self.host.process()
        self.assertEqual(self.diag.level, 65)
        self.host.end()
        s = self.state()
        self.assertEqual((s.session, s.linked, s.request), (1489321, 0, 0))
        self.assertIn('OK APP RX', self.sender.lines('APP RXLOCAL'))
        self.assertEqual(self.state().session, 0)

    def test_lease_expiry_and_reconnect_do_not_replay_unconfirmed_target(self):
        self.scene()
        old = self.state()
        self.sender.lines('@wait 2300')
        self.assertFalse(self.state().linked)
        self.assertIn('ERR APP_RX_STALE_OR_RANGE', self.sender.lines(f'APP RXACK {old.session} {old.request} 25'))
        self.assertIn('ERR APP_RX_STALE_OR_RANGE', self.sender.lines(f'APP RXPING {old.session} 36'))
        self.host.start(4400)
        self.assertEqual(self.state().request, 0)
        self.host.process()
        self.assertFalse(any(k.isdigit() for k in self.diag.commands))
        self.assertEqual(self.diag.level, 36)

    def test_readback_or_pwm_mismatch_never_acknowledges(self):
        self.scene()
        old = self.state().request
        self.diag.bad_duty = True
        with self.assertRaisesRegex(ProtocolError,'Unconfirmed physical'):
            self.host.process()
        self.assertEqual(self.state().request, old)
        self.diag.bad_duty = False
        self.diag.readback_offset = 1
        with self.assertRaisesRegex(ProtocolError,'readback disagrees'):
            self.host.process()
        self.assertEqual(self.state().request, old)
        self.assertFalse(any(e['event']=='applied' for e in self.log))

    def test_receiver_sequence_divergence(self):
        self.scene()
        self.diag.seq = 0xfffffffe
        self.host.process()
        self.assertEqual(self.host.seq, 0xffffffff)
        self.scene(7)
        self.host.process()
        self.assertEqual(self.host.seq, 0)
        self.diag.seq += 1
        self.scene(8)
        with self.assertRaisesRegex(ProtocolError,'Unconfirmed physical'):
            self.host.process()
        self.assertTrue(self.state().request)

    def test_sender_rejects_session_steal_and_drops_link_on_app_exit(self):
        self.assertIn('ERR APP_RX_STALE_OR_RANGE', self.sender.lines('APP RXOPEN 1 80'))
        self.sender.lines('APP OFF')
        self.assertFalse(self.state().active)
        self.assertFalse(self.state().linked)
        with self.assertRaises(ProtocolError):
            self.host.process()

    def test_exact_capability_required_before_write(self):
        self.host.end()
        self.diag.commands=[]
        exact=ExactOutput(self.sender,self.diag,ProtocolError,StaleNotes,read_chunk,State.parse)
        host=Bridge(self.sender,self.diag,self.log.append,exact=exact)
        with self.assertRaisesRegex(ProtocolError,'does not advertise'):
            host.start(8001)
        self.assertEqual(self.diag.commands,['mx list'])

    def test_exact_matrix_pixels_and_atomic_receiver_notes(self):
        self.host.end()
        diag=ExactDiagnostic()
        frames=[]
        source=self.sender.lines
        def capture(command):
            lines=source(command)
            for line in lines:
                if line.startswith('APPMATRIX,'): frames.append(bytes.fromhex(line.split(',')[2]))
            return lines
        self.sender.lines=capture
        exact=ExactOutput(self.sender,diag,ProtocolError,StaleNotes,read_chunk,State.parse)
        host=Bridge(self.sender,diag,self.log.append,exact=exact)
        host.start(8001)
        host.process()
        self.assertEqual(diag.pixels,frames[-1])
        self.assertEqual(len(diag.pixels),72)
        self.assertFalse(any(s.startswith('mx ') and s!='mx list' for s in diag.commands))
        self.assertIn('OK APP APPLIED',self.sender.lines('APP PAGE 12'))
        self.assertIn('OK APP APPLIED',self.sender.lines('APP ACTION 12 4'))
        host.process()
        self.assertEqual(len(diag.tones),16)
        self.assertEqual(diag.tones[:3],[(392,145),(0,25),(523,145)])
        self.assertTrue(any(s.startswith('X PART 8001 ') for s in diag.commands))
        self.scene()
        host.process()
        self.assertEqual(diag.level,25)
        host.end()
        self.assertEqual(diag.owner,0)

    def test_quiet_liveness_and_explicit_network_refresh(self):
        self.host.next_ping = 0.
        self.host.process()

        self.assertEqual(self.diag.commands.count('?'), 1)
        self.assertGreaterEqual(self.diag.commands.count('mx list'), 2)
        self.assertIn('OK APP APPLIED', self.sender.lines('APP PAGE 5'))
        self.assertIn('OK APP APPLIED', self.sender.lines('APP ACTION 5 1'))
        self.assertEqual(self.state().needs_readback, 1)
        self.host.process()
        self.assertEqual(self.diag.commands.count('?'), 2)
        self.assertEqual(self.state().needs_readback, 0)

    def test_real_notes_and_quiet_stop(self):
        class Player:
            def __init__(self): self.last = []
            def play(self, notes): self.last = list(notes)
            def stop(self): self.last = []
        player = Player()
        self.host.speaker = player
        self.sender.lines('APP PAGE 12')
        self.sender.lines('APP ACTION 12 4')
        self.host.process()
        self.assertEqual(len(player.last), 16)
        self.assertEqual(player.last[:3], [(392,145), (0,25), (523,145)])
        self.sender.lines('APP PAGE 7')
        self.sender.lines('APP ACTION 7 10')
        self.host.process()
        self.assertEqual(player.last, [])


class Parsers(unittest.TestCase):
    def test_partial_stream_and_zero_value(self):
        class Wire:
            port = 'fixture'
            in_waiting = 3
            def __init__(self):
                self.parts = iter([b'T,noise\nCUR', b'RENT 0%\r', b'\n'])
            def read(self, n): return next(self.parts, b'')
            def write(self, data): return len(data)
        endpoint = Endpoint.__new__(Endpoint)
        endpoint.io, endpoint.left = Wire(), bytearray()
        endpoint.write_lock, endpoint.observe = threading.Lock(), None
        self.assertEqual(endpoint.request('?', parse_percent), 0)

    def test_note_revision_and_size(self):
        self.assertEqual(read_chunk('APPNOTES,2,0,1,440:100', 2,0,1), [(440,100)])
        with self.assertRaises(StaleNotes): read_chunk('APPNOTES,1,0,1,440:100',2,0,1)
        with self.assertRaises(ProtocolError): read_chunk('APPNOTES,1,0,2,440:100',1,0,2)
        with self.assertRaises(ProtocolError): State.parse('APPRX,100,1,1,-1,0,0,1,5,0')

if __name__ == '__main__':
    unittest.main(verbosity=2)
