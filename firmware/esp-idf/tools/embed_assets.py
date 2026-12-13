"""Build-time asset embedding for the ESP-IDF keychain firmware (firmware spec C14, US-2, G19).

Called by main/CMakeLists.txt on every build where the source changed. Python 3 standard library only.

    embed_assets.py page    <web/index.html>  <out index.html.gz>   gzip, deterministic, verified
    embed_assets.py factory <ImageData.cpp>   <out factory.bin>     Image6color array -> raw bytes
    embed_assets.py frame   <out/face.bin>    <out face.bin>        size-checked copy

Every frame must be exactly G1 = 28,800 bytes; anything else stops the build.
"""
import gzip
import io
import re
import sys

FRAME_BYTES = 28800  # G1


def write_out(path, data):
    # Always written, so the output is newer than its input and the build does not rerun this.
    with open(path, "wb") as f:
        f.write(data)


def page(src, dst):
    raw = open(src, "rb").read()
    buf = io.BytesIO()
    # mtime=0 and no file name: the same page always gives the same bytes.
    with gzip.GzipFile(filename="", mode="wb", fileobj=buf, compresslevel=9, mtime=0) as g:
        g.write(raw)
    gz = buf.getvalue()
    if gzip.decompress(gz) != raw:
        sys.exit("embed_assets: gzip round trip of %s failed" % src)
    write_out(dst, gz)
    print("embed_assets: page %s: %d B -> %d B gzip" % (src, len(raw), len(gz)))


def factory(src, dst):
    text = open(src, encoding="utf-8", errors="replace").read()
    m = re.search(r"Image6color\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
    if not m:
        sys.exit("embed_assets: Image6color not found in %s" % src)
    body = re.sub(r"/\*.*?\*/|//[^\n]*", "", m.group(1), flags=re.S)
    values = [int(v, 16) for v in re.findall(r"0[xX]([0-9a-fA-F]{1,2})\b", body)]
    if len(values) != FRAME_BYTES:
        sys.exit("embed_assets: Image6color has %d bytes, expected %d (G19)" % (len(values), FRAME_BYTES))
    write_out(dst, bytes(values))
    print("embed_assets: factory frame %s: %d B" % (src, len(values)))


def frame(src, dst):
    data = open(src, "rb").read()
    if len(data) != FRAME_BYTES:
        sys.exit("embed_assets: %s is %d B, expected %d (G1)" % (src, len(data), FRAME_BYTES))
    write_out(dst, data)
    print("embed_assets: frame %s: %d B" % (src, len(data)))


if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[1] not in ("page", "factory", "frame"):
        sys.exit(__doc__)
    {"page": page, "factory": factory, "frame": frame}[sys.argv[1]](sys.argv[2], sys.argv[3])
