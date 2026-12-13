"""Build, check and flash the ESP-IDF keychain firmware (firmware spec AC-1, AC-3, §7).

Runs from any terminal: if ESP-IDF is not already active, it loads the environment of the
EIM-installed ESP-IDF (C:\\Espressif\\tools\\eim_idf.json, or KEYCHAIN_IDF_ACTIVATE=<activation .ps1>).

    python firmware/esp-idf/build.py [variant options]                 build one variant
    python firmware/esp-idf/build.py flash -p COM5 [variant options]   build, flash, open the monitor
    python firmware/esp-idf/build.py check [variant options]           AC-3 on an already built variant
    python firmware/esp-idf/build.py matrix                            AC-1 + AC-3 over all 8 variants

Variant options (defaults = the shipping build, C16/C23 defaults):
    --mode system|display   C11 (default system)
    --plan a|b              C16 captive plan (default a)
    --clear off|white       C23 CLEAR_BEFORE_IMAGE (default off)
    --hang                  AC-11 debug build: the refresh never finishes

Each variant builds in its own folder, build/<mode>-plan<A|B>-<clear>[-hang]/, with its own sdkconfig.
"""
import argparse
import gzip
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BUILD = os.path.join(HERE, "build")
INDEX = os.path.join(ROOT, "web", "index.html")
FACE = os.path.join(ROOT, "out", "face.bin")
IMAGEDATA = os.path.join(ROOT, "waveshare-1in54e", "repo", "example", "ESP32", "ImageData.cpp")
EIM_JSON = r"C:\Espressif\tools\eim_idf.json"


# ---------------------------------------------------------------- variants

class Variant:
    def __init__(self, mode="system", plan="a", clear="off", hang=False):
        self.mode, self.plan, self.clear, self.hang = mode, plan, clear, hang

    @property
    def name(self):
        return "%s-plan%s-%s%s" % (self.mode, self.plan.upper(), self.clear, "-hang" if self.hang else "")

    @property
    def dir(self):
        return os.path.join(BUILD, self.name)

    def kconfig(self):
        y = lambda on: "y" if on else "n"
        return "\n".join([
            "CONFIG_KEYCHAIN_MODE_SYSTEM=%s" % y(self.mode == "system"),
            "CONFIG_KEYCHAIN_MODE_DISPLAY_TEST=%s" % y(self.mode == "display"),
            "CONFIG_KEYCHAIN_CAPTIVE_PLAN_A=%s" % y(self.plan == "a"),
            "CONFIG_KEYCHAIN_CAPTIVE_PLAN_B=%s" % y(self.plan == "b"),
            "CONFIG_KEYCHAIN_CLEAR_OFF=%s" % y(self.clear == "off"),
            "CONFIG_KEYCHAIN_CLEAR_WHITE=%s" % y(self.clear == "white"),
            "CONFIG_KEYCHAIN_DEBUG_REFRESH_NEVER_ENDS=%s" % y(self.hang),
        ]) + "\n"


def all_variants():
    return [Variant(m, p, c) for m in ("display", "system") for p in ("a", "b") for c in ("off", "white")]


# ---------------------------------------------------------------- ESP-IDF environment

_ENV = None


def idf_env():
    global _ENV
    if _ENV is not None:
        return _ENV
    if os.environ.get("IDF_PATH") and os.environ.get("IDF_PYTHON_ENV_PATH"):
        _ENV = dict(os.environ)
    else:
        _ENV = load_idf_env()
    # idf.py refuses to run when it sees MSYS/Git Bash variables; the build itself does not need them.
    for k in [k for k in _ENV if k.upper() in ("MSYSTEM", "MSYSTEM_PREFIX", "MINGW_PREFIX")]:
        del _ENV[k]
    return _ENV


def load_idf_env():
    script = os.environ.get("KEYCHAIN_IDF_ACTIVATE")
    if not script:
        if not os.path.isfile(EIM_JSON):
            sys.exit("ESP-IDF not found: run from an ESP-IDF terminal, or set KEYCHAIN_IDF_ACTIVATE (spec A5)")
        cfg = json.load(open(EIM_JSON, encoding="utf-8"))
        sel = [i for i in cfg["idfInstalled"] if i["id"] == cfg.get("idfSelectedId")] or cfg["idfInstalled"]
        script = sel[0]["activationScript"]
    ps = (". '%s' *> $null; $h = @{}; Get-ChildItem env: | ForEach-Object { $h[$_.Name] = $_.Value }; "
          "$h | ConvertTo-Json -Compress" % script)
    r = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", ps],
                       capture_output=True, text=True)
    try:
        return json.loads(r.stdout)
    except ValueError:
        sys.exit("could not load the ESP-IDF environment from %s:\n%s" % (script, r.stderr))


def idf_py(args, log=None):
    env = idf_env()
    py = os.path.join(env["IDF_PYTHON_ENV_PATH"], "Scripts", "python.exe")
    if not os.path.isfile(py):
        py = os.path.join(env["IDF_PYTHON_ENV_PATH"], "bin", "python")
    cmd = [py, os.path.join(env["IDF_PATH"], "tools", "idf.py")] + args
    if log is None:
        return subprocess.run(cmd, cwd=HERE, env=env).returncode, ""
    r = subprocess.run(cmd, cwd=HERE, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       text=True, encoding="utf-8", errors="replace")
    with open(log, "w", encoding="utf-8") as f:
        f.write(r.stdout)
    return r.returncode, r.stdout


def variant_args(v):
    os.makedirs(v.dir, exist_ok=True)
    vfile = os.path.join(v.dir, "sdkconfig.variant")
    old = open(vfile, encoding="utf-8").read() if os.path.exists(vfile) else None
    if old != v.kconfig():
        with open(vfile, "w", encoding="utf-8") as f:
            f.write(v.kconfig())
    defaults = ";".join([os.path.join(HERE, "sdkconfig.defaults"), vfile]).replace("\\", "/")
    return ["-B", v.dir, "-D", "SDKCONFIG=" + os.path.join(v.dir, "sdkconfig").replace("\\", "/"),
            "-D", "SDKCONFIG_DEFAULTS=" + defaults]


def reset_variant_config(v):
    # sdkconfig.defaults only seed a new sdkconfig: if a defaults file changed since, start the
    # variant's sdkconfig again so the defaults always apply.
    cfg = os.path.join(v.dir, "sdkconfig")
    seeds = [os.path.join(HERE, "sdkconfig.defaults"), os.path.join(v.dir, "sdkconfig.variant"),
             os.path.join(HERE, "main", "Kconfig.projbuild")]
    if os.path.exists(cfg) and any(os.path.getmtime(s) > os.path.getmtime(cfg) for s in seeds if os.path.exists(s)):
        for f in ("sdkconfig", "sdkconfig.old"):
            p = os.path.join(v.dir, f)
            if os.path.exists(p):
                os.remove(p)
    # Recompile the project's own sources every time, so their warnings are always seen (AC-1).
    shutil.rmtree(os.path.join(v.dir, "esp-idf", "main"), ignore_errors=True)


# ---------------------------------------------------------------- build + AC-1 evidence

WARN_RE = re.compile(r"^(?P<file>[^\s].*?):(?P<line>\d+):(?:\d+:)?\s+warning:\s+(?P<msg>.*)$", re.M)
SIZE_RE = re.compile(r"(\S+\.bin) binary size (0x[0-9a-fA-F]+) bytes\. Smallest app partition is (0x[0-9a-fA-F]+) bytes")


def is_project_file(path):
    p = os.path.normcase(os.path.abspath(path.strip()))
    mine = [os.path.normcase(os.path.join(HERE, d)) for d in ("main", "tools")]
    return any(p.startswith(m + os.sep) for m in mine)


def build(v):
    reset_variant_config(v)
    log = os.path.join(v.dir, "build.log")
    t0 = time.monotonic()
    rc, out = idf_py(variant_args(v) + ["build"], log=log)
    out = re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", out)     # GCC colours its diagnostics
    warnings = [m for m in WARN_RE.finditer(out)]
    project_warnings = ["%s:%s: %s" % (os.path.relpath(m.group("file").strip(), HERE), m.group("line"), m.group("msg"))
                        for m in warnings if is_project_file(m.group("file"))]
    errors = len(re.findall(r"\berror:", out))
    size = SIZE_RE.search(out)
    built = rc == 0 and os.path.isfile(os.path.join(v.dir, "keychain.bin"))
    res = {
        "variant": v.name, "ok": built, "errors": errors if not built else 0,
        "warnings_project": project_warnings, "warnings_total": len(warnings),
        "seconds": round(time.monotonic() - t0, 1), "log": os.path.relpath(log, ROOT),
    }
    if size:
        b, part = int(size.group(2), 16), int(size.group(3), 16)
        res.update(app_bytes=b, partition_bytes=part, partition_used_pct=round(100.0 * b / part, 1))
    return res


# ---------------------------------------------------------------- AC-3: read the embedded data back out of the ELF

def elf_symbols(path, wanted):
    """Minimal ELF32 little-endian reader: returns {symbol: bytes between <sym>_start and <sym>_end}."""
    d = open(path, "rb").read()
    if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 1:
        raise ValueError("not an ELF32 little-endian file")
    shoff, = struct.unpack_from("<I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    # (name, type, flags, addr, offset, size, link, info, addralign, entsize)
    symtab = next(s for s in secs if s[1] == 2)
    strtab = secs[symtab[6]]

    def cstr(off):
        return d[off:d.index(b"\0", off)].decode()

    syms = {}
    for i in range(symtab[5] // 16):
        name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, symtab[4] + i * 16)
        n = cstr(strtab[4] + name)
        if any(n in ("_binary_%s_start" % w, "_binary_%s_end" % w) for w in wanted):
            syms[n] = (value, shndx)
    out = {}
    for w in wanted:
        (start, sh), (end, _) = syms["_binary_%s_start" % w], syms["_binary_%s_end" % w]
        sec = secs[sh]
        off = sec[4] + (start - sec[3])
        out[w] = d[off:off + (end - start)]
    return out


def factory_bytes():
    text = open(IMAGEDATA, encoding="utf-8", errors="replace").read()
    body = re.search(r"Image6color\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S).group(1)
    body = re.sub(r"/\*.*?\*/|//[^\n]*", "", body, flags=re.S)
    return bytes(int(v, 16) for v in re.findall(r"0[xX]([0-9a-fA-F]{1,2})\b", body))


def check_embedded(v):
    """AC-3 (system) or the US-2 frames (display): embedded bytes == today's source files."""
    elf = os.path.join(v.dir, "keychain.elf")
    if not os.path.isfile(elf):
        return {"ok": False, "evidence": "no keychain.elf in %s" % v.dir}
    if v.mode == "system":
        gz = elf_symbols(elf, ["index_html_gz"])["index_html_gz"]
        page = gzip.decompress(gz)
        want = open(INDEX, "rb").read()
        ok = page == want
        return {"ok": ok, "evidence": "ELF _binary_index_html_gz: %d B gzip -> %d B, %s web/index.html (%d B)"
                % (len(gz), len(page), "byte-identical to" if ok else "DIFFERENT from", len(want))}
    got = elf_symbols(elf, ["factory_bin", "face_bin"])
    ok_f = got["factory_bin"] == factory_bytes()
    ok_face = got["face_bin"] == open(FACE, "rb").read()
    return {"ok": ok_f and ok_face,
            "evidence": "ELF factory_bin %d B %s ImageData.cpp Image6color; face_bin %d B %s out/face.bin"
            % (len(got["factory_bin"]), "==" if ok_f else "!=", len(got["face_bin"]), "==" if ok_face else "!=")}


# ---------------------------------------------------------------- commands

def report_line(r):
    size = ("%d B app, %.1f %% of %d B partition" % (r["app_bytes"], r["partition_used_pct"], r["partition_bytes"])
            if "app_bytes" in r else "size not found")
    return "%-28s build %s  errors %d  project warnings %d (all %d)  %s  embedded %s  (%.0f s)" % (
        r["variant"], "OK  " if r["ok"] else "FAIL", r["errors"], len(r["warnings_project"]), r["warnings_total"],
        size, "OK" if r.get("embedded", {}).get("ok") else "FAIL", r["seconds"])


def cmd_matrix():
    results = []
    for v in all_variants():
        print("building %s ..." % v.name, flush=True)
        r = build(v)
        r["embedded"] = check_embedded(v) if r["ok"] else {"ok": False, "evidence": "build failed"}
        results.append(r)
        print("  " + report_line(r), flush=True)
        for w in r["warnings_project"]:
            print("    warning: " + w)
        if not r["ok"]:
            print("    see " + r["log"])
    ok = all(r["ok"] and not r["warnings_project"] and r["embedded"]["ok"] for r in results)
    env = idf_env()
    summary = {
        "framework": "ESP-IDF", "idf_version": idf_version(env), "toolchain": gcc_version(env),
        "when": time.strftime("%Y-%m-%d %H:%M:%S"), "pass": ok, "variants": results,
    }
    path = os.path.join(BUILD, "matrix-report.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(summary, f, indent=2)
    print("\nAC-1 + AC-3 over %d variants: %s  (%s)" % (len(results), "PASS" if ok else "FAIL", os.path.relpath(path, ROOT)))
    return 0 if ok else 1


def idf_version(env):
    m = re.search(r"IDF_VERSION_MAJOR (\d+)\)\s*set\(IDF_VERSION_MINOR (\d+)\)\s*set\(IDF_VERSION_PATCH (\d+)",
                  open(os.path.join(env["IDF_PATH"], "tools", "cmake", "version.cmake")).read())
    return "v%s.%s.%s" % m.groups() if m else "unknown"


def gcc_version(env):
    exe = shutil.which("riscv32-esp-elf-gcc", path=env.get("PATH") or env.get("Path"))
    if not exe:
        return "unknown"
    r = subprocess.run([exe, "--version"], capture_output=True, text=True)
    return r.stdout.splitlines()[0] if r.stdout else "unknown"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter,
                                 epilog=__doc__.split("\n", 2)[2])
    ap.add_argument("command", nargs="?", default="build", choices=["build", "flash", "check", "matrix"])
    ap.add_argument("--mode", choices=["system", "display"], default="system")
    ap.add_argument("--plan", choices=["a", "b"], default="a")
    ap.add_argument("--clear", choices=["off", "white"], default="off")
    ap.add_argument("--hang", action="store_true")
    ap.add_argument("-p", "--port", help="serial port for flash, e.g. COM5")
    a = ap.parse_args()

    if a.command == "matrix":
        return cmd_matrix()
    v = Variant(a.mode, a.plan, a.clear, a.hang)
    if a.command == "check":
        r = check_embedded(v)
        print("%s: %s  %s" % (v.name, "PASS" if r["ok"] else "FAIL", r["evidence"]))
        return 0 if r["ok"] else 1
    r = build(v)
    r["embedded"] = check_embedded(v) if r["ok"] else {"ok": False}
    print(report_line(r))
    for w in r["warnings_project"]:
        print("  warning: " + w)
    if r["ok"]:
        print("  " + r["embedded"]["evidence"])
    else:
        print("  build failed, see " + r["log"])
        return 1
    if a.command == "flash":
        if not a.port:
            sys.exit("flash needs -p <port>, e.g. -p COM5")
        rc, _ = idf_py(variant_args(v) + ["-p", a.port, "flash", "monitor"])
        return rc
    return 0


if __name__ == "__main__":
    sys.exit(main())
