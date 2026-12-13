"""Regenerate the preview images of the Project status page (status/img/). Standard library only.

Run from the workspace root:  python -I _tools/status_previews.py

Reads (never writes): cad/module.FCStd, web/index.html, web-test/fixtures/photos/face.jpg, out/face.png,
out/dither-comparison-top-chroma1-bottom-chroma10.png. Writes only status/img/*.png.
Needs FreeCAD 1.1 (freecadcmd), OpenSCAD (openscad.com) and Chrome, at the paths below.
CAD: freecadcmd meshes each top-level part of module.FCStd to STL in a temp folder, OpenSCAD colours and renders them.
Page: headless Chrome loads web/index.html at 390 px, picks face.jpg through the file input (CDP), screenshots it.
"""
import base64, json, os, shutil, subprocess, sys, tempfile, time, urllib.request

sys.dont_write_bytecode = True  # importing web-test/run_tests.py must not leave a __pycache__ there

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
IMG = os.path.join(ROOT, "status", "img")
FREECAD = r"C:\Program Files\FreeCAD 1.1\bin\freecadcmd.exe"
OPENSCAD = r"C:\Program Files\OpenSCAD\openscad.com"
CHROME = r"C:\Program Files\Google\Chrome\Application\chrome.exe"

# Colours follow module-cad-SPEC C13 as recorded in cad/BUILD-REPORT.md; KeepOut_Back is left out (it hides the back).
PARTS = [("Panel_Glass", "[0.6,0.6,0.6]"), ("Panel_Ledge", "[0.4,0.4,0.4]"), ("Panel_AA", "[0.95,0.95,0.95]"),
         ("FPC", "[1,0.6,0]"), ("FPC_Stiffener", "[0.6,0.35,0.05]"), ("FPC_Contacts", "[1,0.9,0.35]"),
         ("PCB", "[0,0.2,0.7]"), ("Conn_FPC24", "[0.9,0.87,0.75]"), ("Conn_9pin", "[0.15,0.15,0.15]"),
         ("KeepOut_Passives", "[0.85,0.1,0.1],0.55")] + [("Spacer_" + s, "[0.75,0.6,0.25]") for s in ("TL", "TR", "BL", "BR")]

FC_SCRIPT = """
import FreeCAD, MeshPart
doc = FreeCAD.openDocument(%r, True)
for o in doc.Objects:
    if hasattr(o, 'Shape') and not o.Shape.isNull() and not o.InList and o.Shape.Volume > 0:
        MeshPart.meshFromShape(Shape=o.Shape, LinearDeflection=0.02, AngularDeflection=0.2).write(%r + '/' + o.Name + '.stl')
FreeCAD.closeDocument(doc.Name)
"""


def cad(tmp):
    src = os.path.join(ROOT, "cad", "module.FCStd").replace("\\", "/")
    subprocess.run([FREECAD, "-c", FC_SCRIPT % (src, tmp.replace("\\", "/"))], check=True, capture_output=True)
    scad = os.path.join(tmp, "view.scad")
    with open(scad, "w") as f:
        for name, col in PARTS:
            f.write('color(%s) import("%s.stl");\n' % (col, name))
    for out, cam in (("module-front.png", "0,-3,-3,55,0,25,120"), ("module-back.png", "0,-3,-3,235,0,205,120")):
        subprocess.run([OPENSCAD, "-o", os.path.join(IMG, out), "--imgsize=1000,800", "--camera=" + cam,
                        "--colorscheme=Tomorrow", "--viewall", "--autocenter", scad], check=True, capture_output=True)


def page(tmp):
    sys.path.insert(0, os.path.join(ROOT, "web-test"))
    from run_tests import CDP, wait_http  # the page tests' own CDP client
    proc = subprocess.Popen([CHROME, "--headless=new", "--disable-gpu", "--remote-debugging-port=9333",
                             "--user-data-dir=" + os.path.join(tmp, "prof"), "about:blank"], stderr=subprocess.DEVNULL)
    try:
        wait_http("http://127.0.0.1:9333/json/version")
        tabs = json.load(urllib.request.urlopen("http://127.0.0.1:9333/json"))
        c = CDP([t for t in tabs if t["type"] == "page"][0]["webSocketDebuggerUrl"])
        c.call("Emulation.setDeviceMetricsOverride", width=390, height=1100, deviceScaleFactor=2, mobile=True)
        c.call("Page.enable"); c.call("DOM.enable")
        c.call("Page.navigate", url="file:///" + os.path.join(ROOT, "web", "index.html").replace("\\", "/")); time.sleep(2)
        node = c.call("DOM.querySelector", nodeId=c.call("DOM.getDocument")["root"]["nodeId"], selector="#file")
        c.call("DOM.setFileInputFiles", nodeId=node["nodeId"], files=[os.path.join(ROOT, "web-test", "fixtures", "photos", "face.jpg")])
        time.sleep(4)
        img = c.call("Page.captureScreenshot", format="png", captureBeyondViewport=False)
        with open(os.path.join(IMG, "upload-page.png"), "wb") as f:
            f.write(base64.b64decode(img["data"]))
    finally:
        proc.terminate()


def main():
    os.makedirs(IMG, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="status-")
    try:
        cad(tmp)
        page(tmp)
        shutil.copyfile(os.path.join(ROOT, "out", "face.png"), os.path.join(IMG, "face-preview.png"))
        shutil.copyfile(os.path.join(ROOT, "out", "dither-comparison-top-chroma1-bottom-chroma10.png"), os.path.join(IMG, "dither-comparison.png"))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("wrote", sorted(os.listdir(IMG)))


if __name__ == "__main__":
    sys.exit(main())
