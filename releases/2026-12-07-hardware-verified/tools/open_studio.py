"""Serve the bundled Bluetooth lab, V2 preview and USB console on a private loopback port."""
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import subprocess
import sys
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
PANELS = {"preview", "accessible", "lab"}


def panel_handler(initial):
    class Handler(SimpleHTTPRequestHandler):
        def __init__(self, *args, **kwargs):
            super().__init__(*args, directory=str(ROOT), **kwargs)

        def send_head(self):
            request_path = unquote(urlsplit(self.path).path)
            if request_path in ("/", "/index.html"):
                self.send_response(HTTPStatus.FOUND)
                self.send_header("Location", f"/{initial}/")
                self.end_headers()
                return None
            path = (ROOT / request_path.lstrip("/")).resolve()
            if not any(path == ROOT / panel or ROOT / panel in path.parents for panel in PANELS):
                self.send_error(HTTPStatus.NOT_FOUND)
                return None
            return super().send_head()

        def list_directory(self, path):
            self.send_error(HTTPStatus.NOT_FOUND)
            return None
    return Handler


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in PANELS:
        raise SystemExit("Choose lab, preview or accessible.")
    panel = sys.argv[1]
    with ThreadingHTTPServer(("127.0.0.1", 0), panel_handler(panel)) as server:
        suffix = ""
        url = f"http://127.0.0.1:{server.server_port}/{panel}/{suffix}"
        print(f"Chrome 또는 Edge에서 열기   {url}", flush=True)
        print("종료는 Ctrl+C입니다. 모터는 화면의 STOP으로 정지합니다.", flush=True)
        if sys.platform == "darwin":
            for app in ("Google Chrome", "Microsoft Edge"):
                result = subprocess.run(["open", "-a", app, url], stderr=subprocess.DEVNULL)
                if result.returncode == 0:
                    break
        elif sys.platform.startswith("win"):
            import webbrowser
            webbrowser.open(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
