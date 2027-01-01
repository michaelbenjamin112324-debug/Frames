"""Drawn by code: the panel lines, seams, webbing, tattoos and faces of the soldiers. Every sheet is a pair:
<name>_d.png colour and how much of it covers what is below, <name>_h.png height (127 is level), team paint, light.
All signs and numbers are made up here."""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont
N = 2048
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
def font(s): return ImageFont.truetype(FONT, int(s)) if os.path.exists(FONT) else ImageFont.load_default()

class Sheet:
    def __init__(self, w=N, h=N):
        self.w, self.h = w, h; self.d = Image.new('RGBA', (w, h), (0, 0, 0, 0)); self.z = Image.new('L', (w, h), 127); self.p = Image.new('L', (w, h), 0); self.g = Image.new('L', (w, h), 0)
        self.D, self.Z, self.P, self.G = (ImageDraw.Draw(i) for i in (self.d, self.z, self.p, self.g))
    def xy(self, pts): return [(x * self.w, y * self.h) for x, y in pts]
    def poly(self, pts, color=None, z=None, paint=None, glow=None):
        q = self.xy(pts)
        if color: self.D.polygon(q, fill=color)
        for im, v in ((self.Z, z), (self.P, paint), (self.G, glow)):
            if v is not None: im.polygon(q, fill=v)
    def line(self, pts, w, color=None, z=None, paint=None, glow=None):
        q = self.xy(pts)
        if color: self.D.line(q, fill=color, width=w, joint='curve')
        for im, v in ((self.Z, z), (self.P, paint), (self.G, glow)):
            if v is not None: im.line(q, fill=v, width=w, joint='curve')
    def dot(self, x, y, r, color=None, z=None, paint=None, glow=None):
        b = (x * self.w - r, y * self.h - r, x * self.w + r, y * self.h + r)
        if color: self.D.ellipse(b, fill=color)
        for im, v in ((self.Z, z), (self.P, paint), (self.G, glow)):
            if v is not None: im.ellipse(b, fill=v)
    def text(self, x, y, s, size, color, turn=0, glow=None):
        f = font(size); b = f.getbbox(s); t = Image.new('L', (b[2] + 8, b[3] + 8), 0); ImageDraw.Draw(t).text((4, 2), s, font=f, fill=255); t = t.rotate(turn, expand=True); at = (int(x * self.w - t.width / 2), int(y * self.h - t.height / 2))
        self.d.paste(Image.new('RGBA', t.size, color), at, t)
        if glow: self.g.paste(Image.new('L', t.size, glow), at, t)
    def save(self, folder, name, soft=1.2):
        self.d.save(f'{folder}/{name}_d.png'); Image.merge('RGB', (self.z.filter(ImageFilter.GaussianBlur(soft)), self.p, self.g)).save(f'{folder}/{name}_h.png')

def chamfer(x0, y0, x1, y1, c, corners=(1, 1, 1, 1)):
    a, b, e, f = corners; return [(x0 + c * a, y0), (x1 - c * b, y0), (x1, y0 + c * b), (x1, y1 - c * e), (x1 - c * e, y1), (x0 + c * f, y1), (x0, y1 - c * f), (x0, y0 + c * a)]
GAP = (10, 11, 13, 255)

def panels(s, r, rects, tones, screws=True):
    """Separate shells over a dark core. rects: (x0, y0, x1, y1, kind) kind: p painted, l light, d dark, v vent, r ribs"""
    for x0, y0, x1, y1, k in rects:
        g, c = .006, .02 + .012 * r.random(); q = chamfer(x0 + g, y0 + g, x1 - g, y1 - g, c, [r.random() > .35 for _ in range(4)])
        tone = tones[k]; s.poly(q, tone, 190 if k != 'v' else 150, 255 if k == 'p' else 0)
        if k == 'v':
            n = max(3, int((y1 - y0) / .018))
            for i in range(n): y = y0 + .016 + (y1 - y0 - .032) * i / max(1, n - 1); s.line([(x0 + .03, y), (x1 - .03, y + .008)], 12, (4, 4, 5, 255), 60)
        if k == 'r':
            n = max(3, int((y1 - y0) / .022))
            for i in range(n): y = y0 + .016 + (y1 - y0 - .03) * i / max(1, n - 1); s.line([(x0 + .012, y), (x1 - .012, y)], 16, None, 235)
        if k in 'pld' and x1 - x0 > .1 and y1 - y0 > .08:
            i = .022; s.line(chamfer(x0 + i, y0 + i, x1 - i, y1 - i, c * .8) + [chamfer(x0 + i, y0 + i, x1 - i, y1 - i, c * .8)[0]], 3, tuple(int(a * .45) for a in tone[:3]) + (255,), 150)
        if screws and k in 'pld':
            for x, y in ((x0 + .022, y0 + .022), (x1 - .022, y1 - .022)): s.dot(x, y, 9, (70, 72, 75, 255), 150); s.dot(x, y, 4, (12, 12, 13, 255), 90)

def arm(folder, name, seed, paintjob=True):
    r = random.Random(seed); s = Sheet(); s.poly([(0, 0), (1, 0), (1, 1), (0, 1)], (17, 18, 20, 255), 90)
    for i in range(46): x = i / 46; s.line([(x, 0), (x + .02, 1)], 10, (26, 27, 30, 255), 110)       # muscle cords below
    P = 'p' if paintjob else 'l'; T = {'p': (205, 205, 205, 255), 'l': (150, 153, 156, 255), 'd': (46, 48, 52, 255), 'v': (28, 29, 31, 255), 'r': (60, 62, 66, 255)}
    panels(s, r, [(.02, .03, .36, .30, P), (.02, .31, .22, .46, 'd'), (.23, .31, .36, .46, 'v'), (.38, .03, .62, .2, 'l'), (.38, .21, .62, .46, 'd'), (.64, .03, .97, .24, P), (.64, .25, .8, .46, 'l'), (.82, .25, .97, .46, 'r'),
                  (.02, .54, .30, .78, 'l'), (.02, .79, .30, .95, 'd'), (.32, .54, .5, .95, P), (.52, .54, .66, .7, 'v'), (.52, .71, .66, .95, 'd'), (.68, .54, .97, .84, P), (.68, .85, .97, .95, 'r')], T)
    s.line([(.37, .05), (.37, .24), (.63, .28), (.63, .44)], 9, (255, 255, 255, 255), 100, 0, 255); s.line([(.31, .56), (.31, .8), (.33, .83), (.51, .83), (.51, .93)], 9, (255, 255, 255, 255), 100, 0, 255)
    s.line([(0, .5), (1, .5)], 90, (12, 12, 14, 255), 70)
    for i in range(40): s.line([(i / 40, .482), (i / 40, .518)], 14, (58, 60, 64, 255), 165)        # bearing at the elbow
    s.text(.17, .09, 'KX-04', 74, (20, 20, 22, 255)); s.text(.8, .1, '24V', 60, (20, 20, 22, 255)); s.text(.41, .7, 'TORQUE 90', 46, (20, 20, 22, 255), 90); s.text(.83, .62, 'B7', 110, (20, 20, 22, 255))
    for i in range(7): x = .70 + i * .036; s.poly([(x, .795), (x + .018, .795), (x + .008, .825), (x - .01, .825)], (18, 18, 19, 255), None, 0)
    s.save(folder, name)

def leg(folder, name, seed):
    r = random.Random(seed); s = Sheet(); s.poly([(0, 0), (1, 0), (1, 1), (0, 1)], (16, 17, 19, 255), 90)
    for i in range(40): s.line([(i / 40, 0), (i / 40, 1)], 12, (27, 28, 31, 255), 112)
    T = {'p': (205, 205, 205, 255), 'l': (146, 149, 152, 255), 'd': (44, 46, 50, 255), 'v': (28, 29, 31, 255), 'r': (60, 62, 66, 255)}
    panels(s, r, [(.36, .02, .64, .2, 'p'), (.33, .22, .67, .6, 'l'), (.38, .62, .62, .9, 'p'), (.05, .05, .31, .34, 'd'), (.05, .36, .31, .55, 'v'), (.05, .57, .34, .9, 'p'), (.69, .05, .95, .34, 'd'), (.69, .36, .95, .55, 'v'), (.66, .57, .95, .9, 'p')], T)
    s.line([(.32, .05), (.32, .56), (.355, .61), (.355, .88)], 10, (255, 255, 255, 255), 100, 0, 255); s.line([(.68, .05), (.68, .56), (.645, .61), (.645, .88)], 10, (255, 255, 255, 255), 100, 0, 255)
    s.text(.5, .34, '07', 190, (22, 22, 24, 255)); s.text(.5, .47, 'STRIDE UNIT', 50, (22, 22, 24, 255)); s.text(.2, .7, 'NO STEP', 52, (22, 22, 24, 255), 90)
    s.save(folder, name)

def vest(folder, name, sign, sub):
    """Seen from the front: u across, v down. Webbing, stitched edges, a name strip."""
    s = Sheet()
    for i in range(7): y = .30 + i * .1; s.poly([(0, y), (1, y), (1, y + .052), (0, y + .052)], (34, 35, 36, 200), 175); [s.line([(k / 9, y), (k / 9, y + .052)], 7, (12, 12, 13, 255), 90) for k in range(10)]; s.line([(0, y + .006), (1, y + .006)], 2, (70, 70, 70, 200), 150); s.line([(0, y + .046), (1, y + .046)], 2, (70, 70, 70, 200), 150)
    for i in (.02, .98): s.line([(i, 0), (i, 1)], 26, (22, 23, 24, 255), 165); s.line([(0, i), (1, i)], 26, (22, 23, 24, 255), 165)
    s.poly(chamfer(.14, .06, .86, .22, .02), (175, 175, 172, 255), 185, 255); s.text(.5, .135, sign, 190, (16, 16, 17, 255)); s.text(.5, .255, sub, 54, (150, 150, 145, 255))
    s.save(folder, name)

def plate(folder, name, sign, sub):
    """A ceramic plate: seams, number, hazard edge, scuffs."""
    r = random.Random(sign); s = Sheet(); s.poly([(0, 0), (1, 0), (1, 1), (0, 1)], (200, 200, 198, 255), 150, 255)
    s.line([(.0, .36), (.3, .36), (.38, .46), (.62, .46), (.7, .36), (1, .36)], 12, (16, 16, 17, 255), 40); s.line([(.5, .46), (.5, 1)], 8, (16, 16, 17, 255), 60)
    s.poly([(.06, .06), (.94, .06), (.94, .12), (.06, .12)], (50, 52, 55, 255), 125, 0)
    for i in range(13): x = .07 + i * .068; s.poly([(x + .03, .06), (x + .06, .06), (x + .034, .12), (x + .004, .12)], (190, 150, 30, 255), None, 0)
    s.text(.27, .24, sign, 250, (18, 18, 19, 255)); s.text(.74, .2, sub, 62, (18, 18, 19, 255)); s.text(.74, .26, 'LVL IV / SWAP AFTER HIT', 34, (18, 18, 19, 255)); s.text(.25, .9, 'FRAME WORKS', 54, (18, 18, 19, 255))
    for x, y in ((.05, .03), (.95, .03), (.05, .97), (.95, .97), (.05, .5), (.95, .5)): s.dot(x, y, 20, (50, 51, 54, 255), 90); s.dot(x, y, 9, (110, 112, 115, 255), 140)
    for _ in range(90): x, y, a, l = r.random(), r.random(), r.uniform(-.5, .5), r.uniform(.01, .07); s.line([(x, y), (x + l * math.cos(a), y + l * math.sin(a))], r.choice((2, 3, 5)), (96, 96, 98, 255), 138, 0)
    s.save(folder, name)

def circuits(folder, name, seed):
    """Light under the skin: lines that run along a limb and turn by 45 degrees."""
    r = random.Random(seed); s = Sheet()
    for i in range(9):
        x = .05 + i * .11 + r.uniform(-.02, .02); y = r.uniform(.02, .2); pts = [(x, y)]
        while y < .92:
            l = r.uniform(.06, .2); y += l; pts.append((x, y))
            if r.random() < .8 and y < .9: k = r.choice((-1, 1)) * r.uniform(.02, .05); x += k; y += abs(k); pts.append((x, y))
        s.line(pts, 15, (15, 16, 18, 235), 138); s.line(pts, 6, (230, 230, 230, 255), 120, 0, 190); s.dot(*pts[0], 17, (15, 16, 18, 255), 150); s.dot(*pts[0], 8, (230, 230, 230, 255), None, 0, 230); s.dot(*pts[-1], 14, (15, 16, 18, 255), 150)
    s.save(folder, name)

def face(folder, name, m, hair, kind):
    """Round the head: u .5 is the nose, v down. m: where things are in u and v, measured on the mesh."""
    s = Sheet(); r = random.Random(name); ex, ey, by, my, mx, line, ear = m['eye_u'], m['eye_v'], m['brow_v'], m['mouth_v'], m['mouth_u'], m['hair_v'], m['ear_u']
    soft = lambda im, k: im.filter(ImageFilter.GaussianBlur(k))
    def shade(draw, color, blur, alpha):
        t = Image.new('L', (N, N), 0); draw(ImageDraw.Draw(t)); t = soft(t, blur).point(lambda v: int(v * alpha)); s.d.alpha_composite(Image.merge('RGBA', [Image.new('L', (N, N), c) for c in color] + [t]))
    P = lambda *q: [(x * N, y * N) for x, y in q]
    if kind != 'her':                                          # stubble and a shaved head
        shade(lambda d: d.polygon(P((.5 - ear * .86, my - .05), (.5 - mx * 1.5, my - .035), (.5, my - .05), (.5 + mx * 1.5, my - .035), (.5 + ear * .86, my - .05), (.5 + ear * .7, my + .2), (.5 - ear * .7, my + .2)), fill=255), (28, 22, 20), 34, .55)
    shade(lambda d: [d.polygon(P((0, 0), (1, 0), (1, line + .16), (.5 + ear * 1.25, line + .2), (.5 + ear * .93, line + .17), (.5 + ear * .80, line + .03), (.5 + ear * .42, line - .03), (.5, line - .02), (.5 - ear * .42, line - .03), (.5 - ear * .80, line + .03), (.5 - ear * .93, line + .17), (.5 - ear * 1.25, line + .2), (0, line + .16)), fill=255)], hair, 12, .86)
    for k in (-1, 1):
        shade(lambda d: d.ellipse([(.5 + k * ex - .055) * N, (ey - .03) * N, (.5 + k * ex + .055) * N, (ey + .035) * N], fill=255), (60, 28, 24) if kind != 'her' else (34, 20, 26), 20, .5)
        x = lambda q: .5 + k * q
        shade(lambda d: d.polygon(P((x(ex * .38), by + .012), (x(ex * .9), by - .008), (x(ex * 1.55), by + .006), (x(ex * 1.7), by + .018), (x(ex * .9), by + .010), (x(ex * .42), by + .028)), fill=255), tuple(int(c * .6) for c in hair), 5, .95)
    shade(lambda d: d.polygon(P((.5 - mx, my), (.5 - mx * .3, my - .016), (.5, my - .012), (.5 + mx * .3, my - .016), (.5 + mx, my), (.5 + mx * .4, my + .02), (.5 - mx * .4, my + .02)), fill=255), (120, 48, 44) if kind != 'her' else (96, 22, 34), 7, .55)
    s.line([(.5 - mx * .9, my), (.5, my + .002), (.5 + mx * .9, my)], 3, (40, 16, 14, 200), 110)
    seam = (14, 15, 17, 255)
    def cut(pts, w=7, glow=0): s.line(pts, w + 7, (70, 46, 40, 255), 138); s.line(pts, w, seam, 60); (s.line(pts, 4, (240, 240, 240, 255), None, 0, glow) if glow else None)
    def metal(pts, tone=(92, 95, 99, 255), paint=0): s.poly(pts, tone, 172, paint); s.line(pts + [pts[0]], 9, seam, 60)
    if kind == 'jaw':                                          # a steel jaw and a port at the temple
        metal([(.5 - mx * 1.25, my + .03), (.5 + mx * 1.25, my + .03), (.5 + ear * .62, my - .03), (.5 + ear * .93, my - .1), (.5 + ear * .9, my + .02), (.5 + ear * .5, my + .17), (.5 - ear * .5, my + .17), (.5 - ear * .9, my + .02), (.5 - ear * .93, my - .1), (.5 - ear * .62, my - .03)])
        for x in (-.3, -.15, .15, .3): cut([(.5 + ear * x, my + .05), (.5 + ear * x * 1.1, my + .15)], 6)
        cut([(.5 + ex * 1.9, ey - .05), (.5 + ex * 2.1, ey + .07), (.5 + ex * 1.5, my - .05)], 6, 210); metal([(.5 + ear * .66, ey - .05), (.5 + ear * .84, ey - .05), (.5 + ear * .86, ey + .01), (.5 + ear * .7, ey + .02)]); s.dot(.5 + ear * .765, ey - .018, 13, (255, 255, 255, 255), 90, 0, 255)
    elif kind == 'her':                                        # cheek seams and a row of lights
        for k in (-1, 1):
            cut([(.5 + k * ex, ey + .05), (.5 + k * ex * 1.25, ey + .11), (.5 + k * ex * 1.25, my - .01), (.5 + k * ear * .66, my + .04)], 5, 230); cut([(.5 + k * ex * 1.9, ey - .09), (.5 + k * ear * .8, ey - .01), (.5 + k * ear * .78, my)], 5)
            for i in range(3): s.dot(.5 + k * (ex * 1.55 + i * .018), ey + .055 + i * .012, 9, (255, 255, 255, 255), 90, 0, 255)
        cut([(.5, my + .05), (.5, my + .13)], 5)
    else:                                                      # one side of the face replaced
        metal([(.5 + ex * .42, by - .03), (.5 + ex * .5, line - .0), (.5 + ear * .7, line - .02), (.5 + ear * .9, ey + .02), (.5 + ear * .8, my + .0), (.5 + ex * 1.5, my - .045), (.5 + ex * .62, ey + .06), (.5 + ex * .36, ey)], (58, 60, 64, 255))
        cut([(.5 + ex * 1.7, ey - .01), (.5 + ear * .84, ey - .02)], 6, 230); cut([(.5 + ex * 1.4, ey + .055), (.5 + ear * .78, ey + .07)], 6); cut([(.5 + ex, by - .02), (.5 + ex * 1.1, line)], 6)
        for k in (-1, 1): cut([(.5 + k * ear * .5, my + .06), (.5 + k * ear * .55, my + .2)], 5, 160)
    s.save(folder, name)

def eye(folder, name, iris, glow):
    """Seen from straight ahead: the middle of the sheet is the pupil."""
    s = Sheet(512, 512); s.poly([(0, 0), (1, 0), (1, 1), (0, 1)], (186, 178, 172, 255)); s.dot(.5, .5, 92, tuple(int(c * .35) for c in iris) + (255,)); s.dot(.5, .5, 82, iris + (255,), None, 0, glow); s.dot(.5, .5, 60, tuple(int(c * .6) for c in iris) + (255,), None, 0, glow // 3); s.dot(.5, .5, 36, (3, 3, 4, 255), None, 0, 0)
    if glow: s.line([(.5, .2), (.5, .34)], 5, (20, 20, 22, 255)); s.line([(.5, .66), (.5, .8)], 5, (20, 20, 22, 255))
    s.save(folder, name, .5)
