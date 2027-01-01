"""Draws the neon of the city: python3 make_city_signs.py <NotoSansCJK-Black.ttc>. Every brand and slogan is invented.
Font: Noto Sans CJK, SIL Open Font License. Only pictures of text are kept, not the font."""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
F = lambda s: ImageFont.truetype(sys.argv[1], s, index=0); OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Textures')
CY, MG, YE, OR, GR, VI, RE, WH, INK = (20, 225, 255), (255, 30, 130), (252, 230, 20), (255, 110, 20), (60, 255, 140), (140, 70, 255), (255, 40, 45), (240, 245, 250), (6, 7, 12)

class Art:
    def __init__(s, w, h, bg=INK): s.w, s.h, s.i = w, h, Image.new('RGB', (w, h), bg); s.d = ImageDraw.Draw(s.i)
    def fit(s, text, box, fill, glow=0, hollow=0):
        """Text as big as the box allows. hollow: only the outline, like bent tube."""
        x, y, w, h = box; size = 400; b = F(size).getbbox(text); size = int(size * min(w / (b[2] - b[0]), h / (b[3] - b[1]))); f = F(size); b = f.getbbox(text); at = (x + (w - b[2] + b[0]) / 2 - b[0], y + (h - b[3] + b[1]) / 2 - b[1])
        m = Image.new('L', (s.w, s.h)); d = ImageDraw.Draw(m); d.text(at, text, font=f, fill=255)
        if hollow: m = ImageChops.subtract(m, m.filter(ImageFilter.MinFilter(hollow * 2 + 1)))
        if glow: g = Image.new('RGB', (s.w, s.h), fill); s.i = ImageChops.screen(s.i, Image.composite(g, Image.new('RGB', (s.w, s.h)), m.filter(ImageFilter.GaussianBlur(glow)).point(lambda v: int(v * .8))))
        s.i.paste(Image.new('RGB', (s.w, s.h), tuple(min(255, int(c + (255 - c) * (.45 if hollow else 0))) for c in fill)), (0, 0), m); s.d = ImageDraw.Draw(s.i)
    def down(s, text, x, y, w, h, fill, **k):
        for n, c in enumerate(text): s.fit(c, (x, y + h * n / len(text), w, h / len(text) * .92), fill, **k)
    def ramp(s, a, b):
        for y in range(s.h): t = y / s.h; s.d.line((0, y, s.w, y), fill=tuple(int(p + (q - p) * t) for p, q in zip(a, b)))
    def save(s, name, lines=6):
        o = Image.new('RGB', (s.w, s.h), (255, 255, 255)); d = ImageDraw.Draw(o)
        if lines: [d.line((0, y, s.w, y), fill=(165, 165, 172)) for y in range(0, s.h, lines)]; [d.line((x, 0, x, s.h), fill=(200, 200, 206)) for x in range(0, s.w, lines)]
        ImageChops.multiply(s.i, o).save('%s/T_AK_Neo_%s.png' % (OUT, name), optimize=True)

def head(a, x, y, r, col, eye):
    """A face made of bars: skull, jaw, a visor."""
    for k in range(int(-r * 1.25), int(r * 1.5), max(6, r // 16)):
        t = k / r; w = r * (math.sqrt(max(0, 1 - (t / 1.25) ** 2)) * .92 if t < .2 else max(.25, .92 - (t - .2) * .5)); a.d.rectangle((x - w, y + k, x + w, y + k + max(3, r // 26)), fill=col)
    a.d.rounded_rectangle((x - r * 1.02, y - r * .28, x + r * 1.02, y + r * .12), r * .12, fill=INK); a.d.rounded_rectangle((x - r * .86, y - r * .18, x + r * .55, y + r * .0), r * .06, fill=eye)

a = Art(2048, 1024); a.ramp((30, 0, 60), (190, 10, 90)); [a.d.ellipse((1570 - r, 520 - r, 1570 + r, 520 + r), outline=YE, width=16) for r in (150, 235, 320, 405)]; a.d.ellipse((1470, 420, 1670, 620), fill=YE); a.d.ellipse((1810, 200, 1900, 290), fill=CY); a.fit('ORBIT', (90, 170, 980, 330), WH); a.fit('軌道コーラ', (90, 540, 980, 200), YE); a.fit('ZERO GRAVITY  ZERO REGRET', (90, 810, 980, 70), CY); a.save('Orbit')
a = Art(2048, 1024, (4, 30, 44)); head(a, 1500, 500, 330, CY, MG); a.fit('SLEEP IS', (100, 130, 1000, 210), WH); a.fit('A SUBSCRIPTION', (100, 380, 1000, 170), WH); a.d.rectangle((100, 640, 1100, 652), fill=MG); a.fit('眠りは月額制', (100, 700, 1000, 180), MG); a.save('Sleep')
a = Art(2048, 1024, (250, 225, 20)); [a.d.polygon([(x, 0), (x + 90, 0), (x - 420, 1024), (x - 510, 1024)], fill=(16, 16, 18)) for x in range(1690, 2900, 190)]; a.fit('KITE', (90, 130, 1050, 400), (16, 16, 18)); a.fit('空飛ぶタクシー', (90, 600, 1050, 170), (16, 16, 18)); a.fit('YOUR ROOF IN 4 MIN', (90, 850, 1050, 80), (200, 20, 40)); a.save('Kite')
a = Art(2048, 1024, (8, 6, 22)); a.fit('GRIN', (120, 110, 1800, 480), MG, 26, 9); a.fit('歯科  24H  義歯', (200, 690, 1640, 200), CY, 18, 5); a.d.rounded_rectangle((40, 40, 2008, 984), 60, outline=MG, width=12); a.save('Halo', 0)
a = Art(1024, 2048); a.ramp((10, 40, 70), (4, 6, 16)); head(a, 512, 720, 360, (255, 90, 60), CY); a.fit('MIRROR', (80, 1330, 864, 210), WH); a.fit('新しい顔', (80, 1580, 864, 210), (255, 90, 60)); a.fit('NEW FACE  SAME DEBT', (80, 1850, 864, 70), CY); a.save('Mirror')
a = Art(1024, 2048); a.ramp((110, 0, 150), (255, 90, 40)); [a.d.arc((512 - r, 700 - r, 512 + r, 700 + r), 20 + r // 6, 320 - r // 9, fill=WH if r % 160 else YE, width=26) for r in range(80, 480, 80)]; a.fit('BREATHE', (80, 1290, 864, 230), WH); a.fit('合成肺', (80, 1550, 864, 260), YE); a.fit('LUNG 9 OUT NOW', (80, 1880, 864, 70), WH); a.save('Lung')
for name, jp, en, c, e in (('Udon', 'うどん', 'UDON', OR, YE), ('Rooms', '空室有', 'ROOMS', CY, MG), ('Parts', '部品屋', 'PARTS', GR, WH), ('Tatt', '刺青', 'INK', MG, CY)):
    a = Art(512, 2048, (9, 9, 15)); a.d.rounded_rectangle((26, 26, 486, 2022), 40, outline=e, width=14); a.down(jp, 70, 100, 372, 1300, c, glow=16, hollow=0 if name in ('Udon', 'Parts') else 8); a.fit(en, (80, 1560, 352, 200), e, 12); a.d.rectangle((80, 1840, 432, 1860), fill=c); a.d.rectangle((80, 1890, 300, 1910), fill=c); a.save(name, 0)
