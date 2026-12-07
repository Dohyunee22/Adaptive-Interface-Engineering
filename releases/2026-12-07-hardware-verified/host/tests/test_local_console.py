"""With Chromium installed, exercise the real panel, HTTP adapter, sketch, USB bridge and an independent receiver fixture."""
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import urllib.error
import urllib.request

from test_bridge import ROOT, Diagnostic, ExactDiagnostic, Sender
from exact_output import ExactOutput
from local_console import Console
from serial_bridge import Bridge, Endpoint, service, ProtocolError, StaleNotes, read_chunk, State


class NativeSerial:
    """Pipe-backed UART under the real Endpoint receive/framing loop."""
    port = 'native-sketch'
    def __init__(self, proc):
        self.proc = proc
        self.buf = bytearray()
        self.history = []
        self.lock = threading.Lock()

    @property
    def in_waiting(self):
        with self.lock: return len(self.buf)

    def write(self, data):
        with self.lock:
            cmd = data.decode().strip()
            self.history.append(cmd)
            self.buf.extend(('\n'.join(self.proc.lines(cmd))+'\n').encode())
        return len(data)

    def read(self, n):
        with self.lock:
            data = bytes(self.buf[:n])
            del self.buf[:n]
        if not data: time.sleep(.001)
        return data


def exercise_cdp(base, console, rx, sender):
    """Run through the real tab when Chromium is supplied via a local DevTools endpoint."""
    from websockets.sync.client import connect
    tabs = json.load(urllib.request.urlopen(base.rstrip('/')+'/json/list',timeout=2))
    tab = next(x for x in tabs if x.get('type')=='page')
    with connect(tab['webSocketDebuggerUrl'],proxy=None) as ws:
        seq=0
        def command(method, params):
            nonlocal seq
            seq+=1
            ws.send(json.dumps(dict(method=method,params=params,id=seq)))
            while True:
                msg=json.loads(ws.recv(timeout=4))
                if msg.get('id')==seq:
                    if 'error' in msg: raise AssertionError(msg)
                    return msg.get('result',{})
        def js(expr):
            res=command('Runtime.evaluate',dict(expression=expr,returnByValue=True,userGesture=True))
            if 'exceptionDetails' in res: raise AssertionError(res['exceptionDetails'])
            return res['result'].get('value')
        def wait(expr,sec=5):
            until=time.monotonic()+sec
            while time.monotonic()<until:
                if js(expr):return
                time.sleep(.05)
            raise AssertionError((expr,js("document.body.innerText.slice(0,1800)"),
                                  sender.io.history[-15:]))
        command('Page.navigate',{'url':console.url})
        wait("!!document.querySelector('#connect') && !!window.DialBridgeSerial")
        js("window.$id=(s)=>document.getElementById(s);$id('connect').click()")
        wait("$id('actual').textContent==='36%' && $id('ack').textContent.includes('USB 실물') && !$id('liveLcd').hidden")
        assert 'START' not in sender.io.history
        js("$id('pages').value='8';$id('go').click()")
        wait("$id('options').options.length===15 && !$id('apply').disabled")
        js("$id('options').value='6';$id('apply').click()")
        wait("$id('actual').textContent==='25%'")
        assert rx.level==25
        js("$id('record').click()")
        wait("Number($id('samples').textContent)>2")
        js("$id('recordStop').click();$id('sound').click()")
        wait("!$id('go').disabled")
        js("$id('pages').value='12';$id('go').click()")
        wait("$id('options').options.length===6 && !$id('apply').disabled")
        js("$id('options').value='4';$id('apply').click()")
        wait("$id('audioStatus').textContent.includes('16')")
        assert any(cmd.startswith('APP NOTES ') for cmd in sender.io.history)
        js("$id('stop').click()")
        wait("$id('motorResult').textContent.includes('STOP')")
        js("$id('disconnect').click()")
        wait("!$id('connect').disabled")
        assert 'START' not in sender.io.history


class LocalConsoleTest(unittest.TestCase):
    def test_session_arbitration_bounded_commands_and_stop_priority(self):
        sent = []
        with Console(ROOT, lambda: sent.append('STOP')) as console:
            def post(action,data,origin=None,token=None):
                req=urllib.request.Request(console.origin+'/api/'+action,
                    data=json.dumps(data).encode(),headers={'Content-Type':'application/json',
                    'Authorization':'Bearer '+(console.token if token is None else token),
                    'Origin':console.origin if origin is None else origin})
                return json.load(urllib.request.urlopen(req,timeout=2))
            with self.assertRaises(urllib.error.HTTPError) as denied:
                post('open',{},origin='http://unrelated.invalid')
            self.assertEqual(denied.exception.code,403)
            with self.assertRaises(urllib.error.HTTPError) as denied:
                post('open',{},token='unrelated')
            self.assertEqual(denied.exception.code,403)
            owner=post('open',{})
            with self.assertRaises(urllib.error.HTTPError) as duplicate: post('open',{})
            self.assertEqual(duplicate.exception.code,409)
            with self.assertRaises(urllib.error.HTTPError):
                post('send',{**owner,'command':'APP RXACK 1 1 75'})
            post('send',{**owner,'command':'START'})
            post('send',{**owner,'command':'STOP'})
            self.assertEqual(sent,['STOP'])
            self.assertIsNone(console.take())
            post('close',owner)
            self.assertNotEqual(post('open',{})['client'],owner['client'])

    def test_chromium_dual_usb_console(self):
        try:
            from playwright.sync_api import sync_playwright, expect
        except ImportError:
            self.skipTest('Optional Python playwright package unavailable')
        browser_bin=os.getenv('CHROMIUM') or shutil.which('google-chrome')
        with tempfile.TemporaryDirectory() as temp:
            fw = ROOT/'firmware'/'HapticKnobAutoTune'
            exe=Path(temp)/'sender'
            subprocess.run([os.getenv('CXX','c++'),'-std=c++17','-O1','-I'+str(ROOT/'tests'/'stubs'),'-I'+str(fw),
                            str(Path(__file__).with_name('sender_console.cpp')), str(fw/'AccessibleApp.cpp'),
                            '-o',str(exe)],check=True)
            native=Sender(exe)
            self.addCleanup(native.close)
            ep=Endpoint.__new__(Endpoint)
            ep.io, ep.left, ep.write_lock, ep.observe=NativeSerial(native),bytearray(),threading.Lock(),None
            rx = ExactDiagnostic() if os.getenv('DIAL_CONSOLE_EXACT')=='1' else Diagnostic()
            exact = ExactOutput(ep,rx,ProtocolError,StaleNotes,read_chunk,State.parse) if isinstance(rx,ExactDiagnostic) else None
            bridge=Bridge(ep,rx,emit=lambda _:None,exact=exact)
            bridge.start(123)
            with Console(ROOT,lambda:ep.transmit('STOP')) as console:
                ep.observe=console.push
                stopped=threading.Event()
                errors=[]
                def worker():
                    try:
                        while not stopped.is_set():
                            service(bridge,console)
                            stopped.wait(.023)
                    except Exception as e: errors.append(repr(e))
                thread=threading.Thread(target=worker)
                thread.start()
                try:
                    if os.getenv('DIAL_CDP'):
                        exercise_cdp(os.environ['DIAL_CDP'],console,rx,ep)
                    else:
                        with sync_playwright() as pw:
                            if not browser_bin and not Path(pw.chromium.executable_path).is_file():
                                self.skipTest('Chromium unavailable')
                            browser=pw.chromium.launch(executable_path=browser_bin, args=['--no-sandbox'])
                            page=browser.new_page()
                            page.goto(console.url)
                            page.locator('#connect').click()
                            expect(page.locator('#actual')).to_have_text('36%')
                            expect(page.locator('#ack')).to_contain_text('USB 실물')
                            expect(page.locator('#liveLcd')).to_be_visible()
                            self.assertNotIn('START',ep.io.history)
                            page.locator('#pages').select_option('8')
                            page.locator('#go').click()
                            page.locator('#options').select_option('6')
                            page.locator('#apply').click()
                            expect(page.locator('#actual')).to_have_text('25%')
                            self.assertEqual(rx.level,25)
                            page.locator('#record').click()
                            page.wait_for_function("Number(document.querySelector('#samples').textContent)>2")
                            page.locator('#recordStop').click()
                            page.locator('#sound').click()
                            page.locator('#pages').select_option('12')
                            page.locator('#go').click()
                            page.locator('#options').select_option('4')
                            page.locator('#apply').click()
                            page.wait_for_function("document.querySelector('#audioStatus').textContent.includes('16')")
                            self.assertTrue(any(command.startswith('APP NOTES ') for command in ep.io.history))
                            page.locator('#stop').click()
                            expect(page.locator('#motorResult')).to_contain_text('STOP')
                            page.locator('#disconnect').click()
                            expect(page.locator('#connect')).to_be_enabled()
                            self.assertNotIn('START',ep.io.history)
                            browser.close()
                finally:
                    stopped.set()
                    thread.join(2)
                    bridge.end()
                self.assertEqual(errors,[])


if __name__=='__main__':
    unittest.main(verbosity=2)
