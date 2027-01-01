"""Big loud murals for the walls: python3 make_graffiti.py <Anton.ttf> <ArchivoBlack.ttf> [out]. Words, creatures and colours are our own.
Every picture has a see-through ground. Drawn at double size: letters are bent one by one, then outline, block shadow, dots, shine, drips, spray."""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
TALL, FAT = sys.argv[1], sys.argv[2]; OUT = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Textures'); W, H = 2048, 1024
INK = (12, 10, 18); HOT, ACID, CYAN, VIOLET, SUN, BONE, RED, MINT = (255, 28, 122), (190, 255, 20), (20, 220, 255), (120, 50, 255), (255, 196, 20), (250, 242, 226), (255, 62, 36), (40, 255, 170)
def grow(m, r):
    """A mask made r wider all round."""
    a = m.filter(ImageFilter.GaussianBlur(r * .62)); return a.point(lambda v: 255 if v > 26 else 0).filter(ImageFilter.GaussianBlur(1.2))
def over(im, color, mask): im.paste(Image.new('RGBA', im.size, (*color, 255)), (0, 0), mask); return im
def put(im, color, mask, alpha=1.0):
    l = Image.new('RGBA', im.size, (*color, 0)); l.putalpha(mask.point(lambda v: int(v * alpha))); im.alpha_composite(l)
def noise(seed, n, size=(W, H)): r = np.random.default_rng(seed); return Image.fromarray((r.random((max(2, n * size[1] // size[0]), n)) * 255).astype('uint8')).resize(size, Image.BICUBIC)
def dots(size, step, falloff, turn=.5):
    """Comic print dots that shrink along falloff(x, y)."""
    w, h = size; y, x = np.mgrid[0:h, 0:w].astype(np.float32); c, s = math.cos(turn), math.sin(turn); u, v = (x * c + y * s) / step, (-x * s + y * c) / step; d = np.hypot(u - np.round(u), v - np.round(v)); return Image.fromarray((np.clip((falloff(x / w, y / h) * .62 - d) * step * .7, 0, 1) * 255).astype('uint8'))
def spray(im, seed, color, spots, alpha=.9):
    """Fog of paint with specks round it."""
    m = Image.new('L', im.size, 0); d = ImageDraw.Draw(m); r = random.Random(seed)
    for x, y, k in spots: d.ellipse((x - k, y - k * .7, x + k, y + k * .7), fill=255)
    m = m.filter(ImageFilter.GaussianBlur(46)); n = np.asarray(noise(seed, 90), np.float32) / 255; m = Image.fromarray((np.clip(np.asarray(m, np.float32) / 255 * 1.5 - n * .55, 0, 1) * 255).astype('uint8')); put(im, color, m, alpha); m = Image.new('L', im.size, 0); d = ImageDraw.Draw(m)
    for x, y, k in spots:
        for _ in range(160): a, q = r.uniform(0, math.tau), abs(r.gauss(0, .5)) + .6; s = r.choice((1, 2, 2, 3, 5, 9)) * 1.0; X, Y = x + math.cos(a) * k * q * 1.25, y + math.sin(a) * k * q * .85; d.ellipse((X - s, Y - s, X + s, Y + s), fill=255)
    put(im, color, m, alpha)
def drips(im, mask, seed, color, n=16, long=230):
    a = np.asarray(mask) > 128; r = random.Random(seed); m = Image.new('L', im.size, 0); d = ImageDraw.Draw(m); xs = np.where(a.any(0))[0]
    for _ in range(n):
        x = int(r.choice(xs)); y = int(np.where(a[:, x])[0].max()) - 8; l = r.uniform(.15, 1) ** 2 * long; w = r.choice((4, 5, 7, 9)); d.line((x, y, x, y + l), fill=255, width=w); d.ellipse((x - w * .8, y + l - w, x + w * .8, y + l + w * 1.3), fill=255)
    put(im, color, m)
def word(text, font, size, seed, box, wild=1.0, squash=1.0, overlap=.10, arc=0.0):
    """One mask for all letters, each bent its own way, and the single letters."""
    r = random.Random(seed); f = ImageFont.truetype(font, size); L = []
    for ch in text:
        if ch == ' ': L.append(None); continue
        b = f.getbbox(ch); p = 120; g = Image.new('L', (b[2] - b[0] + 2 * p, int((b[3] - b[1]) + 2 * p)), 0); ImageDraw.Draw(g).text((p - b[0], p - b[1]), ch, font=f, fill=255); w, h = g.size; k = wild
        q = [(r.uniform(-.10, .16) * w * k, r.uniform(-.06, .16) * h * k), (r.uniform(-.14, .10) * w * k, h + r.uniform(-.06, .10) * h * k), (w + r.uniform(-.10, .16) * w * k, h + r.uniform(-.10, .10) * h * k), (w + r.uniform(-.12, .12) * w * k, r.uniform(-.06, .12) * h * k)]
        g = g.transform((w, h), Image.QUAD, [c for pt in q for c in pt], Image.BICUBIC).rotate(r.uniform(-7, 7) * wild, expand=True, resample=Image.BICUBIC); bb = g.point(lambda v: 255 if v > 90 else 0).getbbox(); L.append(g.crop(bb))
    gap = size * .32; total = sum(g.width * (1 - overlap) if g else gap for g in L); tall = max(g.height for g in L if g); x0, y0, x1, y1 = box; k = min((x1 - x0) / total, (y1 - y0) / tall / squash); x = x0 + ((x1 - x0) - total * k) / 2; out = []; whole = Image.new('L', (W, H), 0); n = len(L)
    for i, g in enumerate(L):
        if g is None: x += gap * k; continue
        z = g.resize((max(1, int(g.width * k)), max(1, int(g.height * k * squash))), Image.LANCZOS); m = Image.new('L', (W, H), 0); cy = (y0 + y1) / 2 + math.sin((i + .5) / n * math.pi) * -arc + arc * .5 + r.uniform(-.03, .03) * (y1 - y0) * wild; m.paste(z, (int(x), int(cy - z.height / 2))); out.append(m); whole = ImageChops.lighter(whole, m); x += g.width * (1 - overlap) * k
    return whole, out
def fill(im, mask, top, low, dot=None, box=None):
    """Two colours run into each other, with print dots where they meet."""
    b = mask.getbbox(); y = np.linspace(0, 1, H)[:, None].repeat(W, 1); t = np.clip((y * H - b[1]) / (b[3] - b[1]), 0, 1)[..., None] ** 1.3; a = np.array(top) * (1 - t) + np.array(low) * t; l = Image.fromarray(a.astype('uint8')).convert('RGBA'); l.putalpha(mask); im.alpha_composite(l)
    if dot: put(im, dot, ImageChops.multiply(mask, dots((W, H), 22, lambda u, v: np.clip((v * H - b[1]) / (b[3] - b[1]) * 1.25 - .25, 0, 1))))
def letters(im, whole, each, top, low, line=INK, block=VIOLET, dot=None, shift=(34, 40), rim=BONE, width=15):
    """The full treatment: pale rim, block shadow, outline, fill, shine."""
    fat = grow(whole, width); deep = Image.new('L', (W, H), 0)
    for i in range(0, 41): deep = ImageChops.lighter(deep, ImageChops.offset(fat, int(shift[0] * i / 40), int(shift[1] * i / 40)))
    over(im, rim, grow(deep, 20)); over(im, line, grow(deep, 7)); over(im, block, deep)
    for m in each: over(im, line, grow(m, width)); fill(im, m, top, low, dot); up = ImageChops.subtract(m, ImageChops.offset(m, 9, 11)); put(im, (255, 255, 255), up, .85); put(im, line, ImageChops.subtract(m, ImageChops.offset(m, -12, -13)), .25)
def arrow(im, pts, w, color, line=INK, rim=BONE):
    m = Image.new('L', (W, H), 0); d = ImageDraw.Draw(m); d.line(pts, fill=255, width=w, joint='curve'); (x0, y0), (x1, y1) = pts[-2:]; a = math.atan2(y1 - y0, x1 - x0); t = lambda r, q: (x1 + math.cos(a + q) * r, y1 + math.sin(a + q) * r); d.polygon([t(w * 1.9, 0), t(w * 1.7, 2.1), t(w * .5, math.pi), t(w * 1.7, -2.1)], fill=255); over(im, rim, grow(m, 24)); over(im, line, grow(m, 13)); over(im, color, m); put(im, (255, 255, 255), ImageChops.subtract(m, ImageChops.offset(m, 6, 7)), .7)
def star(im, x, y, r, color, n=4, line=INK):
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).polygon([(x + math.cos(i * math.pi / n - math.pi / 2) * (r if i % 2 == 0 else r * .28), y + math.sin(i * math.pi / n - math.pi / 2) * (r if i % 2 == 0 else r * .28)) for i in range(2 * n)], fill=255); over(im, line, grow(m, 10)); over(im, color, m)
def worn(im, seed, k=.5):
    """Rain and boots took a little of it."""
    a = np.asarray(im).copy(); n = np.asarray(noise(seed, 14), np.float32) * .45 + np.asarray(noise(seed + 1, 60), np.float32) * .3 + np.asarray(noise(seed + 2, 420), np.float32) * .25; hole = np.clip((n - np.quantile(n, 1 - .07 * k)) / 9, 0, 1); a[..., 3] = (a[..., 3] * (1 - hole)).astype('uint8'); return Image.fromarray(a)
def save(im, name, seed): worn(im, seed).save(f'{OUT}/T_AK_Graf_{name}.png', optimize=True); print(name, flush=True)
def new(): return Image.new('RGBA', (W, H), (0, 0, 0, 0))

class Pen:
    """Cartoon shapes: everything gets the same fat line."""
    def __init__(self, im, w=13): self.im, self.w = im, w
    def blob(self, pts, color, line=INK, steps=14, width=None, closed=True):
        n = len(pts); P = []
        for i in range(n):
            a, b, c, e = pts[i - 1], pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
            for k in range(steps): u = k / steps; P.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * u + (2 * a[j] - 5 * b[j] + 4 * c[j] - e[j]) * u * u + (3 * b[j] - a[j] - 3 * c[j] + e[j]) * u ** 3) for j in (0, 1)))
        return self.poly(P, color, line, width)
    def poly(self, P, color, line=INK, width=None): m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).polygon(P, fill=255); over(self.im, line, grow(m, width or self.w)) if line else None; over(self.im, color, m); return m
    def ball(self, x, y, rx, ry, color, line=INK, width=None): return self.poly([(x + math.cos(i / 60 * math.tau) * rx, y + math.sin(i / 60 * math.tau) * ry) for i in range(60)], color, line, width)
    def line(self, pts, color=INK, w=12): m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).line(pts, fill=255, width=w, joint='curve'); over(self.im, color, m.filter(ImageFilter.GaussianBlur(1)))
    def shade(self, m, color, k=.9, step=20, f=None): b = m.getbbox(); put(self.im, color, ImageChops.multiply(m, dots((W, H), step, f or (lambda u, v: np.clip(((u * W - b[0]) / (b[2] - b[0]) + (v * H - b[1]) / (b[3] - b[1])) * .9 - .55, 0, 1)))), k)

def mural(name, seed, text, font, colors, block, cloud, box=(150, 190, 1880, 820), extra=None, **k):
    im = new(); r = random.Random(seed); spray(im, seed, cloud[0], [(r.uniform(300, 1750), r.uniform(280, 760), r.uniform(180, 300)) for _ in range(9)]); spray(im, seed + 9, cloud[1], [(r.uniform(250, 1800), r.uniform(240, 800), r.uniform(70, 150)) for _ in range(7)])
    whole, each = word(text, font, 620, seed, box, **k); drips(im, grow(ImageChops.offset(whole, 34, 40), 18), seed, block); letters(im, whole, each, *colors, block=block, dot=cloud[1]); extra and extra(im); save(im, name, seed)
def cat():                                                      # a cat made of broken television
    im = new(); spray(im, 3, HOT, [(620, 540, 360), (1420, 520, 330), (1000, 560, 330)]); spray(im, 4, SUN, [(330, 330, 120), (1720, 760, 130), (1600, 260, 90)]); p = Pen(im, 15)
    for s in (-1, 1): e = p.poly([(1024 + s * 430, 330), (1024 + s * 400, 40), (1024 + s * 130, 240)], CYAN); p.poly([(1024 + s * 372, 270), (1024 + s * 362, 130), (1024 + s * 232, 236)], HOT, None); p.shade(e, VIOLET)
    h = p.blob([(560, 420), (700, 250), (1024, 215), (1348, 250), (1490, 420), (1480, 680), (1330, 840), (1024, 885), (718, 840), (568, 680)], CYAN); p.shade(h, VIOLET)
    p.blob([(660, 430), (800, 360), (1024, 345), (1250, 360), (1388, 430), (1380, 560), (1240, 625), (1024, 640), (808, 625), (668, 560)], INK, None)
    for s, c in ((-1, ACID), (1, HOT)): x = 1024 + s * 185; p.ball(x, 490, 118, 104, c, None); p.ball(x, 490, 40, 96, INK, None); p.ball(x - 34, 446, 24, 20, (255, 255, 255), None)
    for i in range(7): y = 372 + i * 38; p.line([(690 - (i % 2) * 20, y), (1358 + (i % 2) * 20, y)], (30, 24, 52), 5)
    p.poly([(980, 672), (1068, 672), (1024, 716)], HOT); g = p.blob([(740, 700), (860, 760), (1024, 740), (1188, 760), (1308, 700), (1250, 830), (1024, 866), (798, 830)], INK)
    for i in range(11): x = 800 + i * 41; p.poly([(x, 764 - abs(i - 5) * 3), (x + 38, 764 - abs(i - 4) * 3), (x + 19, 812)], BONE, INK, 5)
    for s in (-1, 1): [p.line([(1024 + s * 420, 690 + i * 44), (1024 + s * 690, 640 + i * 78)], INK, 12) for i in range(3)]
    p.line([(1120, 240), (1180, 110), (1110, 90), (1190, -20)], ACID, 16); star(im, 1620, 190, 96, SUN); star(im, 400, 760, 70, BONE); star(im, 1700, 620, 50, ACID); drips(im, h, 7, CYAN, 12, 170); save(im, 'Cat', 31)
def mouth():                                                    # all teeth, one of them a battery
    im = new(); spray(im, 11, VIOLET, [(560, 500, 330), (1480, 520, 330), (1000, 520, 360)]); spray(im, 12, ACID, [(300, 700, 130), (1780, 300, 140)]); p = Pen(im, 16); o = p.blob([(190, 420), (560, 230), (880, 290), (1024, 340), (1168, 290), (1490, 230), (1860, 420), (1640, 760), (1290, 900), (1024, 920), (758, 900), (410, 760)], HOT); p.shade(o, VIOLET); i_ = p.blob([(330, 450), (620, 360), (1024, 420), (1430, 360), (1720, 450), (1530, 690), (1240, 790), (1024, 800), (808, 790), (520, 690)], INK)
    for i in range(10): x = 410 + i * 124; t = (i - 4.5) / 4.5; y = 424 - 24 * math.cos(t * 3) + 0 * t; c = ACID if i == 6 else BONE; p.blob([(x, y), (x + 58, y - 8), (x + 112, y), (x + 106, y + 96 + 20 * (1 - t * t)), (x + 56, y + 122 + 26 * (1 - t * t)), (x + 8, y + 96 + 20 * (1 - t * t))], c, INK, width=7); c == ACID and (p.line([(x + 62, y + 22), (x + 36, y + 66), (x + 74, y + 62), (x + 48, y + 110)], INK, 10))
    for i in range(8): x = 560 + i * 118; t = (i - 3.5) / 3.5; p.blob([(x, 770 - 44 * t * t), (x + 104, 770 - 44 * t * t), (x + 92, 680 - 30 * t * t), (x + 52, 660 - 30 * t * t), (x + 12, 680 - 30 * t * t)], BONE, INK, width=7)
    for a, b in (((560, 290), (760, 320)), ((1290, 300), (1480, 290))): p.line([a, b], (255, 190, 215), 22)
    star(im, 230, 220, 80, CYAN); star(im, 1820, 800, 100, SUN); drips(im, o, 5, HOT, 14, 110); save(im, 'Grin', 41)
def hand():                                                     # a machine hand that throws the two-finger sign
    im = new(); spray(im, 21, SUN, [(760, 520, 380), (1300, 540, 360)]); spray(im, 22, RED, [(420, 300, 120), (1660, 700, 160), (1560, 220, 90)]); p = Pen(im, 15); M_, D_ = (172, 184, 204), (96, 106, 132)
    def finger(x, y, a, l, n=3, w=92):
        for i in range(n):
            c, s = math.cos(a), math.sin(a); L = l / n; q = [(x - s * w / 2, y + c * w / 2), (x + s * w / 2, y - c * w / 2), (x + s * w * .46 + c * L * .9, y - c * w * .46 + s * L * .9), (x - s * w * .46 + c * L * .9, y + c * w * .46 + s * L * .9)]; m = p.poly(q, M_); p.shade(m, D_, 1, 16); p.ball(x + c * L * .94, y + s * L * .94, w * .34, w * .34, HOT if i < n - 1 else CYAN, INK, 8); x, y, w = x + c * L, y + s * L, w * .92
    finger(880, 480, -1.95, 400); finger(1120, 470, -1.2, 410); m = p.blob([(760, 470), (900, 400), (1120, 395), (1270, 470), (1290, 660), (1200, 800), (1030, 840), (860, 800), (755, 660)], M_); p.shade(m, D_, 1)
    for i, x in enumerate((1110, 1200)): q = p.blob([(x - 52, 500), (x + 40, 490), (x + 62, 600), (x + 30, 670), (x - 50, 668), (x - 64, 590)], M_, INK); p.shade(q, D_, 1, 16); p.ball(x, 520, 24, 24, HOT, INK, 7)
    q = p.blob([(760, 560), (900, 560), (1080, 640), (1120, 700), (1050, 740), (880, 700), (770, 680)], M_); p.shade(q, D_, 1, 16); p.ball(930, 636, 30, 30, CYAN, INK, 8); p.poly([(880, 812), (1180, 812), (1230, 1010), (840, 1010)], VIOLET); [p.line([(868 - i * 8, 850 + i * 42), (1192 + i * 9, 850 + i * 42)], INK, 9) for i in range(4)]
    for a in range(9): t = -2.9 + a * .33; p.line([(1010 + math.cos(t) * 560, 470 + math.sin(t) * 430), (1010 + math.cos(t) * 700, 470 + math.sin(t) * 520)], INK, 18); p.line([(1010 + math.cos(t) * 566, 470 + math.sin(t) * 434), (1010 + math.cos(t) * 692, 470 + math.sin(t) * 514)], ACID, 8)
    whole, each = word('STILL HUMAN', TALL, 300, 8, (60, 640, 800, 880), wild=.5); letters(im, whole, each, BONE, SUN, block=RED, shift=(14, 16), width=10); whole, each = word('MOSTLY', TALL, 300, 9, (1310, 700, 1900, 920), wild=.5); letters(im, whole, each, ACID, MINT, block=VIOLET, shift=(14, 16), width=10); save(im, 'Hand', 51)
def runner():                                                   # somebody who runs along the wall, drawn on the wall
    im = new(); p = Pen(im, 14)
    for i, c in enumerate((VIOLET, HOT, SUN, ACID)):
        y = 560 + i * 52 - 90; p.poly([(0, y + 40), (980 - i * 40, y - 60), (1000 - i * 40, y - 14), (0, y + 88)], c, INK, 9)
    spray(im, 31, CYAN, [(1250, 480, 300), (1000, 560, 220)]); k = lambda pts, c, w: (p.line(pts, INK, w + 26), p.line(pts, c, w))
    k([(1180, 560), (1010, 690), (820, 640)], INK, 64); k([(1180, 560), (1010, 690), (820, 640)], (70, 74, 96), 60); k([(1230, 380), (1060, 430), (960, 330)], CYAN, 50); m = p.blob([(1130, 560), (1160, 400), (1250, 290), (1360, 300), (1370, 400), (1290, 540), (1220, 610)], HOT); p.shade(m, VIOLET, 1, 16)
    k([(1210, 570), (1400, 640), (1380, 830), (1500, 850)], (70, 74, 96), 64); k([(1330, 350), (1500, 430), (1620, 330)], CYAN, 50); h = p.ball(1420, 210, 92, 100, BONE); p.poly([(1400, 170), (1524, 150), (1530, 214), (1420, 226)], ACID, INK, 9); [p.line([(1370 - i * 26, 150 + i * 8), (1180 - i * 50, 90 + i * 46)], HOT, 26) for i in range(4)]; p.ball(820, 640, 44, 34, ACID, INK, 9); p.ball(1510, 850, 52, 32, ACID, INK, 9)
    whole, each = word('DONT STOP', TALL, 300, 12, (70, 60, 900, 380), wild=.7); letters(im, whole, each, SUN, RED, block=VIOLET, shift=(18, 22), dot=HOT); star(im, 1800, 250, 90, SUN); star(im, 1740, 700, 60, CYAN); save(im, 'Runner', 61)
if __name__ == '__main__':
    mural('Glitch', 101, 'GLITCH', FAT, (ACID, MINT), VIOLET, (HOT, SUN), extra=lambda im: (arrow(im, [(1500, 860), (1760, 860), (1860, 640)], 46, SUN), star(im, 210, 250, 90, CYAN)), overlap=.14)
    mural('Loud', 102, 'LOUDER', FAT, (SUN, RED), INK, (CYAN, HOT), extra=lambda im: (star(im, 1840, 220, 100, ACID), star(im, 190, 800, 70, BONE)), overlap=.16, arc=60)
    mural('Wake', 103, 'WAKE UP', TALL, (HOT, VIOLET), CYAN, (SUN, ACID), wild=1.1, squash=.9, extra=lambda im: arrow(im, [(160, 880), (420, 900), (700, 860)], 40, ACID))
    mural('Nine', 104, '9 LIVES', FAT, (BONE, CYAN), HOT, (VIOLET, CYAN), overlap=.12, extra=lambda im: star(im, 1830, 830, 90, SUN))
    mural('Fly', 105, 'FLY', FAT, (CYAN, VIOLET), SUN, (HOT, ACID), box=(260, 120, 1560, 880), wild=1.3, overlap=.2, extra=lambda im: (arrow(im, [(1500, 800), (1700, 560), (1790, 240)], 66, HOT), star(im, 220, 300, 110, ACID)))
    mural('NoGods', 106, 'NO SLEEP', TALL, (ACID, SUN), HOT, (INK, VIOLET), wild=.8, overlap=.06)
    cat(); mouth(); hand(); runner()
