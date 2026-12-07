"""Loopback-only transport for the existing, unmodified dial wire protocol."""
from collections import deque
import contextlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import mimetypes
from pathlib import Path
import re
import secrets
import threading
import time
from urllib.parse import urlsplit



COMMAND = re.compile(
    r'(?:STOP|START|CENTER|TIMING|MODE (?:[1-9]|1[0-6])|GAIN (?:\d{1,2}|100)|VOLT (?:0\.\d{1,2}|1(?:\.\d{1,2})?)|'
    r'APP (?:STATUS|RXSTATUS|ON|OFF|PREV|NEXT|SELECT|BACK|(?:RAW|REVERSE) [01]|PAGE \d{1,2}|'
    r'ACTION \d{1,2} \d{1,2}|TIME [0-4] \d{1,2}|LAB [01245] \d{1,4}|NOTES \d{1,10} \d{1,3}))'
)


class RequestError(Exception):
    def __init__(self, code, text):
        super().__init__(text)
        self.code = code


class Console:
    def __init__(self, directory, emergency, port=0):
        self.root = Path(directory)
        self.token = secrets.token_urlsafe(32)
        self.emergency = emergency
        self.lock = threading.Condition()
        self.owner = None
        self.lease = 0.
        self.lines = deque(maxlen=1024)
        self.sequence = 0
        self.queue = deque()
        self.raw_cleanup = False
        self.raw = False
        self.server = ThreadingHTTPServer(('127.0.0.1', port), self.handler())
        self.server.daemon_threads = True
        self.origin = f'http://127.0.0.1:{self.server.server_port}'
        self.url = self.origin+'/accessible/index.html#bridge='+self.token
        self.worker = threading.Thread(target=self.server.serve_forever, daemon=True)

    def __enter__(self):
        self.worker.start()
        return self

    def __exit__(self, *unused):
        self.server.shutdown()
        self.server.server_close()
        self.worker.join(2)

    def push(self, line):
        with self.lock:
            if self.owner and 0 < len(line) <= 512:
                self.sequence += 1
                self.lines.append((self.sequence, line))
                self.lock.notify_all()

    def release(self):
        self.owner = None
        self.raw_cleanup = True
        self.raw = False
        self.queue.clear()
        self.lines.clear()
        self.lock.notify_all()

    def expire(self):
        if self.owner and time.monotonic()-self.lease > 6.0:
            self.release()

    def take(self):
        with self.lock:
            self.expire()
            if self.raw_cleanup:
                self.raw_cleanup = False
                return 'APP RAW 0'
            if self.queue:
                return self.queue.popleft()
        return None

    def dispatch(self, sender):


        with self.lock:
            cmd = self.take()
            if not cmd:
                return False
            sender.transmit(cmd)
        sender.receive(cmd,command_match(cmd),accept_error=True)
        return True

    def api(self, action, obj):
        with self.lock:
            self.expire()
            if action == 'open':
                if self.owner:
                    raise RequestError(409, '다른 탭에서 이 다이얼을 사용 중입니다.')
                self.owner = secrets.token_urlsafe(24)
                self.lease = time.monotonic()
                return dict(client=self.owner, cursor=self.sequence)
            client = obj.get('client')
            if not self.owner or not isinstance(client,str) or not client.isascii() or not secrets.compare_digest(client,self.owner):
                raise RequestError(409, '콘솔 연결이 끝났습니다. 다시 연결하세요.')
            self.lease = time.monotonic()
            if action == 'close':
                self.release()
            elif action == 'send':
                cmd = obj.get('command')
                if not isinstance(cmd,str) or not COMMAND.fullmatch(cmd):
                    raise RequestError(400, '지원하지 않는 콘솔 명령입니다.')
                if cmd == 'STOP':
                    self.queue.clear()


                    self.emergency()
                elif cmd in ('APP STATUS','APP RXSTATUS') and cmd in self.queue:
                    pass
                elif len(self.queue) >= 24:
                    raise RequestError(429, '명령 대기열이 가득 찼습니다.')
                else:
                    self.queue.append(cmd)
                    if cmd.startswith('APP RAW '):
                        self.raw = cmd.endswith('1')
            elif action == 'events':
                cursor = obj.get('cursor')
                if type(cursor) is not int or cursor < 0 or cursor > self.sequence:
                    raise RequestError(400, '기록 순번이 유효하지 않습니다.')
                if self.sequence == cursor:
                    self.lock.wait(.30)
                if self.owner != obj.get('client'):
                    raise RequestError(409, '연결이 끝났습니다.')
                if self.lines and cursor < self.lines[0][0]-1:
                    raise RequestError(409, '수신 기록을 초과했습니다. 다시 연결하세요.')
                lines = [(i,line) for i,line in self.lines if i>cursor][:128]
                return dict(cursor=lines[-1][0] if lines else cursor, lines=[line for _,line in lines])
            else:
                raise RequestError(404, 'Unknown API')
        return {}

    def handler(self):
        console = self
        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *unused):
                pass

            def output(self, code, body, mime='application/json'):
                self.send_response(code)
                self.send_header('Content-Type', mime)
                self.send_header('Content-Length', str(len(body)))
                self.send_header('Cache-Control','no-store')
                self.send_header('X-Content-Type-Options','nosniff')
                self.send_header('Referrer-Policy','no-referrer')
                self.send_header('Content-Security-Policy', "frame-ancestors 'none'; connect-src 'self'; object-src 'none'; base-uri 'none'")
                self.end_headers()
                with contextlib.suppress(BrokenPipeError, ConnectionResetError):
                    self.wfile.write(body)

            def verify_host(self):
                if self.headers.get('Host') != console.origin.split('://')[1]:
                    raise RequestError(403, 'Invalid local host')

            def do_GET(self):
                try:
                    self.verify_host()
                    path = urlsplit(self.path).path
                    if path=='/':
                        path='/accessible/index.html'
                    if not re.fullmatch(r'/(?:accessible|preview)/[\w.-]+\.(?:html|js|css|png|woff2?)', path):
                        raise RequestError(404,'Unknown file')
                    target = console.root/path.lstrip('/')
                    if not target.is_file():
                        raise RequestError(404,'Unknown file')
                    self.output(200,target.read_bytes(),mimetypes.guess_type(str(target))[0] or 'application/octet-stream')
                except RequestError as e:
                    self.output(e.code, str(e).encode(), 'text/plain; charset=UTF-8')

            def do_POST(self):
                try:
                    self.verify_host()
                    auth=self.headers.get('Authorization','')
                    if self.headers.get('Origin')!=console.origin or not auth.isascii() or not secrets.compare_digest(
                            auth, 'Bearer '+console.token):
                        raise RequestError(403, 'Invalid console session')
                    if self.headers.get('Content-Type','').split(';')[0]!='application/json':
                        raise RequestError(415, 'Expected JSON')
                    size = int(self.headers.get('Content-Length',0))
                    if not 0 < size <= 512:
                        raise RequestError(413,'Request size exceeds limit')
                    self.connection.settimeout(2)
                    obj=json.loads(self.rfile.read(size))
                    if not isinstance(obj,dict) or not self.path.startswith('/api/'):
                        raise RequestError(400,'Invalid API request')
                    self.output(200,json.dumps(console.api(self.path[5:],obj)).encode())
                except RequestError as e:
                    self.output(e.code,json.dumps({'error':str(e)},ensure_ascii=False).encode())
                except (ValueError, UnicodeError, OSError):
                    self.output(400,b'{"error":"Request failed"}')
        return Handler


def command_match(command):
    if command == 'APP STATUS':
        game = False
        def snapshot(line):
            nonlocal game
            if line.startswith('APPSTATE,'):
                cols = line.split(',')
                game = len(cols)>3 and cols[3]=='15'
            if line.startswith('APPGAME,' if game else 'APPCTX,'):
                return True
            return None
        return snapshot
    if command == 'APP RXSTATUS':
        prefix='APPRX,'
    elif command.startswith('APP NOTES '):
        prefix='APPNOTES,'
    elif command.startswith('APP '):
        prefix='OK APP'
    elif command == 'TIMING':
        prefix='TIMING '
    else:
        prefix='OK '+command.split()[0]
    return lambda line: True if line.startswith(prefix) else None
