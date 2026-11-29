"""CONSTANTINE DRUMS - builds the interface skin from the Meta AI pictures in art_src/.
usage: python make_skin.py   -> Assets/skin_*.{jpg,png}
  bridge.jpg     Sidi M'Cid bridge at night          -> header banner
  engraving.jpg  engraved brass/copper dinanderie    -> frame bands + dark panel texture
  knob.jpg       engraved brass knob on black        -> knob.png (alpha, rotated by the UI)
  skin.jpg       derbouka goatskin head              -> pad.png (round drum head with copper rim)
"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'art_src')
out = os.path.join(root, 'Assets')
W, H, HEAD = 1200, 820, 118


def save_jpg(im, name, q=86):
    im.convert('RGB').save(os.path.join(out, name), quality=q, optimize=True)


# ---- header: bridge panorama, 2x for hi-dpi, darkened towards the left where the title sits
br = Image.open(os.path.join(src, 'bridge.jpg')).convert('RGB')
tw, th = W * 2, HEAD * 2
scale = tw / br.width
br2 = br.resize((tw, int(br.height * scale)), Image.LANCZOS)
top = int(br2.height * 0.18)
head = br2.crop((0, top, tw, top + th))
a = np.asarray(head).astype(np.float32) / 255.0
x = np.linspace(0, 1, tw)[None, :, None]
y = np.linspace(0, 1, th)[:, None, None]
shade = 0.25 + 0.75 * np.clip((x - 0.05) / 0.55, 0, 1) ** 1.4      # dark on the left (title)
shade = shade * (0.55 + 0.45 * (1 - y) ** 0.6)                             # darker at the bottom edge
a = a * shade
save_jpg(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)), 'skin_header.jpg', 84)

# ---- engraving: a bright band (frames) and a very dark texture (panels / background)
en = Image.open(os.path.join(src, 'engraving.jpg')).convert('RGB')
band = en.resize((1024, 576), Image.LANCZOS)
save_jpg(ImageEnhance.Contrast(band).enhance(1.1), 'skin_engrave.jpg', 82)
dark = ImageEnhance.Brightness(ImageEnhance.Color(band).enhance(0.6)).enhance(0.16)
save_jpg(dark.filter(ImageFilter.GaussianBlur(0.6)), 'skin_texture.jpg', 80)

# ---- knob: crop the brass disc, alpha outside, 2x size 256
kn = Image.open(os.path.join(src, 'knob.jpg')).convert('RGB')
k = np.asarray(kn).astype(np.float32)
lum = k.mean(2)
ys, xs = np.where(lum > 40)
cx, cy = (xs.min() + xs.max()) / 2, (ys.min() + ys.max()) / 2
r = max(xs.max() - xs.min(), ys.max() - ys.min()) / 2 * 0.985
box = (int(cx - r), int(cy - r), int(cx + r), int(cy + r))
disc = kn.crop(box).resize((256, 256), Image.LANCZOS).convert('RGBA')
mask = Image.new('L', (1024, 1024), 0)
ImageDraw.Draw(mask).ellipse((6, 6, 1018, 1018), fill=255)
disc.putalpha(mask.resize((256, 256), Image.LANCZOS))
disc.save(os.path.join(out, 'skin_knob.png'), optimize=True)

# ---- pad: round goatskin head inside a hammered copper rim (rim cut from the engraving)
sk = Image.open(os.path.join(src, 'skin.jpg')).convert('RGB')
S = 256
c = sk.crop((int(sk.width * 0.12), int(sk.height * 0.12), int(sk.width * 0.88), int(sk.height * 0.88))).resize((S, S), Image.LANCZOS)
c = ImageEnhance.Brightness(c).enhance(0.92)
pad = Image.new('RGBA', (S, S), (0, 0, 0, 0))
rim = band.crop((300, 100, 300 + 400, 100 + 400)).resize((S, S), Image.LANCZOS).convert('RGBA')
m_out = Image.new('L', (S * 4, S * 4), 0)
ImageDraw.Draw(m_out).ellipse((4, 4, S * 4 - 4, S * 4 - 4), fill=255)
m_out = m_out.resize((S, S), Image.LANCZOS)
rim.putalpha(m_out)
pad.alpha_composite(rim)
inner = int(S * 0.085)
m_in = Image.new('L', (S * 4, S * 4), 0)
ImageDraw.Draw(m_in).ellipse((inner * 4, inner * 4, (S - inner) * 4, (S - inner) * 4), fill=255)
m_in = m_in.resize((S, S), Image.LANCZOS)
skin = c.convert('RGBA')
# soft shading so the skin looks stretched over the rim
sh = Image.new('L', (S, S), 0)
ImageDraw.Draw(sh).ellipse((inner, inner, S - inner, S - inner), fill=255)
sh = sh.filter(ImageFilter.GaussianBlur(S * 0.06))
skin = Image.composite(skin, Image.new('RGBA', (S, S), (60, 35, 15, 255)), sh)
skin.putalpha(m_in)
pad.alpha_composite(skin)
pad.save(os.path.join(out, 'skin_pad.png'), optimize=True)

for f in sorted(os.listdir(out)):
    if f.startswith('skin_'):
        print(f, os.path.getsize(os.path.join(out, f)) // 1024, 'KB')
