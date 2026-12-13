"""Export one STL per part from module.scad (spec C4, C5).

Run from anywhere:  python -I build.py
Python only drives openscad.com; all geometry is in module.scad (C1).
"""
import subprocess
import sys
import time
from pathlib import Path

OPENSCAD = r"C:\Program Files\OpenSCAD\openscad.com"
HERE = Path(__file__).resolve().parent
PARTS = ["Panel_Glass", "Panel_Ledge", "Panel_AA", "FPC", "FPC_Stiffener", "FPC_Contacts",
         "PCB", "Conn_FPC24", "Conn_9pin", "KeepOut_Back",
         "Spacer_TL", "Spacer_TR", "Spacer_BL", "Spacer_BR"]


def main():
    stl_dir = HERE / "stl"
    stl_dir.mkdir(exist_ok=True)
    for old in stl_dir.glob("*.stl"):
        old.unlink()

    failed = []
    start = time.time()
    for name in PARTS:
        out = stl_dir / f"{name}.stl"
        run = subprocess.run(
            [OPENSCAD, "-o", str(out), "-D", f'part="{name}"', str(HERE / "module.scad")],
            capture_output=True, text=True)
        log = run.stdout + run.stderr
        bad = run.returncode != 0 or "WARNING" in log or "ERROR" in log or not out.exists()
        print(f"{'FAIL' if bad else 'ok  '} {name}")
        if bad:
            failed.append(name)
            print(log)
    print(f"{len(PARTS)} openscad.com renders, {time.time() - start:.1f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
