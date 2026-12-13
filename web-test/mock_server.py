"""Mock keychain for the upload page (spec AC-7, AC-8, AC-9, assumption A9).

Python 3 standard library only. Never shipped to the device.

    python web-test/mock_server.py [--port 8800] [--host 127.0.0.1] [--delay SECONDS]

Serves web/index.html at "/" (same origin as the upload endpoint, assumption A2), the test
files under "/web-test/", and implements the upload contract the firmware will implement:

    POST /upload            body = exactly G4 bytes, Content-Type: application/octet-stream
    POST /upload?force=1    same, but skips the "too soon" check (A7)

    200 "ok"                after the simulated refresh has finished (held for --delay s)
    400 "bad_size"          wrong body size
    409 "too_soon <s>"      last refresh finished <s> whole seconds ago, less than G8 (A7)
    503 "busy"              another refresh is in progress

Error bodies are plain text: one reason word, then for 409 the whole seconds since the last
refresh finished (proposed spec change; see the build report).

Panel size, the default hold (G7) and the minimum interval (G8) are read from the config table
inside web/index.html, so they are not duplicated here (spec C6).

Test control endpoints (mock only, never part of the device contract):
    POST /__mock/set     JSON, any of:
        {"mode": "device"}                         normal behaviour above (default)
        {"mode": "status", "status": 503}          answer every upload at once with that status
        {"mode": "hold", "hold_s": 20}             hold the response hold_s seconds, then 200
        {"mode": "drop", "drop_after_s": 1}        read the body, wait, then close the socket
                                                   without answering (simulates a G9 restart)
        {"delay_s": 3}                             refresh duration in "device" mode
        {"last_refresh_ago_s": 10}                 pretend the last refresh ended N s ago
    POST /__mock/reset   back to defaults, clear the request log and the last-refresh time
    GET  /__mock/log     JSON list of upload requests received
    GET  /__mock/last-body   raw bytes of the last upload body
"""
import argparse
import hashlib
import json
import mimetypes
import os
import re
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit, parse_qs

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
INDEX = os.path.join(ROOT, "web", "index.html")


def read_config():
    html = open(INDEX, encoding="utf-8").read()
    m = re.search(r'<script type="application/json" id="keychain-config">(.*?)</script>', html, re.S)
    return json.loads(m.group(1))


CFG = read_config()
FRAME_BYTES = CFG["panel"]["width"] * CFG["panel"]["height"] * CFG["panel"]["bitsPerPixel"] // 8
DEFAULTS = {
    "mode": "device",
    "delay_s": float(CFG["timing"]["refreshS"]),    # G7
    "min_interval_s": float(CFG["timing"]["minIntervalS"]),  # G8
    "status": 503,
    "hold_s": 20.0,
    "drop_after_s": 1.0,
}

lock = threading.Lock()
state = {}
log = []
last_body = b""


def reset():
    global last_body
    with lock:
        state.clear()
        state.update(DEFAULTS)
        state["busy"] = False
        state["last_refresh_end"] = None
        log.clear()
        last_body = b""


reset()


class Handler(BaseHTTPRequestHandler):
    server_version = "MockKeychain/1"

    def log_message(self, fmt, *args):
        print("[mock] %s %s" % (self.address_string(), fmt % args), flush=True)

    # ------------------------------------------------------------ helpers
    def reply(self, status, body=b"", ctype="text/plain; charset=utf-8"):
        if isinstance(body, str):
            body = body.encode()
        try:
            self.send_response(status)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError, ConnectionAbortedError):
            print("[mock] client went away before the reply", flush=True)

    def serve_file(self, path):
        if not os.path.isfile(path):
            return self.reply(404, "not_found")
        ctype = mimetypes.guess_type(path)[0] or "application/octet-stream"
        if path.endswith(".js"):
            ctype = "text/javascript"
        with open(path, "rb") as f:
            self.reply(200, f.read(), ctype)

    # ------------------------------------------------------------ GET
    def do_GET(self):
        url = urlsplit(self.path)
        if url.path in ("/", "/index.html"):
            return self.serve_file(INDEX)
        if url.path.startswith("/web-test/"):
            rel = url.path[len("/web-test/"):]
            full = os.path.normpath(os.path.join(HERE, *rel.split("/")))
            if not full.startswith(HERE + os.sep):
                return self.reply(403, "forbidden")
            return self.serve_file(full)
        if url.path == "/__mock/log":
            with lock:
                return self.reply(200, json.dumps(log), "application/json")
        if url.path == "/__mock/last-body":
            with lock:
                return self.reply(200, last_body, "application/octet-stream")
        if url.path == "/__mock/state":
            with lock:
                return self.reply(200, json.dumps({k: v for k, v in state.items()}), "application/json")
        return self.reply(404, "not_found")

    # ------------------------------------------------------------ POST
    def do_POST(self):
        url = urlsplit(self.path)
        length = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(length) if length else b""
        if url.path == "/__mock/set":
            changes = json.loads(body or b"{}")
            with lock:
                for k, v in changes.items():
                    if k == "last_refresh_ago_s":
                        state["last_refresh_end"] = time.monotonic() - float(v)
                    elif k in DEFAULTS:
                        state[k] = v
                return self.reply(200, json.dumps(state), "application/json")
        if url.path == "/__mock/reset":
            reset()
            return self.reply(200, "reset")
        if url.path == "/upload":
            return self.upload(url, body)
        return self.reply(404, "not_found")

    def upload(self, url, body):
        global last_body
        force = parse_qs(url.query).get("force", ["0"])[0] == "1"
        with lock:
            entry = {
                "t": time.time(),
                "path": url.path,
                "query": url.query,
                "force": force,
                "content_type": self.headers.get("Content-Type"),
                "length": len(body),
                "sha256": hashlib.sha256(body).hexdigest(),
                "mode": state["mode"],
            }
            log.append(entry)
            last_body = body
            mode = state["mode"]

        if mode == "status":
            code = int(state["status"])
            reason = {400: "bad_size", 409: "too_soon 5", 503: "busy"}.get(code, "error")
            entry["answer"] = code
            return self.reply(code, reason)
        if mode == "hold":
            time.sleep(float(state["hold_s"]))
            entry["answer"] = 200
            return self.reply(200, "ok")
        if mode == "drop":
            time.sleep(float(state["drop_after_s"]))
            entry["answer"] = "dropped"
            try:
                self.connection.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            self.close_connection = True
            return

        # mode == "device": the contract in spec A6/A7.
        if len(body) != FRAME_BYTES:
            entry["answer"] = 400
            return self.reply(400, "bad_size")
        with lock:
            if state["busy"]:
                entry["answer"] = 503
                return self.reply(503, "busy")
            end = state["last_refresh_end"]
            if end is not None and not force:
                ago = time.monotonic() - end
                if ago < float(state["min_interval_s"]):
                    entry["answer"] = 409
                    return self.reply(409, "too_soon %d" % int(ago))
            state["busy"] = True
            delay = float(state["delay_s"])
        try:
            time.sleep(delay)  # the "panel refresh"
        finally:
            with lock:
                state["busy"] = False
                state["last_refresh_end"] = time.monotonic()
        entry["answer"] = 200
        self.reply(200, "ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--host", default="127.0.0.1", help="use 0.0.0.0 to test from a phone on the same network")
    ap.add_argument("--port", type=int, default=8800)
    ap.add_argument("--delay", type=float, default=None, help="refresh hold in seconds (default: G7 from the config)")
    args = ap.parse_args()
    if args.delay is not None:
        DEFAULTS["delay_s"] = args.delay
        reset()
    srv = ThreadingHTTPServer((args.host, args.port), Handler)
    srv.daemon_threads = True
    print("[mock] keychain mock on http://%s:%d/  frame=%d bytes  hold=%.1fs  min-interval=%.0fs"
          % (args.host, args.port, FRAME_BYTES, DEFAULTS["delay_s"], DEFAULTS["min_interval_s"]), flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
