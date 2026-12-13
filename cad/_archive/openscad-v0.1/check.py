"""Automated acceptance checks AC-1 to AC-9 and AC-11 to AC-13 on the exported STL meshes.

Run after build.py:  python -I check.py      -> writes check.md
Expected values are the spec's Givens, typed here independently of params.scad.
Temporary exports (AC-11 overlaps, assembly render) go to the system temp folder and are deleted.
"""
import itertools
import math
import re
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

OPENSCAD = r"C:\Program Files\OpenSCAD\openscad.com"
HERE = Path(__file__).resolve().parent
PARTS = ["Panel_Glass", "Panel_Ledge", "Panel_AA", "FPC", "FPC_Stiffener", "FPC_Contacts",
         "PCB", "Conn_FPC24", "Conn_9pin", "KeepOut_Back",
         "Spacer_TL", "Spacer_TR", "Spacer_BL", "Spacer_BR"]
SPACERS = PARTS[-4:]

TOL = 0.01        # mm, spec section 4
ARC_TOL = 0.001   # mm, vertices on a Given radius
VOL_TOL = 0.001   # mm3, AC-11
SAME = 1e-4       # mm, "same coordinate" when sorting STL vertices
SEG = 128         # C19

GIVEN = {
    "G1_glass_x": 31.80, "G2_glass_y": 37.32, "G3_panel_t": 0.85,
    "G4_aa_x": 27.00, "G4_aa_y": 27.00, "G5_aa_to_glass_top": 2.40,
    "G6_aa_to_glass_side": 2.40, "G7_aa_to_glass_bottom": 7.92,
    "G8_glass_x_half": 15.90, "G8_glass_y_top": 15.90, "G8_glass_y_bottom": -21.42,
    "G10_fpc_len": 14.30, "G11_fpc_w_at_contacts": 12.50, "G12_fpc_to_glass_right": 9.59,
    "G13_pin_count": 24, "G13_pin_pitch": 0.50, "G14_pin_span": 11.50, "G15_pin_w": 0.30,
    "G16_pin_len": 3.20, "G17_pin1_x_sign": -1, "G18_fpc_stiffened_t": 0.30,
    "G19_stiffener_len": 6.00, "G20_fpc_t": 0.10, "G21_fpc_w": 12.50, "G23_ledge_y": 3.54,
    "G25_pcb_x": 33.00, "G25_pcb_y": 48.00, "G26_pcb_corner_r": 2.50,
    "G27_margin_x": 0.60, "G27_margin_y": 5.34,
    "G27_pcb_y_top": 21.24, "G27_pcb_y_bottom": -26.76,
    "G28_front_to_pcb_back": 2.75, "G28_tape_gap": 0.30,
    "G29_hole_d": 2.50, "G29_hole_inset": 2.50, "G29_hole_x": 14.00,
    "G29_hole_y_top": 18.74, "G29_hole_y_bottom": -24.26,
    "G30_conn_x": 16.50, "G30_conn_y": 4.60, "G30_outer_face_inset": 3.70,
    "G30_back_from_pcb_front": 5.20, "G30_off_pcb_back": 3.60,
    "G31_conn_x": 16.50, "G31_conn_y": 4.60,
    "G31_back_from_pcb_front": 5.20, "G31_off_pcb_back": 3.60,
    "G34_fold_past_notch": 2.00, "G34_fold_outer_y": -26.76,
    "G35_notch_w": 16.50, "G35_notch_d": 2.00,
    "G36_spacer_af": 5.00, "G36_spacer_bore": 2.50, "G36_spacer_len": 6.00,
    "G37_pcb_t": 1.60, "G38_fpc_x_min": -6.19, "G38_fpc_x_max": 6.31,
    "G38_pin1_x": -5.69, "G38_pin24_x": 5.81,
    "G39_stiffener_w": 12.50, "G39_stiffener_t": 0.20,
    "G39_stiffener_y_min": -24.78, "G39_stiffener_y_max": -18.78,
    "G40_pin_t": 0.035,
}
OMITTED_IDS = [9, 22, 24, 32, 33]


# ------------------------------------------------------------------ mesh helpers
def load(path):
    tris, tri = [], []
    for line in path.read_text().splitlines():
        words = line.split()
        if words and words[0] == "vertex":
            tri.append(tuple(float(w) for w in words[1:4]))
            if len(tri) == 3:
                tris.append(tuple(tri))
                tri = []
    return tris


def points(tris):
    return {p for t in tris for p in t}


def plan_points(tris):
    return {(p[0], p[1]) for p in points(tris)}


def bbox(tris):
    pts = points(tris)
    return tuple((min(p[i] for p in pts), max(p[i] for p in pts)) for i in range(3))


def volume(tris):
    total = 0.0
    for a, b, c in tris:
        total += (a[0] * (b[1] * c[2] - b[2] * c[1])
                  - a[1] * (b[0] * c[2] - b[2] * c[0])
                  + a[2] * (b[0] * c[1] - b[1] * c[0]))
    return total / 6


def closed(tris):
    """Every edge in exactly two triangles, run in opposite directions."""
    edges = Counter((t[i], t[(i + 1) % 3]) for t in tris for i in range(3))
    return all(n == 1 and edges.get((b, a), 0) == 1 for (a, b), n in edges.items())


def shells(tris):
    parent = list(range(len(tris)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    seen = {}
    for n, t in enumerate(tris):
        for i in range(3):
            edge = frozenset((t[i], t[(i + 1) % 3]))
            if edge in seen:
                parent[find(n)] = find(seen[edge])
            else:
                seen[edge] = n
    groups = {}
    for n, t in enumerate(tris):
        groups.setdefault(find(n), []).append(t)
    return list(groups.values())


def n(x):
    s = f"{x:.4f}".rstrip("0").rstrip(".")
    return "0" if s == "-0" else s


def span(lo_hi):
    return f"{n(lo_hi[0])}..{n(lo_hi[1])}"


def size(lo_hi):
    return lo_hi[1] - lo_hi[0]


# ------------------------------------------------------------------ result record
class AC:
    def __init__(self):
        self.fails, self.notes = [], []

    def num(self, label, got, want, tol=TOL):
        if abs(got - want) > tol + 1e-9:
            self.fails.append(f"{label} = {n(got)}, want {n(want)}")

    def box(self, label, got, want):
        for axis, g, w in zip("XYZ", got, want):
            self.num(f"{label} {axis} min", g[0], w[0])
            self.num(f"{label} {axis} max", g[1], w[1])

    def true(self, cond, label):
        if not cond:
            self.fails.append(label)

    def note(self, text):
        self.notes.append(text)


def run_openscad(out, *defines):
    cmd = [OPENSCAD, "-o", str(out)]
    for d in defines:
        cmd += ["-D", d]
    run = subprocess.run(cmd + [str(HERE / "module.scad")], capture_output=True, text=True)
    return run.returncode, run.stdout + run.stderr


def main():
    m = {name: load(HERE / "stl" / f"{name}.stl") for name in PARTS}
    box = {name: bbox(m[name]) for name in PARTS}
    res = {f"AC-{i}": AC() for i in (1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13)}
    renders = 0

    # values derived from the Givens
    pcb_z = (-2.75, -2.75 + 1.60)
    r_out = (-0.85 - (-2.75 - 0.10)) / 2
    r_in = r_out - 0.10
    r_mid = r_out - 0.05
    sin_seg = math.sin(2 * math.pi / SEG)
    corner_cut = 2.5 ** 2 - (SEG / 8) * 2.5 ** 2 * sin_seg     # square minus faceted quarter circle
    hole_area = (SEG / 2) * 1.25 ** 2 * sin_seg
    outline_area = 33.0 * 48.0 - 4 * corner_cut - 16.5 * 2.0
    centres = [(-14.0, 18.74, -1, 1), (14.0, 18.74, 1, 1), (-14.0, -24.26, -1, -1), (14.0, -24.26, 1, -1)]
    split = (2.5 + 1.25) / 2      # tells hole or bore vertices from outline vertices

    # ---- AC-1 to AC-4: panel
    panel = m["Panel_Glass"] + m["Panel_Ledge"] + m["Panel_AA"]
    px, py, pz = bbox(panel)
    a = res["AC-1"]
    a.num("X", size(px), 31.80)
    a.num("Y", size(py), 37.32)
    a.num("Z", size(pz), 0.85)
    a.note(f"panel union X {n(size(px))}, Y {n(size(py))}, Z {n(size(pz))}")

    a = res["AC-2"]
    a.box("panel", (px, py, pz), ((-15.90, 15.90), (-21.42, 15.90), (-0.85, 0)))
    a.note(f"X {span(px)}, Y {span(py)}, front face Z {n(pz[1])}")

    a = res["AC-3"]
    aa = box["Panel_AA"]
    a.box("AA", aa[:2], ((-13.5, 13.5), (-13.5, 13.5)))
    a.num("AA front Z", aa[2][1], 0)
    a.note(f"{n(size(aa[0]))} x {n(size(aa[1]))}, centre ({n(sum(aa[0]) / 2)}, {n(sum(aa[1]) / 2)}), "
           f"Z {span(aa[2])}")

    a = res["AC-4"]
    led = box["Panel_Ledge"]
    a.box("ledge", led, ((-15.90, 15.90), (-21.42, -17.88), (-0.85, 0)))
    a.note(f"{n(size(led[0]))} x {n(size(led[1]))}, Y {span(led[1])}, Z {span(led[2])}")

    # ---- AC-5: folded FPC and stiffener
    a = res["AC-5"]
    fx, fy, fz = box["FPC"]
    pts = points(m["FPC"])
    cz = sum(fz) / 2
    radius = size(fz) / 2
    glass_y = max(p[1] for p in pts if p[2] > cz)
    tail_y = max(p[1] for p in pts if p[2] < cz)
    top_end = [p[2] for p in pts if p[2] > cz and abs(p[1] - glass_y) < SAME]
    tail_end = [p[2] for p in pts if p[2] < cz and abs(p[1] - tail_y) < SAME]
    thick = max(top_end) - min(top_end)
    cy = fy[0] + radius
    straight = (glass_y - cy) + (tail_y - cy)
    length = straight + math.pi * (radius - thick / 2)
    length_poly = straight + SEG * (radius - thick / 2) * math.sin(math.pi / SEG)
    arc = [p for p in pts if p[1] < cy - SAME]
    arc_err = max(min(abs(math.dist((p[1], p[2]), (cy, cz)) - r) for r in (r_out, r_in)) for p in arc)
    conn = box["Conn_FPC24"]
    insertion = tail_y - conn[1][0]
    a.num("unfolded centreline length", length, 14.30)
    a.num("FPC starts at the glass edge", glass_y, -21.42)
    a.num("top face Z", fz[1], -0.85)
    a.num("FPC thickness", thick, 0.10)
    a.num("return run PCB face Z", max(tail_end), -2.75)
    a.num("fold outside Y", fy[0], -26.76)
    a.num("FPC X min", fx[0], -6.19)
    a.num("FPC X max", fx[1], 6.31)
    a.true(arc_err <= ARC_TOL, f"bend vertex off its radius by {arc_err:.5f}")
    a.true(insertion >= 3.20, f"insertion {n(insertion)} < 3.20")
    a.num("tail end Y", tail_y, -18.78)
    a.true(conn[1][0] < tail_y < conn[1][1] and conn[0][0] < fx[0] and fx[1] < conn[0][1]
           and conn[2][0] <= min(tail_end) and max(tail_end) <= conn[2][1] + SAME,
           "tail end is not inside Conn_FPC24")
    a.num("short of the inner face", conn[1][1] - tail_y, 0.32)
    st = box["FPC_Stiffener"]
    a.box("stiffener", st, ((-6.19, 6.31), (-24.78, -18.78), (-3.05, -2.85)))
    a.num("stiffener ends at the tail end", st[1][1], tail_y)
    a.num("stiffener sits on the face away from the PCB", st[2][1], min(tail_end))
    a.note(f"centreline {n(glass_y - cy)} + pi x {n(radius - thick / 2)} + {n(tail_y - cy)} = {n(length)} "
           f"(faceted {n(length_poly)}); fold outside Y {n(fy[0])}; bend vertices within {arc_err:.5f} of "
           f"R{n(r_out)}/R{n(r_in)}; tail Y {n(tail_y)}; insertion {n(insertion)}; "
           f"{n(conn[1][1] - tail_y)} short of the inner face; stiffener {n(size(st[0]))} x {n(size(st[1]))} "
           f"x {n(size(st[2]))}, Z {span(st[2])}")

    # ---- AC-6: contacts
    a = res["AC-6"]
    pins = sorted((bbox(s) for s in shells(m["FPC_Contacts"])), key=lambda b: b[0][0])
    mids = [sum(b[0]) / 2 for b in pins]
    a.true(len(pins) == 24, f"{len(pins)} contact shells")
    for i, b in enumerate(pins, 1):
        a.num(f"pin {i} width", size(b[0]), 0.30)
        a.num(f"pin {i} length", size(b[1]), 3.20)
        a.num(f"pin {i} ends at the tail", b[1][1], tail_y)
        a.num(f"pin {i} Z min", b[2][0], -2.785)
        a.num(f"pin {i} Z max", b[2][1], -2.75)
        a.num(f"pin {i} centre", mids[i - 1], -5.69 + 0.5 * (i - 1))
    pitch = [q - p for p, q in zip(mids, mids[1:])]
    for p in pitch:
        a.num("pitch", p, 0.50)
    a.num("pin 1 centre", mids[0], -5.69)
    a.num("pin 24 centre", mids[-1], 5.81)
    a.num("pin 1 to pin 24", mids[-1] - mids[0], 11.50)
    len_back = 14.30 - (-21.42 - (-26.76 + r_out)) - math.pi * r_mid
    len_top = -21.42 - (-26.76 + r_out)
    profile = (len_top + len_back) * 0.10 + (SEG / 4) * math.sin(2 * math.pi / SEG) * (r_out ** 2 - r_in ** 2)
    fpc_want = profile * 12.50 - 24 * 0.30 * 3.20 * 0.035
    a.num("FPC volume with 24 pockets", volume(m["FPC"]), fpc_want, 0.005)
    a.note(f"{len(pins)} shells, {n(size(pins[0][0]))} x {n(size(pins[0][1]))} x {n(size(pins[0][2]))}, "
           f"Z {span(pins[0][2])}; pitch {n(min(pitch))}..{n(max(pitch))}; pin 1 X {n(mids[0])}, "
           f"pin 24 X {n(mids[-1])}, span {n(mids[-1] - mids[0])}; FPC volume {n(volume(m['FPC']))} mm3 "
           f"(pocketed polygon {n(fpc_want)})")

    # ---- AC-7: PCB
    a = res["AC-7"]
    pcb = box["PCB"]
    xy = plan_points(m["PCB"])
    a.box("PCB", pcb, ((-16.5, 16.5), (-26.76, 21.24), pcb_z))
    corner_err, hole_err, hole_meas = 0.0, 0.0, []
    for cx_, cy_, sx, sy in centres:
        corner = [p for p in xy if sx * (p[0] - cx_) >= -SAME and sy * (p[1] - cy_) >= -SAME
                  and math.dist(p, (cx_, cy_)) > split]
        hole = [p for p in xy if math.dist(p, (cx_, cy_)) < split]
        a.true(len(corner) == SEG // 4 + 1, f"corner at ({cx_}, {cy_}): {len(corner)} vertices")
        a.true(len(hole) == SEG, f"hole at ({cx_}, {cy_}): {len(hole)} vertices")
        corner_err = max([corner_err] + [abs(math.dist(p, (cx_, cy_)) - 2.5) for p in corner])
        hole_err = max([hole_err] + [abs(math.dist(p, (cx_, cy_)) - 1.25) for p in hole])
        hx = (min(p[0] for p in hole), max(p[0] for p in hole))
        hy = (min(p[1] for p in hole), max(p[1] for p in hole))
        a.num("hole diameter X", size(hx), 2.50)
        a.num("hole diameter Y", size(hy), 2.50)
        a.num("hole centre X", sum(hx) / 2, cx_)
        a.num("hole centre Y", sum(hy) / 2, cy_)
        hole_meas.append((sum(hx) / 2, sum(hy) / 2))
    a.true(corner_err <= ARC_TOL, f"corner vertex off R2.5 by {corner_err:.5f}")
    a.true(hole_err <= ARC_TOL, f"hole vertex off R1.25 by {hole_err:.5f}")
    notch = sorted(p for p in xy if abs(p[0]) <= 8.25 + TOL and p[1] <= -24.76 + TOL)
    want_notch = [(-8.25, -26.76), (-8.25, -24.76), (8.25, -26.76), (8.25, -24.76)]
    a.true(len(notch) == 4, f"{len(notch)} notch vertices")
    for p, w in zip(notch, want_notch):
        a.num("notch X", p[0], w[0])
        a.num("notch Y", p[1], w[1])
    a.true(len(xy) == 4 * (SEG // 4 + 1) + 4 * SEG + 4, f"{len(xy)} plan vertices, unexpected feature")
    pcb_want = (outline_area - 4 * hole_area) * 1.60
    a.num("PCB volume", volume(m["PCB"]), pcb_want, 0.05)
    margins = (px[0] - pcb[0][0], pcb[0][1] - px[1], py[0] - pcb[1][0], pcb[1][1] - py[1])
    for got, want in zip(margins, (0.60, 0.60, 5.34, 5.34)):
        a.num("glass margin", got, want)
    a.note(f"{n(size(pcb[0]))} x {n(size(pcb[1]))} x {n(size(pcb[2]))}, Y {span(pcb[1])}, back face Z "
           f"{n(pcb[2][0])}; corners R2.5 within {corner_err:.5f}; holes D2.5 within {hole_err:.5f} at "
           + ", ".join(f"({n(x)}, {n(y)})" for x, y in hole_meas)
           + f"; notch {n(notch[-1][0] - notch[0][0])} x {n(notch[1][1] - notch[0][1])}, bottom Y "
           f"{n(notch[1][1])}; volume {n(volume(m['PCB']))} mm3 (polygon {n(pcb_want)}); glass margins "
           + ", ".join(n(v) for v in margins))

    # ---- AC-8: connector blocks and keep-out
    a = res["AC-8"]
    for name, ys in (("Conn_FPC24", (-23.06, -18.46)), ("Conn_9pin", (16.64, 21.24))):
        b = box[name]
        a.box(name, b, ((-8.25, 8.25), ys, (-6.35, -2.75)))
        a.num(f"{name} back face from PCB front", pcb[2][1] - b[2][0], 5.20)
        a.num(f"{name} volume", volume(m[name]), 16.5 * 4.6 * 3.6, 0.05)
        a.note(f"{name}: X {span(b[0])}, Y {span(b[1])}, Z {span(b[2])}, back face "
               f"{n(pcb[2][1] - b[2][0])} from PCB front")
    ko = box["KeepOut_Back"]
    a.box("KeepOut_Back", ko, ((-16.5, 16.5), (-26.76, 21.24), (-6.35, -2.75)))
    a.num("KeepOut reaches the 9-pin back face", ko[2][0], box["Conn_9pin"][2][0])
    ko_xy = plan_points(m["KeepOut_Back"])
    pcb_outline = [p for p in xy if min(math.dist(p, c[:2]) for c in centres) > split]
    gap = max(min(math.dist(p, q) for q in pcb_outline) for p in ko_xy)
    a.true(len(ko_xy) == len(pcb_outline) and gap <= ARC_TOL, "KeepOut outline differs from PCB outline")
    ko_want = outline_area * 3.60
    a.num("KeepOut volume", volume(m["KeepOut_Back"]), ko_want, 0.05)
    a.note(f"KeepOut_Back: Z {span(ko[2])}, same {len(ko_xy)}-vertex outline as the PCB (max gap {gap:.5f}), "
           f"volume {n(volume(m['KeepOut_Back']))} mm3 (polygon {n(ko_want)})")

    # ---- AC-9: files and meshes
    a = res["AC-9"]
    files = sorted(p.name for p in (HERE / "stl").iterdir())
    a.true(files == sorted(f"{name}.stl" for name in PARTS), f"stl/ holds {files}")
    total = 0
    for name in PARTS:
        count = len(shells(m[name]))
        total += count
        a.true(closed(m[name]), f"{name} is not closed")
        a.true(volume(m[name]) > 0, f"{name} volume is not positive")
        a.true(count == (24 if name == "FPC_Contacts" else 1), f"{name}: {count} shells")
    a.true(total == 37, f"{total} shells in all")
    a.note(f"{len(files)} files, all closed with positive volume, {total} shells (FPC_Contacts 24, others 1)")

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)

        # ---- AC-11: no overlap
        a = res["AC-11"]
        exempt = {frozenset(("KeepOut_Back", o)) for o in
                  ["Conn_FPC24", "Conn_9pin", *SPACERS, "FPC", "FPC_Stiffener", "FPC_Contacts"]}
        exempt |= {frozenset(("Conn_FPC24", o)) for o in ["FPC", "FPC_Stiffener", "FPC_Contacts"]}

        def overlap_volume(p, q):
            out = tmp / f"{p}__{q}.stl"
            code, log = run_openscad(out, f'pair=["{p}","{q}"]')
            if "Current top level object is empty" in log and not out.exists():
                return 0.0
            if code != 0 or "ERROR" in log or not out.exists():
                raise RuntimeError(f"{p} x {q}: {log}")
            return abs(volume(load(out)))

        by_box, rendered = 0, []
        for p, q in itertools.combinations(PARTS, 2):
            if frozenset((p, q)) in exempt:
                continue
            if any(min(box[p][i][1], box[q][i][1]) - max(box[p][i][0], box[q][i][0]) <= 1e-9
                   for i in range(3)):
                by_box += 1
                continue
            v = overlap_volume(p, q)
            renders += 1
            rendered.append(f"{p} x {q} = {n(v)}")
            a.true(v < VOL_TOL, f"{p} x {q} overlap {n(v)} mm3")
        # positive control: an exempt pair with a known overlap must be seen
        control = overlap_volume("FPC", "KeepOut_Back")
        renders += 1
        control_want = 12.50 * ((-26.76 + r_out + len_back) - (-24.76)) * 0.10 - 24 * 0.30 * 3.20 * 0.035
        a.num("control FPC x KeepOut_Back", control, control_want, 0.01)
        pairs = len(PARTS) * (len(PARTS) - 1) // 2
        a.note(f"{pairs} pairs: {len(exempt)} exempt, {by_box} apart or only touching by bounding box, "
               f"{len(rendered)} rendered ({'; '.join(rendered)} mm3); control FPC x KeepOut_Back = "
               f"{n(control)} mm3 (expected {n(control_want)})")

        # ---- not an AC: the assembly (C5) renders
        out = tmp / "assembly.stl"
        code, log = run_openscad(out)
        renders += 1
        problems = [line for line in log.splitlines() if "WARNING" in line or "ERROR" in line]
        assembly_note = "renders cleanly" if code == 0 and out.exists() and not problems else \
            f"exit {code}: {'; '.join(problems) or log.strip()}"

    # ---- AC-13: spacers
    a = res["AC-13"]
    hex_r = 5.00 / math.sqrt(3)
    for name, (cx_, cy_, _, _), hole in zip(SPACERS, centres, hole_meas):
        b = box[name]
        xy_s = plan_points(m[name])
        outer = sorted((p for p in xy_s if math.dist(p, (cx_, cy_)) > split),
                       key=lambda p: math.atan2(p[1] - cy_, p[0] - cx_))
        bore = [p for p in xy_s if math.dist(p, (cx_, cy_)) <= split]
        a.true(len(outer) == 6, f"{name}: {len(outer)} outer vertices")
        a.true(len(bore) == SEG, f"{name}: {len(bore)} bore vertices")
        a.true(max(abs(math.dist(p, (cx_, cy_)) - hex_r) for p in outer) <= ARC_TOL, f"{name}: hex radius")
        a.true(max(abs(math.dist(p, (cx_, cy_)) - 1.25) for p in bore) <= ARC_TOL, f"{name}: bore radius")
        edges = list(zip(outer, outer[1:] + outer[:1]))
        for p, q in edges:
            to_axis = abs((q[0] - p[0]) * (p[1] - cy_) - (q[1] - p[1]) * (p[0] - cx_)) / math.dist(p, q)
            a.num(f"{name} across flats", 2 * to_axis, 5.00)
        flat_x = sum(abs(p[1] - q[1]) < SAME for p, q in edges)
        a.true(flat_x == 2, f"{name}: {flat_x} flats parallel to X")
        axis = (sum(p[0] for p in outer) / 6, sum(p[1] for p in outer) / 6)
        a.num(f"{name} axis X", axis[0], hole[0])
        a.num(f"{name} axis Y", axis[1], hole[1])
        a.num(f"{name} length", size(b[2]), 6.00)
        a.num(f"{name} Z top", b[2][1], -2.75)
        a.num(f"{name} Z bottom", b[2][0], -8.75)
        want = (1.5 * math.sqrt(3) * hex_r ** 2 - hole_area) * 6.00
        a.num(f"{name} volume", volume(m[name]), want, 0.05)
        a.note(f"{name}: axis ({n(axis[0])}, {n(axis[1])}), {n(size(b[1]))} across flats, "
               f"{n(size(b[0]))} across corners, bore D2.5, Z {span(b[2])}")

    # ---- AC-12: params.scad holds the Givens
    a = res["AC-12"]
    values = {}
    for line in (HERE / "params.scad").read_text().splitlines():
        code_part = line.split("//")[0].strip()
        if not code_part:
            continue
        found = re.fullmatch(r"(G\d+_\w+)\s*=\s*(-?\d+(?:\.\d+)?)\s*;", code_part)
        a.true(bool(found), f"not a plain literal: {code_part}")
        if found:
            a.true(found[1] not in values, f"{found[1]} assigned twice")
            values[found[1]] = float(found[2])
    a.true(set(values) == set(GIVEN), f"variable names differ: {sorted(set(values) ^ set(GIVEN))}")
    for key, want in GIVEN.items():
        if key in values:
            a.true(abs(values[key] - want) < 1e-9, f"{key} = {values[key]}, Given {want}")
    used = set(re.findall(r"\bG\d+_\w+", (HERE / "module.scad").read_text()))
    a.true(used <= set(values), f"used but not defined: {sorted(used - set(values))}")
    ids = {int(re.match(r"G(\d+)", k)[1]) for k in values}
    omitted = sorted(set(range(1, 41)) - ids)
    a.true(omitted == OMITTED_IDS, f"G-ids left out: {omitted}")
    a.note(f"{len(values)} variables covering {len(ids)} G-ids, all equal to the Givens; module.scad uses "
           f"{len(used)} of them; left out: " + ", ".join(f"G{i}" for i in omitted))

    # ---- check.md
    failed = [k for k, a in res.items() if a.fails]
    lines = ["pass" if not failed else "fail: " + ", ".join(failed), "",
             "# Check: display module CAD, OpenSCAD build (spec module-cad-openscad v0.1)", "",
             "Written by `check.py` from the STL meshes in `stl/`. Lengths in mm, threshold 0.01.", "",
             "| AC | Result | Measured |", "|---|---|---|"]
    for i in range(1, 14):
        key = f"AC-{i}"
        if i == 10:
            lines.append("| AC-10 | needs-bench | Tirta: screenshots beside photos and a caliper re-check of "
                         "3 dimensions, recorded in `bench/` |")
            continue
        a = res[key]
        detail = "; ".join(a.notes)
        if a.fails:
            detail = "FAILED: " + "; ".join(a.fails[:8]) + ". Measured: " + detail
        lines.append(f"| {key} | {'fail' if a.fails else 'pass'} | {detail} |")
    lines += ["", f"Also checked (not an AC): the assembly in `module.scad` {assembly_note}."]
    (HERE / "check.md").write_text("\n".join(lines) + "\n", encoding="utf-8")

    for key, a in res.items():
        print(f"{'FAIL' if a.fails else 'pass'} {key}")
        for f in a.fails[:8]:
            print("     ", f)
    print(lines[0])
    print(f"assembly: {assembly_note}")
    print(f"openscad.com renders: {renders}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
