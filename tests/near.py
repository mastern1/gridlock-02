#!/usr/bin/env python3
# near.py DIR DIR: how far the pictures of two runs of scenes.sh are apart. On a graphics card two runs of the same program differ by one step of 256 in a few
# pixels of a hundred thousand; more than that is a change. Exit code 1 if any pixel differs by more than 2.
import glob, sys
import numpy as np
from PIL import Image
a, b = sys.argv[1:3]; bad = n = 0
for f in sorted(glob.glob(a + "/*/*.png")):
    x, y = (np.asarray(Image.open(p).convert("RGB")).astype(int) for p in (f, f.replace(a, b, 1)))
    d = abs(x - y).max(2); n += 1; bad |= d.max() > 2
    if d.max(): print("%-22s differ %.4f%%  by more than 2: %.4f%%  more than 8: %.4f%%  at most %d" % (f[len(a) + 1:], *((d > k).mean() * 100 for k in (0, 2, 8)), d.max()))
print("%d pictures, %s" % (n, "DIFFERENT" if bad else "alike")); sys.exit(bool(bad))
