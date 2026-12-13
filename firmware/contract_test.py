"""Contract test for the keychain upload interface (firmware spec US-9, AC-2, AC-8).

Python 3 standard library only. It checks the contract in firmware/CONTRACT.md against any base URL:
the mock (web-test/mock_server.py) or a real keychain. It uses no /__mock endpoints, so both are
tested the same way.

    python firmware/contract_test.py http://127.0.0.1:8800 --min-hold 2      # mock started with --delay 3
    python firmware/contract_test.py http://192.168.4.1                       # real keychain, real timing
    python firmware/contract_test.py http://192.168.4.1 --frame out/dark.bin  # send another frame (AC-12)

Cases, in order:
  page      GET / returns the page, byte-identical to web/index.html (after gzip decoding)
  bad_size  short and empty bodies -> 400 "bad_size", answered at once
  upload    full frame -> 200 "ok", only after the refresh hold (>= --min-hold s)
  too_soon  same frame again, not forced -> 409 "too_soon <s>", <s> = seconds since the 200
  force     same frame with ?force=1 -> 200 "ok" after the hold
  busy      while a forced upload is held: forced upload -> 503 "busy", unforced -> 503 "busy",
            bad size -> 400 "bad_size"; then the held upload ends with 200 "ok"

If the first upload gets 409 (the device refreshed within G3 in this power session, for example
from an earlier run), the test says so, resends with force=1 and goes on.

Total time is about 3 holds: about 85 s on a real keychain, about 170 s with CLEAR_BEFORE_IMAGE=WHITE.
Exit code 0 if every case passes, 1 otherwise.
"""
import argparse
import gzip
import http.client
import json
import os
import re
import sys
import threading
import time
from urllib.parse import urlsplit

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
INDEX = os.path.join(ROOT, "web", "index.html")


def read_config():
    html = open(INDEX, encoding="utf-8").read()
    m = re.search(r'<script type="application/json" id="keychain-config">(.*?)</script>', html, re.S)
    return json.loads(m.group(1))


CFG = read_config()
FRAME_BYTES = CFG["panel"]["width"] * CFG["panel"]["height"] * CFG["panel"]["bitsPerPixel"] // 8
REFRESH_S = float(CFG["timing"]["refreshS"])
MIN_INTERVAL_S = float(CFG["timing"]["minIntervalS"])
WATCHDOG_S = float(CFG["timing"]["watchdogS"])
UPLOAD_PATH = CFG["upload"]["path"]
FORCE_PATH = UPLOAD_PATH + "?" + CFG["upload"]["forceQuery"]
QUICK_S = 3.0  # an error answer (400/409/503) must come back within this time


class Target:
    def __init__(self, base):
        u = urlsplit(base)
        if u.scheme != "http":
            raise SystemExit("base URL must start with http://")
        self.host = u.hostname
        self.port = u.port or 80

    def request(self, method, path, body=None, headers=None, timeout=WATCHDOG_S + 60):
        """Returns (status, headers dict lower-case, body bytes, seconds)."""
        t0 = time.monotonic()
        conn = http.client.HTTPConnection(self.host, self.port, timeout=timeout)
        try:
            conn.request(method, path, body=body, headers=headers or {})
            r = conn.getresponse()
            data = r.read()
            hdrs = {k.lower(): v for k, v in r.getheaders()}
            return r.status, hdrs, data, time.monotonic() - t0
        finally:
            conn.close()

    def upload(self, body, force=False):
        return self.request("POST", FORCE_PATH if force else UPLOAD_PATH, body=body,
                            headers={"Content-Type": "application/octet-stream"})


results = []


def check(case, ok, evidence):
    results.append((case, bool(ok), evidence))
    print("%-9s %s  %s" % (case, "PASS" if ok else "FAIL", evidence), flush=True)
    return ok


def text(body):
    return body.decode("utf-8", "replace")


def is_plain(hdrs):
    return hdrs.get("content-type", "").startswith("text/plain")


def case_page(t):
    st, h, body, s = t.request("GET", "/", headers={"Accept-Encoding": "gzip"})
    if h.get("content-encoding", "").lower() == "gzip":
        body = gzip.decompress(body)
        enc = "gzip"
    else:
        enc = "identity"
    want = open(INDEX, "rb").read()
    check("page", st == 200 and body == want and h.get("content-type", "").startswith("text/html"),
          "GET / -> %d, %s, %s, %d B decoded, %s web/index.html (%.2f s)"
          % (st, h.get("content-type"), enc, len(body), "identical to" if body == want else "DIFFERENT from", s))


def case_bad_size(t):
    for n in (100, 0, FRAME_BYTES + 1):
        st, h, body, s = t.upload(b"\x11" * n)
        check("bad_size", st == 400 and text(body) == "bad_size" and is_plain(h) and s < QUICK_S,
              "%d B -> %d %r (%.2f s)" % (n, st, text(body), s))


def held_upload(t, frame, force, min_hold, label):
    st, h, body, s = t.upload(frame, force=force)
    ok = st == 200 and text(body) == "ok" and is_plain(h) and min_hold <= s < WATCHDOG_S
    check(label, ok, "%s %d B -> %d %r after %.1f s (expected 200 'ok' after >= %.1f s)"
          % ("force" if force else "plain", len(frame), st, text(body), s, min_hold))
    return st, text(body), time.monotonic()


def run(t, frame, min_hold):
    case_page(t)
    case_bad_size(t)

    # upload (plain). A 409 here means this power session already had a refresh within G3.
    st, h, body, s = t.upload(frame)
    if st == 409 and re.fullmatch(r"too_soon \d+", text(body)):
        print("upload    note: device answered %r (refreshed within %d s in this power session); resending with force=1"
              % (text(body), MIN_INTERVAL_S), flush=True)
        check("upload", True, "plain -> 409 %r at once (%.2f s), allowed because of an earlier refresh" % (text(body), s))
        held_upload(t, frame, True, min_hold, "upload")
    else:
        ok = st == 200 and text(body) == "ok" and is_plain(h) and min_hold <= s < WATCHDOG_S
        check("upload", ok, "plain %d B -> %d %r after %.1f s (expected 200 'ok' after >= %.1f s)"
              % (len(frame), st, text(body), s, min_hold))
    done_at = time.monotonic()

    # too_soon
    time.sleep(1.5)
    st, h, body, s = t.upload(frame)
    ago = time.monotonic() - done_at
    m = re.fullmatch(r"too_soon (\d+)", text(body))
    ok = st == 409 and m is not None and is_plain(h) and s < QUICK_S and abs(int(m.group(1)) - ago) <= 2.5 \
        and int(m.group(1)) < MIN_INTERVAL_S
    check("too_soon", ok, "plain resend %.1f s after the 200 -> %d %r (%.2f s)" % (ago, st, text(body), s))

    # force
    held_upload(t, frame, True, min_hold, "force")

    # busy: hold one forced upload in a thread, probe while it runs.
    holder = {}

    def hold():
        holder["r"] = t.upload(frame, force=True)

    th = threading.Thread(target=hold, daemon=True)
    th.start()
    time.sleep(min(2.0, max(0.5, min_hold / 3)))
    probes = [
        ("forced upload", lambda: t.upload(frame, force=True), 503, "busy"),
        ("plain upload", lambda: t.upload(frame), 503, "busy"),
        ("bad size", lambda: t.upload(b"\x11" * 10, force=True), 400, "bad_size"),
    ]
    for name, fn, want_st, want_body in probes:
        st, h, body, s = fn()
        check("busy", st == want_st and text(body) == want_body and is_plain(h) and s < QUICK_S,
              "during a held refresh: %s -> %d %r (%.2f s), expected %d %r" % (name, st, text(body), s, want_st, want_body))
    th.join(WATCHDOG_S + 60)
    if "r" not in holder:
        check("busy", False, "held upload never finished")
    else:
        st, h, body, s = holder["r"]
        check("busy", st == 200 and text(body) == "ok" and s >= min_hold,
              "the held forced upload -> %d %r after %.1f s" % (st, text(body), s))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("base", help="base URL, e.g. http://192.168.4.1 or http://127.0.0.1:8800")
    ap.add_argument("--frame", default=os.path.join(ROOT, "out", "face.bin"),
                    help="frame to upload (default out/face.bin)")
    ap.add_argument("--min-hold", type=float, default=REFRESH_S * 0.7,
                    help="shortest acceptable hold before 200, s (default 0.7 x refreshS = %.1f; "
                         "scale down only for the mock)" % (REFRESH_S * 0.7))
    a = ap.parse_args()
    frame = open(a.frame, "rb").read()
    if len(frame) != FRAME_BYTES:
        raise SystemExit("%s is %d bytes, expected %d" % (a.frame, len(frame), FRAME_BYTES))
    print("contract test -> %s  frame=%s (%d B)  min-hold=%.1f s" % (a.base, a.frame, len(frame), a.min_hold), flush=True)
    t0 = time.monotonic()
    try:
        run(Target(a.base), frame, a.min_hold)
    except (OSError, http.client.HTTPException) as e:
        check("network", False, "%s: %s" % (type(e).__name__, e))
    failed = [r for r in results if not r[1]]
    print("\n%d checks, %d failed, %.1f s" % (len(results), len(failed), time.monotonic() - t0))
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
