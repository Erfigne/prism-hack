"""Downloads and builds the binary assets of Prism Hack (fonts, licenses, logo).

Run from the repository root:  python tools/prepare_assets.py
Needs: pip install fonttools pillow
"""
import glob
import os
import re
import subprocess
import sys
import urllib.request

from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools import subset

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "resources")
LIC = os.path.join(ROOT, "licenses")
TMP = os.path.join(ROOT, "build-assets")
os.makedirs(RES, exist_ok=True)
os.makedirs(LIC, exist_ok=True)
os.makedirs(TMP, exist_ok=True)

URLS = {
    "InterVar.ttf": "https://raw.githubusercontent.com/google/fonts/main/ofl/inter/Inter%5Bopsz,wght%5D.ttf",
    "fa-solid-900.ttf": "https://raw.githubusercontent.com/FortAwesome/Font-Awesome/6.x/webfonts/fa-solid-900.ttf",
    "Inter-OFL.txt": "https://raw.githubusercontent.com/google/fonts/main/ofl/inter/OFL.txt",
    "FontAwesome-LICENSE.txt": "https://raw.githubusercontent.com/FortAwesome/Font-Awesome/6.x/LICENSE.txt",
}


def fetch(name):
    path = os.path.join(TMP, name)
    if not os.path.exists(path):
        print("downloading", URLS[name])
        urllib.request.urlretrieve(URLS[name], path)
    return path


def do_subset(src, dst, unicodes, keep_layout):
    opts = subset.Options()
    opts.layout_features = ["*"] if keep_layout else []
    opts.hinting = False
    font = TTFont(src)
    sub = subset.Subsetter(opts)
    sub.populate(unicodes=unicodes)
    sub.subset(font)
    font.save(dst)


# ---- Inter (static weights, Latin only)
latin = list(range(0x20, 0x7F)) + list(range(0xA0, 0x100)) + [0x2018, 0x2019, 0x201C, 0x201D, 0x2026, 0x20AC, 0x00B7]
for weight, name in [(500, "Inter-Medium.ttf"), (700, "Inter-Bold.ttf")]:
    var = TTFont(fetch("InterVar.ttf"))
    inst = instancer.instantiateVariableFont(var, {"wght": weight, "opsz": 14})
    tmp = os.path.join(TMP, name)
    inst.save(tmp)
    do_subset(tmp, os.path.join(RES, name), latin, True)

# ---- Font Awesome (only the icons used in the code)
header = open(os.path.join(ROOT, "src", "ui", "IconsFontAwesome6.h"), encoding="utf-8").read()
codes = dict(re.findall(r'#define (ICON_FA_[A-Z0-9_]+) "[^"]*"\s*// U\+([0-9a-fA-F]+)', header))
used = set()
for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
    used |= set(re.findall(r"ICON_FA_[A-Z0-9_]+", open(f, encoding="utf-8").read()))
missing = sorted(u for u in used if u not in codes)
if missing:
    sys.exit("icons missing from IconsFontAwesome6.h: " + ", ".join(missing))
do_subset(fetch("fa-solid-900.ttf"), os.path.join(RES, "fa-solid-900.ttf"),
          [int(codes[u], 16) for u in used], False)

# ---- licenses
for name in ["Inter-OFL.txt", "FontAwesome-LICENSE.txt"]:
    with open(fetch(name), "rb") as s, open(os.path.join(LIC, name), "wb") as d:
        d.write(s.read())

# ---- logo
subprocess.check_call([sys.executable, os.path.join(ROOT, "tools", "make_logo.py"), os.path.join(ROOT, "logo.png")])
print("assets ready")
