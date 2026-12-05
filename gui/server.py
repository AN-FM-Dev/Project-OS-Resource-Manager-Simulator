#!/usr/bin/env python3
# EXTRA: Local GUI bridge; outside the Phase 1 and Phase 2 C core.
import json
import subprocess
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
GUI_ROOT = Path(__file__).resolve().parent
OS_MANAGER = ROOT / "bin" / "os_manager"
PORT = 8765
results = {}
results_lock = threading.Lock()


def json_bytes(value):
    return json.dumps(value).encode("utf-8")


# for GUI
def run_process(process_id):
    completed = subprocess.run(
        [str(OS_MANAGER), "--gui-process", str(process_id)],
        cwd=ROOT,
        capture_output=True,
        text=True,
        timeout=15,
        check=False,
    )

    for line in completed.stdout.splitlines():
        if line.startswith("GUI_RESULT "):
            return json.loads(line[len("GUI_RESULT "):])

    raise RuntimeError(completed.stderr.strip() or "The C core did not return a GUI result.")


# for GUI
class GuiHandler(BaseHTTPRequestHandler):
    def send_json(self, status, value):
        body = json_bytes(value)
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def send_file(self, filename, content_type):
        body = (GUI_ROOT / filename).read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/":
            return self.send_file("index.html", "text/html; charset=utf-8")
        if self.path == "/style.css":
            return self.send_file("style.css", "text/css; charset=utf-8")
        if self.path == "/app.js":
            return self.send_file("app.js", "application/javascript; charset=utf-8")
        if self.path == "/api/state":
            with results_lock:
                current = list(results.values())
            return self.send_json(200, {"results": current})
        return self.send_json(404, {"error": "Not found"})

    def do_POST(self):
        if self.path != "/api/process/start":
            return self.send_json(404, {"error": "Not found"})

        try:
            length = int(self.headers.get("Content-Length", "0"))
            payload = json.loads(self.rfile.read(length))
            process_id = int(payload["id"])
            if process_id < 1 or process_id > 100:
                raise ValueError("Process id must be between 1 and 100")

            result = run_process(process_id)
            with results_lock:
                results[process_id] = result
            self.send_json(200, result)
        except Exception as error:
            self.send_json(500, {"error": str(error)})

    def log_message(self, _format, *_args):
        return


if __name__ == "__main__":
    server = ThreadingHTTPServer(("127.0.0.1", PORT), GuiHandler)
    print(f"OS Resource Manager GUI: http://127.0.0.1:{PORT}")
    threading.Timer(0.4, lambda: webbrowser.open(f"http://127.0.0.1:{PORT}")).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
