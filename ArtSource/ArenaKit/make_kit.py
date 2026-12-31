"""Builds the arena kit in Blender and writes one FBX per piece, with UCX collision.

blender --background --factory-startup --python make_kit.py -- <output folder>

Centimetres. Grid 400 (half modules 200, fine snap 100). Every piece: pivot in the middle of its footprint,
at the bottom. Floors: pivot in the middle of the TOP surface, so floors, walls and props share the same Z.
Ramps rise towards +X. Vertex colour: R edge wear, G baked shade, B faces that may take graffiti.
Faces of the slot Trim lie on the trim sheet of make_trims.py.
Material slots are named by role: Surface, Trim, Accent, Glass, Glow, Sign, Leaf, Rubber, Soil, Facade, Rain, Holo, Steam, Imposter.
"""
import math, os, random, sys, json
import bpy, bmesh
from mathutils import Vector, Matrix

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
PIECES = {}
rnd = random.Random(7)
# The strips of the trim sheet, from make_trims.py: widest face in cm that takes it, first and last pixel row of 2048.
TRIMS = ((9, 0, 128), (17, 128, 320), (30, 320, 576), (46, 576, 832), (90, 832, 1216), (9999, 1216, 1728)); TREAD = (1728, 2048)

def trim_uv(face, layer):
    """Lays a face on the strip that fits its short side. The strip runs along the long side and repeats."""
    n = face.normal; k = max(range(3), key=lambda i: abs(n[i])); ax = [i for i in range(3) if i != k]; P = [(l, l.vert.co[ax[0]], l.vert.co[ax[1]]) for l in face.loops]
    lo = [min(q[i] for q in P) for i in (1, 2)]; size = [max(q[i] for q in P) - lo[i - 1] for i in (1, 2)]; turn = size[1] > size[0]; short = max(.5, min(size))
    a, b = next((a, b) for w, a, b in TRIMS if short <= w)
    if k == 2 and n.z > 0 and short > 30: a, b = TREAD  # what people walk on
    if abs(n[k]) < .985 or len(face.verts) > 6: a, b = a + (b - a) * .30, a + (b - a) * .42  # bevels and round things: the plain part of the strip
    for l, u, v in P: x, y = (v, u - lo[0]) if turn else (u, v - lo[1]); l[layer].uv = (x * (b - a) / short / 2048, 1 - (b - y / short * (b - a)) / 2048)


class Piece:
    def __init__(self, name):
        self.name, self.bm, self.slots, self.hulls = name, bmesh.new(), [], []
        self.uv = self.bm.loops.layers.uv.new('UVMap')
        self.col = self.bm.loops.layers.color.new('Col')
        PIECES[name] = self

    def slot(self, name):
        if name not in self.slots: self.slots.append(name)
        return self.slots.index(name)

    def _finish(self, verts, slot, wear=1.0, uv=None, smooth=False, tile=400.0):
        index = self.slot(slot)
        faces = {f for v in verts for f in v.link_faces}
        for f in faces:
            f.material_index = index
            f.smooth = smooth
            f.normal_update()
            n = f.normal
            flat = max(abs(n.x), abs(n.y), abs(n.z)) > 0.985
            big = f.calc_area() > 6000 and abs(n.z) < 0.3
            for l in f.loops:
                p = l.vert.co
                l[self.col] = (0.0 if flat else wear, 0, 1.0 if big else 0.0, 1)
                if uv == 'keep': continue
                a = [abs(n.x), abs(n.y), abs(n.z)]
                k = a.index(max(a))
                if k == 2: u, v = p.x / tile + .5, p.y / tile + .5
                elif k == 1: u, v = (p.x if n.y < 0 else -p.x) / tile + .5, p.z / tile
                else: u, v = (p.y if n.x > 0 else -p.y) / tile + .5, p.z / tile
                l[self.uv].uv = (u, v)
            if slot == 'Trim' and uv != 'keep': trim_uv(f, self.uv)
        return self

    def box(self, c, s, slot='Surface', bevel=2.0, wear=1.0, rot=None, tile=400.0):
        r = bmesh.ops.create_cube(self.bm, size=1.0)
        vs = r['verts']
        for v in vs: v.co = Vector((v.co.x * s[0], v.co.y * s[1], v.co.z * s[2]))
        if bevel:
            b = min(bevel, min(s) * .3)
            es = list({e for v in vs for e in v.link_edges})
            r = bmesh.ops.bevel(self.bm, geom=es, offset=b, segments=1, affect='EDGES', profile=.5)
            vs = list({v for f in r['faces'] for v in f.verts} | {v for v in vs if v.is_valid})
        if rot:
            m = Matrix.Rotation(math.radians(rot[2]), 3, 'Z') @ Matrix.Rotation(math.radians(rot[1]), 3, 'Y') @ Matrix.Rotation(math.radians(rot[0]), 3, 'X')
            for v in vs: v.co = m @ v.co
        for v in vs: v.co += Vector(c)
        return self._finish(vs, slot, wear, tile=tile)

    def prism(self, pts, axis, a, b, slot='Surface', wear=1.0, bevel=0.0):
        """Outline pts in the plane across `axis` ('y': points are (x,z)), from a to b."""
        def at(p, t): return Vector((p[0], t, p[1])) if axis == 'y' else (Vector((t, p[0], p[1])) if axis == 'x' else Vector((p[0], p[1], t)))
        lo = [self.bm.verts.new(at(p, a)) for p in pts]; hi = [self.bm.verts.new(at(p, b)) for p in pts]
        fs = [self.bm.faces.new(lo), self.bm.faces.new(list(reversed(hi)))]
        n = len(pts)
        for i in range(n): fs.append(self.bm.faces.new((lo[(i + 1) % n], lo[i], hi[i], hi[(i + 1) % n])))
        bmesh.ops.recalc_face_normals(self.bm, faces=fs)
        vs = lo + hi
        if bevel:
            r = bmesh.ops.bevel(self.bm, geom=list({e for v in vs for e in v.link_edges}), offset=bevel, segments=1, affect='EDGES', profile=.5)
            vs = list({v for f in r['faces'] for v in f.verts} | {v for v in vs if v.is_valid})
        return self._finish(vs, slot, wear)

    def tube(self, a, b, r, slot='Trim', seg=14, r2=None, wear=0.35, caps=True):
        a, b = Vector(a), Vector(b)
        d = b - a
        res = bmesh.ops.create_cone(self.bm, cap_ends=caps, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length)
        m = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        m.translation = (a + b) / 2
        bmesh.ops.transform(self.bm, matrix=m, verts=res['verts'])
        self._finish(res['verts'], slot, wear)
        for f in {f for v in res['verts'] for f in v.link_faces}: f.smooth = len(f.verts) == 4
        return self

    def quad(self, corners, slot, uv=((0, 0), (1, 0), (1, 1), (0, 1))):
        """Corners: bottom left, bottom right, top right, top left, as seen from the front."""
        vs = [self.bm.verts.new(Vector(c)) for c in corners]
        f = self.bm.faces.new(vs)
        for l, t in zip(f.loops, uv): l[self.uv].uv = t
        return self._finish(vs, slot, 0, uv='keep')

    def sheet(self, fn, nu, nv, slot, smooth=True, uv=lambda u, v: (u, v)):
        g = [[self.bm.verts.new(Vector(fn(i / nu, j / nv))) for i in range(nu + 1)] for j in range(nv + 1)]
        for j in range(nv):
            for i in range(nu):
                f = self.bm.faces.new((g[j][i], g[j][i + 1], g[j + 1][i + 1], g[j + 1][i]))
                for l, (a, b) in zip(f.loops, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))): l[self.uv].uv = uv(a / nu, b / nv)
        return self._finish([v for r in g for v in r], slot, 0, uv='keep', smooth=smooth)

    def hull(self, *pts): self.hulls.append([Vector(p) for p in pts]); return self

    def solid(self, c, s):
        x, y, z = (k / 2 for k in s)
        return self.hull(*[(c[0] + i * x, c[1] + j * y, c[2] + k * z) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)])


def bolts(p, xs, y, zs, slot='Trim'):
    for x in xs:
        for z in zs: p.box((x, y, z), (5, 3, 5), slot, 1)

# ------------------------------------------------------------------ floors
def floor(name, w, d, t=40):
    p = Piece(name)
    nx, ny = max(1, w // 200), max(1, d // 200)
    p.box((0, 0, -t / 2 - 2), (w, d, t - 4), 'Surface', 0)
    for i in range(nx):
        for j in range(ny):
            p.box((-w / 2 + (i + .5) * w / nx, -d / 2 + (j + .5) * d / ny, -4), (w / nx - 1.5, d / ny - 1.5, 8), 'Surface', 1.5)
    p.solid((0, 0, -t / 2), (w, d, t))
    return p
floor('SM_AK_Floor_400x400', 400, 400); floor('SM_AK_Floor_200x400', 200, 400); floor('SM_AK_Floor_200x200', 200, 200)
floor('SM_AK_Floor_800x800', 800, 800)

p = Piece('SM_AK_Catwalk_400x400')
for y in (-192, 192): p.box((0, y, -12), (400, 16, 24), 'Accent', 2)
for x in (-192, 0, 192): p.box((x, 0, -14), (12, 370, 18), 'Trim', 1.5)
for i in range(18): p.box((-191.25 + i * 22.5, 0, -3), (13, 368, 5), 'Trim', 0)
for y in (-90, 0, 90): p.box((0, y, -6), (396, 5, 8), 'Trim', 0)
p.solid((0, 0, -12), (400, 400, 24))

for h in (400, 200):
    p = Piece('SM_AK_Block_400x400x%d' % h)
    p.box((0, 0, h / 2), (396, 396, h), 'Surface', 3)
    p.box((0, 0, h - 11), (400, 400, 18), 'Trim', 2); p.box((0, 0, 12), (400, 400, 24), 'Trim', 2)
    for s in (-1, 1):
        for t in (-1, 1): p.box((s * 192, t * 192, h / 2), (18, 18, h - 2), 'Trim', 2)
    p.solid((0, 0, h / 2), (400, 400, h))

# ------------------------------------------------------------------ walls: along X, 40 thick
def wall_core(p, x0, x1, z0, z1, panel=True):
    if z1 in (200, 400): z1 -= 1.5  # never level with the floor on top
    w, h = x1 - x0, z1 - z0
    p.box(((x0 + x1) / 2, 0, (z0 + z1) / 2), (w, 34, h), 'Surface', 1.5)
    if not panel: return
    n = max(1, round(w / 200))
    for i in range(n):
        for s in (-1, 1): p.box((x0 + (i + .5) * w / n, s * 17, (z0 + z1) / 2), (w / n - 5, 6, h - 5), 'Surface', 2.5)

def wall(name, w, h):
    p = Piece(name)
    wall_core(p, -w / 2, w / 2, 0, h)
    for s in (-1, 1): p.box((0, s * 18, 14), (w, 5, 28), 'Trim', 1.5)
    p.solid((0, 0, h / 2), (w, 40, h))
    return p
wall('SM_AK_Wall_400x400', 400, 400); wall('SM_AK_Wall_200x400', 200, 400); wall('SM_AK_Wall_400x200', 400, 200)

p = Piece('SM_AK_WallDoor_400x400')
wall_core(p, -200, -120, 0, 400); wall_core(p, 120, 200, 0, 400); wall_core(p, -120, 120, 300, 400)
for s in (-1, 1): p.box((s * 122, 0, 150), (10, 48, 300), 'Accent', 2)
p.box((0, 0, 303), (254, 48, 10), 'Accent', 2)
for s in (-1, 1): p.box((0, s * 24, 330), (90, 6, 10), 'Glow', 1)
p.solid((-160, 0, 200), (80, 40, 400)); p.solid((160, 0, 200), (80, 40, 400)); p.solid((0, 0, 350), (240, 40, 100))

p = Piece('SM_AK_WallWindow_400x400')  # sill 100: vault through, or shoot over it
wall_core(p, -200, -160, 0, 400); wall_core(p, 160, 200, 0, 400); wall_core(p, -160, 160, 0, 100); wall_core(p, -160, 160, 300, 400)
p.box((0, 0, 102), (330, 54, 8), 'Accent', 2); p.box((0, 0, 298), (330, 46, 8), 'Trim', 2)
for s in (-1, 1): p.box((s * 161, 0, 200), (8, 46, 200), 'Trim', 2)
p.solid((-180, 0, 200), (40, 40, 400)); p.solid((180, 0, 200), (40, 40, 400)); p.solid((0, 0, 50), (320, 40, 100)); p.solid((0, 0, 350), (320, 40, 100))

p = Piece('SM_AK_WallGlass_400x400')  # see through, blocks movement and bullets
for x in (-195, -65, 65, 195): p.box((x, 0, 200), (10, 24, 400), 'Trim', 2)
for z in (6, 130, 394): p.box((0, 0, z), (400, 26, 12), 'Trim', 2)
p.box((0, 0, 200), (384, 4, 380), 'Glass', 0)
p.solid((0, 0, 200), (400, 24, 400))

p = Piece('SM_AK_WallRun_800x400')  # board for wall runs: smooth both sides, no trim on the running face
p.box((0, 0, 200), (800, 34, 392), 'Surface', 3)
for s in (-1, 1):
    p.quad([(400, 18.2, 8), (-400, 18.2, 8), (-400, 18.2, 392), (400, 18.2, 392)] if s > 0 else
           [(-400, -18.2, 8), (400, -18.2, 8), (400, -18.2, 392), (-400, -18.2, 392)], 'Sign')
p.box((0, 0, 397), (806, 44, 10), 'Accent', 2); p.box((0, 0, 3), (806, 44, 10), 'Accent', 2)
for s in (-1, 1): p.box((s * 401, 0, 200), (8, 44, 400), 'Accent', 2)
p.solid((0, 0, 200), (806, 40, 402))

p = Piece('SM_AK_BoardLegs_800x100')  # stands a wall run board 100 cm off the floor
for x in (-340, 0, 340):
    p.box((x, 0, 50), (22, 30, 100), 'Trim', 2); p.box((x, 0, 4), (60, 90, 8), 'Trim', 2)
    for s in (-1, 1): p.box((x, s * 26, 34), (10, 8, 78), 'Accent', 1, rot=(s * 28, 0, 0))
    p.solid((x, 0, 50), (30, 40, 100))

p = Piece('SM_AK_Pillar_400')
p.box((0, 0, 200), (52, 52, 400), 'Surface', 5); p.box((0, 0, 14), (62, 62, 28), 'Trim', 3); p.box((0, 0, 388), (62, 62, 24), 'Trim', 3)
p.box((0, 0, 250), (55, 55, 14), 'Accent', 2)
p.solid((0, 0, 200), (56, 56, 400))

p = Piece('SM_AK_Parapet_400x100')
p.box((0, 0, 46), (400, 30, 92), 'Surface', 3); p.box((0, 0, 95), (400, 42, 10), 'Trim', 2)
p.solid((0, 0, 50), (400, 40, 100))
p = Piece('SM_AK_Railing_400')
for x in (-190, -63, 63, 190): p.box((x, 0, 50), (6, 6, 100), 'Accent', 1)
for z in (52, 100): p.tube((-200, 0, z), (200, 0, z), 3.2, 'Accent', 10)
p.box((0, 0, 8), (400, 3, 14), 'Trim', .5)
p.solid((0, 0, 51), (400, 10, 102))
p = Piece('SM_AK_Railing_200')
for x in (-90, 90): p.box((x, 0, 50), (6, 6, 100), 'Accent', 1)
for z in (52, 100): p.tube((-100, 0, z), (100, 0, z), 3.2, 'Accent', 10)
p.box((0, 0, 8), (200, 3, 14), 'Trim', .5)
p.solid((0, 0, 51), (200, 10, 102))

# ------------------------------------------------------------------ ramps, rise towards +X, 26.6 degrees
def ramp(name, l, h, w=400, closed=True):
    p = Piece(name); a = l / 2; y = w / 2
    ang = math.degrees(math.atan2(h, l)); L = math.hypot(l, h)
    if closed: p.prism([(-a, 0), (a, 0), (a, h - 6), (-a + 12, 0.1)], 'y', -y + 4, y - 4, 'Surface', 1)
    def deck(x, zoff): return Vector((x, 0, (x + a) * h / l + zoff))
    n = Vector((-h, 0, l)).normalized()
    # deck plate and grip strips
    p.prism([(-a, 0), (a, h), (a, h - 14), (-a + 28, 0)], 'y', -y, y, 'Trim', 1)
    k = int(L // 50)
    for i in range(1, k):
        x = -a + i * l / k
        p.box(deck(x, .6), (12, w - 60, 2.4), 'Rubber', 0, rot=(0, -ang, 0))
    for s in (-1, 1):
        p.prism([(-a, 0), (-a, 6), (a, h + 6), (a, h - 22), (-a + 44, 0)], 'y', s * y - (0 if s < 0 else 12), s * y + (12 if s < 0 else 0), 'Accent', 1)
    if not closed:
        for x in (a - 30,):
            for s in (-1, 1): p.box((x, s * (y - 20), (x + a) * h / l / 2 - 8), (16, 16, (x + a) * h / l - 12), 'Trim', 2)
    p.hull((-a, -y, 0), (-a, y, 0), (a, -y, 0 if closed else h - 20), (a, y, 0 if closed else h - 20), (a, -y, h), (a, y, h)) if closed else \
        p.hull((-a, -y, 0), (-a, y, 0), (-a + 40, -y, 0), (-a + 40, y, 0), (a, -y, h - 20), (a, y, h - 20), (a, -y, h), (a, y, h))
ramp('SM_AK_Ramp_800x400x400', 800, 400); ramp('SM_AK_Ramp_400x400x200', 400, 200)
ramp('SM_AK_Ramp_800x200x400', 800, 400, 200); ramp('SM_AK_RampOpen_800x400x400', 800, 400, closed=False)

p = Piece('SM_AK_Stairs_800x400x400')
for i in range(20):
    x = -400 + (i + .5) * 40
    p.box((x, 0, (i + 1) * 20 - 5), (42, 392, 10), 'Surface', 1.5); p.box((x + 16, 0, (i + 1) * 20 - 18), (6, 380, 20), 'Trim', 0)
for s in (-1, 1): p.prism([(-400, 0), (-400, 26), (400, 426), (400, 370), (-340, 0)], 'y', s * 200 - (0 if s < 0 else 10), s * 200 + (10 if s < 0 else 0), 'Accent')
p.hull((-400, -200, 0), (-400, 200, 0), (400, -200, 380), (400, 200, 380), (400, -200, 400), (400, 200, 400), (-360, -200, 0), (-360, 200, 0))

# ------------------------------------------------------------------ cover
p = Piece('SM_AK_Barrier_200x110')  # a cast barrier with an army's steel shoulder on it
p.prism([(-34, 0), (34, 0), (34, 16), (17, 42), (15, 88), (-15, 88), (-17, 42), (-34, 16)], 'x', -100, 100, 'Surface', 1, 2.5)
p.prism([(-17, 74), (17, 74), (15, 104), (9, 112), (-9, 112), (-15, 104)], 'x', -94, 94, 'Trim', 1, 1.5)
for x in (-60, 0, 60):
    for s in (-1, 1): p.box((x, s * 17.5, 84), (34, 3, 16), 'Trim', 1)
for s in (-1, 1): p.box((0, s * 15.4, 97), (150, 2, 3), 'Glow', 0)
p.solid((0, 0, 22), (200, 62, 44)); p.solid((0, 0, 55), (200, 32, 110))
p = Piece('SM_AK_CoverWall_200x150')  # a field shield: folded plate, ribs, a lit slit. Chest high, vaults at full speed
p.prism([(-20, 12), (20, 12), (20, 60), (14, 84), (14, 138), (-14, 138), (-14, 84), (-20, 60)], 'x', -98, 98, 'Surface', 1, 2.5)
p.box((0, 0, 144), (206, 50, 12), 'Accent', 3); p.box((0, 0, 8), (206, 50, 16), 'Trim', 3)
for s in (-1, 1):
    for x in (-92, -31, 31, 92): p.prism([(s * 14, 16), (s * 25, 16), (s * 25, 66), (s * 19, 92), (s * 19, 138), (s * 14, 138)], 'x', x - 6, x + 6, 'Trim', 1)
    for x in (-61, 0, 61): p.box((x, s * 20.5, 36), (40, 3, 30), 'Trim', 1.5); p.box((x, s * 15, 112), (44, 4, 30), 'Surface', 2)
    p.box((0, s * 15.5, 91), (170, 2.5, 3.5), 'Glow', 0)
p.solid((0, 0, 75), (206, 48, 150))

def case(name, l, w, h):  # an army's supply crate: cut corners, clamps, a status light. The slots keep the order the maps know
    p = Piece(name)
    for z in ('Surface', 'Trim', 'Accent'): p.slot(z)
    c = min(l, w) * .13; q = [(-l / 2 + 4 + c, -w / 2 + 4), (l / 2 - 4 - c, -w / 2 + 4), (l / 2 - 4, -w / 2 + 4 + c), (l / 2 - 4, w / 2 - 4 - c), (l / 2 - 4 - c, w / 2 - 4), (-l / 2 + 4 + c, w / 2 - 4), (-l / 2 + 4, w / 2 - 4 - c), (-l / 2 + 4, -w / 2 + 4 + c)]
    p.prism(q, 'z', 5, h * .62, 'Surface', 1, 2.5); p.prism(q, 'z', h * .66, h - 5, 'Surface', 1, 2.5); p.prism([(x * .97, y * .97) for x, y in q], 'z', h * .61, h * .67, 'Trim', 0)
    for sx in (-1, 1):
        for sy in (-1, 1): p.box((sx * (l / 2 - 12), sy * (w / 2 - 12), 7), (24, 24, 14), 'Trim', 2); p.box((sx * (l / 2 - 14), sy * (w / 2 - 14), h - 6), (28, 28, 12), 'Trim', 2)
    for s in (-1, 1):
        n = max(1, int(l // 70))
        for i in range(n): x = (i - (n - 1) / 2) * 62; p.box((x, s * (w / 2 - 3), h * .64), (15, 6, h * .16), 'Accent', 1.5); p.box((x, s * (w / 2 - 3.5), h * .34), (40, 4, h * .26), 'Trim', 1.5)
        p.box((s * (l / 2 - 3), 0, h * .36), (6, w * .44, h * .3), 'Trim', 2); p.box((s * (l / 2 - 2), 0, h * .36), (4, w * .3, 5), 'Accent', 1)
        p.box((s * (l / 2 - 3), w * .2, h * .8), (6, 16, 5), 'Glow', 0)
    p.box((0, 0, h - 3), (l * .6, w * .5, 6), 'Trim', 2)
    p.solid((0, 0, h / 2), (l, w, h))
case('SM_AK_Case_160x100x100', 160, 100, 100); case('SM_AK_Case_100x100x100', 100, 100, 100); case('SM_AK_Case_200x200x200', 200, 200, 200)

p = Piece('SM_AK_Container_600x240x260')
for s in (-1, 1):
    p.box((0, s * 113, 130), (590, 6, 240), 'Surface', 0)
    for i in range(26): p.box((-281 + i * 22.5, s * 117, 130), (11, 6, 228), 'Surface', 2)
    for t in (-1, 1): p.box((s * 292, t * 112, 130), (16, 16, 260), 'Trim', 3)
    p.box((0, s * 112, 252), (600, 16, 16), 'Trim', 3); p.box((0, s * 112, 8), (600, 16, 16), 'Trim', 3)
    p.box((s * 294, 0, 130), (6, 216, 236), 'Surface', 2)
    for y in (-70, -30, 30, 70): p.tube((s * 299, y, 14), (s * 299, y, 246), 2.6, 'Trim', 8)
    p.box((s * 292, 0, 252), (16, 240, 16), 'Trim', 3)
p.box((0, 0, 255), (580, 224, 6), 'Surface', 0)
for i in range(12): p.box((-264 + i * 48, 0, 258), (22, 216, 4), 'Surface', 1.5)
p.solid((0, 0, 130), (600, 240, 260))

p = Piece('SM_AK_Inflatable_300x100x130')  # glossy air barrier
def torus_tube(z, r, L):
    def fn(u, v):
        x = (u - .5) * L; e = max(0, abs(x) - (L / 2 - r)) / r
        rr = r * math.sqrt(max(0, 1 - e * e)) * (1 - .07 * (1 - abs(math.sin(u * math.pi * 7))) ** 4)
        a = v * 2 * math.pi
        return (x, rr * math.sin(a), z + rr * math.cos(a) * .92)
    p.sheet(fn, 84, 18, 'Surface')
torus_tube(33, 37, 300); torus_tube(75, 33, 290); torus_tube(109, 25, 272)
for x in (-95, 0, 95): p.box((x, 0, 62), (9, 82, 124), 'Rubber', 3)
p.box((0, 0, 5), (260, 84, 10), 'Rubber', 3); p.tube((142, 0, 30), (156, 0, 30), 5, 'Trim', 10)
p.solid((0, 0, 65), (296, 70, 130))

def planter(name, l, w, h=100):
    p = Piece(name)
    for s in (-1, 1):
        p.box((0, s * (w / 2 - 8), h / 2), (l, 16, h), 'Surface', 3); p.box((s * (l / 2 - 8), 0, h / 2), (16, w - 20, h), 'Surface', 3)
    p.box((0, 0, h - 14), (l - 30, w - 30, 8), 'Soil', 0)
    for s in (-1, 1): p.box((0, s * (w / 2 - 8), h - 2), (l + 4, 22, 6), 'Accent', 2); p.box((s * (l / 2 - 8), 0, h - 2), (22, w - 20, 6), 'Accent', 2)
    p.solid((0, 0, h / 2), (l, w, h))
planter('SM_AK_Planter_400x200x100', 400, 200); planter('SM_AK_Planter_200x200x100', 200, 200); planter('SM_AK_Planter_400x100x100', 400, 100)

p = Piece('SM_AK_CRTStack_200x100x230')  # wall of dead televisions
z = 6
p.box((0, 0, 4), (204, 100, 8), 'Trim', 2)
for row, (n, h) in enumerate(((2, 82), (3, 66), (2, 74))):
    x = -100
    for i in range(n):
        w = 200 / n
        cx = x + w / 2; x += w; d = rnd.uniform(84, 96); cz = z + h / 2
        p.box((cx, 0, cz), (w - 3, d, h - 3), 'Surface', 4)
        for s in (-1, 1):
            p.box((cx - w * .07, s * d / 2, cz), (w * .78, 5, h * .84), 'Rubber', 2)
            X, Z, Y = w * .34, h * .36, s * (d / 2 + 3)
            cl = [(cx - w * .07 - X * -s * -1, Y, cz - Z), (cx - w * .07 + X * -s * -1, Y, cz - Z), (cx - w * .07 + X * -s * -1, Y, cz + Z), (cx - w * .07 - X * -s * -1, Y, cz + Z)]
            if s < 0: cl = [(cx - w * .07 - X, Y, cz - Z), (cx - w * .07 + X, Y, cz - Z), (cx - w * .07 + X, Y, cz + Z), (cx - w * .07 - X, Y, cz + Z)]
            else: cl = [(cx - w * .07 + X, Y, cz - Z), (cx - w * .07 - X, Y, cz - Z), (cx - w * .07 - X, Y, cz + Z), (cx - w * .07 + X, Y, cz + Z)]
            p.quad(cl, 'Glow')
            for k in range(3): p.box((cx + w * .42, s * d / 2, cz - h * .2 + k * h * .16), (4, 4, 5), 'Trim', 1)
    z += h
p.solid((0, 0, 115), (204, 96, 230))

p = Piece('SM_AK_Server_100x100x220')
p.box((0, 0, 110), (96, 96, 220), 'Trim', 4)
for s in (-1, 1):
    for i in range(9): p.box((0, s * 48, 22 + i * 22), (84, 6, 17), 'Surface', 1.5); p.box((-28 + (i * 37 % 50), s * 51.5, 22 + i * 22), (10, 2, 3), 'Glow', 0)
p.solid((0, 0, 110), (100, 104, 220))

# ------------------------------------------------------------------ props
p = Piece('SM_AK_HVAC_200x200x150')
p.box((0, 0, 78), (192, 192, 128), 'Surface', 5); p.box((0, 0, 7), (200, 200, 14), 'Trim', 3); p.box((0, 0, 143), (200, 200, 12), 'Trim', 3)
for s in (-1, 1):
    for i in range(8): p.box((0, s * 97, 30 + i * 13), (160, 5, 6), 'Trim', 0, rot=(s * 25, 0, 0))
p.tube((0, 0, 148), (0, 0, 153), 78, 'Trim', 28)
for i in range(6): p.box((0, 0, 154), (150, 6, 3), 'Accent', 0, rot=(0, 0, i * 30))
p.solid((0, 0, 75), (200, 200, 150))
p = Piece('SM_AK_Duct_400')
p.box((0, 0, 0), (400, 70, 60), 'Surface', 4)
for x in (-196, -65, 65, 196): p.box((x, 0, 0), (8, 78, 68), 'Trim', 2)
p.solid((0, 0, 0), (400, 74, 64))
p = Piece('SM_AK_Pipes_400')
for y, r in ((-22, 9), (0, 6), (18, 11)):
    p.tube((-200, y, 0), (200, y, 0), r, 'Surface', 14)
    for x in (-150, 0, 150): p.tube((x - 6, y, 0), (x + 6, y, 0), r + 2.5, 'Trim', 14)
for x in (-100, 100): p.box((x, 0, -12), (8, 66, 6), 'Trim', 1)
p = Piece('SM_AK_Mast_800')
for s in (-1, 1):
    for t in (-1, 1): p.tube((s * 45, t * 45, 0), (s * 14, t * 14, 800), 4.5, 'Accent', 8)
for i in range(8):
    a, b = 45 - i * 3.9, 45 - (i + 1) * 3.9; z0, z1 = i * 100, (i + 1) * 100
    for q in range(4):
        c = [(1, 1), (1, -1), (-1, -1), (-1, 1)]; u, v = c[q], c[(q + 1) % 4]
        p.tube((u[0] * a, u[1] * a, z0), (v[0] * b, v[1] * b, z1), 2, 'Trim', 6)
for z, r in ((560, 46), (680, 34)): p.tube((20, 0, z), (44, 0, z), r * .25, 'Surface', 20, r); p.tube((44, 0, z), (47, 0, z), r, 'Surface', 20)
p.tube((0, 0, 800), (0, 0, 900), 2.5, 'Trim', 8); p.box((0, 0, 905), (10, 10, 10), 'Glow', 2)
p.solid((0, 0, 200), (90, 90, 400))
p = Piece('SM_AK_Dish_200')
def bowl(u, v): a = u * 2 * math.pi; r = 96 * v; return (r * math.cos(a) * .8 + 40 * v * v * 0 + (v * v) * 34, r * math.sin(a), 130 + r * math.cos(a) * .6 * -1 + v * v * 30)
p.sheet(bowl, 32, 8, 'Surface', uv=lambda u, v: (u * 2, v * .3))
p.tube((0, 0, 0), (0, 0, 128), 9, 'Trim'); p.box((0, 0, 5), (90, 90, 10), 'Trim', 3); p.tube((0, 0, 130), (66, 0, 190), 2.5, 'Trim', 8); p.box((68, 0, 192), (16, 14, 14), 'Accent', 2)
p.solid((0, 0, 64), (40, 40, 128))
p = Piece('SM_AK_Lamp_200')
p.box((0, 0, 0), (200, 16, 12), 'Trim', 2); p.box((0, 0, -7), (186, 9, 5), 'Glow', 1)
p = Piece('SM_AK_Floodlight_300')
p.tube((0, 0, 0), (0, 0, 290), 6, 'Trim', 12); p.box((0, 0, 5), (50, 50, 10), 'Trim', 2); p.box((0, 0, 290), (10, 130, 10), 'Trim', 2)
for y in (-42, 42): p.box((8, y, 292), (22, 62, 42), 'Accent', 3, rot=(0, 18, 0)); p.box((21, y, 288), (3, 52, 32), 'Glow', 0, rot=(0, 18, 0))
p.solid((0, 0, 150), (20, 20, 300))
p = Piece('SM_AK_Vending_100x90x200')
p.box((0, 0, 100), (100, 86, 200), 'Surface', 5); p.quad([(-44, -43.6, 62), (22, -43.6, 62), (22, -43.6, 186), (-44, -43.6, 186)], 'Glow')
p.box((36, -43, 120), (18, 5, 60), 'Trim', 1); p.box((-10, -43, 34), (66, 5, 26), 'Rubber', 2)
p.solid((0, 0, 100), (100, 90, 200))
p = Piece('SM_AK_Bench_200')
for i in range(4): p.box((0, -21 + i * 14, 45), (200, 11, 6), 'Accent', 1.5)
for x in (-75, 75): p.box((x, 0, 21), (10, 50, 42), 'Trim', 2)
p.solid((0, 0, 24), (200, 56, 48))
p = Piece('SM_AK_Awning_400x150')  # hangs on a wall: back edge on the pivot
p.sheet(lambda u, v: ((u - .5) * 400, -v * 150, -v * 55 - 7 * math.sin(v * math.pi) - 3 * math.sin(u * math.pi * 8) * v), 32, 8, 'Rubber', uv=lambda u, v: (u, v * .4))
for x in (-196, 0, 196): p.tube((x, 0, 2), (x, -150, -55), 2.5, 'Trim', 8)

# ------------------------------------------------------------------ signs: picture faces -Y, whole picture 0..1
def sign(name, w, h, d=18, legs=0, both=False):
    p = Piece(name)
    z = legs + h / 2
    p.box((0, 0, z), (w, d, h), 'Trim', 2)
    f = 7
    p.quad([(-w / 2 + f, -d / 2 - .8, z - h / 2 + f), (w / 2 - f, -d / 2 - .8, z - h / 2 + f), (w / 2 - f, -d / 2 - .8, z + h / 2 - f), (-w / 2 + f, -d / 2 - .8, z + h / 2 - f)], 'Sign')
    if both: p.quad([(w / 2 - f, d / 2 + .8, z - h / 2 + f), (-w / 2 + f, d / 2 + .8, z - h / 2 + f), (-w / 2 + f, d / 2 + .8, z + h / 2 - f), (w / 2 - f, d / 2 + .8, z + h / 2 - f)], 'Sign')
    if legs:
        for x in (-w * .38, w * .38): p.box((x, d * .5, legs / 2 + h * .3), (14, 14, legs + h * .6), 'Trim', 2); p.solid((x, d * .5, legs / 2), (16, 16, legs))
    p.solid((0, 0, z), (w, d, h))
sign('SM_AK_Sign_800x400', 800, 400, 24); sign('SM_AK_Sign_800x400_Legs', 800, 400, 24, 200); sign('SM_AK_Sign_400x200', 400, 200); sign('SM_AK_Sign_200x100', 200, 100, 12)
sign('SM_AK_SignBlade_100x300', 100, 300, 20, both=True); sign('SM_AK_Screen_300x170', 300, 170, 14)
p = Piece('SM_AK_Banner_150x400')  # cloth, hangs from the pivot
p.sheet(lambda u, v: ((u - .5) * 150, -4 - 6 * math.sin(v * 5 + u * 2) * v, -400 + v * 400), 6, 18, 'Sign');
PIECES['SM_AK_Banner_150x400'].box((0, -2, 2), (166, 8, 8), 'Trim', 2)

# ------------------------------------------------------------------ plants: cards, no collision
def cards(p, n, r, h, spread, lean=.25, z=0, aspect=1.0):
    for i in range(n):
        a = i * math.pi / n * (1 if n < 5 else 2.4) + rnd.uniform(-.2, .2)
        cx, cy = rnd.uniform(-spread[0], spread[0]), rnd.uniform(-spread[1], spread[1]); s = rnd.uniform(.8, 1.15)
        dx, dy = math.cos(a) * r * s, math.sin(a) * r * s; lx, ly = -math.sin(a) * h * lean * rnd.uniform(-1, 1), math.cos(a) * h * lean * rnd.uniform(-1, 1)
        hh = h * s
        p.quad([(cx - dx, cy - dy, z), (cx + dx, cy + dy, z), (cx + dx + lx, cy + dy + ly, z + hh), (cx - dx + lx, cy - dy + ly, z + hh)], 'Leaf')
cards(Piece('SM_AK_Shrub_A'), 9, 62, 105, (38, 38)); cards(Piece('SM_AK_Shrub_Row_400'), 22, 60, 95, (150, 34)); cards(Piece('SM_AK_Grass_Tuft'), 5, 38, 52, (14, 14), .3)
p = Piece('SM_AK_Tree_Small')
pts = [(0, 0, 0), (8, 4, 90), (-4, 12, 170), (10, 2, 240)]
for a, b, r in zip(pts, pts[1:], (9, 7, 5.5)): p.tube(a, b, r, 'Soil', 9, r - 1.6)
for i in range(6): a = i * 1.05; p.tube(pts[2 + (i % 2)], (math.cos(a) * 85, math.sin(a) * 85, 270 + 30 * (i % 3)), 3.5, 'Soil', 6, 1.2)
cards(p, 16, 85, 150, (80, 80), .5, 215)
def ivy(name, w, h, n):
    p = Piece(name)  # hangs from the pivot, wall behind it at +Y
    for i in range(n):
        x0 = -w / 2 + rnd.uniform(0, w * .25) + i * w / n * .8; ww = w / n * rnd.uniform(1.3, 1.8); hh = h * rnd.uniform(.6, 1.05); ph = rnd.uniform(0, 6); off = -4 - i * 2.2
        p.sheet(lambda u, v: (x0 + (u - .3) * ww, off - 9 * math.sin(v * 4 + ph + u * 3) * (1 - v) - 12 * (1 - v) * 0, 12 - (1 - v) * hh), 4, 8, 'Leaf')
    p.sheet(lambda u, v: ((u - .5) * w, -22 + v * 60, 10 + 8 * math.sin(u * 11) + 6 * v), 10, 3, 'Leaf')
ivy('SM_AK_Ivy_400x200', 400, 200, 5); ivy('SM_AK_Ivy_200x300', 200, 300, 3)

# ------------------------------------------------------------------ backdrop, never reachable
def tower(name, parts):
    p = Piece(name)
    for c, s in parts: p.box(c, s, 'Facade', 0, tile=3200)
    top = max(c[2] + s[2] / 2 for c, s in parts)
    p.box((0, 0, top + 60), (300, 300, 120), 'Trim', 0); p.tube((60, 60, top), (60, 60, top + 900), 14, 'Trim', 6)
tower('SM_AK_Skyline_A', [((0, 0, 4000), (2000, 2000, 8000)), ((0, 0, 8600), (1500, 1500, 1200))])
tower('SM_AK_Skyline_B', [((0, 0, 3000), (3200, 1800, 6000)), ((-600, 0, 6700), (1600, 1500, 1400))])
tower('SM_AK_Skyline_C', [((0, 0, 5200), (1600, 1600, 10400)), ((900, 0, 2600), (1200, 1400, 5200))])

# ------------------------------------------------------------------ candles: a dish with seven, no collision
p = Piece('SM_AK_Candles')
p.tube((0, 0, 0), (0, 0, 2), 24, 'Trim', 24, 26)
for x, y, r, h in ((0, 0, 4.5, 24), (10, 3, 4, 17), (-9, 6, 4.2, 20), (3, -11, 3.6, 13), (-8, -8, 4, 10), (13, -8, 3.2, 8), (4, 13, 3.8, 11)):
    p.tube((x, y, 1.5), (x, y, h), r, 'Wax', 20, r * .94); p.tube((x, y, 1.5), (x, y, 3), r + 2.2, 'Wax', 20, r + .6)
    for a in (.4, 2.3, 4.6): p.tube((x + r * .9 * math.cos(a), y + r * .9 * math.sin(a), h - .6), (x + r * math.cos(a), y + r * math.sin(a), h * (.45 + .1 * a % .3)), .9, 'Wax', 8, .5)
    p.tube((x, y, h), (x, y, h + 1.2), .25, 'Rubber', 6); p.tube((x, y, h + 1), (x, y, h + 2.6), .35, 'Glow', 10, .95); p.tube((x, y, h + 2.6), (x, y, h + 6), .95, 'Glow', 10, .05)

# ------------------------------------------------------------------ neon: bent glass tube on a wall, faces -Y, middle on the pivot, no collision
def neon(name, strokes, bars=()):
    p = Piece(name)
    for pts in strokes:
        for a, b in zip(pts, pts[1:]): p.tube((a[0], -9, a[1]), (b[0], -9, b[1]), 2.5, 'Glow', 10)
        for x, z in (pts[0], pts[-1]): p.tube((x, -9, z), (x, 0, z), 1.3, 'Trim', 8)
    for z, w in bars: p.box((0, -2, z), (w, 4, 4), 'Trim', 0)
FONT = dict(D=[[(0, 0), (0, 10), (4, 10), (7, 7), (7, 3), (4, 0), (0, 0)]], E=[[(7, 0), (0, 0), (0, 10), (7, 10)], [(0, 5), (5, 5)]], A=[[(0, 0), (3.5, 10), (7, 0)], [(1.4, 4), (5.6, 4)]], I=[[(3.5, 0), (3.5, 10)]], R=[[(0, 0), (0, 10), (5, 10), (7, 8), (7, 6), (5, 5), (0, 5)], [(3.5, 5), (7, 0)]])
strokes, x = [], 0
for ch in 'DEAD AIR':
    if ch == 'I': strokes += [[((x + a - 2) * 6, b * 6 - 30) for a, b in s] for s in FONT[ch]]; x += 6; continue
    if ch != ' ': strokes += [[((x + a) * 6, b * 6 - 30) for a, b in s] for s in FONT[ch]]
    x += 10 if ch != ' ' else 5
half = (x - 3) * 3; neon('SM_AK_Neon_DeadAir', [[(a - half, b) for a, b in s] for s in strokes], ((-20, half * 2), (20, half * 2)))
ring = [(70 * math.cos(i * math.pi / 14), 70 * math.sin(i * math.pi / 14)) for i in range(29)]
neon('SM_AK_Neon_Wave', [ring, [(-120 + i * 6, 34 * math.sin(i * .62) * math.exp(-((i - 20) / 11) ** 2)) for i in range(41)]], ((0, 236),))
neon('SM_AK_Neon_Bolt', [[(-10, 80), (-46, -8), (-6, -8), (-24, -80), (46, 18), (6, 18), (34, 80), (-10, 80)]], ((0, 60), (60, 40)))

# ------------------------------------------------------------------ glowing fungi, no collision
def cap(p, x, y, z, r, h):
    p.sheet(lambda u, v: (x + r * math.sin(v * math.pi / 2) * math.cos(u * 2 * math.pi), y + r * math.sin(v * math.pi / 2) * math.sin(u * 2 * math.pi), z + h * math.cos(v * math.pi / 2)), 14, 5, 'Fungus'); p.tube((x, y, z - h * .12), (x, y, z), r * .3, 'Fungus', 14, r, caps=False)
rnd = random.Random(31); p = Piece('SM_AK_Fungi')
for i in range(17):
    a, q = rnd.uniform(0, 6.283), 30 * rnd.random() ** .6; x, y, h = q * math.cos(a), q * math.sin(a) * .8, rnd.uniform(5, 24) * (1.2 - q / 40); x2, y2 = x + rnd.uniform(-3, 3), y + rnd.uniform(-3, 3)
    p.tube((x, y, -1), (x2, y2, h), .9, 'Fungus', 8, .6, caps=False); cap(p, x2, y2, h, rnd.uniform(2.4, 6.5), rnd.uniform(2, 4.5))
p = Piece('SM_AK_Fungi_Shelf')  # on a wall: wall plane y = 0, faces -Y
for i in range(13):
    x, z, r = rnd.uniform(-34, 34), rnd.uniform(-45, 45), rnd.uniform(6, 15)
    p.sheet(lambda u, v: (x + r * v * math.cos(math.pi * (1 + u)), 1 + r * .8 * v * math.sin(math.pi * (1 + u)), z + 2.5 * (1 - v * v)), 12, 4, 'Fungus'); p.sheet(lambda u, v: (x + r * v * math.cos(math.pi * (1 + u)), 1 + r * .8 * v * math.sin(math.pi * (1 + u)), z - 3 * (1 - v)), 12, 4, 'Fungus')

# ------------------------------------------------------------------ dust in the air: specks the material turns to the camera, no collision
p = Piece('SM_AK_Dust_400')
for i in range(450):
    x, y, z = rnd.uniform(-200, 200), rnd.uniform(-200, 200), rnd.uniform(10, 330); p.quad([(x - .3, y, z - .3), (x + .3, y, z - .3), (x + .3, y, z + .3), (x - .3, y, z + .3)], 'Dust')
# ------------------------------------------------------------------ the slum: scrap, cables, bedding, fire. Things on a wall: wall plane y = 0, they face -Y
rnd = random.Random(71)
def wavy(p, x0, x1, z0, z1, y=0, slot='Surface', amp=2.6, step=7.6, lean=0.0):
    """Corrugated iron, both faces."""
    n = max(2, int((x1 - x0) / (step / 2)))
    for s in (-1, 1): p.sheet(lambda u, v: (x0 + (x1 - x0) * (u if s < 0 else 1 - u), y + amp * math.sin((u if s < 0 else 1 - u) * n * math.pi / 2) + s * .5 + lean * v, z0 + (z1 - z0) * v), n * 2, 1, slot, uv=lambda u, v: ((x1 - x0) * u / 400, (z1 - z0) * v / 400))
def sack(p, x, y, z, r, h, slot='Rubber'):
    a, b = rnd.uniform(0, 6), rnd.uniform(.05, .13)
    def fn(u, v):
        t, k = u * 2 * math.pi, v * math.pi; w = r * math.sin(k) ** .72 * (1 + b * math.sin(3 * t + a) + b * .7 * math.sin(7 * t + a * 2) * math.sin(k)); return (x + w * math.cos(t), y + w * math.sin(t) * .9, z + h * (.5 - .5 * math.cos(k)) ** .85)
    p.sheet(fn, 18, 9, slot, uv=lambda u, v: (u * r / 60, v * h / 60)); p.tube((x, y, z + h - 2), (x + rnd.uniform(-3, 3), y, z + h + r * .28), r * .10, slot, 8, r * .17)
def sag(a, b, drop, n=14): return [tuple(a[k] + (b[k] - a[k]) * i / n - (drop * 4 * (i / n) * (1 - i / n) if k == 2 else 0) for k in range(3)) for i in range(n + 1)]
def wire(p, pts, r, slot='Rubber', seg=6):
    for a, b in zip(pts, pts[1:]): p.tube(a, b, r, slot, seg, caps=False)
def cloth(p, x, w, h, z, slot, y=0, tilt=0.0):
    f = rnd.uniform(0, 6); p.sheet(lambda u, v: (x + (u - .5) * w * (1 - .06 * v), y + 4 * math.sin(u * 9 + f) * v + 2 * math.sin(v * 6 + f), z - h * v - tilt * (u - .5)), 12, 8, slot, uv=lambda u, v: (u, v))

p = Piece('SM_AK_Barricade_300x100x130')  # doors, iron and furniture thrown together. Vaults like any low cover
p.box((0, 0, 26), (286, 84, 52), 'Trim', 3); p.box((-70, 6, 78), (130, 70, 50), 'Surface', 3, rot=(0, 4, 0)); p.box((84, -4, 74), (96, 76, 46), 'Accent', 3, rot=(0, -6, 8)); wavy(p, -146, 20, 4, 122, -46, lean=6); wavy(p, 10, 148, 0, 104, 46, 'Accent', lean=-5)
for i in range(7): x = -130 + i * 43; p.box((x, rnd.uniform(-44, 44), 72), (17, 4, 118), 'Soil', 1, rot=(rnd.uniform(-9, 9), rnd.uniform(-16, 16), 0))
p.box((0, -52, 96), (280, 5, 16), 'Soil', 1, rot=(0, 3, 0)); p.box((-20, 50, 60), (250, 5, 16), 'Soil', 1, rot=(0, -5, 0)); p.solid((0, 0, 65), (300, 100, 130))

p = Piece('SM_AK_ShackRow_600x240x260')  # two rooms of iron and pallets, nobody lets you in. As big as the container
for x0, x1, s in ((-300, -96, 'Surface'), (-96, 110, 'Accent'), (110, 300, 'Surface')): wavy(p, x0, x1, 0, 236, -116, s); wavy(p, x0 + 10, x1, 0, 226, 116, 'Accent' if s == 'Surface' else 'Surface')
for s in (-1, 1): p.prism([(-116, 0), (116, 0), (116, 226), (-116, 240)], 'x', s * 298 - 1, s * 298 + 1, 'Surface')
p.prism([(-128, 246), (128, 232), (128, 238), (-128, 252)], 'x', -308, 308, 'Trim', bevel=1)
for x in (-298, -96, 110, 298): p.box((x, -118, 122), (9, 9, 244), 'Soil', 1)
p.box((-30, -121, 95), (78, 5, 190), 'Soil', 2); p.box((-30, -124, 95), (70, 3, 182), 'Trim', 1); p.tube((-2, -130, 92), (-2, -122, 92), 3, 'Accent', 8)
p.box((205, -121, 150), (92, 5, 66), 'Soil', 2); p.quad(((163, -124, 121), (247, -124, 121), (247, -124, 179), (163, -124, 179)), 'Sign'); cloth(p, -205, 120, 150, 222, 'Rubber', -122)
for i in range(5): p.box((rnd.uniform(-270, 270), rnd.uniform(-90, 90), 254), (rnd.uniform(20, 50), rnd.uniform(16, 40), 14), 'Trim', 2, rot=(0, 0, rnd.uniform(0, 90)))
wire(p, sag((-298, -118, 250), (298, -118, 246), 16), 1.6); p.solid((0, 0, 126), (612, 244, 252))

p = Piece('SM_AK_CarWreck_440x190x140')  # burnt out, glass gone
side = [(-218, 30), (-214, 74), (-150, 86), (-96, 134), (52, 136), (108, 90), (206, 78), (218, 60), (216, 30)]
p.prism(side, 'y', -88, 88, 'Surface', bevel=5)
for s in (-1, 1):
    p.prism([(-88, 92), (-60, 126), (-14, 127), (-14, 92)], 'y', s * 88 - 2, s * 88 + 2, 'Trim'); p.prism([(-4, 92), (-4, 127), (46, 128), (84, 92)], 'y', s * 88 - 2, s * 88 + 2, 'Trim')
    for x in (-138, 138): p.tube((x, s * 70, 32 if x < 0 else 27), (x, s * 95, 32 if x < 0 else 27), 32 if x < 0 else 22, 'Rubber' if x < 0 else 'Trim', 18)
    p.box((s * 60 - 160, s * 70, 80), (30, 26, 9), 'Trim', 2)
p.prism([(-140, 91), (-98, 131), (-96, 129), (-136, 88)], 'y', -76, 76, 'Trim'); p.box((158, 0, 92), (100, 168, 5), 'Accent', 2, rot=(4, -14, 3)); p.box((218, 0, 50), (10, 150, 22), 'Trim', 3)
for i in range(6): p.box((-110 + i * 34, rnd.uniform(-50, 50), 139), (rnd.uniform(14, 34), rnd.uniform(14, 34), 3), 'Soil', 1, rot=(0, 0, rnd.uniform(0, 90)))
p.solid((0, 0, 45), (438, 180, 90)); p.hull(*[(x, y, z) for y in (-84, 84) for x, z in ((-150, 86), (-96, 136), (52, 138), (108, 88))])

p = Piece('SM_AK_TrashPile_300')  # against a wall, no collision
for i in range(15): x = rnd.uniform(-125, 125); y = -rnd.uniform(18, 70 - abs(x) * .2); sack(p, x, y, rnd.uniform(-4, 22) if y > -45 else -3, rnd.uniform(20, 34), rnd.uniform(36, 60), 'Rubber' if i % 4 else 'Accent')
for i in range(7): p.box((rnd.uniform(-140, 140), rnd.uniform(-110, -30), rnd.uniform(6, 16)), (rnd.uniform(24, 60), rnd.uniform(20, 46), rnd.uniform(9, 30)), 'Soil', 1, rot=(rnd.uniform(-14, 14), rnd.uniform(-14, 14), rnd.uniform(0, 180)))
for i in range(9): x, y = rnd.uniform(-150, 150), rnd.uniform(-140, -70); p.tube((x, y, 3.4), (x + rnd.uniform(-11, 11), y + rnd.uniform(-11, 11), 3.4), 3.2, 'Trim', 10)

def drum(p, slot, h=92, r=30):
    p.tube((0, 0, 0), (0, 0, h), r, slot, 24)
    for z in (2, h * .34, h * .66, h - 2): p.tube((0, 0, z - 2), (0, 0, z + 2), r + 1.8, slot, 24)
p = Piece('SM_AK_FuelBarrel'); drum(p, 'Surface'); p.tube((0, 0, 28), (0, 0, 64), 30.6, 'Accent', 24, caps=False); p.tube((14, 8, 90), (14, 8, 96), 5, 'Trim', 10); p.tube((-15, -6, 90), (-15, -6, 94), 3, 'Trim', 10); p.solid((0, 0, 46), (58, 58, 92))
p = Piece('SM_AK_FireDrum'); p.tube((0, 0, 0), (0, 0, 84), 30, 'Surface', 24, caps=False); p.tube((0, 0, 82), (0, 0, 86), 32, 'Surface', 24, caps=False); p.tube((0, 0, 84), (0, 0, 40), 28.4, 'Surface', 24, caps=False); p.tube((0, 0, 56), (0, 0, 60), 27, 'Glow', 20)
for i in range(10): a = i * .628; p.box((30 * math.cos(a), 30 * math.sin(a), 24 + 9 * (i % 2)), (5, 5, 7), 'Glow', 0, rot=(0, 0, math.degrees(a)))
for i in range(6): a = i * 1.1; p.box((14 * math.cos(a), 14 * math.sin(a), 74), (6, 5, 52), 'Soil', 1, rot=(rnd.uniform(-22, 22), rnd.uniform(-22, 22), 0))
p.solid((0, 0, 43), (60, 60, 86))

p = Piece('SM_AK_StreetLamp_Wall')  # the light goes at (0, -112, -14)
p.box((0, -4, 0), (22, 8, 44), 'Surface', 2); wire(p, [(0, -6, 6), (0, -46, 22), (0, -92, 20), (0, -118, 8)], 3.4, 'Surface', 10); wire(p, [(0, -6, -14), (0, -52, 18)], 2, 'Surface', 8); p.tube((0, -112, 10), (0, -112, -4), 7, 'Surface', 16, 25, caps=False); p.tube((0, -112, -3), (0, -112, -9), 11, 'Glow', 14, 6)
p = Piece('SM_AK_StreetLamp_Pole')  # 460 high, the light goes at (0, -112, 432)
p.tube((0, 0, 0), (0, 0, 30), 11, 'Surface', 14, 8); p.tube((0, 0, 28), (0, 0, 460), 6.5, 'Surface', 14, 4.6); wire(p, [(0, 0, 452), (0, -46, 466), (0, -92, 466), (0, -118, 454)], 3.4, 'Surface', 10); p.tube((0, -112, 456), (0, -112, 442), 7, 'Surface', 16, 25, caps=False); p.tube((0, -112, 443), (0, -112, 437), 11, 'Glow', 14, 6)
p.box((0, -9, 150), (26, 12, 40), 'Trim', 2); wire(p, [(0, -8, 172), (3, -7, 260), (0, -7, 430)], 1.4); p.solid((0, 0, 230), (16, 16, 460))

p = Piece('SM_AK_Fusebox')  # cover hanging open, the cables come down to the wet floor
p.box((0, -9, 0), (58, 18, 82), 'Surface', 2); p.box((0, -18.6, 0), (48, 1.5, 72), 'Trim', 0); p.box((-44, -30, -1), (3, 54, 80), 'Surface', 1.5, rot=(0, 0, 24))
for i in range(8): p.box((-15 + i % 4 * 10, -20.5, 15 - i // 4 * 27), (7, 4, 15), 'Accent', 1)
p.quad(((-16, -20, -36), (16, -20, -36), (16, -20, -22), (-16, -20, -22)), 'Glow')
for i in range(4): x = -16 + i * 11; wire(p, [(x, -8, -40), (x + 4, -16, -90), (x + rnd.uniform(-14, 14), -13, -150), (x + rnd.uniform(-40, 40), -34, -196)], 1.8)
p.solid((0, -10, 0), (60, 22, 84))

p = Piece('SM_AK_Cables_800')  # hangs between two walls, pivot in the middle of the span, ends at z 0
for i in range(8): y = rnd.uniform(-16, 16); wire(p, sag((-400, y, rnd.uniform(-6, 10)), (400, y + rnd.uniform(-26, 26), rnd.uniform(-6, 10)), rnd.uniform(34, 95)), rnd.uniform(1.0, 2.8))
for x in (-210, 60, 250): p.box((x, 0, -40 - 30 * (1 - abs(x) / 400)), (12, 18, 9), 'Trim', 1.5)
p = Piece('SM_AK_Laundry_400')
wire(p, sag((-200, 0, 0), (200, 0, 0), 14), .7)
for i, (x, w, h) in enumerate(((-150, 62, 84), (-78, 44, 52), (-14, 74, 96), (66, 38, 60), (122, 66, 74))): cloth(p, x, w, h, -14 * 4 * ((x + 200) / 400) * (1 - (x + 200) / 400) + 1, ('Rubber', 'Accent', 'Sign')[i % 3])
p = Piece('SM_AK_Tarp_400x300')  # on four poles, 230 high, only the poles block
for x in (-190, 190):
    for y in (-140, 140): p.tube((x, y, 0), (x, y, 236 if y > 0 else 214), 3, 'Soil', 8); p.solid((x, y, 110), (8, 8, 220))
p.sheet(lambda u, v: (-205 + 410 * u, -160 + 320 * v, 214 + 22 * v - 30 * math.sin(u * math.pi) * math.sin(v * math.pi) + 3 * math.sin(u * 17) * math.sin(v * 13)), 20, 16, 'Rubber')

p = Piece('SM_AK_ACUnit_90'); p.box((0, -26, 0), (90, 44, 60), 'Surface', 3); p.tube((-16, -47, 0), (-16, -50, 0), 25, 'Trim', 20); p.box((29, -49, 0), (20, 2, 46), 'Trim', 0)
for i in range(6): p.box((-16, -51, -20 + i * 8), (44 - abs(i - 2.5) * 7, 1.5, 1.6), 'Accent', 0)
for x in (-34, 34): p.box((x, -20, -33), (5, 40, 5), 'Trim', 1)
wire(p, [(38, -8, -28), (40, -5, -70), (37, -4, -150)], 1.6)

p = Piece('SM_AK_Mattress'); a = 0
p.sheet(lambda u, v: (95 * math.copysign(abs(math.cos(u * 6.283)) ** .25, math.cos(u * 6.283)) * min(1, math.sin(v * math.pi) * 2.6), 44 * math.copysign(abs(math.sin(u * 6.283)) ** .25, math.sin(u * 6.283)) * min(1, math.sin(v * math.pi) * 2.6), 9 - 9 * math.cos(v * math.pi) + 1.2 * math.sin(u * 40) * math.sin(v * 9)), 40, 14, 'Surface', uv=lambda u, v: (u * 1.4, v))
cloth(p, 0, 1, 1, 0, 'Rubber'); p.sheet(lambda u, v: (-20 + 105 * u, -52 + 96 * v, 20 + 3.5 * math.sin(u * 11 + v * 5) * math.sin(v * 9) - (12 if v < .06 else 0)), 22, 18, 'Rubber'); sack(p, -70, 6, 14, 22, 14, 'Accent')
p = Piece('SM_AK_Tent_200')
for s in (-1, 1): p.sheet(lambda u, v: (-105 + 210 * u, s * (72 * (1 - v) + 4 * math.sin(v * math.pi) * math.sin(u * 6)), 118 * v - 9 * math.sin(u * math.pi) * v), 14, 10, 'Rubber')
p.sheet(lambda u, v: (-102, -70 + 140 * u, (118 - 236 * abs(u - .5)) * v * .97 + .5), 12, 4, 'Rubber'); p.sheet(lambda u, v: (104 + 3 * math.sin(v * 7), 66 * (1 - v) * (.35 + .65 * u), 116 * v), 8, 8, 'Accent'); p.box((20, 0, 5), (150, 76, 8), 'Accent', 3)
p = Piece('SM_AK_Tyres')
for x, y, n in ((0, 0, 3), (58, 26, 1), (12, -62, 2)):
    for i in range(n): p.sheet(lambda u, v, x=x, y=y, i=i: (x + 3 * i % 5 + (22 + 9 * math.cos(v * 6.283)) * math.cos(u * 6.283), y + (22 + 9 * math.cos(v * 6.283)) * math.sin(u * 6.283), 9 + i * 17 + 9 * math.sin(v * 6.283)), 20, 8, 'Rubber')
p = Piece('SM_AK_Belongings')  # what fits on the pavement after an eviction
p.box((-60, 0, 24), (74, 46, 44), 'Surface', 5, rot=(0, 0, 12)); p.box((-60, 0, 48), (78, 50, 4), 'Trim', 2, rot=(0, 0, 12)); p.box((-52, 6, 66), (54, 34, 32), 'Soil', 2, rot=(0, 3, -9)); p.box((42, 14, 22), (60, 22, 40), 'Accent', 4, rot=(0, -24, 6))
for x, y in ((92, -30), (124, -30), (92, 2), (124, 2)): p.tube((x, y, 0), (x + 5, y, 44), 2, 'Soil', 8)
p.box((112, -14, 46), (42, 42, 5), 'Soil', 2); p.box((130, -14, 72), (5, 42, 50), 'Soil', 2, rot=(0, 9, 0)); p.quad(((-20, -38, 0), (30, -38, 2), (27, -30, 38), (-22, -30, 36)), 'Sign'); sack(p, -14, 34, 0, 24, 40); sack(p, 8, 62, 0, 20, 30, 'Accent')
p = Piece('SM_AK_Bear_30')  # left at the shrine
def ball(p, x, y, z, r, slot='Accent', k=(1, 1, 1)): p.sheet(lambda u, v: (x + r * k[0] * math.sin(v * math.pi) * math.cos(u * 6.283), y + r * k[1] * math.sin(v * math.pi) * math.sin(u * 6.283), z - r * k[2] * math.cos(v * math.pi)), 14, 8, slot)
ball(p, 0, 0, 9, 9, k=(1, .85, 1.05)); ball(p, 0, -1, 23, 7.4)
for s in (-1, 1): ball(p, s * 5.6, 0, 29, 2.8); ball(p, s * 9.5, -4, 13, 3.4, k=(1.5, 1, 1)); ball(p, s * 6, -9, 3.6, 3.8, k=(1, 1.7, 1)); ball(p, s * 2.5, -8, 24.4, .9, 'Trim')
ball(p, 0, -7.4, 21.6, 2.6, 'Soil'); ball(p, 0, -9.8, 22.6, .9, 'Trim')
p = Piece('SM_AK_Shrine_160')  # photographs on a board, boxes for candles and flowers
p.box((0, -3, 105), (170, 5, 92), 'Soil', 2); p.quad(((-80, -6, 64), (80, -6, 64), (80, -6, 146), (-80, -6, 146)), 'Sign'); p.box((-42, -22, 20), (76, 38, 40), 'Soil', 2); p.box((36, -20, 14), (64, 34, 28), 'Trim', 2); p.box((74, -30, 9), (34, 34, 18), 'Soil', 2)
for i in range(16): x = rnd.uniform(-78, 78); z = 40 if x < -4 else 28; y = rnd.uniform(-34, -12); r = rnd.uniform(1.8, 3.4); h = rnd.uniform(5, 15); p.tube((x, y, z), (x, y, z + h), r, 'Wax', 10); p.tube((x, y, z + h), (x, y, z + h + 4), .9, 'Glow', 6, .1)
for i in range(12): x = rnd.uniform(-90, 90); wire(p, [(x, -40, 1), (x + rnd.uniform(-16, 16), -58, 4)], .5, 'Leaf', 5); ball(p, x + rnd.uniform(-16, 16), -58, 4.5, 2.6, 'Accent')
p = Piece('SM_AK_Tape_400')  # police line, sags between two points
pts = sag((-200, 0, 0), (200, 0, 0), 12, 20); p.sheet(lambda u, v: (pts[round(u * 20)][0], 2.5 * math.sin(u * 15) * (v - .3), pts[round(u * 20)][2] - 7.5 * v), 20, 1, 'Sign', uv=lambda u, v: (u * 4, 1 - v))
p = Piece('SM_AK_Window_200x100')  # a lit window with a frame, for walls nobody can climb
p.quad(((-100, -4, -50), (100, -4, -50), (100, -4, 50), (-100, -4, 50)), 'Sign')
for x in (-103, 103): p.box((x, -6, 0), (8, 12, 112), 'Trim', 1.5)
for z in (-53, 53): p.box((0, -6, z), (214, 12, 8), 'Trim', 1.5)
p.box((0, -9, -59), (226, 20, 5), 'Surface', 1.5)
p = Piece('SM_AK_RainCurtain')  # three open cylinders around the camera, the material makes them rain
for r, h in ((170, 500), (420, 1000), (950, 2000)): p.sheet(lambda u, v: (r * math.cos(u * 6.283), r * math.sin(u * 6.283), h * (v - .5)), 32, 1, 'Rain', uv=lambda u, v: (u * r * 6.283 / 100, v * h / 100))

# ------------------------------------------------------------------ the city: towers, billboards, a rail and what flies between them. No collision, seen from far away
def mega(name, boxes, fins, strips, crown):
    """boxes: (x, y, z, w, d, h). fins: ribs up the front and back. strips: vertical lines of light (x, y, z0, z1)."""
    p = Piece(name)
    for x, y, z, w, d, h in boxes:
        p.box((x, y, z + h / 2), (w, d, h), 'Facade', 0); p.box((x, y, z + h + 20), (w + 90, d + 90, 60), 'Trim', 0)
        for k in range(1, int(h // 1900) + 1): p.box((x, y, z + k * 1900), (w + 70, d + 70, 110), 'Trim', 0)
    for x, y, z, w, d, h in fins: p.box((x, y, z + h / 2), (w, d, h), 'Trim', 0)
    for x, y, a, b in strips: p.box((x, y, (a + b) / 2), (26, 26, b - a), 'Glow', 0)
    for x, y, z, h in crown: p.tube((x, y, z), (x, y, z + h), 16, 'Trim', 6, 5); p.box((x, y, z + h), (30, 30, 40), 'Glow', 0)
mega('SM_AK_Mega_A', [(0, 0, 0, 1800, 1500, 7200), (0, 0, 7260, 1300, 1100, 2300), (-1150, 0, 0, 500, 1100, 4600)], [(s * (300 + 260 * k), t * 770, 0, 70, 90, 7100 - 500 * k) for s in (-1, 1) for k in range(3) for t in (-1, 1)], [(s * 915, t * 765, 600, 7000) for s in (-1, 1) for t in (-1, 1)], [(-300, 0, 9600, 1500), (280, 200, 9600, 900)])
mega('SM_AK_Mega_B', [(-620, 0, 0, 900, 1300, 8800), (620, 0, 0, 900, 1300, 7400), (0, 0, 4200, 700, 700, 620)], [(x, t * 670, 0, 60, 80, 7300) for x in (-900, -340, 340, 900) for t in (-1, 1)], [(x, t * 665, 900, 7200) for x in (-160, 160) for t in (-1, 1)] + [(-1080, 0, 900, 8700)], [(-620, 0, 8870, 2100), (620, 0, 7470, 700)])
mega('SM_AK_Mega_C', [(0, 0, 0, 2600, 1500, 3400), (-300, 0, 3460, 1700, 1300, 3000), (-300, 0, 6520, 1000, 1000, 1700)], [(-1250 + 250 * k, t * 770, 0, 50, 90, 3300) for k in range(11) for t in (-1, 1)], [(-1160, t * 665, 3500, 6400) for t in (-1, 1)] + [(560, t * 665, 3500, 6400) for t in (-1, 1)], [(-300, 0, 8280, 1800)])
for name, w, h in (('SM_AK_Billboard_2000x1000', 2000, 1000), ('SM_AK_Billboard_1000x2000', 1000, 2000)):
    p = Piece(name); p.quad(((-w / 2, -30, 0), (w / 2, -30, 0), (w / 2, -30, h), (-w / 2, -30, h)), 'Sign'); p.box((0, 0, h / 2), (w + 60, 50, h + 60), 'Trim', 0)
    for x in (-w / 2 + 100, w / 2 - 100): p.box((x, 90, h / 2), (50, 180, h * .9), 'Trim', 0)
    p.box((0, -34, -34), (w + 60, 14, 12), 'Glow', 0)
p = Piece('SM_AK_Rail_1600')
p.prism([(-70, 0), (70, 0), (95, 60), (95, 150), (-95, 150), (-95, 60)], 'x', -800, 800, 'Surface'); p.box((0, 0, 168), (1600, 60, 36), 'Trim', 0)
for y in (-98, 98): p.box((0, y, 105), (1600, 6, 10), 'Glow', 0)
for x in range(-700, 701, 200): p.box((x, 0, 60), (24, 204, 130), 'Trim', 0)
p = Piece('SM_AK_RailPylon'); p.prism([(-150, 0), (150, 0), (70, 2400), (-70, 2400)], 'x', -70, 70, 'Surface'); p.box((0, 0, 2430), (180, 460, 90), 'Surface', 0); p.box((74, 0, 1500), (8, 14, 1500), 'Glow', 0)
p = Piece('SM_AK_Train_1800')
p.prism([(-100, 40), (100, 40), (120, 130), (95, 280), (60, 300), (-60, 300), (-95, 280), (-120, 130)], 'x', -900, 900, 'Surface'); p.box((0, 0, 20), (1700, 120, 50), 'Trim', 0)
for y in (-112, 112): p.box((0, y, 205), (1660, 14, 62), 'Glow', 0); p.box((0, y * 1.06, 120), (1700, 8, 22), 'Accent', 0)
for x in (-903, 903): p.box((x, 0, 200), (8, 130, 50), 'Glow', 0)
p = Piece('SM_AK_Flyer')
p.prism([(-260, 30), (-200, 0), (170, 0), (260, 34), (150, 62), (60, 108), (-120, 112), (-230, 74)], 'y', -92, 92, 'Surface'); p.prism([(130, 64), (62, 100), (-110, 104), (-190, 74)], 'y', -96, 96, 'Rubber')
for x in (-170, 150):
    for y in (-108, 108): p.tube((x, y, 14), (x, y, 40), 44, 'Trim', 14); p.tube((x, y, 8), (x, y, 14), 34, 'Glow', 14)
p.box((255, 0, 38), (10, 150, 8), 'Accent', 0); p.box((-256, 0, 44), (10, 160, 10), 'Accent', 0)

# ------------------------------------------------------------------ the garrison: what the force that locked the quarter down has bolted onto it
p = Piece('SM_AK_Mil_Panel_400x400')  # armour plate over a wall, 9 cm deep, its back on y 0, looks towards -Y. Nothing sticks out, so walls stay good to run on
p.prism([(-196, 60), (-150, 14), (150, 14), (196, 60), (196, 340), (150, 386), (-150, 386), (-196, 340)], 'y', -5, 0, 'Surface', 1)
for x in (-98, 98): p.prism([(x - 86, 84), (x - 60, 58), (x + 86, 58), (x + 86, 176), (x + 60, 202), (x - 86, 202)], 'y', -8, -4, 'Surface', 1, 1.2)
p.prism([(-184, 226), (184, 226), (184, 330), (146, 368), (-146, 368), (-184, 330)], 'y', -8, -4, 'Surface', 1, 1.2)
for x in range(-160, 161, 40): p.box((x, -7, 34), (22, 4, 14), 'Trim', 1)
for x in (-176, 0, 176):
    for z in (70, 190): p.tube((x, -5, z), (x, -9, z), 3.4, 'Trim', 8)
p.box((0, -7, 214), (372, 4, 5), 'Glow', 0); p.box((0, -7, 209), (380, 4, 3), 'Trim', 0); p.quad(((-120, -8.4, 248), (120, -8.4, 248), (120, -8.4, 348), (-120, -8.4, 348)), 'Sign')
p = Piece('SM_AK_Mil_Gate_400x400')  # a closed blast door in its frame, 14 cm deep
for x in (-184, 184): p.box((x, -7, 200), (32, 14, 400), 'Trim', 2)
p.box((0, -7, 384), (400, 14, 32), 'Trim', 2)
p.prism([(-168, 0), (-6, 0), (-6, 120), (-46, 190), (-6, 260), (-6, 368), (-168, 368)], 'y', -8, 0, 'Surface', 1, 1.5); p.prism([(168, 0), (168, 368), (6, 368), (6, 260), (-34, 190), (6, 120), (6, 0)], 'y', -8, 0, 'Surface', 1, 1.5)
for z in (50, 100, 290, 330):
    for x in (-92, 92): p.box((x, -9, z), (120, 4, 18), 'Trim', 1.5)
for k in range(7): p.prism([(-160 + k * 48, 4), (-136 + k * 48, 4), (-116 + k * 48, 26), (-140 + k * 48, 26)], 'y', -10.5, -7, 'Accent', 0)
for x in (-184, 184): p.box((x, -14.5, 200), (6, 2, 240), 'Glow', 0)
p.quad(((40, -9, 170), (160, -9, 170), (160, -9, 220), (40, -9, 220)), 'Sign')
p = Piece('SM_AK_Mil_Turret')  # a watching gun on a wall top. Pivot under its foot, looks towards -Y
p.prism([(-34, -30), (34, -30), (44, 0), (34, 30), (-34, 30), (-44, 0)], 'z', 0, 16, 'Trim', 1, 2); p.tube((0, 0, 16), (0, 0, 52), 15, 'Trim', 12)
p.prism([(46, 48), (-20, 44), (-62, 62), (-62, 84), (-30, 106), (40, 110), (58, 92), (58, 60)], 'x', -24, 24, 'Surface', 1, 3)
for x in (-34, 34): p.prism([(30, 58), (-30, 58), (-44, 72), (-30, 96), (30, 96)], 'x', x - 9, x + 9, 'Surface', 1, 2); p.tube((x, -40, 76), (x, -128, 76), 4.6, 'Trim', 10); p.tube((x, -112, 76), (x, -134, 76), 7, 'Trim', 10)
p.box((0, -63, 78), (26, 6, 9), 'Glow', 0); p.box((0, 20, 114), (30, 40, 8), 'Accent', 1.5); p.tube((16, 40, 110), (16, 44, 178), 1.4, 'Trim', 6)
p = Piece('SM_AK_Mil_Tower')  # watch post: mast, cabin with a slit, floodlights and a dish. 1500 high, stands behind the houses
for x in (-1, 1):
    for y in (-1, 1): p.tube((x * 150, y * 150, 0), (x * 96, y * 96, 1000), 13, 'Trim', 8)
for k in range(5):
    w0, w1 = 150 - k * 10.8, 150 - (k + 1) * 10.8
    for t in range(4): m = [(1, 1), (1, -1), (-1, -1), (-1, 1)]; u, v = m[t], m[(t + 1) % 4]; p.tube((u[0] * w0, u[1] * w0, k * 200), (v[0] * w1, v[1] * w1, k * 200 + 200), 6, 'Trim', 6)
p.prism([(-190, -140), (-140, -190), (140, -190), (190, -140), (190, 140), (140, 190), (-140, 190), (-190, 140)], 'z', 1000, 1050, 'Trim', 1, 4); p.prism([(-160, -120), (-120, -160), (120, -160), (160, -120), (160, 120), (120, 160), (-120, 160), (-160, 120)], 'z', 1050, 1250, 'Surface', 1, 5)
p.prism([(-166, -124), (-124, -166), (124, -166), (166, -124), (166, 124), (124, 166), (-124, 166), (-166, 124)], 'z', 1160, 1186, 'Glow', 0); p.prism([(-200, -150), (-150, -200), (150, -200), (200, -150), (200, 150), (150, 200), (-150, 200), (-200, 150)], 'z', 1250, 1290, 'Trim', 1, 4)
for x in (-120, 120):
    for y in (-190, 190): p.box((x, y, 1316), (90, 34, 46), 'Trim', 3); p.box((x, y * 1.1, 1316), (78, 6, 34), 'Glow', 0)
p.tube((0, 0, 1290), (0, 0, 1500), 9, 'Trim', 8, 4); p.box((60, 0, 1360), (110, 14, 60), 'Surface', 3, rot=(0, 0, 24)); p.box((0, 0, 1500), (14, 14, 14), 'Accent', 0)
p = Piece('SM_AK_Mil_Dropship')  # hangs over the roofs, 15 m long, nose towards +X
p.prism([(-620, 60), (-560, 0), (380, 0), (560, 40), (720, 96), (700, 132), (520, 190), (300, 236), (-420, 244), (-620, 190)], 'y', -120, 120, 'Surface', 1, 10); p.prism([(500, 120), (706, 116), (690, 138), (520, 194), (430, 210)], 'y', -96, 96, 'Rubber', 0)
p.prism([(-560, 150), (300, 150), (240, 262), (-500, 262)], 'y', -70, 70, 'Trim', 1, 8)
for y in (-1, 1):
    p.prism([(-300, 150), (120, 150), (60, 196), (-280, 196)], 'y', min(y * 110, y * 330), max(y * 110, y * 330), 'Surface', 1, 6)
    for x in (-250, 60): p.tube((x, y * 330, 70), (x, y * 330, 250), 92, 'Trim', 20, 78); p.tube((x, y * 330, 62), (x, y * 330, 70), 70, 'Glow', 20)
    p.prism([(-640, 180), (-480, 180), (-560, 420), (-660, 420)], 'y', min(y * 96, y * 108), max(y * 96, y * 108), 'Surface', 1, 2); p.box((-60, y * 121, 100), (300, 4, 130), 'Trim', 2); p.box((-60, y * 123, 172), (300, 4, 8), 'Glow', 0); p.box((420, y * 112, 60), (120, 20, 26), 'Trim', 3); p.tube((430, y * 128, 52), (640, y * 128, 52), 7, 'Trim', 8)
    p.quad(((-420 if y < 0 else -240, y * 121.5, 130), (-240 if y < 0 else -420, y * 121.5, 130), (-240 if y < 0 else -420, y * 121.5, 205), (-420 if y < 0 else -240, y * 121.5, 205)), 'Sign')
p.box((560, 0, 26), (60, 120, 14), 'Glow', 0); p.box((-624, 0, 126), (10, 180, 60), 'Accent', 0)
p = Piece('SM_AK_Mil_Drone')  # patrols the street: two rings, a head with one eye
p.prism([(-60, 0), (-30, -14), (40, -14), (70, 4), (52, 26), (-44, 30)], 'y', -26, 26, 'Surface', 1, 4); p.box((66, 0, -2), (14, 18, 10), 'Glow', 0); p.box((-10, 0, 32), (60, 18, 8), 'Accent', 2)
for y in (-86, 86):
    p.sheet(lambda u, v, y=y: ((56 + 7 * math.cos(v * 6.283)) * math.cos(u * 6.283), y + (56 + 7 * math.cos(v * 6.283)) * math.sin(u * 6.283), 10 + 11 * math.sin(v * 6.283)), 24, 6, 'Trim'); p.box((0, y, 10), (104, 7, 5), 'Trim', 0); p.box((0, y, 10), (7, 104, 5), 'Trim', 0); p.tube((0, y, 2), (0, y, 20), 11, 'Surface', 10)
for x in (-20, 20): p.tube((x, 0, -14), (x + 14, 0, -34), 5, 'Trim', 8)

# ------------------------------------------------------------------ light in the air: advertising without a screen, and steam from below
p = Piece('SM_AK_Holo_300x400')  # hangs in the air above its projector. Seen from both sides
p.quad(((-150, 0, 0), (150, 0, 0), (150, 0, 400), (-150, 0, 400)), 'Holo'); p.box((0, 0, -34), (150, 26, 12), 'Trim', 2); p.box((0, 0, -27), (130, 8, 3), 'Glow', 0)
p = Piece('SM_AK_Steam_200x450')  # one upright sheet, seen from both sides
p.quad(((-100, 0, 0), (100, 0, 0), (100, 0, 450), (-100, 0, 450)), 'Steam')

# ------------------------------------------------------------------ the far city: 48 towers on cards, two triangles each, one draw. The pictures are in T_AK_Imposters, from make_imposters.py
p = Piece('SM_AK_FarCity')
for i in range(48):
    a = math.radians(i * 7.5 + rnd.uniform(-2.6, 2.6)); d = rnd.uniform(15500, 21000); h = rnd.uniform(7000, 12500); w = h * .5; c = Vector((math.cos(a), math.sin(a), 0)); t = Vector((-c.y, c.x, 0)); m = c * d; z = rnd.uniform(-5200, -3800); k = rnd.randrange(8); u, v = k % 4 / 4, k // 4 / 2; q = .002
    p.quad([m + t * w / 2 + Vector((0, 0, z)), m - t * w / 2 + Vector((0, 0, z)), m - t * w / 2 + Vector((0, 0, z + h)), m + t * w / 2 + Vector((0, 0, z + h))], 'Imposter', ((u + q, v + q), (u + .25 - q, v + q), (u + .25 - q, v + .5 - q), (u + q, v + .5 - q)))

def bake(p, rays=20, reach=130.0):
    """Shade that never changes, baked into the vertices (green): how closed in a corner is, by the piece itself and by the ground under it."""
    from mathutils.bvhtree import BVHTree
    if any(k in p.name for k in ('FarCity', 'Skyline', 'Mega', 'Rain', 'Dust', 'Holo', 'Steam', 'Leaf')): return
    tree = BVHTree.FromBMesh(p.bm); low = min(v.co.z for v in p.bm.verts); g = random.Random(3); ways = []
    for i in range(rays): z = math.sqrt((i + .5) / rays); f = i * 2.39996; ways.append((math.cos(f) * math.sqrt(1 - z * z), math.sin(f) * math.sqrt(1 - z * z), z))
    for f in p.bm.faces:
        n = f.normal; t = n.orthogonal().normalized(); b = n.cross(t); mid = f.calc_center_median()
        for l in f.loops:
            o = l.vert.co + (mid - l.vert.co).normalized() * min(1.5, (mid - l.vert.co).length * .3) + n * .4; dark = 0
            for x, y, z in ways:
                w = t * x + b * y + n * z; hit = tree.ray_cast(o, w, reach); d = hit[3] if hit[0] is not None else reach
                if w.z < -.05 and low > -30: d = min(d, max(0, (o.z - low) / -w.z))
                dark += 1 - d / reach
            c = l[p.col]; l[p.col] = (c[0], min(1, dark / rays * 1.25), c[2], 1)

# ------------------------------------------------------------------ export
def write(p):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene; scene.unit_settings.system = 'METRIC'; scene.unit_settings.scale_length = 1.0
    me = bpy.data.meshes.new(p.name)
    if p.name.startswith('SM_AK_Wall') or True: p.bm.normal_update()
    bake(p); p.bm.to_mesh(me)
    for s in p.slots: me.materials.append(bpy.data.materials.new(s))
    me.transform(Matrix.Scale(.01, 4))
    ob = bpy.data.objects.new(p.name, me); scene.collection.objects.link(ob)
    for i, h in enumerate(p.hulls):
        b = bmesh.new(); vs = [b.verts.new(v * .01) for v in h]
        r = bmesh.ops.convex_hull(b, input=vs)
        for v in [v for v in b.verts if not v.link_faces]: b.verts.remove(v)
        m = bpy.data.meshes.new('UCX'); b.to_mesh(m); b.free()
        scene.collection.objects.link(bpy.data.objects.new('UCX_%s_%02d' % (p.name, i), m))
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, p.name + '.fbx'), object_types={'MESH'}, use_mesh_modifiers=False, mesh_smooth_type='FACE', colors_type='LINEAR', add_leaf_bones=False, bake_anim=False, path_mode='STRIP', apply_scale_options='FBX_SCALE_NONE')
    d = [[min(v.co[k] for v in p.bm.verts) for k in range(3)], [max(v.co[k] for v in p.bm.verts) for k in range(3)]]
    return dict(slots=p.slots, tris=sum(len(f.verts) - 2 for f in p.bm.faces), min=[round(x, 1) for x in d[0]], max=[round(x, 1) for x in d[1]], hulls=len(p.hulls))

if '--only' in sys.argv: PIECES = {n: p for n, p in PIECES.items() if any(o in n for o in sys.argv[sys.argv.index('--only') + 1].split(','))}
info = {n: write(p) for n, p in PIECES.items()}
if '--only' in sys.argv: info = json.load(open(os.path.join(OUT, 'kit.json'))) | info
json.dump(info, open(os.path.join(OUT, 'kit.json'), 'w'), indent=1)
print('KIT', len(info), 'pieces', sum(i['tris'] for i in info.values()), 'triangles')
