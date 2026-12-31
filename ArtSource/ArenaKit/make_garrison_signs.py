"""Stencilled plates of the garrison: python3 make_garrison_signs.py <a bold .ttf>. The force and its marks are invented."""
import os, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
F = lambda s: ImageFont.truetype(sys.argv[1], s); OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Textures'); rng = np.random.default_rng(4)
def plate(n, big, small, bg, ink, bar):
    i = Image.new('RGB', (1024, 512), bg); d = ImageDraw.Draw(i); f = F(210)
    while f.getlength(big) > 900: f = F(f.size - 6)
    d.text((56, 70), big, font=f, fill=ink); d.rectangle((60, 330, 964, 340), fill=ink); g = F(54); d.text((60, 366), small, font=g, fill=ink)
    for k in range(9): d.polygon([(700 + k * 44, 480), (722 + k * 44, 480), (752 + k * 44, 440), (730 + k * 44, 440)], fill=bar)
    for x in (330, 640): d.rectangle((x, 60, x + 9, 320), fill=bg)  # bridges of the stencil
    layer = lambda w: np.asarray(Image.fromarray((rng.random((w // 2, w)) * 255).astype('uint8')).resize((1024, 512), Image.BICUBIC), float) / 255
    a = np.asarray(i, float); n1 = layer(10) * .5 + layer(28) * .27 + layer(90) * .15 + layer(320) * .10; worn = np.clip((n1 - np.quantile(n1, .88)) * 26, 0, 1)
    y, x = np.mgrid[0:512, 0:1024]; edge = np.minimum(np.minimum(x, 1023 - x), np.minimum(y, 511 - y)); worn = np.maximum(worn, np.clip((n1 - .42) * 14, 0, 1) * np.clip(1 - edge / 26, 0, 1)); run = layer(10) * np.linspace(.0, .35, 512)[:, None]
    a = a * (1 - run[..., None]) + np.array([58, 38, 24]) * run[..., None]; a = a * (1 - worn[..., None] * .85) + np.array([44, 40, 36]) * worn[..., None] * .85
    Image.fromarray(a.astype('uint8')).save('%s/T_AK_Sign_Mil%d.png' % (OUT, n), optimize=True)
plate(1, 'SECTOR 07', 'NO MOVEMENT AFTER 21:00', (196, 192, 178), (22, 23, 24), (214, 84, 12)); plate(2, 'QC-114', 'QUARTER CONTROL  /  AIR UNIT', (214, 84, 12), (18, 18, 18), (232, 226, 210)); plate(3, 'KEEP CLEAR', 'AUTOMATIC FIRE WITHOUT WARNING', (30, 34, 35), (226, 220, 204), (214, 84, 12))
