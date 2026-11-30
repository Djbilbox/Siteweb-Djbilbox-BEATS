"""CONSTANTINE DRUMS - builds the interface pictures from the Meta AI images in art_src/.
usage: python make_skin.py
  art_src/bridge.jpg       Sidi M'Cid bridge of Constantine at night  -> Assets/banner.jpg (2x, 2336 x 352)
  art_src/logo_chrome.jpg  3D chrome HUMPIRE PLUGINS logo on black   -> Assets/logo.png (alpha, cropped)
"""
import os
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'art_src')
out = os.path.join(root, 'Assets')

# ---- banner: the bridge band, darker on the left for the title
BW, BH = 2336, 352
br = Image.open(os.path.join(src, 'bridge.jpg')).convert('RGB')
s = BW / br.width
br = br.resize((BW, int(br.height * s)), Image.LANCZOS)
top = int(br.height * 0.16)
band = np.asarray(br.crop((0, top, BW, top + BH))).astype(np.float32) / 255.0
x = np.linspace(0, 1, BW)[None, :, None]
y = np.linspace(0, 1, BH)[:, None, None]
shade = 0.22 + 0.78 * np.clip((x - 0.08) / 0.5, 0, 1) ** 1.3
shade = shade * (0.75 + 0.25 * (1 - np.abs(y - 0.45) * 1.6).clip(0, 1))
img = Image.fromarray((np.clip(band * shade, 0, 1) * 255).astype(np.uint8))
img.save(os.path.join(out, 'banner.jpg'), quality=88, optimize=True)

# ---- logo: key out the black background
lg = Image.open(os.path.join(src, 'logo_chrome.jpg')).convert('RGB')
a = np.asarray(lg).astype(np.float32)
lum = a.max(axis=2)
mask = lum > 26
mask = ndimage.binary_closing(mask, iterations=3)
mask = ndimage.binary_fill_holes(mask)
mask = ndimage.binary_opening(mask, iterations=1)
lab, n = ndimage.label(mask)
sizes = ndimage.sum(mask, lab, range(1, n + 1))
keep = np.isin(lab, [i + 1 for i, sz in enumerate(sizes) if sz > 400])
alpha = Image.fromarray((keep * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))
soft = np.clip((lum - 6) / 30, 0, 1)                      # glow edges stay soft
al = np.maximum(np.asarray(alpha).astype(np.float32) / 255.0, soft * 0.6)
rgba = np.dstack([a, al * 255]).astype(np.uint8)
im = Image.fromarray(rgba, 'RGBA')
ys, xs = np.where(al > 0.1)
im = im.crop((max(0, xs.min() - 8), max(0, ys.min() - 8), min(im.width, xs.max() + 8), min(im.height, ys.max() + 8)))
h = 120
im = im.resize((int(im.width * h / im.height), h), Image.LANCZOS)
im.save(os.path.join(out, 'logo.png'), optimize=True)
print('banner', img.size, 'logo', im.size)
