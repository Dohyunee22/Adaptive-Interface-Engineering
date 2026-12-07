"""Exercise shipping S3 + Kepler board code with GATT chunks, native clocks and hardware doubles."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

THIS = Path(__file__).resolve().parent
ROOT = THIS.parents[2]


class DialPair(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.s3 = Path(cls.temp.name)/'s3'
        cls.rx = Path(cls.temp.name)/'kepler'
        cls.cds = Path(cls.temp.name)/'kepler-cds'
        cls.low = Path(cls.temp.name)/'kepler-low'
        cxx = os.getenv('CXX','c++')
        fw=ROOT/'firmware/HapticKnobAutoTune'
        subprocess.run([cxx,'-std=c++17','-O1','-I'+str(ROOT/'tests/stubs'),'-I'+str(fw),
                        THIS/'s3_console.cpp',fw/'AccessibleApp.cpp','-o',cls.s3],check=True)
        base=[cxx,'-std=c++17','-O1','-I'+str(THIS/'stubs'),
              '-I'+str(ROOT/'receiver/exact_output/tests/stubs')]
        cls.audio_test=Path(cls.temp.name)/'audio-control'
        subprocess.run([*base,THIS/'music_device.cpp','-o',cls.audio_test],check=True)
        subprocess.run([*base,THIS/'central_console.cpp','-o',cls.rx],check=True)
        subprocess.run([*base,'-DKEPLER_CDS_ENABLED=1',THIS/'central_console.cpp','-o',cls.cds],check=True)
        subprocess.run([*base,'-DKEPLER_CDS_ENABLED=1','-DKEPLER_RGB_ACTIVE_LOW=1',THIS/'central_console.cpp','-o',cls.low],check=True)
    @classmethod
    def tearDownClass(cls):cls.temp.cleanup()

    def bind(self,cds=False,low=False):
        def launch(path):
            child=subprocess.Popen([path],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
            def close():
                child.stdin.close()
                child.wait(timeout=3)
                child.stdout.close()
            self.addCleanup(close)
            return child
        self.sender=launch(self.s3)
        self.kepler=launch(self.low if low else self.cds if cds else self.rx)
        self.requests=[]
        self.max_notify=0
        self.max_write=0
        self.input=bytearray()
        self.tx(self.sender,'link')
        self.assertIn('OPEN 1',self.tx(self.kepler,'boot'))

    def tx(self,proc,cmd):
        proc.stdin.write(cmd+'\n');proc.stdin.flush();out=[]
        while True:
            line=proc.stdout.readline()
            if not line:raise AssertionError('Fixture stopped: '+cmd)
            line=line.rstrip()
            if line=='@DONE':return out
            if line.startswith('WRITE '):
                packet=bytes.fromhex(line[6:])
                self.max_write=max(self.max_write,len(packet));self.input.extend(packet)
                if self.input.endswith(b'\n'):
                    self.requests.append(self.input.decode().strip());self.input.clear()
                for response in self.tx(self.sender,'w '+line[6:]):
                    if response.startswith('NOTIFY '):
                        self.max_notify=max(self.max_notify,len(bytes.fromhex(response[7:])))
                        proc.stdin.write(response+'\n')
                proc.stdin.write('.\n');proc.stdin.flush()
            else:out.append(line)

    def usb(self,cmd):return self.tx(self.sender,cmd)
    def device(self,cmd):return self.tx(self.kepler,cmd)
    def advance(self,ms):
        self.usb('wait '+str(ms))
        self.device('wait '+str(ms))
    def check_service(self):self.assertIn('SERVICE 1',self.device('run'))
    def test_actual_dual_board_software(self):
        self.bind()
        self.assertIn('APPROUTE,BLE_KEPLER',self.usb('APP ROUTE'))
        self.assertIn('APP RXSENS 98543 -1 1 1',self.requests)
        self.assertIn('KEPLER STATUS CONNECTED level=0 matrix=1 buzzer=1',self.device('STATUS'))
        self.assertIn('OK APP APPLIED',self.usb('APP PAGE 8'))
        self.assertIn('OK APP APPLIED',self.usb('APP ACTION 8 6'))
        self.advance(210)
        self.assertFalse(any(s.startswith('APP RXACK') for s in self.requests))
        self.check_service()
        self.assertIn('OUT 25 64 64 64 0',self.device('peek'))
        self.assertTrue(any(line.startswith('APPLASTACK,98543,') and line.endswith(',25') for line in self.usb('APP LASTACK')))
        self.assertTrue(any(s.startswith('APP RXACK 98543 ') for s in self.requests))
        self.advance(210);self.check_service()
        src=next(line[7:] for line in self.usb('APP PIXELS') if line.startswith('APPPIX,'))
        self.assertIn('PIX '+src,self.device('pixels'))
        self.assertEqual(len(bytes.fromhex(src)),72)
        self.assertEqual((self.max_notify,self.max_write),(20,20))
        self.assertIn('OK APP APPLIED',self.usb('APP PAGE 12'))
        self.assertIn('OK APP APPLIED',self.usb('APP ACTION 12 2'))
        self.check_service()
        self.assertIn('OUT 25 64 64 64 523',self.device('peek'))
        self.assertTrue(any(s.endswith(' 90') and s.startswith('APP NOTES ') for s in self.requests))
        self.device('wait 445')
        self.assertIn('OUT 25 64 64 64 0',self.device('peek'))
        self.device('wait 35')
        self.assertIn('OUT 25 64 64 64 659',self.device('peek'))
        self.device('wait 2250')
        self.assertIn('OUT 25 64 64 64 0',self.device('peek'))
        self.assertIn('PIX '+'00'*72,self.device('pixels'))
        self.usb('lost')
        self.assertIn('APPROUTE,IDLE',self.usb('APP ROUTE'))

    def test_local_music_event_order_and_gating(self):
        subprocess.run([self.audio_test],check=True)

    def audio(self):
        row=next(line for line in self.device('audio') if line.startswith('AUDIO '))
        return tuple(map(int,row.split()[1:]))

    def test_real_sender_knob_and_board_music_duty(self):
        self.bind()
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICPLAY 0'))
        self.check_service()
        hz,duty,gate,cap,starts=self.audio()
        self.assertEqual((hz,duty,gate,cap),(330,82,1,1))
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICVOL 80'))
        self.advance(137);self.check_service()
        self.assertEqual(self.audio(),(330,327,1,1,starts))
        self.usb('knob 160')
        self.assertTrue(any(line.startswith('APPMUSIC,0,0,82,') for line in self.usb('APP MUSIC')))
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICVOL 0'))
        self.advance(140);self.check_service();self.assertEqual(self.audio()[1:3],(0,0))
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICVOL 100'))
        self.advance(139);self.check_service();self.assertEqual(self.audio()[1:3],(511,1))
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICCLICK'))
        self.advance(139);self.check_service();self.assertEqual(self.audio()[:3],(0,0,0))
        self.assertTrue(any(line.startswith('APPMUSIC,0,1,100,') for line in self.usb('APP MUSIC')))
        self.assertIn('OK APP MUSIC',self.usb('APP MUSICCLICK'))
        self.advance(139);self.check_service();self.assertEqual(self.audio()[1:3],(511,1))
        self.device('close');self.assertEqual(self.audio()[:3],(0,0,0))
        self.assertTrue(any(line.startswith('APPMUSIC,-1,0,100,') for line in self.usb('APP MUSIC')))

    def test_music_pitch_failure_and_independent_lease(self):
        self.bind()
        self.usb('APP MUSICPLAY 1');self.check_service();self.assertGreater(self.audio()[0],0)
        self.device('badpitch');self.device('wait 850')
        self.assertEqual(self.audio()[1:4],(0,0,0))
        self.advance(700);self.check_service()
        self.assertIn('APP RXSENS 98543 -1 1 0',self.requests)
        self.assertEqual(self.audio()[1:4],(0,0,0))

    def test_music_mutes_on_unpolled_board_lease_expiry(self):
        self.bind();self.usb('APP MUSICPLAY 0');self.check_service()
        self.assertEqual(self.audio()[2],1)
        self.device('wait 2250');self.assertEqual(self.audio()[:3],(0,0,0))
        self.usb('lost');self.assertTrue(any(line.startswith('APPMUSIC,-1,0,') for line in self.usb('APP MUSIC')))

    def test_mismatched_pwm_readback_never_acknowledges(self):
        self.bind()
        self.assertIn('OK APP APPLIED',self.usb('APP PAGE 8'))
        self.assertIn('OK APP APPLIED',self.usb('APP ACTION 8 6'))
        self.device('badread')
        self.assertIn('SERVICE 0',self.device('run'))
        self.assertFalse(any(s.startswith('APP RXACK') for s in self.requests))
        self.assertIn('APPLASTACK,0,0,-1',self.usb('APP LASTACK'))

    def test_shift_and_diagnostics(self):
        self.bind(cds=True)
        self.usb('APP PAGE 8');self.usb('APP ACTION 8 6')
        self.advance(210);self.check_service();self.advance(210);self.check_service()
        self.assertIn('KEPLER DIAG level=25 pwm=64,64,64 active_low=0 adc=943 mxshift=0',self.device('DIAG'))
        self.assertIn('KEPLER ADC 943',self.device('ADC'))
        self.device('adc 3200')
        self.assertIn('KEPLER ADC 3200',self.device('ADC'))
        for shift in [-1,-2,2,0]:
            self.assertIn(f'OK KEPLER MXSHIFT {shift}',self.device(f'MXSHIFT {shift}'))
            self.advance(1050);self.check_service()
            src=bytes.fromhex(next(line[7:] for line in self.usb('APP PIXELS') if line.startswith('APPPIX,')))
            dst=bytearray(72)
            for y in range(8):
                for x in range(9):dst[y*9+(x+shift)%9]=src[y*9+x]
            self.assertIn('PIX '+dst.hex().upper(),self.device('pixels'))
        self.assertIn('ERR KEPLER MXSHIFT_RANGE',self.device('MXSHIFT 3'))
        self.assertIn('ERR KEPLER MXSHIFT_RANGE',self.device('MXSHIFT -1 x'))

    def test_active_low_pwm_and_ack(self):
        self.bind(low=True)
        self.assertIn('OUT 0 256 256 256 0',self.device('peek'))
        self.usb('APP PAGE 8');self.usb('APP ACTION 8 6')
        self.advance(210);self.check_service()
        self.assertIn('OUT 25 191 191 191 0',self.device('peek'))
        self.assertTrue(any(s.startswith('APP RXACK 98543 ') for s in self.requests))
        self.assertIn('KEPLER DIAG level=25 pwm=191,191,191 active_low=1 adc=943 mxshift=0',self.device('DIAG'))

    def test_real_optional_adc_and_missing_matrix(self):
        self.bind(cds=True)
        self.assertIn('APP RXSENS 98543 943 1 1',self.requests)
        self.assertTrue(any(line.startswith('APPCTX,') and ',1,1,943,1,1,' in line for line in self.usb('APP STATUS')))
        self.device('matrixoff')
        self.advance(700);self.check_service()
        self.advance(700);self.check_service()
        self.assertIn('APP RXSENS 98543 943 0 1',self.requests)
        self.assertIn('KEPLER STATUS CONNECTED level=0 matrix=0 buzzer=1',self.device('STATUS'))
        self.device('close')
        self.assertIn('APP RXCLOSE 98543',self.requests)
        self.assertIn('APPROUTE,IDLE',self.usb('APP ROUTE'))
        self.assertIn('DIALS 0',self.device('multiple'))

if __name__=='__main__':unittest.main(verbosity=2)
