"""Generate the synthetic test images in web-test/fixtures/ (spec C10: AC-3, AC-5, AC-6, AC-12).

Standard library only (spec C3). Run from anywhere:

    python web-test/make_fixtures.py          # write all fixtures
    python web-test/make_fixtures.py --probe  # print the base64 EXIF probe JPEG embedded in web/index.html

The test card's bar order is read from the config table in web/index.html (spec C6), so it
always follows "config order" (AC-3).
"""
import base64
import json
import os
import re
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FIXTURES = os.path.join(HERE, "fixtures")

# Nominal sRGB colour for each palette role. The test card and AC-5 images use these pure
# colours; the page's gamut mapping sends each one exactly onto its measured G5 colour.
NOMINAL = {
    "black": (0, 0, 0),
    "white": (255, 255, 255),
    "yellow": (255, 255, 0),
    "red": (255, 0, 0),
    "blue": (0, 0, 255),
    "green": (0, 255, 0),
}


def read_config():
    html = open(os.path.join(ROOT, "web", "index.html"), encoding="utf-8").read()
    m = re.search(r'<script type="application/json" id="keychain-config">(.*?)</script>', html, re.S)
    return json.loads(m.group(1))


# ---------------------------------------------------------------- PNG writer
def write_png(path, width, height, pixel):
    """pixel(x, y) -> (r, g, b). 8-bit RGB, no filtering."""
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        for x in range(width):
            raw.extend(pixel(x, y))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


# ---------------------------------------------------------------- tiny JPEG writer
# Baseline JPEG for images made of flat 8x8 blocks: every block's AC coefficients are zero,
# so only the DC term is coded. Quantisation table = all ones. Enough to make a real JPEG
# with an EXIF orientation tag without any imaging library.
DC_BITS = [0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0]  # standard luminance DC table
DC_VALS = list(range(12))
AC_BITS = [1] + [0] * 15  # one code of length 1 ...
AC_VALS = [0x00]          # ... for EOB, the only AC symbol we ever write


def huff_codes(bits, vals):
    codes, code, k = {}, 0, 0
    for length in range(1, 17):
        for _ in range(bits[length - 1]):
            codes[vals[k]] = (code, length)
            code += 1
            k += 1
        code <<= 1
    return codes


class BitWriter:
    def __init__(self):
        self.out = bytearray()
        self.acc = 0
        self.n = 0

    def write(self, value, length):
        for i in range(length - 1, -1, -1):
            self.acc = (self.acc << 1) | ((value >> i) & 1)
            self.n += 1
            if self.n == 8:
                self.out.append(self.acc)
                if self.acc == 0xFF:
                    self.out.append(0x00)
                self.acc, self.n = 0, 0

    def flush(self):
        while self.n:
            self.write(1, 1)
        return bytes(self.out)


def write_jpeg(path, width, height, block_rgb, orientation):
    """block_rgb(bx, by) -> (r, g, b) for the 8x8 block at block coords (bx, by)."""
    assert width % 8 == 0 and height % 8 == 0
    dc = huff_codes(DC_BITS, DC_VALS)
    ac = huff_codes(AC_BITS, AC_VALS)

    def seg(marker, data):
        return struct.pack(">HH", marker, len(data) + 2) + data

    tiff = b"MM\x00\x2a" + struct.pack(">I", 8) + struct.pack(">H", 1)
    tiff += struct.pack(">HHI", 0x0112, 3, 1) + struct.pack(">HH", orientation, 0) + struct.pack(">I", 0)
    out = b"\xff\xd8"
    out += seg(0xFFE1, b"Exif\x00\x00" + tiff)
    out += seg(0xFFDB, b"\x00" + b"\x01" * 64)
    out += seg(0xFFC0, struct.pack(">BHHB", 8, height, width, 3) + b"\x01\x11\x00\x02\x11\x00\x03\x11\x00")
    out += seg(0xFFC4, b"\x00" + bytes(DC_BITS) + bytes(DC_VALS) + b"\x10" + bytes(AC_BITS) + bytes(AC_VALS))
    out += seg(0xFFDA, b"\x03\x01\x00\x02\x00\x03\x00\x00\x3f\x00")

    bw = BitWriter()
    pred = [0, 0, 0]
    for by in range(height // 8):
        for bx in range(width // 8):
            r, g, b = block_rgb(bx, by)
            ycc = (0.299 * r + 0.587 * g + 0.114 * b,
                   128 - 0.168736 * r - 0.331264 * g + 0.5 * b,
                   128 + 0.5 * r - 0.418688 * g - 0.081312 * b)
            for c in range(3):
                v = max(0.0, min(255.0, ycc[c]))
                dcv = int(round(8 * (v - 128)))  # DC of a flat block with quantiser 1
                diff = dcv - pred[c]
                pred[c] = dcv
                cat = abs(diff).bit_length()
                code, length = dc[cat]
                bw.write(code, length)
                if cat:
                    bw.write(diff if diff >= 0 else diff + (1 << cat) - 1, cat)
                code, length = ac[0x00]
                bw.write(code, length)
    out += bw.flush() + b"\xff\xd9"
    if path:
        with open(path, "wb") as f:
            f.write(out)
    return out


def probe_jpeg():
    """16x8 stored pixels with orientation 6: a browser that honours EXIF reports 8x16."""
    return write_jpeg(None, 16, 8, lambda bx, by: (255, 255, 255) if bx == 0 else (0, 0, 0), 6)


def main():
    if "--probe" in sys.argv:
        print(base64.b64encode(probe_jpeg()).decode())
        return
    os.makedirs(FIXTURES, exist_ok=True)
    cfg = read_config()
    roles = [p["role"] for p in cfg["palette"]]
    W, H = cfg["panel"]["width"], cfg["panel"]["height"]
    bar = W // len(roles)

    # AC-3: six vertical bars, one per palette colour in config order.
    write_png(os.path.join(FIXTURES, "test-card.png"), W, H,
              lambda x, y: NOMINAL[roles[min(x // bar, len(roles) - 1)]])
    # AC-5: 1000 x 500, left half pure red, right half pure blue.
    write_png(os.path.join(FIXTURES, "red-blue-1000x500.png"), 1000, 500,
              lambda x, y: NOMINAL["red"] if x < 500 else NOMINAL["blue"])
    # AC-5: 1000 x 1000 quadrants: top-left red, top-right green, bottom-left blue, bottom-right yellow.
    quad = [[NOMINAL["red"], NOMINAL["green"]], [NOMINAL["blue"], NOMINAL["yellow"]]]
    write_png(os.path.join(FIXTURES, "quadrants-1000x1000.png"), 1000, 1000,
              lambda x, y: quad[y // 500][x // 500])
    # AC-12(b): uniform mid-grey.
    write_png(os.path.join(FIXTURES, "grey-128.png"), 480, 480, lambda x, y: (128, 128, 128))
    # AC-6: portrait photo stored landscape (640 x 480) with EXIF orientation 6 (rotate 90 deg CW).
    # Upright it is 480 x 640: top half red, bottom half blue. Stored, the top edge is the
    # left edge, so stored pixels are: left half red, right half blue.
    write_jpeg(os.path.join(FIXTURES, "exif-orientation-6.jpg"), 640, 480,
               lambda bx, by: NOMINAL["red"] if bx < 40 else NOMINAL["blue"], 6)
    print("fixtures written to", FIXTURES)


if __name__ == "__main__":
    main()
