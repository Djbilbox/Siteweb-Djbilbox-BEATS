"""Inno Setup wizard images for CONSTANTINE DRUMS, from a capture of the interface (ArTest --ui).
usage: python make_art.py <page0.png> <logo.png> <CinzelBold.ttf> <InterBold.ttf>   -> art/*.bmp
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ui = Image.open(sys.argv[1]).convert('RGB')
logo = Image.open(sys.argv[2]).convert('RGBA')
cinzel, inter = sys.argv[3], sys.argv[4]
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'art')
os.makedirs(out, exist_ok=True)
GOLD, GREEN, BG = (222, 188, 115), (35, 210, 123), (7, 9, 10)

big = (410, 797)
side = Image.new('RGBA', big, BG + (255,))
# the pattern bank and MIDI view of the interface, tilted down the panel
crop = ui.crop((518, 84, 1184, 642)).resize((560, 469), Image.LANCZOS).convert('RGBA')
crop = crop.rotate(8, resample=Image.BICUBIC, expand=True)
side.alpha_composite(crop, (-60, 300))
shade = Image.new('RGBA', big, (0, 0, 0, 0))
d = ImageDraw.Draw(shade)
for y in range(big[1]):
    a = 0
    if y < 420:
        a = int(255 * min(1, (420 - y) / 160))
    if y > big[1] - 220:
        a = max(a, int(240 * ((y - (big[1] - 220)) / 220) ** 1.2))
    d.line([(0, y), (big[0], y)], fill=BG + (a,))
side = Image.alpha_composite(side, shade)
glow = Image.new('RGBA', big, (0, 0, 0, 0))
ImageDraw.Draw(glow).ellipse((-120, -160, 530, 260), fill=GREEN + (40,))
side = Image.alpha_composite(side, glow.filter(ImageFilter.GaussianBlur(60)))
dr = ImageDraw.Draw(side)
lw = 300
lg = logo.resize((lw, int(logo.height * lw / logo.width)), Image.LANCZOS)
side.alpha_composite(lg, ((big[0] - lw) // 2, 60))
f1 = ImageFont.truetype(cinzel, 50)
dr.text((big[0] // 2, 222), 'CONSTANTINE', font=f1, fill=GOLD, anchor='mm')
dr.text((big[0] // 2, 278), 'DRUMS', font=f1, fill=GOLD, anchor='mm')
dr.line([(120, 318), (290, 318)], fill=GREEN, width=2)

dr.text((big[0] // 2, big[1] - 60), '104 STYLES  ·  1352 MIDI PATTERNS', font=ImageFont.truetype(inter, 17), fill=(150, 160, 155), anchor='mm')
side = side.convert('RGB')

for w, h in [(164, 314), (192, 386), (246, 459), (273, 556), (328, 604), (355, 700), (410, 797)]:
    im = side.resize((w, int(big[1] * w / big[0])), Image.LANCZOS)
    canvas = Image.new('RGB', (w, h), BG)
    canvas.paste(im, (0, (h - im.height) // 2))
    canvas.save(os.path.join(out, f'wizard_{w}x{h}.bmp'))
for w, h in [(55, 58), (64, 68), (83, 80), (92, 97), (110, 106), (119, 123), (138, 140)]:
    canvas = Image.new('RGB', (w, h), BG)
    lw2 = w - 6
    sm = logo.resize((lw2, max(1, int(logo.height * lw2 / logo.width))), Image.LANCZOS)
    canvas.paste(sm, ((w - lw2) // 2, (h - sm.height) // 2), sm)
    canvas.save(os.path.join(out, f'small_{w}x{h}.bmp'))
side.save(os.path.join(out, 'preview.png'))
print('art written to', out)
