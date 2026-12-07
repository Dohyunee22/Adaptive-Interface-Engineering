from pathlib import Path
import os
import subprocess
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[3]
TESTS=Path(__file__).resolve().parent
sys.path[:0]=[str(ROOT/'host'),str(ROOT/'host/tests')]
from serial_bridge import Bridge, ProtocolError, StaleNotes, State, read_chunk
from exact_output import ExactOutput
from test_bridge import Sender


class ExactPath(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp=tempfile.TemporaryDirectory()
        out=Path(cls.temp.name)
        cls.sender=out/'sender'
        cls.receiver=out/'receiver'
        fw=ROOT/'firmware/HapticKnobAutoTune'
        cxx=os.environ.get('CXX','c++')
        subprocess.run([cxx,'-std=c++17','-O2','-I'+str(TESTS/'stubs'),TESTS/'receiver_console.cpp','-o',cls.receiver],check=True)
        subprocess.run([cxx,'-std=c++17','-O2','-I'+str(ROOT/'tests/stubs'),'-I'+str(fw),
                        ROOT/'host/tests/sender_console.cpp',fw/'AccessibleApp.cpp','-o',cls.sender],check=True)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def setUp(self):
        self.rx=Sender(self.receiver)
        self.addCleanup(self.rx.close)

    def send(self,cmd,expected):
        self.assertIn(expected,self.rx.lines(cmd))

    def test_window_and_note_commit(self):
        self.send('X OPEN 31','XOK OPEN 31')
        self.send('X STOP 31 15','XOK STOP 15')
        self.send('X BEGIN 31 15 4','XOK BEGIN 15')
        self.send('X PART 31 15 0 440:20 0:10','XOK PART 15 0')
        self.send('X PART 31 15 2 5000:15','ERR EXACT NOTE')
        self.send('X PLAY 31 15','ERR EXACT INCOMPLETE')
        self.assertIn('TONE 0',self.rx.lines('@peek')[0])
        self.send('X PART 31 15 2 880:10 0:10','XOK PART 15 2')
        self.rx.lines('@tones')
        self.send('X PLAY 31 15','XOK PLAY 15')
        self.rx.lines('@wait 50')
        tones=[tuple(map(int,s.split(':'))) for s in self.rx.lines('@tones') if ':' in s]
        self.assertEqual([hz for t,hz in tones],[440,0,880,0,0])
        self.assertEqual([t-tones[0][0] for t,hz in tones],[0,20,30,40,50])
        self.send('X STOP 31 16','XOK STOP 16')
        self.send('X PLAY 31 15','ERR EXACT REVISION')
        self.send('X STOP 31 14','ERR EXACT REVISION')

    def test_all_pixels_owner_rgb_and_expiration(self):
        pixels=bytes(i%61 for i in range(72)).hex().upper()
        self.send('X OPEN 6','XOK OPEN 6')
        self.send('X PIX 6 123 '+pixels,'XOK PIX 123')
        self.assertIn(pixels,self.rx.lines('@peek'))
        self.send('100','APPLIED value=100 duty=255 seq=1 source=local matrix=ok')
        self.send('?','CURRENT 100%')
        self.assertIn(pixels,self.rx.lines('@peek'))
        self.send('X PIX 6 124 '+('00'*71)+'ff','ERR EXACT PIXELS')
        self.send('X PIX 777 124 '+('00'*72),'ERR EXACT OWNER')
        self.assertIn(pixels,self.rx.lines('@peek'))
        self.send('X STOP 6 2','XOK STOP 2')
        self.send('X BEGIN 6 2 2','XOK BEGIN 2')
        self.send('X PART 6 2 0 660:2000 660:2000','XOK PART 2 0')
        self.send('X PLAY 6 2','XOK PLAY 2')
        self.rx.lines('@wait 2201')
        peek=self.rx.lines('@peek')
        self.assertIn('RGB 256 256 256, TONE 0 EN 0',peek)
        self.assertIn('00'*72,peek)
        self.send('X PING 6','ERR EXACT OWNER')

    def test_replacement_close_and_matrix_fault(self):
        self.send('X OPEN 12','XOK OPEN 12')
        self.send('X STOP 12 4294967295','XOK STOP 4294967295')
        self.send('X BEGIN 12 4294967295 1','XOK BEGIN 4294967295')
        self.send('X PART 12 4294967295 0 330:2000','XOK PART 4294967295 0')
        self.send('X PLAY 12 4294967295','XOK PLAY 4294967295')
        self.assertIn('TONE 330 EN 1',self.rx.lines('@peek')[0])

        self.send('X STOP 12 0','XOK STOP 0')
        self.assertIn('TONE 0 EN 0',self.rx.lines('@peek')[0])
        self.send('X BEGIN 12 0 1','XOK BEGIN 0')
        self.send('X PART 12 0 0 990:1000','XOK PART 0 0')
        self.send('X PLAY 12 0','XOK PLAY 0')
        self.assertIn('TONE 990 EN 1',self.rx.lines('@peek')[0])
        self.rx.lines('@matrixoff')
        self.send('X PIX 12 1 '+'01'*72,'ERR EXACT MATRIX_BUS')
        self.rx.lines('@matrixon')
        self.send('X PIX 12 1 '+'01'*72,'XOK PIX 1')
        self.send('X CLOSE 12','XOK CLOSE 12')
        self.assertIn('TONE 0 EN 0',self.rx.lines('@peek')[0])
        self.assertIn('00'*72,self.rx.lines('@peek'))

    def test_host_and_both_native_firmwares(self):
        dial=Sender(self.sender);self.addCleanup(dial.close)
        output=ExactOutput(dial,self.rx,ProtocolError,StaleNotes,read_chunk,State.parse)
        bridge=Bridge(dial,self.rx,lambda ev:None,exact=output)
        bridge.start(337);self.addCleanup(bridge.end)
        for cmd in ['APP PAGE 8','APP ACTION 8 6']:
            self.assertIn('OK APP APPLIED',dial.lines(cmd))
        bridge.process()
        self.assertIn('CURRENT 25%',self.rx.lines('?'))

        frame=output.frame
        self.assertTrue(frame and any(bytes.fromhex(frame)))
        self.assertIn(frame,self.rx.lines('@peek'))

        for _ in range(14):
            dial.lines('@wait 100')
            bridge.next_ping=0
            bridge.process()
        self.assertIn('OK APP APPLIED',dial.lines('APP PAGE 12'))
        self.assertIn('OK APP APPLIED',dial.lines('APP ACTION 12 2'))
        state=dial.request('APP RXSTATUS',State.parse)
        self.assertEqual(state.count,96)
        notes=[]
        while len(notes)<state.count:
            offset=len(notes)
            notes.extend(dial.request(f'APP NOTES {state.revision} {offset}',
                lambda s:read_chunk(s,state.revision,offset,state.count)))
        self.rx.lines('@tones')
        bridge.process()
        self.assertIn(f'TONE {notes[0][0]}',self.rx.lines('@peek')[0])

        remaining=sum(ms for hz,ms in notes)
        while remaining:
            hop=min(500,remaining)
            self.rx.lines('@wait '+str(hop))
            self.send('X PING 337','XOK PING 337')
            remaining-=hop
        events=[tuple(map(int,s.split(':'))) for s in self.rx.lines('@tones') if ':' in s]
        start=next(i for i,(_,hz) in enumerate(events) if hz==notes[0][0])
        events=events[start:]
        self.assertEqual([hz for t,hz in events],[hz for hz,ms in notes]+[0])
        self.assertEqual([events[i+1][0]-events[i][0] for i in range(len(notes))],
                         [ms for hz,ms in notes])
        self.assertIn('TONE 0 EN 0',self.rx.lines('@peek')[0])

if __name__=='__main__':
    unittest.main()
