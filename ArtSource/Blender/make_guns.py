"""The seven guns and the player's own hands, modelled and painted by code. None of them copies a real product: working parts are where
they are on real rifles, the shapes and the markings are ours.
python make_guns.py <out folder> [name ...] [--look-only]
Centimetres: barrel along +X, the right hand round the grip at (-12, -7), up is Z. Writes SM_<gun>.glb, pictures, and the table of where
attachments go (gun_fits.json)."""
import json, math, os, sys
ARGS = sys.argv[1:]; sys.argv = [sys.argv[0], ARGS[0]]
import bpy
import make_humans as H
import human_sheets as sheets
from mathutils import Vector as V
OUT, TMP, MATS, parts = H.OUT, H.TMP, H.MATS, H.parts
c = lambda *p: tuple(a / 100 for a in p)
def box(m, at, size, rot=(0, 0, 0), top=(1, 1), shift=(0, 0), bevel=.12, uv=None): return H.box('hips', m, c(*at), c(*size), rot, top, c(*shift), bevel / 100, uv)
def tube(m, a, b, r, r1=None, n=20, bevel=.06, caps=True): return H.tube('hips', m, c(*a), c(*b), r / 100, None if r1 is None else r1 / 100, n, caps, bevel / 100)
def hose(m, pts, r, n=8): return H.hose('hips', m, [c(*p) for p in pts], r / 100, n)
def prof(m, pts, w, bevel=.14, y=0, uv=None, top=1.0):
    """A side view cut out of a block. pts: (x, z) round the outline."""
    lo, hi = min(z for _, z in pts), max(z for _, z in pts); k = lambda z: 1 - (1 - top) * max(0, (z - lo) / (hi - lo)); a = [V(c(x, y - w / 2 * k(z), z)) for x, z in pts]; b = [V(c(x, y + w / 2 * k(z), z)) for x, z in pts]; n = len(pts)
    return H.made(H.mesh(a + b, [tuple(range(n)), tuple(reversed(range(n, 2 * n)))] + [(i, n + i, n + (i + 1) % n, (i + 1) % n) for i in range(n)]), m, 'hips', bevel=bevel / 100, seg=2, uv=uv)
def rail(x0, x1, z, m='Gunmetal', w=2.1):
    box(m, ((x0 + x1) / 2, 0, z + .2), (x1 - x0, w * .74, .5), bevel=.05); n = int((x1 - x0) / 1.0)
    for i in range(n): box(m, (x0 + .5 + i * (x1 - x0 - 1) / max(1, n - 1), 0, z + .62), (.52, w, .46), top=(1, .8), bevel=.05)
def pins(spots, w, r=.28):
    for x, z in spots: tube('Steel', (x, -w / 2 - .06, z), (x, w / 2 + .06, z), r, n=12, bevel=.05)
def grip(x=-12, z=-2.2, m='Polymer', lean=2.6, long=10.0, w=3.0):
    prof(m, [(x + 2.3, z), (x + 1.9 - lean * .25, z - 2.0), (x + 1.5 - lean * .5, z - 5), (x + 1.6 - lean, z - long + .4), (x + 1.0 - lean, z - long), (x - 2.6 - lean, z - long + .2), (x - 2.9 - lean * .8, z - long + 1.4), (x - 2.5 - lean * .35, z - 4), (x - 2.9, z - 1.3), (x - 3.9, z)], w, .5)
    for s in (-1, 1): prof('Rubber', [(x + 1.0 - lean * .35, z - 2.6), (x + .7 - lean * .9, z - long + 1.6), (x - 2.0 - lean * .9, z - long + 1.6), (x - 1.7 - lean * .4, z - 2.8)], .3, .08, s * w / 2)
def trigger(x=-8.6, z=-2.4, m='Gunmetal', l=5.6): hose(m, [(x + l * .5, 0, z + .2), (x + l * .46, 0, z - 2.4), (x + l * .1, 0, z - 3.1), (x - l * .4, 0, z - 2.9), (x - l * .5, 0, z - .8)], .28); prof('Steel', [(x - .3, z + .3), (x + .5, z + .3), (x + .25, z - .9), (x + .6, z - 2.1), (x + .15, z - 2.2), (x - .35, z - .9)], .7, .1)
def magazine(x, z, l, w=2.3, d=6.2, bend=2.2, m='Polymer', lean=.0, ribs=5):
    n = 6; f = [(x + d / 2 + bend * (i / n) ** 2 + lean * i / n, z - l * i / n) for i in range(n + 1)]; b = [(x - d / 2 + bend * (i / n) ** 2 * 1.05 + lean * i / n, z - l * i / n - .3 * i / n) for i in range(n + 1)]; prof(m, f + b[::-1], w, .25)
    fx, fz = f[-1]; bx, bz = b[-1]; prof('Gunmetal', [(fx + .35, fz + .5), (fx + .4, fz - .6), (bx - .35, bz - .7), (bx - .3, bz + .4)], w + .5, .15)
    for s in (-1, 1):
        for i in range(ribs): t = (i + 1.2) / (ribs + 1); X = x + bend * t * t + lean * t; box(m, (X, s * w / 2, z - l * t), (d * .74, .22, .5), (0, math.degrees(bend * 2 * t / l) * 1.0, 0), bevel=.06)
        box('Glow', (x - d * .32 + bend * .3, s * (w / 2 + .02), z - l * .55), (.35, .12, l * .20), (0, 4, 0), bevel=.03)
def port(x, z, l=6.4, h=1.7, w=3.4): box('Hole', (x, -w / 2 + .05, z), (l, .25, h), bevel=.05); tube('Steel', (x - l * .42, -w / 2 + .55, z), (x + l * .40, -w / 2 + .55, z), .68, n=16); box('Gunmetal', (x, -w / 2 - .12, z - h * .62), (l + .5, .22, .4), bevel=.06); prof('Gunmetal', [(x - l * .5 - 2.2, z - .5), (x - l * .5 - .3, z - .9), (x - l * .5 - .3, z + .9)], .7, .1, -w / 2)
def brake(x, z, l=5.5, r=1.25, slots=3):
    tube('Gunmetal', (x, 0, z), (x + l, 0, z), r, n=20, bevel=.15); tube('Hole', (x + l - .05, 0, z), (x + l + .03, 0, z), r * .55, n=16, bevel=0); tube('Steel', (x - .5, 0, z), (x + .1, 0, z), r * .82, n=8)
    for i in range(slots): X = x + l * (.3 + .22 * i); [box('Hole', (X, s * r * .9, z), (l * .12, r * .5, r * .9), bevel=.03) for s in (-1, 1)]; box('Hole', (X, 0, z + r * .9), (l * .12, r * .8, r * .4), bevel=.03)
def guard(x0, x1, z, r=2.35, m='Gunmetal', rows=6, taper=1.0, rails=True, slot=2.6):
    """An eight-sided fore-end with long openings that show the barrel."""
    R = []
    for x, k in ((x0, 1.0), (x0 + .5, 1.04), (x1 - .7, taper), (x1, taper * .94)): R.append([V(c(x, math.cos(a) * r * .88 * k, z + math.sin(a) * r * 1.06 * k)) for a in [math.radians(22.5 + 45 * i) for i in range(8)]])
    H.loft('hips', m, R, bevel=.0012); step = (x1 - x0 - 2) / rows
    for i in range(rows):
        X = x0 + 1 + step * (i + .5); k = 1 - (1 - taper) * (X - x0) / (x1 - x0)
        for s in (-1, 1): box('Hole', (X, s * r * .813 * k, z), (slot, .1, .75), bevel=.02); [box('Hole', (X, s * r * .59 * k, z + u * r * .745 * k), (slot, .1, .62), (s * u * 45, 0, 0), bevel=.02) for u in (-1, 1)]
def stock(x0, x1, z, m='Polymer', tall=9.5, cheek=True, tube_=True):
    """Collapsing: a buffer tube and a body that slides on it."""
    if tube_: tube('Gunmetal', (x0, 0, z), (x1 + 2, 0, z), 1.45, n=18); [box('Gunmetal', (x0 - 2.4 - i * 1.7, 0, z - 1.35), (.8, 1.0, .5), bevel=.05) for i in range(5)]
    L = x0 - x1; prof(m, [(x1 + L * .62, z + 2.0), (x1 + L * .66, z - 1.9), (x1 + L * .5, z - 2.5), (x1 + 3.4, z - tall + 2.6), (x1 + 1.2, z - tall + 1.6), (x1, z - tall + 2), (x1, z + 2.2), (x1 + 1, z + 2.6)], 3.2, .3); box('Rubber', (x1 - .55, 0, z - tall / 2 + 2.3), (1.3, 3.5, tall + .8), bevel=.35)
    for s in (-1, 1): prof('Hole', [(x1 + L * .42, z - 2.3), (x1 + 3.8, z - tall + 4.0), (x1 + 2.6, z - tall + 4.1), (x1 + 2.6, z - 2.3)], .15, .02, s * 1.58); box('Gunmetal', (x1 + L * .5, s * 1.75, z + .4), (2.2, .4, .8), bevel=.1)
    if cheek: prof(m, [(x1 + .8, z + 2.3), (x1 + 1.6, z + 3.3), (x1 + L * .5, z + 3.3), (x1 + L * .58, z + 2.0)], 2.7, .35)
def sights(x0, x1, z):
    for x in (x0, x1): box('Gunmetal', (x, 0, z + .5), (2.2, 2.0, 1.0), bevel=.12)
def side_uv(x0, x1, z0, z1): return lambda v, cc: ((lambda u: 1 - u if cc[1] > 0 else u)((v[0] * 100 - x0) / (x1 - x0)), (v[2] * 100 - z0) / (z1 - z0))  # so that words read right on both sides
def controls(x, z, w): tube('Steel', (x, w / 2, z), (x, w / 2 + .35, z), .5, n=14); box('Steel', (x + .8, w / 2 + .3, z + .1), (1.7, .3, .55), (0, 12, 0), bevel=.1); box('Gunmetal', (x + 6.2, -w / 2 - .1, z + .4), (1.2, .5, 1.2), bevel=.15); tube('Steel', (x + 7.6, w / 2, z + 1.4), (x + 7.6, w / 2 + .4, z + 1.4), .55, n=14)
def sling(x, z): hose('Steel', [(x - .9, 0, z), (x - .8, 0, z - 1.3), (x + .8, 0, z - 1.3), (x + .9, 0, z)], .18)

def AR():                                                       # a short-stroke carbine: upper, lower, free-floated fore-end
    u = side_uv(-18, 8, -4.5, 5.5); prof('Receiver', [(-17, 4.0), (-17, .6), (8, .6), (8, 4.3), (4, 4.6), (-15.5, 4.6)], 3.5, .22, uv=u); prof('Lower', [(-17.2, .7), (-17.2, -1.4), (-15.5, -2.4), (-3.9, -2.6), (-3.4, -5.4), (4.4, -5.0), (4.9, .7)], 3.1, .2, uv=u)
    rail(-16.4, 34, 4.6); guard(8, 35, 2.1, 2.5, rows=6, slot=2.9); tube('Gunmetal', (30, 0, 2.1), (41, 0, 2.1), .95, n=18); box('Gunmetal', (36.3, 0, 2.6), (2.0, 2.2, 2.9), bevel=.2); brake(40.5, 2.1, 5.5, 1.2); grip(); trigger(); magazine(.6, -4.6, 14.5); port(-3.0, 2.5, 6.6, 1.8, 3.5); controls(-13, -.2, 3.1); pins(((-15.4, -.3), (3.9, -.2), (-10.4, -.9)), 3.1)
    prof('Gunmetal', [(-17.2, 3.9), (-20, 3.9), (-20, 3.2), (-17.2, 3.0)], 3.9, .15); stock(-17.2, -37.5, 1.9); box('Paint', (21, 2.12, 2.1), (9, .12, .9), bevel=.03); box('Paint', (21, -2.12, 2.1), (9, .12, .9), bevel=.03); sling(-34, -4.2)
    return dict(MuzzleX=46, MuzzleZ=2.1, OpticX=-5, Top=5.45, GripX=20, Under=-.55, MagazineX=2, MagazineBottom=-19.6)
def Compact():                                                  # a machine pistol with a folded wire stock and the magazine in front
    u = side_uv(-20, 20, -4, 5); prof('Receiver', [(-17.5, 4.1), (-18, 1.2), (-16, -2.2), (-2, -2.5), (-1.6, -5.2), (5.6, -5.2), (6.2, -1.2), (18, -.6), (18.6, .4), (18.6, 4.1), (17.4, 4.5), (-16.4, 4.5)], 3.6, .3, uv=u)
    rail(-15, 17, 4.5); tube('Gunmetal', (18, 0, 2.2), (23, 0, 2.2), 1.15, n=18); brake(22, 2.2, 4.4, 1.5, 2); grip(long=9.4); trigger(); magazine(2.0, -5.0, 17.5, w=2.1, d=4.6, bend=.8); port(-4.5, 2.5, 5.4, 1.6, 3.6); controls(-13.5, .0, 3.6); pins(((-15, 1), (8, 0), (15, 1.2)), 3.6)
    for s in (-1, 1): hose('Steel', [(-17, s * 1.5, 2.8), (-27, s * 1.5, 2.8), (-28.6, s * 1.4, 2.0), (-29, s * 1.2, -4.4)], .36); [box('Hole', (9.5 + i * 2.2, s * 1.8, 1.6), (1.3, .12, 1.5), (0, 18, 0), bevel=.03) for i in range(4)]
    box('Rubber', (-29.3, 0, -1.4), (1.2, 3.4, 8.4), bevel=.35); prof('Polymer', [(8, -.9), (17, -.5), (16.4, -2.4), (14.5, -3.0), (9.4, -2.6)], 2.8, .35); tube('Gunmetal', (-3, 1.7, 3.2), (-3, 3.3, 3.2), .42, n=12); box('Paint', (12.5, 1.84, 3.2), (8, .1, .7), bevel=.03); box('Paint', (12.5, -1.84, 3.2), (8, .1, .7), bevel=.03)
    return dict(MuzzleX=26.4, MuzzleZ=2.2, OpticX=-6, Top=5.35, GripX=13, Under=-2.6, MagazineX=2.3, MagazineBottom=-22.8)
def SMG():                                                      # closed bolt, perforated jacket, long straight magazine
    u = side_uv(-20, 12, -4.5, 5); prof('Receiver', [(-18, 4.2), (-18, 1.0), (10, .6), (10, 4.4), (-17, 4.4)], 3.5, .5, uv=u); prof('Lower', [(-18, 1.1), (-18, -1.2), (-15.8, -2.4), (-3.4, -2.5), (-3.0, -5.6), (4.4, -5.6), (4.8, -1.6), (9.4, -1.0), (9.4, .8)], 3.0, .25, uv=u)
    rail(-16, 9, 4.4); guard(10, 27, 2.2, 2.3, 'Polymer', rows=4, slot=2.6); rail(11, 26, 4.5); tube('Gunmetal', (26, 0, 2.2), (34, 0, 2.2), 1.0, n=18); brake(33, 2.2, 4.0, 1.35, 2); grip(long=9.6); trigger(); magazine(.8, -5.2, 19, w=2.2, d=4.4, bend=1.6); port(-4, 2.6, 5.6, 1.6, 3.5); controls(-13.4, -.3, 3.0); pins(((-16, 0), (8, -.1)), 3.0)
    tube('Gunmetal', (6.0, 1.6, 3.2), (6.0, 3.6, 3.2), .5, n=12); stock(-18, -32, 2.1, tall=8.6, cheek=False); box('Paint', (18.5, 1.96, 2.2), (7, .1, .8), bevel=.03); box('Paint', (18.5, -1.96, 2.2), (7, .1, .8), bevel=.03)
    return dict(MuzzleX=37, MuzzleZ=2.2, OpticX=-5, Top=5.25, GripX=18, Under=-.3, MagazineX=1.4, MagazineBottom=-24.4)
def Shotgun():                                                  # pump action, shells on the side, tube below the barrel
    u = side_uv(-18, 10, -3.5, 5); prof('Receiver', [(-17, 2.8), (-17.6, -.6), (-15.6, -2.4), (6, -2.4), (9.4, -1.0), (9.4, 4.2), (-14.6, 4.2)], 3.8, .45, uv=u); rail(-14, 8, 4.2); tube('Gunmetal', (9, 0, 2.6), (42, 0, 2.6), 1.25, n=22); tube('Gunmetal', (9, 0, -.2), (37, 0, -.2), 1.3, n=22); tube('Steel', (37, 0, -.2), (38.6, 0, -.2), 1.38, 1.2, n=18)
    prof('Gunmetal', [(35.0, 4.0), (35.0, -1.4), (36.6, -1.4), (36.6, 4.0)], 1.5, .2); tube('Hole', (41.96, 0, 2.6), (42.06, 0, 2.6), .9, n=18, bevel=0); box('Gunmetal', (40.6, 0, 4.15), (1.2, .35, .9), bevel=.06); box('Glow', (40.9, 0, 4.55), (.6, .28, .25), bevel=.03)
    R = [[V(c(x, math.cos(a) * 2.25 * k, -.2 + math.sin(a) * 2.35 * k)) for a in [math.tau * i / 12 for i in range(12)]] for x, k in ((14, .86), (14.8, 1), (28.4, 1), (29.4, .86))]; H.loft('hips', 'Polymer', R, bevel=.001)
    for i in range(7): tube('Rubber', (16 + i * 1.9, 0, -.2), (16.9 + i * 1.9, 0, -.2), 2.42, n=12, bevel=.1)
    grip(lean=3.2); trigger(); port(-3, 1.6, 7.2, 2.0, 3.8); box('Hole', (-2, 0, -2.42), (7.6, 2.2, .1), bevel=.02); prof('Polymer', [(-16.8, 2.9), (-16.8, -1.8), (-21, -2.0), (-36.5, -7.6), (-38, -7.4), (-38, 2.2), (-36, 2.8), (-22, 2.2)], 3.3, .55); box('Rubber', (-38.6, 0, -2.6), (1.4, 3.6, 10.4), bevel=.4)
    for i in range(5): tube('Paint', (-7.5 + i * 2.5, 2.55, -1.2), (-7.5 + i * 2.5, 2.55, 3.6), 1.0, n=14); tube('Brass', (-7.5 + i * 2.5, 2.55, -2.3), (-7.5 + i * 2.5, 2.55, -1.2), 1.05, n=14)
    box('Webbing', (-2.5, 2.3, 1.2), (13.5, 1.1, 2.0), bevel=.2); pins(((-13.5, -.6), (4, -1.2)), 3.8)
    return dict(MuzzleX=42, MuzzleZ=2.6, OpticX=-4, Top=5.05, GripX=21.5, Under=-2.6, MagazineX=0, MagazineBottom=0)
def DMR():                                                      # a long carbine with a skeleton stock and a two-legged rest folded below
    u = side_uv(-18, 10, -4.5, 5.5); prof('Receiver', [(-17, 4.2), (-17, .6), (10, .6), (10, 4.6), (-15.5, 4.8)], 3.7, .22, uv=u); prof('Lower', [(-17.2, .7), (-17.2, -1.5), (-15.5, -2.4), (-4.6, -2.6), (-4.2, -5.0), (5.2, -4.7), (5.6, .7)], 3.3, .2, uv=u); rail(-16.4, 46, 4.75)
    guard(10, 47, 2.2, 2.55, 'Tan', rows=8, slot=3.1); tube('Gunmetal', (45, 0, 2.2), (60, 0, 2.2), 1.05, n=18); brake(59, 2.2, 6.6, 1.5, 3); grip(m='Tan'); trigger(); magazine(.4, -4.3, 12.5, w=2.6, d=7.6, bend=1.0, ribs=3); port(-3.4, 2.6, 7.4, 2.0, 3.7); controls(-13.2, -.3, 3.3); pins(((-15.4, -.3), (4.6, -.2)), 3.3)
    prof('Tan', [(-17, 3.6), (-17, -1.2), (-22, -1.6), (-38, -6.6), (-39, -6.2), (-39, 3.4), (-37.5, 4.2), (-22, 3.6)], 3.0, .4); [prof('Hole', [(-22.6, .4), (-34.6, -3.2), (-35.6, -2.6), (-35.6, .6)], .12, .02, s * 1.5) for s in (-1, 1)]; box('Rubber', (-39.7, 0, -1.4), (1.5, 3.6, 10.6), bevel=.4); prof('Polymer', [(-36, 4.0), (-35, 5.0), (-25, 5.0), (-24, 3.6)], 2.7, .35)
    for s in (-1, 1): tube('Gunmetal', (43, s * 1.0, -.9), (26, s * 1.25, -1.5), .5, n=12); tube('Rubber', (26.5, s * 1.25, -1.5), (24.6, s * 1.25, -1.56), .72, n=12); box('Paint', (33, s * 2.17, 2.2), (11, .1, .8), bevel=.03)
    box('Gunmetal', (43.6, 0, -.8), (2.4, 2.8, 1.2), bevel=.2)
    return dict(MuzzleX=65.6, MuzzleZ=2.2, OpticX=-3, Top=5.6, GripX=18, Under=-.6, MagazineX=1, MagazineBottom=-17.6)
def Sniper():                                                   # a bolt rifle in a chassis, heavy fluted barrel
    u = side_uv(-20, 14, -4.5, 5.5); tube('Gunmetal', (-15, 0, 2.6), (14, 0, 2.6), 1.9, n=24, bevel=.15); prof('Receiver', [(-19, 1.6), (-19, -1.6), (-15.6, -2.4), (-5, -2.5), (-4.6, -4.6), (5.6, -4.4), (6.4, -2.2), (16, -1.8), (40, -.9), (41, .2), (41, 1.5), (14, 1.9)], 3.7, .3, 0, uv=u); rail(-15, 13, 4.3)
    tube('Gunmetal', (13, 0, 2.6), (68, 0, 2.6), 1.5, 1.15, n=24); [box('Hole', (42, math.cos(a) * 1.26, 2.6 + math.sin(a) * 1.26), (34, .28, .28), bevel=.05) for a in [math.tau * i / 6 + .5 for i in range(6)]]; brake(67.5, 2.6, 9, 1.95, 3); grip(m='Tan'); trigger()
    magazine(.5, -4.2, 9.5, w=2.9, d=8.4, bend=.3, ribs=2); port(0, 3.0, 8.6, 1.8, 3.7); tube('Steel', (-9.5, -1.5, 2.6), (-9.8, -4.4, 1.3), .5, n=14); tube('Gunmetal', (-9.7, -4.0, 1.45), (-9.95, -6.4, .5), .95, 1.1, n=16, bevel=.3); tube('Steel', (-20, 0, 2.6), (-14.8, 0, 2.6), 1.15, n=18)
    prof('Tan', [(-19, 1.5), (-19, -1.6), (-26, -1.8), (-30, -5.6), (-43, -7.0), (-44, -6.4), (-44, 2.0), (-42.6, 2.9), (-26, 2.4)], 3.4, .5); prof('Polymer', [(-41, 2.7), (-40, 4.5), (-28, 4.5), (-27, 2.4)], 2.9, .45); box('Rubber', (-44.8, 0, -2.2), (1.7, 3.8, 10.6), bevel=.45); tube('Steel', (-34, 1.72, .4), (-34, 1.95, .4), 1.0, n=18)
    for s in (-1, 1): [box('Hole', (19 + i * 4.4, s * 1.86, .1), (3.0, .1, .9), bevel=.02) for i in range(5)]; tube('Gunmetal', (38, s * .8, -1.4), (20, s * 1.7, -2.5), .55, n=12); tube('Rubber', (20.6, s * 1.7, -2.46), (18.4, s * 1.72, -2.6), .8, n=12); box('Paint', (30, s * 1.9, 1.25), (16, .1, .45), bevel=.03)
    return dict(MuzzleX=76.5, MuzzleZ=2.6, OpticX=-1, Top=5.15, GripX=16, Under=-2.2, MagazineX=.6, MagazineBottom=-14.6)
def Pistol():                                                   # a striker-fired pistol with a cut slide and a light below
    u = side_uv(-18, 10, -1, 5); prof('Receiver', [(-17, 4.0), (-17.4, 1.0), (7.6, 1.0), (8.2, 1.6), (8.2, 3.8), (7.4, 4.4), (-16.4, 4.4)], 2.8, .28, uv=u, top=.86); prof('Polymer', [(-17.8, 1.1), (-18.4, .3), (-16.6, -.8), (-15.4, -2.4), (-7.0, -2.0), (-5.0, -1.2), (7.0, -1.0), (7.4, 1.1)], 2.7, .25)
    grip(-12.2, -1.2, long=10.6, lean=2.8, w=2.9); trigger(-6.4, -1.4, 'Polymer', 5.4); tube('Gunmetal', (8, 0, 2.7), (9.6, 0, 2.7), .85, n=18); tube('Hole', (9.56, 0, 2.7), (9.66, 0, 2.7), .5, n=16, bevel=0); port(-3.6, 3.3, 4.6, 1.5, 2.6)
    for s in (-1, 1): [box('Hole', (-15.8 + i * .85, s * 1.38, 2.6), (.34, .1, 2.0), (0, 14, 0), bevel=.02) for i in range(5)]; [box('Hole', (4.2 + i * .85, s * 1.38, 2.6), (.34, .1, 2.0), (0, 14, 0), bevel=.02) for i in range(3)]
    box('Gunmetal', (3.6, 0, -2.0), (6.6, 2.6, 2.0), bevel=.3); tube('Glass', (6.9, 0, -2.0), (7.2, 0, -2.0), .9, n=18); box('Gunmetal', (-15.6, 0, 4.7), (1.4, 2.0, .7), bevel=.1); box('Gunmetal', (6.8, 0, 4.7), (.8, .5, .7), bevel=.08); box('Glow', (6.45, 0, 4.85), (.1, .28, .28), bevel=.0); [box('Glow', (-16.32, s * .55, 4.85), (.1, .28, .28), bevel=0) for s in (-1, 1)]
    box('Gunmetal', (-16.2, 0, -12.1), (5.2, 2.7, .9), (0, -4, 0), bevel=.2); box('Paint', (-3, 0, 4.42), (7.5, 1.5, .1), bevel=.03)
    return dict(MuzzleX=9.6, MuzzleZ=2.7, OpticX=-13, Top=4.5, GripX=-10, Under=-6.6, MagazineX=0, MagazineBottom=0)
def Scope2x():
    prof('Gunmetal', [(-4, 0), (4, 0), (4, 1.0), (5, 1.6), (5.4, 5.4), (4.6, 6.0), (-4.4, 6.0), (-5.2, 5.4), (-5, 1.6), (-4, 1.0)], 4.0, .35); [tube('Glass', (s * 5.1, 0, 3.6), (s * 5.35, 0, 3.6), 1.55, n=24) for s in (-1, 1)]; [tube('Shell', (s * 4.6, 0, 3.6), (s * 5.5, 0, 3.6), 1.95, n=24, caps=True) for s in ()]; tube('Gunmetal', (0, -2, 3.6), (0, -3, 3.6), 1.1, n=18); tube('Gunmetal', (0, 0, 6.0), (0, 0, 6.9), 1.1, n=18); box('Glow', (-5.1, 1.4, 1.9), (.15, .5, .3), bevel=0); box('Paint', (0, 2.02, 3.6), (6, .1, .7), bevel=.03); return {}
def Scope4x():
    for a, b, r, r1 in ((-10.5, -6.2, 2.1, 2.1), (-6.2, -4.6, 2.1, 1.45), (-4.6, 4.2, 1.45, 1.45), (4.2, 6.4, 1.45, 2.5), (6.4, 11, 2.5, 2.5)): tube('Gunmetal', (a, 0, 4.0), (b, 0, 4.0), r, r1, n=26, bevel=.08)
    tube('Glass', (10.9, 0, 4.0), (11.06, 0, 4.0), 2.1, n=26); tube('Glass', (-10.56, 0, 4.0), (-10.4, 0, 4.0), 1.7, n=26); tube('Gunmetal', (0, 0, 4), (0, 0, 7.0), 1.15, n=20); tube('Gunmetal', (0, -2.9, 4), (0, 0, 4), 1.1, n=20); [(box('Gunmetal', (x, 0, 1.2), (1.9, 2.6, 2.6), bevel=.2), tube('Gunmetal', (x - .95, 0, 4), (x + .95, 0, 4), 1.85, n=22)) for x in (-3, 3)]; tube('Paint', (6.6, 0, 4.0), (7.2, 0, 4.0), 2.56, n=26, bevel=.02); return {}
# What is screwed on. Muzzle parts start at 0 and point along +X, grips hang from 0, the laser sits round 0
def Suppressor(): tube('Gunmetal', (-.5, 0, 0), (1.2, 0, 0), 1.5, n=24, bevel=.1); tube('Shell', (1.0, 0, 0), (16.4, 0, 0), 2.0, n=28, bevel=.25); [tube('Gunmetal', (3 + i * 4.2, 0, 0), (3.5 + i * 4.2, 0, 0), 2.08, n=28, bevel=.05) for i in range(3)]; tube('Hole', (16.35, 0, 0), (16.45, 0, 0), .7, n=16, bevel=0); tube('Paint', (14.6, 0, 0), (15.2, 0, 0), 2.05, n=28, bevel=.02); return {}
def Compensator(): brake(0, 0, 6.5, 1.5, 3); return {}
def Brake(): tube('Gunmetal', (-.5, 0, 0), (1.4, 0, 0), 1.3, n=20); box('Gunmetal', (4.4, 0, 0), (6.6, 4.6, 2.7), bevel=.4); [box('Hole', (2.9 + i * 2.6, s * 2.28, 0), (1.5, .1, 1.7), bevel=.02) for i in range(2) for s in (-1, 1)]; tube('Hole', (7.68, 0, 0), (7.74, 0, 0), .6, n=16, bevel=0); return {}
def LongBarrel(): tube('Gunmetal', (-.5, 0, 0), (10.4, 0, 0), 1.0, n=20); tube('Steel', (9.4, 0, 0), (10.2, 0, 0), 1.06, n=20); [tube('Gunmetal', (2 + i * 2.2, 0, 0), (2.9 + i * 2.2, 0, 0), 1.18, n=20) for i in range(3)]; return {}
def ForeGripV(): box('Gunmetal', (0, 0, -.35), (4.4, 2.6, .9), bevel=.12); prof('Polymer', [(1.7, -.6), (1.35, -3), (1.5, -7.8), (1.0, -8.8), (-1.2, -8.8), (-1.6, -7.8), (-1.35, -3), (-1.7, -.6)], 2.7, .5); [box('Rubber', (0, 0, -2.6 - i * 1.15), (3.1, 2.85, .5), bevel=.15) for i in range(5)]; return {}
def ForeGripA(): box('Gunmetal', (0, 0, -.35), (8.4, 2.6, .9), bevel=.12); prof('Polymer', [(4.6, -.6), (3.4, -1.3), (-1.4, -4.6), (-3.4, -4.4), (-3.9, -3.2), (-3.4, -.6)], 2.6, .45); [box('Rubber', (1.9 - i * 1.25, 0, -2.25 - i * .84), (.5, 2.75, .9), (0, 34, 0), bevel=.1) for i in range(4)]; return {}
def Laser(): box('Shell', (0, 0, 0), (6.4, 2.3, 2.5), bevel=.3); tube('Gunmetal', (3.0, 0, .2), (3.6, 0, .2), .85, n=18); tube('Glow', (3.55, 0, .2), (3.66, 0, .2), .4, n=14, bevel=0); box('Rubber', (-1.4, .9, .9), (2.4, .8, .8), bevel=.15); box('Paint', (.6, 1.17, 0), (2.2, .06, .6), bevel=.01); return {}
ATTACHMENTS = dict(Suppressor=Suppressor, Compensator=Compensator, Brake=Brake, LongBarrel=LongBarrel, ForeGripV=ForeGripV, ForeGripA=ForeGripA, Laser=Laser)
GUNS = dict(**ATTACHMENTS, AR=AR, Shotgun=Shotgun, SMG=SMG, Sniper=Sniper, DMR=DMR, Compact=Compact, Pistol=Pistol, Scope2x=Scope2x, Scope4x=Scope4x)
WORDS = dict({n: ('', '') for n in ATTACHMENTS}, AR=('KR-5', 'CAL 5.8 / SELECT'), Shotgun=('BRK-12', 'GAUGE 12 / PUMP'), SMG=('VEX 9', 'CAL 9 / AUTO'), Sniper=('LONGSHIFT', 'CAL .338 / BOLT'), DMR=('SABLE 7', 'CAL 7.6 / SEMI'), Compact=('MITE', 'CAL 9 / AUTO'), Pistol=('P-04', 'CAL 9 / SEMI'), Scope2x=('', ''), Scope4x=('', ''))

def plate_sheet(name):
    s = sheets.Sheet(); big, small = WORDS[name]; ink = (132, 134, 138, 255); s.text(.34, .32, big, 120, ink); s.text(.34, .40, small, 40, ink); s.text(.80, .30, 'FRAME WORKS', 40, ink); s.text(.80, .35, 'NO. ' + str(4000 + sum(map(ord, name)) * 7), 36, ink)
    for a in (((.1, .18), (.9, .18), (.94, .22)), ((.55, .2), (.6, .45), (.9, .45)), ((.1, .5), (.3, .5), (.34, .56), (.5, .56))): s.line(list(a), 9, (10, 10, 11, 255), 95)
    s.text(.2, .72, 'SAFE', 34, (190, 190, 190, 255)); s.text(.2, .62, 'FIRE', 34, (190, 60, 40, 255)); s.save(TMP, 'gun')
def materials():
    H.mat('Receiver', (.050, .053, .058), .44, .72, sheet='gun', grain=('scratch', 340, .0002), wear=.9, bare=(.36, .36, .37), dirt=.35); H.mat('Lower', (.060, .063, .068), .5, .6, sheet='gun', grain=('leather', 700, .0002), wear=.8, bare=(.36, .36, .37), dirt=.35)
    H.mat('Gunmetal', (.040, .042, .046), .40, .8, grain=('scratch', 360, .0002), wear=.9, bare=(.42, .42, .43), dirt=.35); H.mat('Steel', (.42, .43, .44), .28, .95, grain=('scratch', 420, .0002), vary=.2); H.mat('Hole', (.006, .006, .007), .9, dirt=0); H.mat('Brass', (.55, .36, .12), .3, .95, vary=.2)
    H.mat('Polymer', (.034, .035, .037), .66, grain=('leather', 520, .0006), wear=.35, bare=(.12, .12, .12), dirt=.3); H.mat('Tan', (.20, .155, .105), .68, grain=('leather', 520, .0006), wear=.45, bare=(.34, .28, .2), dirt=.45); H.mat('Rubber', (.016, .016, .017), .85, grain=('leather', 420, .0014)); H.mat('Webbing', (.022, .023, .025), .8, grain=('weave', 620, .0008))
    H.mat('Paint', (.62, .62, .61), .42, .1, 1.0, grain=('scratch', 260, .0003), wear=1.0, bare=(.2, .2, .21)); H.mat('Shell', (.085, .088, .094), .5, .15, wear=.9); H.mat('Glow', (.95, .95, .95), .4, glow=1.0, dirt=0); H.mat('Glass', (.02, .035, .06), .04, .6, dirt=0, vary=0)

def hands():
    """The player's own arms: the right one is the machine, the left one wears a glove."""
    from human_body import J
    import numpy as np
    J['foreR'] = J['handR'] + np.array([-.235, -.055, -.115]); J['armR'] = J['foreR'] + np.array([-.1, -.05, .2]); J['foreL'] = J['handL'] + np.array([-.265, .10, -.15]); J['armL'] = J['foreL'] + np.array([-.15, .05, .18])
    for b in ('foreR', 'armR', 'foreL', 'armL'): H.Jv[b] = V(J[b])
    k = H.Man(muscle=1.0); sheets.face(TMP, 'face', H.landmarks(k), (30, 25, 22), 'jaw'); [sheets.eye(TMP, e, (250, 250, 250), 255) for e in ('eyeL', 'eyeR')]; sheets.arm(TMP, 'armA', 4); sheets.leg(TMP, 'legA', 4); sheets.vest(TMP, 'vest', 'A', 'B'); sheets.plate(TMP, 'plate', '07', 'UNIT'); sheets.circuits(TMP, 'circuits', 3); H.materials(0)
    middle = {s: np.mean([k.v[k.raw[f'finger{n}-{p}.{s}'][0]].mean(0) for n in (3, 4) for p in (1, 2, 3)], 0) for s in 'RL'}
    def right(): H.cyber_arm(k, 'R', 'ArmA', shoulder=False)
    def left(): H.fore(k, 'L', 'Shirt', .0, .8, off=.008, smooth=3, fold=.003); H.hand(k, 'L', 'Glove', -.05); k.wrap('foreL', 'foreL', 'Webbing', H.Jv['foreL'], H.Jv['handL'], .80, .9, (0, 1, 0), 0, 360, off=.010, thick=.005, n=18, rows=1); k.panel('foreL', 'foreL', 'Plate', (H.Jv['foreL'] + H.Jv['handL']) / 2, (-.1, .4, 1), H.Jv['handL'] - H.Jv['foreL'], .075, .15, off=.014, thick=.009, nx=6, ny=6)
    return {'HandR': (right, middle['R']), 'HandL': (left, middle['L'])}

def export(o, name):
    for l in [l.name for l in o.data.uv_layers if l.name != 'UVMap']: o.data.uv_layers.remove(o.data.uv_layers[l])
    o.vertex_groups.clear(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; lo = [min(v.co[i] for v in o.data.vertices) * 100 for i in range(3)]; hi = [max(v.co[i] for v in o.data.vertices) * 100 for i in range(3)]
    m = o.data.materials[0]; old = list(o.data.materials); bare = bpy.data.materials.get('Plain') or bpy.data.materials.new('Plain'); o.data.materials[0] = bare; bpy.ops.export_scene.gltf(filepath=f'{OUT}/SM_{name}.glb', export_format='GLB', use_selection=True, export_yup=True, export_animations=False, export_materials='EXPORT'); o.data.materials[0] = m; return lo, hi
def table(fits, frames):
    """Writes where everything sits into the game's own tables."""
    order = ('AR', 'Shotgun', 'SMG', 'Sniper', 'DMR', 'Compact', 'Pistol'); row = lambda f: '{ %.1f, %.1f, %.1f,  %.1f, %.1f,  %.1f, %.1f,  %.1f, %.1f,  %.1f, %.1f }' % (f['Low'][0], f['Low'][2], f['High'][0] - f['Low'][0], f['MuzzleX'], f['MuzzleZ'], f['OpticX'], f['Top'], f['GripX'], f['Under'], f['MagazineX'], f['MagazineBottom'])
    open(frames + '/Guns/BLGunModels.inl', 'w').write('// Made by ArtSource/Blender/make_guns.py, in centimetres and in the order of BLWeapons::Guns.\n// back, bottom, length | muzzle X Z | optic X, top Z | foregrip X, underside Z | magazine X, bottom Z (0 = none)\nstatic const FBLGunFit GGunFits[] =\n{\n' + ''.join('\t%s, // %s\n' % (row(fits[n]), n) for n in order) + '};\n')
    path = frames + '/World/BLModels.inl'; text = open(path).read(); import re
    for n in ('HandL', 'HandR'):  # Blender's left is Unreal's minus
        f = fits[n]; lo = (f['Low'][0], -f['High'][1], f['Low'][2]); size = [b - a for a, b in zip(f['Low'], f['High'])]; text = re.sub(r'\{ TEXT\("SM_%s"\).*' % n, '{ TEXT("SM_%s"), { %.2ff, %.2ff, %.2ff }, { %.2ff, %.2ff, %.2ff } },' % (n, *lo, *size), text)
    open(path, 'w').write(text)

if __name__ == '__main__':
    look = '--look-only' in ARGS; names = [a for a in ARGS[1:] if not a.startswith('--')] or list(GUNS) + ['HandR', 'HandL']; path = OUT + '/gun_fits.json'; fits = json.load(open(path)) if os.path.exists(path) else {}; own = hands if any(n.startswith('Hand') for n in names) else None
    for n in names:
        bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); parts.clear(); extra = {}
        if n in GUNS: plate_sheet(n); materials(); extra = GUNS[n]()
        else: make, mid = own()[n]; make()
        if '--parts' in ARGS: H.loose(n, (.9, .22, .05)); continue
        H.SIZE = 512 if n in ATTACHMENTS else 2048 if n not in ('Scope2x', 'Scope4x', 'Pistol') else 1024; o = H.finish('SM_' + n, ('Receiver', 'Lower'))
        if n not in GUNS: o.data.transform(H.M.Translation(-V(mid))); o.data.transform(H.M.Scale(1.12, 4))
        if not look: H.bake(o, n); H.plain(o, n, 0)
        lo, hi = export(o, n) if not look else ([0] * 3, [1] * 3); fits[n] = dict(extra, Low=lo, High=hi); json.dump(fits, open(path, 'w'), indent=1)
        if not look: bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/gun_{n}.blend', compress=True)
        at = [sum(v.co[i] for v in o.data.vertices) / len(o.data.vertices) for i in (0, 1, 2)]; L = max(v.co.x for v in o.data.vertices) - min(v.co.x for v in o.data.vertices); at[0] = (max(v.co.x for v in o.data.vertices) + min(v.co.x for v in o.data.vertices)) / 2
        if n in GUNS: [H.picture(f'{OUT}/gun_{n}_{i}.png', d, V(at), L * s, (1500, 620), 20) for i, (d, s) in enumerate((((.25, -1, .25), 1.06), ((-.55, 1, .45), .98)))]
        else: H.picture(f'{OUT}/gun_{n}_0.png', (-1, -.4 if n == 'HandR' else .4, .6), at, .5, (700, 700), 20)
