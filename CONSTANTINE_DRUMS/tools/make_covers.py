"""CONSTANTINE DRUMS - store covers (Gumroad / site) from the Meta AI pictures and real interface captures.
usage: python make_covers.py <ui dir (ArTest --ui ... 2)> <ui dir of a second style> <out dir>
  cover_main_1920x1080.jpg  studio photo (art_src/cover_studio.jpg) with the plug-in on the green screen
  8_cover_1280x720.png      the same, store size
  9_cover_interface_1280x720.png   the PLAYER page on the Constantine bridge
  10_cover_kit_1280x720.png        the KIT page on the Constantine bridge
  7_thumbnail_600x600.png / thumbnail_1200.png   square
No price on any cover.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageEnhance
from scipy import ndimage

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'art_src')
ui_dir, ui2_dir, out = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(out, exist_ok=True)
CINZEL = os.path.join(root, 'Assets', 'CinzelBold.ttf')
INTER = os.path.join(root, 'Assets', 'InterBold.ttf')
GOLD_TOP, GOLD_BOT = (246, 226, 170), (198, 150, 74)
logo = Image.open(os.path.join(root, 'Assets', 'logo.png')).convert('RGBA')


def gold_text(img, xy, text, size, anchor='mm', spacing=0.08, font=CINZEL):
    """gold gradient lettering with a soft shadow, letter-spaced"""
    f = ImageFont.truetype(font, size)
    chars = list(text)
    widths = [f.getlength(c) for c in chars]
    total = sum(widths) + spacing * size * (len(chars) - 1)
    asc, desc = f.getmetrics()
    w, h = int(total) + 4, asc + desc + 4
    mask = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(mask)
    x = 2
    for c, cw in zip(chars, widths):
        d.text((x, 2), c, font=f, fill=255)
        x += cw + spacing * size
    grad = Image.new('RGB', (w, h))
    gd = ImageDraw.Draw(grad)
    for yy in range(h):
        t = yy / max(1, h - 1)
        gd.line([(0, yy), (w, yy)], fill=tuple(int(GOLD_TOP[i] * (1 - t) + GOLD_BOT[i] * t) for i in range(3)))
    if anchor == 'mm':
        x0, y0 = int(xy[0] - w / 2), int(xy[1] - h / 2)
    else:
        x0, y0 = int(xy[0]), int(xy[1] - h / 2)
    shadow = Image.new('RGBA', img.size, (0, 0, 0, 0))
    shadow.paste((0, 0, 0, 200), (x0 + 3, y0 + 4), mask)
    img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(size * 0.08)))
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    layer.paste(grad, (x0, y0), mask)
    img.alpha_composite(layer)


def spaced(img, xy, text, size, fill=(232, 228, 220), spacing=0.3, anchor='mm'):
    f = ImageFont.truetype(INTER, size)
    total = sum(f.getlength(c) for c in text) + spacing * size * (len(text) - 1)
    x = xy[0] - total / 2 if anchor == 'mm' else xy[0]
    d = ImageDraw.Draw(img)
    for c in text:
        d.text((x, xy[1]), c, font=f, fill=fill, anchor='lm')
        x += f.getlength(c) + spacing * size


def put_logo(img, cx, cy, height):
    lw = int(logo.width * height / logo.height)
    lg = logo.resize((lw, height), Image.LANCZOS)
    img.alpha_composite(lg, (int(cx - lw / 2), int(cy - height / 2)))


# ------------------------------------------------------------- 1. studio photo with the plug-in on screen
photo = Image.open(os.path.join(src, 'cover_studio.jpg')).convert('RGB')
a = np.asarray(photo).astype(int)
g = (a[:, :, 1] > 140) & (a[:, :, 1] > a[:, :, 0] + 60) & (a[:, :, 1] > a[:, :, 2] + 60)
lab, n = ndimage.label(g)
k = int(np.argmax(ndimage.sum(g, lab, range(1, n + 1)))) + 1
ys, xs = np.where(lab == k)
x0, x1, y0, y1 = xs.min() - 2, xs.max() + 3, ys.min() - 2, ys.max() + 3
sw, sh = x1 - x0, y1 - y0
ui = Image.open(os.path.join(ui_dir, 'page0.png')).convert('RGB')
screen = Image.new('RGB', (sw, sh), (11, 12, 14))
s = min(sw / ui.width, sh / ui.height)
uis = ui.resize((int(ui.width * s), int(ui.height * s)), Image.LANCZOS)
screen.paste(uis, ((sw - uis.width) // 2, (sh - uis.height) // 2))
screen = ImageEnhance.Brightness(screen).enhance(1.05)
comp = photo.copy()
comp.paste(screen, (x0, y0))
# monitor glow onto the desk and a faint glass reflection
glow = Image.new('RGBA', comp.size, (0, 0, 0, 0))
ImageDraw.Draw(glow).rectangle((x0 - 30, y0 - 20, x1 + 30, y1 + 40), fill=(214, 168, 92, 46))
comp = Image.alpha_composite(comp.convert('RGBA'), glow.filter(ImageFilter.GaussianBlur(60)))
refl = Image.new('RGBA', comp.size, (0, 0, 0, 0))
ImageDraw.Draw(refl).polygon([(x0, y0), (x0 + sw * 0.35, y0), (x0 + sw * 0.15, y1), (x0, y1)], fill=(255, 255, 255, 14))
comp = Image.alpha_composite(comp, refl)
comp.paste(Image.fromarray(np.asarray(comp)[y0:y1, x0:x1]), (x0, y0))  # keep the screen itself crisp

W, H = comp.size
shade = Image.new('RGBA', comp.size, (0, 0, 0, 0))
sd = ImageDraw.Draw(shade)
for yy in range(int(H * 0.34)):
    sd.line([(0, yy), (W, yy)], fill=(0, 0, 0, int(215 * (1 - yy / (H * 0.34)) ** 1.2)))
comp = Image.alpha_composite(comp, shade)
put_logo(comp, W / 2, int(H * 0.065), int(H * 0.07))
gold_text(comp, (W / 2, int(H * 0.175)), 'CONSTANTINE DRUMS', int(H * 0.095))
spaced(comp, (W / 2, int(H * 0.262)), 'ALGERIAN DRUM MACHINE  ·  104 STYLES  ·  1352 MIDI PATTERNS', int(H * 0.022))
main = comp.convert('RGB').resize((1920, 1080), Image.LANCZOS)
main.save(os.path.join(out, 'cover_main_1920x1080.jpg'), quality=92)
main.resize((1280, 720), Image.LANCZOS).save(os.path.join(out, '8_cover_1280x720.png'))

# ------------------------------------------------------------- 2/3. interface pages on the bridge
bridge = Image.open(os.path.join(src, 'bridge.jpg')).convert('RGB')


def bridge_bg(w, h):
    b = bridge.resize((int(bridge.width * h / bridge.height), h), Image.LANCZOS)
    if b.width < w:
        b = bridge.resize((w, int(bridge.height * w / bridge.width)), Image.LANCZOS)
    b = b.crop(((b.width - w) // 2, (b.height - h) // 2, (b.width - w) // 2 + w, (b.height - h) // 2 + h))
    b = ImageEnhance.Brightness(b.filter(ImageFilter.GaussianBlur(3))).enhance(0.55)
    return b.convert('RGBA')


def ui_cover(page, fname, line):
    W2, H2 = 1920, 1080
    bg = bridge_bg(W2, H2)
    shot = Image.open(page).convert('RGBA')
    py = int(H2 * 0.255)
    uw = int(min(W2 * 0.70, (H2 - py - 36) * shot.width / shot.height))
    shot = shot.resize((uw, int(shot.height * uw / shot.width)), Image.LANCZOS)
    m = Image.new('L', shot.size, 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, shot.width - 1, shot.height - 1), radius=18, fill=255)
    shot.putalpha(m)
    px = (W2 - uw) // 2
    sh_ = Image.new('RGBA', bg.size, (0, 0, 0, 0))
    ImageDraw.Draw(sh_).rounded_rectangle((px + 10, py + 24, px + uw + 10, py + shot.height + 24), radius=20, fill=(0, 0, 0, 210))
    bg = Image.alpha_composite(bg, sh_.filter(ImageFilter.GaussianBlur(28)))
    bg.alpha_composite(shot, (px, py))
    put_logo(bg, W2 / 2, 62, 66)
    gold_text(bg, (W2 / 2, 150), 'CONSTANTINE DRUMS', 84)
    spaced(bg, (W2 / 2, 222), line, 22)
    bg.convert('RGB').resize((1280, 720), Image.LANCZOS).save(os.path.join(out, fname))


ui_cover(os.path.join(ui2_dir, 'page0.png'), '9_cover_interface_1280x720.png', '8 KITS  ·  INTROS, GROOVES, FILLS, BREAKS & ENDINGS  ·  DRAG & DROP MIDI')
ui_cover(os.path.join(ui_dir, 'page1.png'), '10_cover_kit_1280x720.png', 'REAL PERCUSSION  ·  16 OUTPUTS  ·  VST3 / AU  ·  WINDOWS & MAC')

# ------------------------------------------------------------- 4. square thumbnail
sq = Image.open(os.path.join(out, 'cover_main_1920x1080.jpg')).convert('RGB')
sq = photo.copy() if False else Image.open(os.path.join(src, 'cover_studio.jpg')).convert('RGB')
S = sq.height
sqc = Image.fromarray(np.asarray(comp.convert('RGB'))).crop(((W - S) // 2, 0, (W - S) // 2 + S, S))
t = sqc.convert('RGBA')
# redo the title bigger for the square
cover_sq = Image.alpha_composite(t, Image.new('RGBA', t.size, (0, 0, 0, 0)))
base = Image.fromarray(np.asarray(photo)).crop(((W - S) // 2, 0, (W - S) // 2 + S, S)).convert('RGBA')
# re-use the composited screen (no text) for the square: rebuild without text
clean = photo.copy()
clean.paste(screen, (x0, y0))
clean = clean.crop(((W - S) // 2, 0, (W - S) // 2 + S, S)).convert('RGBA')
sh2 = Image.new('RGBA', clean.size, (0, 0, 0, 0))
d2 = ImageDraw.Draw(sh2)
for yy in range(int(S * 0.36)):
    d2.line([(0, yy), (S, yy)], fill=(0, 0, 0, int(225 * (1 - yy / (S * 0.36)) ** 1.1)))
clean = Image.alpha_composite(clean, sh2)
put_logo(clean, S / 2, int(S * 0.075), int(S * 0.085))
gold_text(clean, (S / 2, int(S * 0.19)), 'CONSTANTINE', int(S * 0.088), spacing=0.05)
gold_text(clean, (S / 2, int(S * 0.285)), 'DRUMS', int(S * 0.088), spacing=0.05)
clean.convert('RGB').resize((1200, 1200), Image.LANCZOS).save(os.path.join(out, 'thumbnail_1200.png'))
clean.convert('RGB').resize((600, 600), Image.LANCZOS).save(os.path.join(out, '7_thumbnail_600x600.png'))
print('covers written to', out)
