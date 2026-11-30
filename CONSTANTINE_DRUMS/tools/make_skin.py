"""CONSTANTINE DRUMS - builds the kit banners from the Meta AI pictures in art_src/.
usage: python make_skin.py   -> Assets/banner_<kit>.jpg

art_src/kit<N>_<name>.jpg are photographs of Algerian crafts generated with Meta AI (Constantine copper tray,
Oran zellige, Kabyle silver jewel, Chaoui carpet, diwane cowrie beadwork, Tuareg silver, Tlemcen carved plaster,
modern carbon star). The object is moved to the right of a wide banner; the left stays dark for the kit name.
"""
import glob, os
import numpy as np
from PIL import Image

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'art_src')
out = os.path.join(root, 'Assets')
BW, BH = 2336, 360          # 2x of the 1168 x 180 banner
BG = np.array([16, 17, 19], np.float32)

for f in sorted(glob.glob(os.path.join(src, 'kit*_*.jpg'))):
    idx = int(os.path.basename(f)[3])
    im = Image.open(f).convert('RGB')
    # the object fills ~85% of the picture height: scale it to slightly overfill the banner
    s = BH * 2.5 / im.height
    im = im.resize((int(im.width * s), int(im.height * s)), Image.LANCZOS)
    a = np.asarray(im).astype(np.float32)
    canvas = np.ones((BH, BW, 3), np.float32) * BG
    cx = int(BW * 0.74)                                    # object centre at 70% of the width
    x0 = cx - im.width // 2
    y0 = (BH - im.height) // 2
    w = im.width
    fade = np.ones(w, np.float32)
    edge = int(w * 0.16)
    fade[:edge] = np.linspace(0, 1, edge) ** 1.6
    fade[-edge:] = np.linspace(1, 0, edge) ** 1.6
    xs, xe = max(0, x0), min(BW, x0 + w)
    ys, ye = max(0, y0), min(BH, y0 + im.height)
    patch = a[ys - y0:ye - y0, xs - x0:xe - x0]
    m = fade[xs - x0:xe - x0][None, :, None]
    canvas[ys:ye, xs:xe] = canvas[ys:ye, xs:xe] * (1 - m) + patch * m
    x = np.linspace(0, 1, BW)[None, :, None]
    y = np.linspace(-1, 1, BH)[:, None, None]
    canvas = BG + (canvas - BG) * np.clip((x - 0.30) / 0.28, 0, 1)
    canvas = BG + (canvas - BG) * (1 - 0.35 * np.abs(y) ** 3)
    Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)).save(os.path.join(out, f'banner_{idx}.jpg'), quality=86, optimize=True)
    print('banner', idx, os.path.basename(f))
