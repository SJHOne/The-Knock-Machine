"""Gathers the rendered pieces into art/images, which is built into the plugin. Usage: pack.py rendered_folder"""
import sys, os
import numpy as np
from PIL import Image
src = sys.argv[1]; dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images"); os.makedirs(dst, exist_ok=True)
def load(n): i = Image.open(os.path.join(src, n + ".png")).convert("RGBA"); b = Image.new("RGBA", i.size, (0, 0, 0, 255)); b.alpha_composite(i); return b.convert("RGB")
load("window").save(os.path.join(dst, "window.jpg"), quality=91)           # twice the size of the window as designed
load("staves").save(os.path.join(dst, "staves.jpg"), quality=91)
def soft(i):                                                               # the shadow must end before the picture does
    w = i.width; p = np.array(i.convert("RGBA")).astype(float); d = np.minimum(np.arange(w), w - 1 - np.arange(w)) / (w * .16); f = np.clip(np.minimum(d[None, :], d[:, None]), 0, 1); solid = p[..., :3].max(2) > 12; p[..., 3] *= np.where(solid & (p[..., 3] > 200), 1, f * f * (3 - 2 * f)); return Image.fromarray(p.round().astype("uint8"))
soft(Image.open(os.path.join(src, "lever.png"))).save(os.path.join(dst, "lever.png"), optimize=True)
sheet = Image.new("RGBA", (96 * 71, 192))                                  # a row for each kind, from 105 degrees below the front to 105 above
for k in range(2):
    for i in range(71): sheet.paste(soft(Image.open(os.path.join(src, "peg%d_%02d.png" % (k, i)))), (96 * i, 96 * k))
sheet.save(os.path.join(dst, "pegs.png"), optimize=True)
