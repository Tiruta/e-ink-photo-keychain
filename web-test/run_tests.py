"""Run the automated tests (and the AC-13 timings) in headless Chrome. Standard library only.

    python web-test/run_tests.py            # all automated ACs; exit code 1 if any fail
    python web-test/run_tests.py --bench    # AC-13 timings with 6x CPU throttling
    python web-test/run_tests.py --chrome "C:/path/to/chrome.exe"

It starts web-test/mock_server.py on a free port, starts Chrome with a throw-away profile,
drives it over the Chrome DevTools Protocol (a tiny WebSocket client is included below), and
writes reports to out/:
    out/test-report.json        every test with pass/fail and evidence
    out/network-log.txt         every URL the browser requested during the run (AC-9)
    out/<photo>.bin / .png      the frame and preview for each reference photo (US-7, AC-11)
    out/ac13-timings.json       --bench only
"""
import argparse
import base64
import json
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, "out")

CHROME_CANDIDATES = [
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
    os.path.expandvars(r"%LOCALAPPDATA%\Google\Chrome\Application\chrome.exe"),
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/chromium-browser",
]


def free_port():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


def wait_http(url, timeout=20):
    end = time.time() + timeout
    while time.time() < end:
        try:
            return urllib.request.urlopen(url, timeout=2).read()
        except OSError:
            time.sleep(0.2)
    raise RuntimeError("no answer from " + url)


# ------------------------------------------------------------------ minimal WebSocket client
class WebSocket:
    def __init__(self, url):
        assert url.startswith("ws://")
        hostport, path = url[5:].split("/", 1)
        host, port = hostport.split(":")
        self.sock = socket.create_connection((host, int(port)), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        req = ("GET /%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
               "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n" % (path, hostport, key))
        self.sock.sendall(req.encode())
        head = b""
        while b"\r\n\r\n" not in head:
            chunk = self.sock.recv(1)
            if not chunk:
                raise RuntimeError("websocket handshake failed")
            head += chunk
        if b" 101 " not in head.split(b"\r\n")[0]:
            raise RuntimeError("websocket handshake refused: %r" % head[:80])

    def _recv_exact(self, n):
        buf = b""
        while len(buf) < n:
            chunk = self.sock.recv(n - len(buf))
            if not chunk:
                raise RuntimeError("websocket closed")
            buf += chunk
        return buf

    def send(self, text):
        data = text.encode()
        header = bytearray([0x81])
        n = len(data)
        if n < 126:
            header.append(0x80 | n)
        elif n < 65536:
            header.append(0x80 | 126)
            header += struct.pack(">H", n)
        else:
            header.append(0x80 | 127)
            header += struct.pack(">Q", n)
        mask = os.urandom(4)
        header += mask
        self.sock.sendall(bytes(header) + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def recv(self):
        message = b""
        while True:
            b0, b1 = self._recv_exact(2)
            opcode, n = b0 & 0x0F, b1 & 0x7F
            if n == 126:
                n = struct.unpack(">H", self._recv_exact(2))[0]
            elif n == 127:
                n = struct.unpack(">Q", self._recv_exact(8))[0]
            payload = self._recv_exact(n)
            if opcode == 0x9:  # ping
                continue
            if opcode == 0x8:
                raise RuntimeError("websocket closed by browser")
            message += payload
            if b0 & 0x80:
                return message.decode("utf-8", "replace")


class CDP:
    def __init__(self, ws_url):
        self.ws = WebSocket(ws_url)
        self.next_id = 0
        self.events = []

    def call(self, method, **params):
        self.next_id += 1
        my_id = self.next_id
        self.ws.send(json.dumps({"id": my_id, "method": method, "params": params}))
        while True:
            msg = json.loads(self.ws.recv())
            if msg.get("id") == my_id:
                if "error" in msg:
                    raise RuntimeError("%s: %s" % (method, msg["error"]))
                return msg.get("result", {})
            if "method" in msg:
                self.events.append(msg)

    def evaluate(self, expr):
        r = self.call("Runtime.evaluate", expression=expr, returnByValue=True, awaitPromise=True)
        if "exceptionDetails" in r:
            raise RuntimeError(json.dumps(r["exceptionDetails"])[:500])
        return r["result"].get("value")


# ------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bench", action="store_true", help="AC-13 timings with 6x CPU throttling")
    ap.add_argument("--chrome", help="path to chrome.exe")
    ap.add_argument("--throttle", type=float, default=6.0)
    ap.add_argument("--show", action="store_true", help="show the browser window instead of headless")
    args = ap.parse_args()

    chrome = args.chrome or next((c for c in CHROME_CANDIDATES if os.path.isfile(c)), None)
    if not chrome:
        sys.exit("Chrome not found; pass --chrome PATH")
    os.makedirs(OUT, exist_ok=True)

    port, dbg = free_port(), free_port()
    origin = "http://127.0.0.1:%d" % port
    mock = subprocess.Popen([sys.executable, os.path.join(HERE, "mock_server.py"), "--port", str(port)],
                            stdout=open(os.path.join(OUT, "mock-server.log"), "w"), stderr=subprocess.STDOUT)
    profile = tempfile.mkdtemp(prefix="keychain-chrome-")
    flags = ["--remote-debugging-port=%d" % dbg, "--user-data-dir=" + profile, "--no-first-run",
             "--no-default-browser-check", "--disable-extensions", "--disable-background-networking",
             "--disable-component-update", "--disable-sync", "--window-size=1200,1300"]
    if not args.show:
        flags.append("--headless=new")
    browser = subprocess.Popen([chrome] + flags + ["about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        wait_http(origin + "/web-test/test.html")
        targets = json.loads(wait_http("http://127.0.0.1:%d/json/list" % dbg))
        page = next(t for t in targets if t.get("type") == "page")
        cdp = CDP(page["webSocketDebuggerUrl"])
        cdp.call("Network.enable")
        cdp.call("Page.enable")
        version = json.loads(wait_http("http://127.0.0.1:%d/json/version" % dbg))
        print("Browser:", version.get("Browser"), "| mock:", origin)

        if args.bench:
            cdp.call("Emulation.setCPUThrottlingRate", rate=args.throttle)
            cdp.call("Page.navigate", url=origin + "/web-test/test.html?bench=1")
            result = None
            end = time.time() + 600
            while time.time() < end and result is None:
                time.sleep(1)
                result = cdp.evaluate("window.__bench")
            if result is None:
                sys.exit("bench did not finish")
            result["cpuThrottlingRate"] = args.throttle
            result["browser"] = version.get("Browser")
            json.dump(result, open(os.path.join(OUT, "ac13-timings.json"), "w"), indent=1)
            print(json.dumps(result, indent=1))
            code = 0
        else:
            cdp.call("Page.navigate", url=origin + "/web-test/test.html?autorun=1")
            end = time.time() + 600
            done = False
            while time.time() < end and not done:
                time.sleep(1)
                done = cdp.evaluate("window.__done === true")
            results = cdp.evaluate("window.__results")
            artifacts = cdp.evaluate("window.__artifacts") or {}
            for name, files in artifacts.items():
                open(os.path.join(OUT, name + ".bin"), "wb").write(base64.b64decode(files["bin"]))
                open(os.path.join(OUT, name + ".png"), "wb").write(base64.b64decode(files["png"]))
            json.dump({"browser": version.get("Browser"), "results": results}, open(os.path.join(OUT, "test-report.json"), "w"), indent=1)
            failed = 0
            for r in results or []:
                mark = "PASS" if r["pass"] else "FAIL"
                failed += not r["pass"]
                print("%-5s %-6s %s" % (mark, r["ac"], r["name"]))
                for line in r["evidence"].splitlines():
                    print("             " + line)
            if not done:
                print("TIMED OUT before all tests finished")
                failed += 1
            print("\n%d passed, %d failed" % (len(results or []) - failed, failed))
            code = 1 if failed else 0

        urls = [e["params"]["request"]["url"] for e in cdp.events if e.get("method") == "Network.requestWillBeSent"]
        with open(os.path.join(OUT, "network-log.txt" if not args.bench else "network-log-bench.txt"), "w") as f:
            f.write("\n".join(urls) + "\n")
        foreign = sorted({u for u in urls if not u.startswith(origin + "/") and not u.startswith("data:")
                          and not u.startswith("blob:") and not u.startswith("about:")})
        print("\nNetwork log: %d requests; to hosts other than %s: %s" % (len(urls), origin, foreign or "none"))
        return code
    finally:
        browser.terminate()
        mock.terminate()
        try:
            browser.wait(10)
        except subprocess.TimeoutExpired:
            browser.kill()
        shutil.rmtree(profile, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
