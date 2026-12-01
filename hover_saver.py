from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


def find_base_dir():
    for letter in "GHIJKLMNOPQRSTUVWXYZDEF":
        mydrive = Path(f"{letter}:/My Drive")
        if mydrive.exists():
            return mydrive / "HoverBot_Photos"
    return Path.home() / "Documents" / "HoverBot_Photos"


BASE_DIR = find_base_dir()
BASE_DIR.mkdir(parents=True, exist_ok=True)
print(f"Saving detection photos to: {BASE_DIR}")


class Handler(BaseHTTPRequestHandler):
    def _cors(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type, X-Filename")

    def do_OPTIONS(self):
        self.send_response(204)
        self._cors()
        self.end_headers()

    def do_GET(self):
        if self.path == "/health":
            self.send_response(200)
            self._cors()
            self.end_headers()
            self.wfile.write(b"ok")
        else:
            self.send_response(404)
            self.end_headers()

    def do_POST(self):
        if self.path != "/save":
            self.send_response(404)
            self.end_headers()
            return

        length = int(self.headers.get("Content-Length", 0))
        data = self.rfile.read(length)

        now = datetime.now()
        target_dir = BASE_DIR / now.strftime("%Y-%m-%d")
        target_dir.mkdir(parents=True, exist_ok=True)

        raw_name = Path(self.headers.get("X-Filename", "capture.jpg")).name
        suffix = raw_name.split("_", 1)[1] if "_" in raw_name else raw_name
        name = f"{now.strftime('%H-%M-%S')}_{suffix}"

        (target_dir / name).write_bytes(data)
        print(f"Saved: {target_dir / name} ({len(data)} bytes)")

        self.send_response(200)
        self._cors()
        self.end_headers()
        self.wfile.write(b"saved")

    def log_message(self, *args):
        pass


ThreadingHTTPServer(("127.0.0.1", 5050), Handler).serve_forever()
