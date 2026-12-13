#!/usr/bin/env python3
"""palette_ab.py - A/B test frame for the Waveshare 1.54" Spectra 6 (240x240).

Renders the same six target bands twice: left half (x 0-119) dithered with the
OLD palette, right half (x 120-239) with the NEW (measured) palette. Each half is
dithered as its own 120x240 image, so no error crosses the centre line.

Dithering: Floyd-Steinberg, serpentine scan. Nearest ink by Euclidean distance
in OKLab; error is diffused in linear-light RGB. This is only an APPROXIMATION
of the upload page's dithering, intended for A/B palette comparison only.

Output: 4 bpp, 2 px/byte (even-x pixel in the high nibble), row-major, 120
bytes/row, 28,800 bytes. Ink codes: 0 black, 1 white, 2 yellow, 3 red,
5 blue, 6 green. Pure standard library (runs on a bare Raspberry Pi).

Usage: python3 palette_ab.py [output.bin]   (default palette_ab.bin)
"""
import sys

W, H, HALF, BAND = 240, 240, 120, 40

# (code, OLD sRGB, NEW sRGB)
INKS = [
    (0x0, (26, 13, 35), (26, 13, 35)),        # black
    (0x1, (185, 202, 205), (185, 202, 205)),  # white
    (0x2, (202, 184, 0), (202, 184, 0)),      # yellow
    (0x3, (121, 9, 0), (121, 9, 0)),          # red
    (0x5, (0, 69, 139), (46, 99, 175)),       # blue
    (0x6, (40, 82, 57), (81, 104, 102)),      # green
]


def to_lin(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def oklab(r, g, b):
    """Linear RGB (0..1) -> OKLab."""
    l = (0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b) ** (1 / 3)
    m = (0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b) ** (1 / 3)
    s = (0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b) ** (1 / 3)
    return (0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
            1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
            0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s)


def lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def target(x, y):
    """sRGB target colour at (x, y) inside a 120-px-wide half."""
    t = x / (HALF - 1)
    band = y // BAND
    blk = x * 4 // HALF
    if band == 0:
        return lerp((20, 60, 25), (150, 205, 120), t)
    if band == 1:
        return [(60, 90, 40), (110, 130, 60), (60, 120, 110), (90, 160, 90)][blk]
    if band == 2:
        return lerp((60, 120, 200), (205, 228, 248), t)
    if band == 3:
        return [(20, 40, 110), (40, 80, 150), (70, 110, 170), (110, 140, 190)][blk]
    if band == 4:
        return lerp((120, 80, 60), (240, 205, 180), t)
    return lerp((0, 0, 0), (255, 255, 255), t)


def dither(pal):
    """Dither the 120x240 target with pal = [(code, sRGB)]; returns rows of codes."""
    codes = [c for c, _ in pal]
    lins = [tuple(to_lin(v) for v in rgb) for _, rgb in pal]
    labs = [oklab(*p) for p in lins]
    # working buffer in linear RGB, one row list of [r, g, b] per y
    buf = [[[to_lin(v) for v in target(x, y)] for x in range(HALF)] for y in range(H)]
    out = [[0] * HALF for _ in range(H)]
    for y in range(H):
        ltr = (y % 2 == 0)
        xs = range(HALF) if ltr else range(HALF - 1, -1, -1)
        d = 1 if ltr else -1
        row, nxt = buf[y], (buf[y + 1] if y + 1 < H else None)
        for x in xs:
            r, g, b = (min(1.0, max(0.0, v)) for v in row[x])
            L, A, B = oklab(r, g, b)
            best, bi = 1e9, 0
            for i, (l2, a2, b2) in enumerate(labs):
                dd = (L - l2) ** 2 + (A - a2) ** 2 + (B - b2) ** 2
                if dd < best:
                    best, bi = dd, i
            out[y][x] = codes[bi]
            pr, pg, pb = lins[bi]
            er, eg, eb = r - pr, g - pg, b - pb
            # Floyd-Steinberg weights, mirrored on right-to-left rows
            for dx, dy, w in ((d, 0, 7 / 16), (-d, 1, 3 / 16), (0, 1, 5 / 16), (d, 1, 1 / 16)):
                nx = x + dx
                if 0 <= nx < HALF:
                    tgt = row if dy == 0 else nxt
                    if tgt is not None:
                        p = tgt[nx]
                        p[0] += er * w
                        p[1] += eg * w
                        p[2] += eb * w
    return out


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "palette_ab.bin"
    left = dither([(c, old) for c, old, _ in INKS])
    right = dither([(c, new) for c, _, new in INKS])
    rows = [left[y] + right[y] for y in range(H)]
    for y in range(H):  # 1-px black divider either side of the centre line
        rows[y][119] = rows[y][120] = 0x0
    data = bytearray()
    for r in rows:
        for x in range(0, W, 2):
            data.append((r[x] << 4) | r[x + 1])  # even-x pixel -> high nibble
    assert len(data) == W * H // 2
    with open(path, "wb") as f:
        f.write(data)
    print("wrote %s: %d bytes" % (path, len(data)))
    print("left = old palette, right = new palette; "
          "bands top->bottom: green ramp, foliage, sky, denim, skin, grey")


if __name__ == "__main__":
    main()
