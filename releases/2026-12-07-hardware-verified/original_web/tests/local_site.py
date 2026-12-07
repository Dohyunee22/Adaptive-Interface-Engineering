from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Thread
import atexit

class QuietHandler(SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass

def serve():
    site = Path(__file__).resolve().parents[1] / 'site'
    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(QuietHandler, directory=str(site)))
    Thread(target=server.serve_forever, daemon=True).start()
    atexit.register(server.server_close)
    return f'http://127.0.0.1:{server.server_port}/'
