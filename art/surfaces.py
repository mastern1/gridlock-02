# Turns photographed CC0 surfaces into what the game reads: assets/surfaces/<nn>_<name>_c.jpg and _n.jpg.
#   python3 art/surfaces.py FOLDER     (FOLDER: where the 1K originals are, sources and licence in assets/surfaces/SOURCES.md)
# _c: colour relative to the average of the material (x 0.4, sRGB), because every building keeps the colour the game gives it. For bricks,
#     bricks and mortar each relative to their own average.  _n: red, green: normal (OpenGL); blue: roughness, for bricks how much of it is mortar.
import sys, os, glob
import numpy as np
from scipy.ndimage import grey_closing
from PIL import Image, ImageFilter
SRC = sys.argv[1]; OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../assets/surfaces")
# name, how much uneven light to take out, how much of the photo's own colour differences to keep, for bricks: pixels wider than a joint
LIST = [("asphalt_04", .75, .6, 0), ("asphalt_02", .7, .5, 0), ("Concrete047A", .75, .12, 0), ("red_brick", .5, .9, 30), ("brick_wall_006", .5, .9, 15), ("brick_wall_09", .6, .9, 12),
        ("Marble012", .3, .8, 0), ("Marble016", .3, .8, 0), ("Granite002A", .5, .8, 0), ("Concrete048", .6, .7, 0),
        ("weathered_brown_planks", .5, .7, 0), ("plywood", .6, .8, 0), ("bark_willow", .5, .8, 0), ("green_metal_rust", .4, .35, 0), ("denim_fabric", .5, .4, 0), ("jogging_melange", .6, .2, 0), ("bitumen", .4, .6, 0)]
def find(n, kinds):
    for k in kinds:
        f = glob.glob("%s/**/%s_%s.jpg" % (SRC, n, k), recursive=True)
        if f: return Image.open(f[0])
    raise SystemExit("missing %s %s" % (n, kinds))
arr = lambda im, mode: np.asarray(im.convert(mode).resize((1024, 1024), Image.LANCZOS), np.float32)/255
lin = lambda c: np.where(c <= .04045, c/12.92, ((c+.055)/1.055)**2.4)
srgb = lambda c: np.where(c <= .0031308, c*12.92, 1.055*np.clip(c, 1e-9, 1)**(1/2.4)-.055)
def blur(a, r):  # wraps round the edges, so that the tile stays seamless
    f = np.fft.fft2(a, axes=(0, 1)); k = np.fft.fftfreq(1024)[:, None]**2+np.fft.fftfreq(1024)[None]**2
    g = np.exp(-2*(np.pi*r)**2*k); return np.real(np.fft.ifft2(f*(g[..., None] if a.ndim == 3 else g), axes=(0, 1)))
W = np.array([.25, .66, .09])
for i, (n, flat, hue, brick) in enumerate(LIST):
    c = lin(arr(find(n, ("diff", "1K-JPG_Color")), "RGB")); nor = arr(find(n, ("nor", "1K-JPG_NormalGL")), "RGB"); ro = arr(find(n, ("rough", "1K-JPG_Roughness")), "L")
    L = c @ W; low = blur(L, 90); c = c*((low.mean()/low)**flat)[..., None]
    third = ro
    if brick:
        d = find(n, ("disp",)); d = np.asarray(d, np.float32); d = d if d.ndim == 2 else d[..., 0]; d = d/d.max()
        d = np.asarray(Image.fromarray(d).resize((1024, 1024), Image.LANCZOS)); d = grey_closing(d, brick, mode="wrap")-d  # only what is narrower than a brick: joints, not bricks that lie deeper
        h, e = np.histogram(d, 256); m = (e[1:]+e[:-1])/2; w = np.cumsum(h)/h.sum(); mu = np.cumsum(h*m)/h.sum(); s = (mu[-1]*w-mu)**2/np.maximum(w*(1-w), 1e-6); t = m[np.argmax(s)]*.85  # Otsu
        k = np.clip((d-t)/(.5*d.std())+.5, 0, 1); k = blur(k, .8); third = k
        mean = lambda q: (c*q[..., None]).sum((0, 1))/q.sum()
        rel = c/mean(1-k)*(1-k)[..., None]+c/mean(k)*k[..., None]; print("  mortar %.0f%%" % (100*k.mean()))
    else: rel = c/c.mean((0, 1))
    g = (rel @ W)[..., None]; rel = g+(rel-g)*hue
    Image.fromarray((srgb(np.clip(rel*.4, 0, 1))*255+.5).astype(np.uint8)).save("%s/%02d_%s_c.jpg" % (OUT, i, n.lower()), quality=86, optimize=True)
    Image.fromarray((np.clip(np.dstack([nor[..., 0], nor[..., 1], third]), 0, 1)*255+.5).astype(np.uint8)).save("%s/%02d_%s_n.jpg" % (OUT, i, n.lower()), quality=85, subsampling=0, optimize=True)
    print(i, n, "clipped %.1f%%" % (100*(rel*.4 > 1).any(-1).mean()), "rough %.2f" % ro.mean(), "normal %.3f" % np.abs(nor[..., :2]-.5).mean())
