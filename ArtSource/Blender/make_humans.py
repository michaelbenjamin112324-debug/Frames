"""The three soldiers: people with machine parts. Builds them on MakeHuman's open body (CC0, see human_body.py), dresses them, bakes one
set of textures each, and writes an FBX with fourteen bones named like the joints in the game.
python make_humans.py <out folder> [look 0..2] [texture size] [--look-only]     needs: pip install bpy numpy pillow"""
import bpy, bmesh, math, os, random, sys
import numpy as np
from mathutils import Vector as V, Matrix as M, noise
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import human_sheets as sheets
from human_body import man, J, BONES
OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.getcwd(); ONLY = [int(sys.argv[2])] if len(sys.argv) > 2 and sys.argv[2].isdigit() else [0, 1, 2]
SIZE = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 2048
PARENT = dict(hips=None, chest='hips', head='chest', armR='chest', foreR='armR', armL='chest', foreL='armL', legR='hips', shinR='legR', footR='shinR', legL='hips', shinL='legL', footL='shinL', gun='chest')
TMP = OUT + '/sheets'; os.makedirs(TMP, exist_ok=True)
Jv = {k: V(p) for k, p in J.items()}
AXES = {'arm': ('arm', 'fore'), 'fore': ('fore', 'hand'), 'leg': ('leg', 'shin'), 'shin': ('shin', 'foot')}

# ------------------------------------------------------------------ materials: everything ends up in the baked textures
MATS = {}
def mat(name, color, rough, metal=0.0, paint=0.0, glow=0.0, sheet=None, grain=None, wear=0.0, bare=(.42, .42, .43), dirt=.5, vary=.12, tint=None):
    """grain: (kind, size, depth) kind: weave, leather, skin, scratch, fold. wear: how much of the edges is worn to `bare`."""
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; t.nodes.clear(); N, L = t.nodes, t.links
    def node(kind, **k):
        n = N.new('ShaderNode' + kind)
        for a, b in k.items(): setattr(n, a, b)
        return n
    def math_(op, a, b=None, clamp=True):
        n = node('Math', operation=op, use_clamp=clamp)
        for i, x in enumerate((a, b)):
            if x is None: continue
            if isinstance(x, (int, float)): n.inputs[i].default_value = x
            else: L.new(x, n.inputs[i])
        return n.outputs[0]
    def mix(f, a, b):
        n = node('Mix', data_type='RGBA')
        for s, x in ((n.inputs[0], f), (n.inputs[6], a), (n.inputs[7], b)):
            if isinstance(x, (int, float)): s.default_value = x
            elif isinstance(x, tuple): s.default_value = (*x[:3], 1)
            else: L.new(x, s)
        return n.outputs[2]
    def val(x):
        n = node('Value'); n.outputs[0].default_value = x; return n.outputs[0]
    def ramp(x, lo, hi): n = node('MapRange', clamp=True); L.new(x, n.inputs[0]); n.inputs[1].default_value = lo; n.inputs[2].default_value = hi; return n.outputs[0]
    def noise_(size, detail=4, rough_=.55, scale=(1, 1, 1)):
        g = node('NewGeometry'); mp = node('Mapping'); mp.inputs['Scale'].default_value = scale; L.new(g.outputs['Position'], mp.inputs[0]); n = node('TexNoise'); n.inputs['Scale'].default_value = size; n.inputs['Detail'].default_value = detail; n.inputs['Roughness'].default_value = rough_; L.new(mp.outputs[0], n.inputs['Vector']); return n.outputs[0]
    big = noise_(9); C = mix(ramp(big, .3, .7), tuple(c * (1 - vary) for c in color), tuple(min(1, c * (1 + vary)) for c in color))
    if tint: C = mix(math_('MULTIPLY', ramp(noise_(26, 6), .42, .68), .55), C, tint)
    R = math_('ADD', val(rough), math_('MULTIPLY', math_('SUBTRACT', noise_(34, 5), .5, False), .22, False)); Me = val(metal); P = val(paint); G = val(glow); H = val(0.0)
    def height(x, k):
        nonlocal H; H = math_('ADD', H, math_('MULTIPLY', x, k, False), False)
    if sheet:
        uv = node('UVMap', uv_map='draw'); a = node('TexImage'); a.image = bpy.data.images.load(f'{TMP}/{sheet}_d.png'); b = node('TexImage'); b.image = bpy.data.images.load(f'{TMP}/{sheet}_h.png'); b.image.colorspace_settings.name = 'Non-Color'
        for q in (a, b): L.new(uv.outputs[0], q.inputs[0])
        s = node('SeparateColor'); L.new(b.outputs[0], s.inputs[0]); C = mix(a.outputs[1], C, a.outputs[0]); P = math_('MAXIMUM', P, s.outputs[1]); G = math_('MAXIMUM', G, s.outputs[2]); height(math_('SUBTRACT', s.outputs[0], .5, False), .0032)
        if sheet.startswith('face'): Me = ramp(s.outputs[0], .6, .66); R = math_('SUBTRACT', R, math_('MULTIPLY', Me, .2))
    if grain:
        kind, size, depth = grain
        if kind == 'weave':
            uv = node('TexCoord'); w1 = node('TexWave', wave_type='BANDS', bands_direction='Z'); w1.inputs['Scale'].default_value = size; w2 = node('TexWave', wave_type='BANDS', bands_direction='DIAGONAL'); w2.inputs['Scale'].default_value = size
            g = node('NewGeometry'); L.new(g.outputs['Position'], w1.inputs[0]); L.new(g.outputs['Position'], w2.inputs[0]); height(math_('MULTIPLY', w1.outputs[1], w2.outputs[1]), depth)
            f = noise_(15, 2, .4, (1, 1, 2.6)); height(f, .016); height(noise_(38, 3, .5, (1, 1, 1.6)), .005); C = mix(math_('MULTIPLY', ramp(f, .62, .4), .35), C, (0, 0, 0))
        elif kind == 'skin':
            n = node('TexVoronoi', feature='F1'); n.inputs['Scale'].default_value = size; g = node('NewGeometry'); L.new(g.outputs['Position'], n.inputs[0]); height(n.outputs[0], depth * .35); height(noise_(60, 5), .0005)
        elif kind == 'leather': height(noise_(size, 6, .7), depth); height(noise_(18, 3), .006)
        else: height(noise_(size, 2, .5, (1, 1, .06)), depth)
    bump = node('Bump'); bump.inputs['Strength'].default_value = 1.0; bump.inputs['Distance'].default_value = 1.0; L.new(H, bump.inputs['Height'])
    if wear:
        bv = node('Bevel', samples=6); bv.inputs[0].default_value = .0035; g = node('NewGeometry'); d = node('VectorMath', operation='DOT_PRODUCT'); L.new(bv.outputs[0], d.inputs[0]); L.new(g.outputs['Normal'], d.inputs[1])
        e = math_('MULTIPLY', ramp(d.outputs['Value'], .995, .9), ramp(noise_(70, 6, .7), .38, .56)); e = math_('MULTIPLY', e, wear); C = mix(e, C, bare); P = math_('MULTIPLY', P, math_('SUBTRACT', 1.0, e)); Me = math_('MAXIMUM', Me, math_('MULTIPLY', e, .9)); R = math_('SUBTRACT', R, math_('MULTIPLY', e, .15)); L.new(bv.outputs[0], bump.inputs['Normal'])
        sc = ramp(noise_(240, 2, .4, (1, .05, 1)), .70, .74); C = mix(math_('MULTIPLY', sc, .35 * wear), C, bare)
    ao = node('AmbientOcclusion', samples=8); ao.inputs['Distance'].default_value = .05; o = ao.outputs[1]
    C = mix(math_('MULTIPLY', ramp(o, .75, .25), dirt), C, (.012, .010, .008)); low = node('SeparateXYZ'); g = node('NewGeometry'); L.new(g.outputs['Position'], low.inputs[0]); C = mix(math_('MULTIPLY', math_('MULTIPLY', ramp(low.outputs[2], .55, .0), ramp(noise_(14, 6), .35, .65)), .5 * dirt), C, (.10, .085, .07))
    b = node('BsdfPrincipled'); e = node('Emission'); out = node('OutputMaterial'); L.new(bump.outputs[0], b.inputs['Normal'])
    k1 = node('CombineColor'); L.new(R, k1.inputs[0]); L.new(Me, k1.inputs[1]); L.new(P, k1.inputs[2]); k2 = node('CombineColor'); [L.new(G, k2.inputs[i]) for i in range(3)]; lin = node('Gamma'); lin.inputs[1].default_value = 1.0; L.new(C, lin.inputs[0])
    MATS[name] = dict(plain=(color, rough, metal, paint, glow, sheet), m=m, C=lin.outputs[0], K=k1.outputs[0], G=k2.outputs[0], emit=e, bsdf=b, out=out); L.new(b.outputs[0], out.inputs[0]); return m

# ------------------------------------------------------------------ pieces
parts = []
def weigh(o, bone):
    if isinstance(bone, str): o.vertex_groups.new(name=bone).add(range(len(o.data.vertices)), 1, 'REPLACE')
def draw_uv(o, f):
    """f(vertex position, polygon centre) gives the place on the sheet."""
    uv = o.data.uv_layers.get('draw') or o.data.uv_layers.new(name='draw')
    for p in o.data.polygons:
        for l in p.loop_indices: uv.data[l].uv = f(o.data.vertices[o.data.loops[l].vertex_index].co, p.center)
def made(me, mat_, bone=None, smooth=True, bevel=0, seg=1, uv=None, solid=0, name='p'):
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); me.materials.clear(); me.materials.append(MATS[mat_]['m'])
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    if solid: k = o.modifiers.new('s', 'SOLIDIFY'); k.thickness = solid; k.offset = 1; k.use_even_offset = False; bpy.ops.object.modifier_apply(modifier='s')
    if bevel: k = o.modifiers.new('b', 'BEVEL'); k.width = bevel; k.segments = seg; k.limit_method = 'ANGLE'; k.angle_limit = .6; k.harden_normals = False; bpy.ops.object.modifier_apply(modifier='b')
    if solid or bevel: k = o.modifiers.new('n', 'WEIGHTED_NORMAL'); k.keep_sharp = False; k.weight = 80
    for p in me.polygons: p.use_smooth = smooth
    if solid or bevel: bpy.ops.object.modifier_apply(modifier='n')
    if bone: weigh(o, bone)
    draw_uv(o, uv or (lambda v, c: (.5, .5))); parts.append(o); return o
def mesh(vs, fs):
    me = bpy.data.meshes.new('m'); me.from_pydata([tuple(v) for v in vs], [], fs); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); return me
def box(bone, m, at, size, rot=(0, 0, 0), top=(1, 1), shift=(0, 0), bevel=.006, uv=None, turn=None):
    vs = []
    for z in (-.5, .5):
        k = top if z > 0 else (1, 1); s = shift if z > 0 else (0, 0)
        for x, y in ((-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)): vs.append(V((x * size[0] * k[0] + s[0], y * size[1] * k[1] + s[1], z * size[2])))
    R = turn or (M.Rotation(math.radians(rot[2]), 3, 'Z') @ M.Rotation(math.radians(rot[1]), 3, 'Y') @ M.Rotation(math.radians(rot[0]), 3, 'X'))
    return made(mesh([R @ v + V(at) for v in vs], [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]), m, bone, bevel=min(bevel, min(size) * .3), uv=uv)
def tube(bone, m, a, b, r0, r1=None, n=12, caps=True, bevel=.0):
    a, b = V(a), V(b); z = (b - a).normalized(); x = z.orthogonal().normalized(); y = z.cross(x); r1 = r0 if r1 is None else r1
    vs = [p + (x * math.cos(i / n * math.tau) + y * math.sin(i / n * math.tau)) * r for p, r in ((a, r0), (b, r1)) for i in range(n)]; fs = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    if caps: fs += [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
    return made(mesh(vs, fs), m, bone, bevel=bevel)
def hose(bone, m, pts, r, n=6, steps=5):
    P = [V(p) for p in pts]; Q = []
    for i in range(len(P) - 1):
        p0, p1, p2, p3 = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
        for k in range(steps): u = k / steps; Q.append(.5 * (2 * p1 + (p2 - p0) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (3 * p1 - p0 - 3 * p2 + p3) * u ** 3))
    Q.append(P[-1]); vs, fs = [], []
    for i, q in enumerate(Q):
        z = (Q[min(i + 1, len(Q) - 1)] - Q[max(0, i - 1)]).normalized(); x = z.cross(V((.3, .2, .93))).normalized(); y = z.cross(x); vs += [q + (x * math.cos(k / n * math.tau) + y * math.sin(k / n * math.tau)) * r for k in range(n)]
    for i in range(len(Q) - 1): fs += [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for k in range(n)]
    return made(mesh(vs, fs + [tuple(range(n)), tuple(range(len(Q) * n - n, len(Q) * n))]), m, bone)
def loft(bone, m, rings, closed=True, bevel=0, uv=None, solid=0, caps=True):
    """rings: lists of equally many points"""
    n = len(rings[0]); vs = [p for r in rings for p in r]; fs = []
    for i in range(len(rings) - 1):
        for k in range(n if closed else n - 1): fs.append((i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k))
    if closed and caps: fs += [tuple(range(n)), tuple(range(len(vs) - n, len(vs)))]
    return made(mesh(vs, fs), m, bone, bevel=bevel, uv=uv, solid=solid)

class Man:
    """The body, and ways to lay things on it."""
    skin = None  # weights for more bones than our fourteen, see make_people.py
    def __init__(self, **k):
        v, faces, groups, w, raw = man(**k); self.v, self.faces, self.groups, self.w, self.raw = v, faces, groups, w, raw; self.n = len(v)
        self.body = [f for f, g in zip(faces, groups) if g == 'body']; self.trees = {}
        self.arms = w[:, [BONES.index(b) for b in ('armR', 'foreR', 'armL', 'foreL')]].sum(1)
        self.finger = np.zeros(self.n)
        for b, (i, x) in raw.items():
            if b.startswith('finger'): np.maximum.at(self.finger, i, x)
    def tree(self, zone):
        if zone not in self.trees:
            keep = {'torso': self.arms < .5, 'head': self.w[:, BONES.index('head')] > .3}.get(zone); keep = self.w[:, BONES.index(zone)] > .25 if keep is None else keep
            self.trees[zone] = BVHTree.FromPolygons([tuple(p) for p in self.v], [f for f in self.body if all(keep[i] for i in f)])
        return self.trees[zone]
    def cast(self, zone, rays, smooth=2, fall=.03):
        """rays: rows of (from, towards). Returns rows of points on the body; holes are filled from their neighbours."""
        t = self.tree(zone); D = [[None if (h := t.ray_cast(o, d, 1.0))[0] is None else h[3] for o, d in row] for row in rays]; a, b = len(D), len(D[0])
        for _ in range(a + b):
            if all(x is not None for r in D for x in r): break
            D = [[D[i][j] if D[i][j] is not None else (lambda q: sum(q) / len(q) if q else None)([D[k][l] for k, l in ((i - 1, j), (i + 1, j), (i, j - 1), (i, j + 1)) if 0 <= k < a and 0 <= l < b and D[k][l] is not None]) for j in range(b)] for i in range(a)]
        for _ in range(smooth): D = [[(lambda q: min(D[i][j] + .004, sum(q) / len(q)))([D[k][l] for k in range(max(0, i - 1), min(a, i + 2)) for l in range(max(0, j - 1), min(b, j + 2))]) for j in range(b)] for i in range(a)]
        return [[o + d * D[i][j] for j, (o, d) in enumerate(row)] for i, row in enumerate(rays)]
    def panel(self, zone, bone, m, at, out, up, w, h, off=.006, thick=.014, shape=lambda t: 1, nx=8, ny=8, bevel=.004, smooth=3, arc=0, skew=0):
        """A plate that follows the body. shape(t): share of the width from bottom 0 to top 1. arc: lower corners pulled up."""
        out, up = V(out).normalized(), V(up); up = (up - out * up.dot(out)).normalized(); side = up.cross(out); at = V(at); rays, uvs = [], {}
        for i in range(ny + 1):
            t = i / ny; row = []
            for j in range(nx + 1): s = (j / nx - .5) * 2; p = at + up * ((t - .5) * h + arc * s * s * (1 - t)) + side * (s * w / 2 * shape(t) + skew * (t - .5)); row.append((p + out * .4, -out))
            rays.append(row)
        pts = [[p + out * off for p in r] for r in self.cast(zone, rays, smooth)]
        return loft(bone, m, pts, closed=False, solid=thick, bevel=bevel, uv=lambda v, c: (.5 + (V(v) - at).dot(side) / w, .5 + (V(v) - at).dot(up) / h)), pts
    def wrap(self, zone, bone, m, a, b, t0, t1, ref, a0, a1, off=.004, thick=.006, n=20, rows=3, bevel=.002, smooth=2, uv=None):
        """A band round a limb or the body from angle a0 to a1 (degrees from ref)."""
        a, b = V(a), V(b); z = (b - a).normalized(); x = V(ref); x = (x - z * x.dot(z)).normalized(); y = z.cross(x); full = abs(a1 - a0) >= 359; rays = []
        for i in range(rows + 1):
            p = a + (b - a) * (t0 + (t1 - t0) * i / rows); row = []
            for k in range(n if full else n + 1): q = math.radians(a0 + (a1 - a0) * k / n); d = x * math.cos(q) + y * math.sin(q); row.append((p + d * .4, -d))
            rays.append(row)
        pts = [[p - r[1] * off for p, r in zip(R, Q)] for R, Q in zip(self.cast(zone, rays, smooth), rays)]
        if not full: return loft(bone, m, pts, closed=False, solid=thick, bevel=bevel, uv=uv)
        outer = [[p - r[1] * thick for p, r in zip(R, Q)] for R, Q in zip(pts, rays)]; return loft(bone, m, [pts[0]] + outer + [pts[-1]], bevel=0, uv=uv, caps=False)
    def cloth(self, m, keep, cuts=(), off=.004, smooth=0, fold=0.0, uv=None, seed=0, bones=None, shrink=None, decimate=1.0, group='body', limbs=None):
        """A piece of the body itself: kept where keep(weights, position) says, cut clean at planes, blown up by off."""
        bm = bmesh.new(); dl = bm.verts.layers.deform.verify(); fl = bm.verts.layers.float.new('finger'); vs = {}; src = [f for f, g in zip(self.faces, self.groups) if g == group]
        for f in src:
            if not any(keep(self.w[i], self.v[i]) for i in f): continue
            for i in f:
                if i not in vs:
                    q = vs[i] = bm.verts.new(self.v[i]); q[fl] = self.finger[i]
                    for b in range(14):
                        if self.w[i, b] > .004: q[dl][b] = self.w[i, b]
                    if self.skin is not None:
                        for b in self.near[i]: q[dl][14 + b] = self.skin[i, b]
            try: bm.faces.new([vs[i] for i in f])
            except ValueError: pass
        for p, n, zone in cuts:                                # the side that n points to goes, where zone(weights) holds
            on = lambda f: all(zone([v[dl].get(b, 0) for b in range(14)]) for v in f.verts); fs = [f for f in bm.faces if on(f)]; geom = fs + list({e for f in fs for e in f.edges}) + list({v for f in fs for v in f.verts})
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=V(p), plane_no=V(n).normalized(), clear_outer=False); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[f for f in bm.faces if on(f) and (f.calc_center_median() - V(p)).dot(V(n)) > 1e-5], context='FACES')
        bm.verts.ensure_lookup_table(); bm.normal_update()
        for _ in range(smooth): bmesh.ops.smooth_vert(bm, verts=[v for v in bm.verts if not v.is_boundary], factor=.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
        bm.normal_update(); mv = []
        for v in bm.verts:
            d = off(v.co) if callable(off) else off
            if fold: s = v.co + V((seed, 0, 0)); d += fold * (noise.noise(V((s.x * 14, s.y * 14, s.z * 34))) + .6 * noise.noise(V((s.x * 30, s.y * 30, s.z * 60 + 9))))
            mv.append(v.normal * d)
        for v, d in zip(bm.verts, mv): v.co += d
        if shrink: [setattr(v, 'co', shrink(v.co)) for v in bm.verts]
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); me = bpy.data.meshes.new('c'); bm.to_mesh(me); bm.free(); o = made(me, m, uv=uv)
        for b in BONES: o.vertex_groups.new(name=b)
        if self.skin is not None:
            for b in self.names: o.vertex_groups.new(name=b + '+')   # both lists have a head
            for b in BONES: o.vertex_groups.remove(o.vertex_groups[b])
            for g in o.vertex_groups: g.name = g.name.rstrip('+')
        if decimate < 1: k = o.modifiers.new('d', 'DECIMATE'); k.ratio = decimate; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier='d')
        return o

def limb_uv(a, b, ref, k=1):
    """Round the limb and along it."""
    a, b = V(a), V(b); z = (b - a).normalized(); x = V(ref); x = (x - z * x.dot(z)).normalized(); y = z.cross(x) * k
    def f(v, c):
        q = V(c) - a; m = math.atan2(q.dot(y), q.dot(x)) / math.tau; q = V(v) - a; u = math.atan2(q.dot(y), q.dot(x)) / math.tau; u += round(m - u); return (u % 1 if False else u + .5, 1 - min(.999, max(.001, q.dot(z) / (b - a).length)))
    return f
def side(s): return -1 if s == 'R' else 1
def zone(*names): idx = [BONES.index(n) for n in names]; return lambda w: sum(w[i] for i in idx) > .5

# ------------------------------------------------------------------ what they wear
def boots(k, s, m='Leather', sole='Rubber', top=.27, plate_=None):
    y = J['foot' + s][1]; x0 = J['foot' + s][0]; n = 14
    def ring(x, lo, hi, w, tilt=0): return [V((x + tilt * (.5 + .5 * math.sin(a)), y + math.copysign(abs(math.cos(a)) ** .75, math.cos(a)) * w, lo + (hi - lo) * (.5 + .5 * math.copysign(abs(math.sin(a)) ** .7, math.sin(a))))) for a in [i / n * math.tau for i in range(n)]]
    loft('foot' + s, m, [ring(x0 - .058, .022, .075, .022), ring(x0 - .05, .016, .115, .036), ring(x0 - .01, .014, .135, .044), ring(x0 + .045, .014, .128, .046), ring(x0 + .09, .014, .1, .049), ring(x0 + .135, .014, .078, .05), ring(x0 + .172, .016, .062, .042), ring(x0 + .19, .022, .046, .024)])
    out = [(-.066, .030), (-.05, .045), (.03, .046), (.1, .054), (.15, .054), (.185, .042), (.203, .02)]; line = [V((x0 + a, y + b, 0)) for a, b in out] + [V((x0 + a, y - b, 0)) for a, b in reversed(out)]
    loft('foot' + s, sole, [[p + V((0, 0, .001)) for p in line], [p + V((0, 0, .024)) for p in line]], bevel=.004)
    for i in range(5): box('foot' + s, sole, (x0 - .045 + i * .052, y, .002), (.022, .098 - .02 * (i == 0), .010), bevel=.002)
    a = V((x0 - .004, y, .07)); rows = []
    ax, bx = Jv['foot' + s], Jv['shin' + s]
    for h, rx, ry, dx in ((.085, .052, .046, .012), (.13, .050, .045, .004), (.18, .050, .046, 0), (top - .03, .054, .051, -.002), (top, .057, .054, -.002)):
        c = ax + (bx - ax) * ((h - ax.z) / (bx.z - ax.z)); rows.append([c + V((dx + math.cos(i / n * math.tau) * rx, math.sin(i / n * math.tau) * ry, 0)) for i in range(n)])
    loft('shin' + s, m, rows, caps=False); k.wrap('shin' + s, 'shin' + s, sole, ax, bx, (top - .11) / .37 + .0, (top - .085) / .37, (1, 0, 0), 0, 360, off=.014, thick=.004, n=14, rows=1)
    for i in range(6): z = .105 + i * .024; x = x0 + .062 - max(0, .135 - z) * -.35 - i * .003; box('shin' + s if z > .135 else 'foot' + s, 'Webbing', (x, y, z), (.006, .046, .007), (0, -18, 0), bevel=.001)
    if plate_: box('foot' + s, plate_, (x0 + .135, y, .068), (.085, .085, .016), (0, 16, 0), top=(.7, .8), bevel=.005)
def knee(k, s, m='Plate'):
    a, b = Jv['leg' + s], Jv['shin' + s]; k.panel('shin' + s, 'shin' + s, m, b + V((.0, 0, -.015)), (1, side(s) * .12, 0), (0, 0, 1), .105, .13, off=.022, thick=.012, shape=lambda t: .72 + .5 * math.sin(t * 2.6) * .6, nx=6, ny=6); box('shin' + s, 'Rubber', b + V((.088, side(s) * .008, -.012)), (.016, .05, .05), (0, 0, side(s) * 7), bevel=.005)
    k.wrap('shin' + s, 'shin' + s, 'Webbing', b, Jv['foot' + s], .10, .15, (1, 0, 0), 0, 360, off=.013, thick=.004, n=16, rows=1)
def shin(k, s, m='Plate'):
    a, b = Jv['shin' + s], Jv['foot' + s]; k.panel('shin' + s, 'shin' + s, m, a + (b - a) * .52, (1, side(s) * .1, 0), (0, 0, 1), .10, .19, off=.018, thick=.011, shape=lambda t: .7 + .34 * t, nx=6, ny=7)
    for t in (.32, .7): k.wrap('shin' + s, 'shin' + s, 'Webbing', a, b, t, t + .05, (1, 0, 0), 0, 360, off=.014, thick=.004, n=16, rows=1)
def pants(k, m='Trousers', off=.011, fold=.005, hem=.20):
    cuts = [(Jv['foot' + s] + (Jv['shin' + s] - Jv['foot' + s]) * ((hem - .09) / .37), (0, 0, -1), zone('shin' + s, 'foot' + s)) for s in 'RL'] + [((0, 0, .985), (0, 0, 1), lambda w: True)]
    def d(c): return off + .006 * max(0, math.sin((.82 - c.z) * 9)) + (.006 if c.z < .36 else 0)
    return k.cloth(m, lambda w, p: w[[BONES.index(b) for b in ('hips', 'legR', 'legL', 'shinR', 'shinL')]].sum() > .02 and p[2] < 1.0, cuts, off=d, smooth=5, fold=fold)
def belt(k, m='Webbing', z=.935, pouches=()):
    k.wrap('torso', 'hips', m, (0, 0, z - .024), (0, 0, z + .024), 0, 1, (1, 0, 0), 0, 360, off=.014, thick=.007, n=28, rows=1); box('hips', 'Steel', (.143, 0, z), (.014, .05, .036), bevel=.004)
    for q, w, h, dd, mm in pouches:
        a = math.radians(q); d = V((math.cos(a), math.sin(a), 0)); o = k.cast('torso', [[(V((0, 0, z)) + d * .4, -d)]], 0)[0][0] + d * (.02 + dd / 2); t = M((d, V((-d.y, d.x, 0)), V((0, 0, 1)))).transposed(); box('hips', mm, o + V((0, 0, -.03)), (dd, w, h), turn=t, bevel=.007); box('hips', mm, o + d * .004 + V((0, 0, h * .5 - .045)), (dd + .008, w + .006, h * .34), turn=t, bevel=.005); box('hips', 'Webbing', o + d * (dd / 2 + .004) + V((0, 0, h * .5 - .065)), (.005, .018, .04), turn=t, bevel=.001)
def hand(k, s, m, wrist=.0, off=.0025):
    a, b = Jv['fore' + s], Jv['hand' + s]; u = (b - a).normalized(); return k.cloth(m, lambda w, p: w[BONES.index('fore' + s)] > .5 and (V(p) - a).dot(u) > (b - a).length * .7, [(b + u * wrist, -u, lambda w: True)], off=off, decimate=.55)
def fore(k, s, m, t0=.0, t1=1.0, off=.0, **q):
    a, b = Jv['fore' + s], Jv['hand' + s]; u = (b - a).normalized(); up = Jv['arm' + s]; L = (b - a).length
    return k.cloth(m, lambda w, p: w[BONES.index('fore' + s)] > .02 and (V(p) - a).dot(u) < L * (t1 + .15), [(a + u * L * t1, u, zone('fore' + s)), (a + u * L * t0, -u, lambda w: True)], off=off, **q)
def upper(k, s, m, t0=.25, t1=1.0, off=.0, **q):
    a, b = Jv['arm' + s], Jv['fore' + s]; u = (b - a).normalized(); L = (b - a).length
    return k.cloth(m, lambda w, p: w[BONES.index('arm' + s)] > .1, [(a + u * L * t1, u, lambda w: True), (a + u * L * t0, -u, lambda w: True)], off=off, **q)
def cyber_arm(k, s, sheet, shoulder=True):
    """Shells over a dark core, a bearing at the elbow, pistons, and a hand of metal."""
    a, e, h = Jv['arm' + s], Jv['fore' + s], Jv['hand' + s]; o = (0, side(s), .2)
    upper(k, s, sheet, .16, .93, off=.004, smooth=1, uv=limb_uv(a, e, o, side(s))); fo = limb_uv(e, h, (-.2, side(s), 0), side(s)); fore(k, s, sheet, .13, .93, off=.004, smooth=1, uv=lambda v, c: (fo(v, c)[0], fo(v, c)[1] * .5))
    upper(k, s, 'Core', .05, 1.0, off=-.008); fore(k, s, 'Core', -.25, 1.05, off=-.006)
    ax = (h - e).cross(a - e).normalized()
    for r, l, m in ((.041, .084, 'Gunmetal'), (.026, .100, 'Steel'), (.012, .106, 'Glow')): tube('fore' + s, m, e - ax * l / 2, e + ax * l / 2, r, n=18, bevel=.003 if m != 'Glow' else 0)
    k.wrap('fore' + s, 'fore' + s, 'Gunmetal', e, h, .93, 1.0, (0, 0, 1), 0, 360, off=.006, thick=.006, n=16, rows=1); hand(k, s, 'CyberHand', -.005, .001)
    bk = (h - e).normalized(); up = ax * (1 if ax.z > 0 else -1)
    for q in (-.018, .018): p = V((0, side(s), 0)) * .036; tube('fore' + s, 'Steel', e + bk * .05 + p + V((0, 0, q)), e + bk * .15 + p * .9 + V((0, 0, q)), .006, n=8); tube('fore' + s, 'Gunmetal', e + bk * .10 + p * .97 + V((0, 0, q)), e + bk * .19 + p * .8 + V((0, 0, q)), .0095, n=8)
    if shoulder: tube('arm' + s, 'Gunmetal', a + V((0, -side(s) * .05, .0)), a + V((0, side(s) * .038, .012)), .058, .05, n=18, bevel=.006); tube('arm' + s, 'Glow', a + V((0, side(s) * .036, .012)), a + V((0, side(s) * .042, .013)), .022, n=14)
    hose('arm' + s, 'Rubber', [a + V((-.045, side(s) * .0, .01)), a + V((-.065, side(s) * .03, -.06)), e + V((-.05, side(s) * .01, .07)), e + V((-.035, 0, .02))], .0075)
def pauldron(k, s, m='Plate', big=1.0):
    a, e = Jv['arm' + s], Jv['fore' + s]; o = V((.06, side(s), .55)); k.panel('arm' + s, 'arm' + s, m, a + V((0, side(s) * .01, -.005)), o, (0, -side(s) * .5, 1), .135 * big, .125 * big, off=.022, thick=.012, shape=lambda t: .86 + .2 * math.sin(t * 3), nx=7, ny=6, smooth=5)
    k.panel('arm' + s, 'arm' + s, m, a + (e - a) * .42, (.1, side(s), .1), (0, 0, 1), .105 * big, .09, off=.014, thick=.010, shape=lambda t: .8 + .2 * t, nx=6, ny=5, smooth=4); k.wrap('arm' + s, 'arm' + s, 'Webbing', a, e, .42, .5, (0, side(s), 0), 0, 360, off=.008, thick=.004, n=14, rows=1)
def pack(z=1.13, m='Shell'):
    box('chest', m, (-.165, 0, z), (.07, .20, .25), top=(.8, .86), bevel=.012); box('chest', 'Gunmetal', (-.20, 0, z + .02), (.03, .12, .17), bevel=.008)
    for y in (-.032, .032): box('chest', 'Glow', (-.2165, y, z + .03), (.004, .012, .11), bevel=.001)
    for y in (-.085, .085): tube('chest', 'Steel', (-.175, y, z - .13), (-.175, y, z + .09), .021, n=14, bevel=.004); tube('chest', 'Gunmetal', (-.175, y, z - .16), (-.175, y, z - .13), .014, .024, n=14)
    hose('chest', 'Rubber', [(-.17, .05, z + .12), (-.13, .09, z + .17), (-.05, .12, z + .15), (.03, .1, z + .11)], .009); tube('chest', 'Gunmetal', (-.19, -.07, z + .1), (-.2, -.09, z + .30), .0035, n=6); tube('chest', 'Glow', (-.2, -.09, z + .30), (-.2005, -.091, z + .306), .005, n=6)
def head(k, face_mat, eye_mat='EyeL', eye_r='EyeR', bald=True):
    c = V((J['head'][0] - .005, 0, 0)); H = BONES.index('head'); lo, hi = 1.27, k.v[:13380, 2].max()
    def uv(v, cc): m = math.atan2(cc[1], cc[0] - c.x) / math.tau; u = math.atan2(v[1], v[0] - c.x) / math.tau; u += round(m - u); return (.5 - u, (v[2] - lo) / (hi - lo + .004))
    k.cloth(face_mat, lambda w, p: p[2] > 1.2 and w[H] + w[1] > .5 and math.hypot(p[0], p[1]) < .16, [((0, 0, 1.287), (0, 0, -1), lambda w: True)], off=0, uv=uv)
    for g, m in (('helper-l-eye', eye_mat), ('helper-r-eye', eye_r)):
        i = sorted({a for f, q in zip(k.faces, k.groups) if q == g for a in f}); ce = k.v[i].mean(0); r = (k.v[i].max(0) - k.v[i].min(0)).max() / 2; o = k.cloth(m, lambda w, p: True, off=0, group=g, uv=lambda v, cc: (.5 + (v[1] - ce[1]) / r / 2, .5 + (v[2] - ce[2]) / r / 2)); o.vertex_groups.clear(); weigh(o, 'head')
def landmarks(k):
    c = J['head'][0] - .005; lo, hi = 1.27, k.v[:13380, 2].max(); U = lambda p: abs(math.atan2(p[1], p[0] - c)) / math.tau; Vv = lambda p: 1 - (p[2] - lo) / (hi - lo + .004)
    def group(g): return k.v[sorted({a for f, q in zip(k.faces, k.groups) if q == g for a in f})].mean(0)
    def moved(t):
        from human_body import DATA; return np.array([int(l.split()[0]) for l in open(f'{DATA}/targets/{t}.target') if l.strip() and not l.startswith('#')])
    eye = group('helper-l-eye'); brow = k.v[moved('eyebrows/eyebrows-angle-up')]; lip = k.v[moved('mouth/mouth-lowerlip-volume-incr')]; up = k.v[moved('mouth/mouth-upperlip-volume-incr')]; ear = k.v[moved('ears/l-ear-scale-incr')].mean(0)
    m = dict(eye_u=U(eye), eye_v=Vv(eye), brow_v=Vv(brow.mean(0)) - .012, mouth_v=(Vv(lip.mean(0)) + Vv(up.mean(0))) / 2, mouth_u=max(U(p) for p in lip[lip[:, 1] > 0]) * .9, ear_u=U(ear)); m['hair_v'] = m['eye_v'] - (m['mouth_v'] - m['eye_v']) * .88; print('face', {a: round(float(b), 3) for a, b in m.items()}); return m
def neck_cover(k, m, z0=1.235, z1=1.298, off=.006): k.wrap('torso', 'chest', m, (-.012, 0, z0), (.0, 0, z1), 0, 1, (1, 0, 0), 0, 360, off=off, thick=.008, n=20, rows=3)

def helmet(k):
    # helmet: open at the face, with ear cups and one glowing glass
    c = V((-.008, 0, 1.455)); rows = []
    for i in range(9):
        q = i / 8 * 1.52; row = []
        for j in range(25): a = math.radians(-180 + 360 * j / 24); f = max(0, math.cos(a)); low = -.030 * (1 - f ** .6) + .018 * f - .0; z0 = low - .012; rr = math.cos(q * .985) ** .5; row.append(c + V((math.cos(a) * .112 * rr - .004, math.sin(a) * .094 * rr, z0 + (.112 - z0) * math.sin(q))))
        rows.append(row)
    loft('head', 'Shell', rows, closed=False, solid=.008, bevel=.0); box('head', 'Plate', (.0, 0, 1.5685), (.10, .016, .012), bevel=.003); box('head', 'Gunmetal', (.103, 0, 1.512), (.022, .05, .034), (0, -14, 0), bevel=.004); box('head', 'Shell', (-.01, 0, 1.566), (.12, .03, .012), bevel=.004)
    for y in (-1, 1): tube('head', 'Shell', (-.004, y * .078, 1.425), (-.004, y * .106, 1.425), .038, .032, n=18, bevel=.005); tube('head', 'Gunmetal', (-.004, y * .104, 1.425), (-.004, y * .110, 1.425), .018, n=14); hose('head', 'Webbing', [(.0, y * .083, 1.40), (.035, y * .068, 1.36), (.055, y * .03, 1.327), (.06, 0, 1.322)], .0045)
    hose('head', 'Gunmetal', [(.01, -.1, 1.41), (.06, -.085, 1.378), (.096, -.045, 1.366)], .004); box('head', 'Rubber', (.1, -.036, 1.365), (.014, .022, .014), bevel=.004); hose('head', 'Gunmetal', [(.10, .03, 1.505), (.118, .036, 1.48), (.116, .036, 1.455)], .005); tube('head', 'Gunmetal', (.098, .034, 1.432), (.122, .034, 1.432), .021, n=18, bevel=.003); tube('head', 'Glow', (.1215, .034, 1.432), (.1235, .034, 1.432), .0135, n=16)
def crest(k):
    # hair: a crest, and a band of glass over the eyes pushed up on the brow
    r = random.Random(5)
    for i in range(170):
        q = r.uniform(-.15, 1.0); a = q * 2.35 + .25; y = r.gauss(0, .010); p = k.cast('head', [[(V((-.005, y, 1.455)) + V((math.cos(a), 0, math.sin(a))) * .4, -V((math.cos(a), 0, math.sin(a))))]], 0)[0][0]; d = V((math.cos(a) - .55, y * 9 + r.uniform(-.15, .15), math.sin(a) + .25)).normalized(); L = r.uniform(.04, .075) * (1.0 - .35 * abs(q - .45)); w = r.uniform(.0035, .0075); s_ = d.cross(V((0, 1, 0))).normalized(); t_ = d.cross(s_); b = d.lerp(V((-.8, 0, -.25)), .38).normalized()
        R = [[p - d * .006 + (s_ * math.cos(j * math.tau / 5) * 1.7 + t_ * math.sin(j * math.tau / 5)) * w for j in range(5)], [p + d * L * .55 + (s_ * math.cos(j * math.tau / 5) * 1.3 + t_ * math.sin(j * math.tau / 5) * .7) * w * .8 for j in range(5)], [p + d * L * .55 + b * L * .5 + (s_ * math.cos(j * math.tau / 5) + t_ * math.sin(j * math.tau / 5)) * w * .12 for j in range(5)]]; loft('head', 'Hair', R)
    k.wrap('head', 'head', 'Glass', (-.005, 0, 1.418), (-.005, 0, 1.452), 0, 1, (1, 0, 0), -72, 72, off=.010, thick=.006, n=18, rows=3, smooth=8, bevel=.002); k.wrap('head', 'head', 'Glow', (-.005, 0, 1.4525), (-.005, 0, 1.4555), 0, 1, (1, 0, 0), -66, 66, off=.012, thick=.004, n=18, rows=1, smooth=8, bevel=0); k.wrap('head', 'head', 'Webbing', (-.005, 0, 1.422), (-.005, 0, 1.446), 0, 1, (-1, 0, 0), -112, 112, off=.004, thick=.004, n=24, rows=1, smooth=5)
    for y in (-1, 1): tube('head', 'Gunmetal', (.005, y * .074, 1.434), (.005, y * .09, 1.434), .017, n=14, bevel=.003)
def hood(k):
    rows = []
    for i in range(10):
        q = i / 9; row = []
        for j in range(17):                                     # an arch over the head, from the brow to the nape
            b = math.radians(-146 + 292 * j / 16); x = .088 - .205 * q; r = (.108 - .030 * max(0, q - .55) / .45 * 1.6) * (1 - .55 * max(0, q - .8) / .2); drop = .012 * math.sin(j * 1.9 + i); row.append(V((x - .012 * math.cos(b) * (q < .3) * 0 + .022 * max(0, math.cos(b)) * (1 - q), math.sin(b) * r * (1.0 + .0), 1.452 + math.cos(b) * (r + .022) * (1 if math.cos(b) > 0 else .95) - .02 * q + drop * .25)))
        rows.append(row)
    loft('head', 'Coat', rows, closed=False, solid=.006, bevel=0)
    # the mask
    k.panel('head', 'head', 'Shell', (0, 0, 1.358), (1, 0, 0), (0, 0, 1), .098, .066, off=.006, thick=.014, shape=lambda t: .62 + .38 * t, nx=8, ny=6, smooth=6, arc=.0)
    for y in (-1, 1): tube('head', 'Gunmetal', (.066, y * .034, 1.342), (.098, y * .046, 1.334), .020, .018, n=16, bevel=.004); tube('head', 'Plate', (.097, y * .0457, 1.3342), (.101, y * .047, 1.3334), .014, n=14); hose('head', 'Webbing', [(.07, y * .05, 1.366), (.02, y * .08, 1.376), (-.05, y * .075, 1.39)], .005)
    box('head', 'Glow', (.1185, 0, 1.352), (.006, .018, .004), bevel=.001)

def materials(look):
    skin = [(.50, .30, .21), (.30, .165, .105), (.145, .078, .05)][look]
    mat('Skin', skin, .46, grain=('skin', 620, .0012), tint=tuple(c * f for c, f in zip(skin, (1.05, .74, .68))), dirt=.35); mat('Face', skin, .44, sheet='face', grain=('skin', 620, .0010), tint=tuple(c * f for c, f in zip(skin, (1.05, .74, .68))), dirt=.25)
    mat('Inked', skin, .46, sheet='circuits', grain=('skin', 620, .0012), dirt=.35)
    mat('EyeL', (.7, .68, .66), .12, sheet='eyeL', dirt=.3); mat('EyeR', (.7, .68, .66), .12, sheet='eyeR', dirt=.3)
    mat('Trousers', [(.060, .062, .052), (.036, .038, .046), (.045, .040, .037)][look], .88, grain=('weave', 330, .0010), vary=.25); mat('Shirt', [(.030, .032, .035), (.05, .05, .054), (.028, .028, .032)][look], .9, grain=('weave', 420, .0009), vary=.2)
    mat('Coat', (.042, .043, .047), .62, grain=('leather', 90, .0035), wear=.5, bare=(.13, .12, .11), vary=.25); mat('Lining', (.55, .55, .55), .85, paint=.9, grain=('weave', 330, .001))
    mat('Vest', (.055, .058, .052), .9, sheet='vest', grain=('weave', 360, .0010), vary=.2); mat('Pouch', (.062, .064, .057), .9, grain=('weave', 360, .0010), vary=.25); mat('Webbing', (.022, .023, .025), .8, grain=('weave', 620, .0008)); mat('Leather', (.032, .029, .027), .58, grain=('leather', 120, .003), wear=.5, bare=(.16, .13, .11)); mat('Glove', (.026, .027, .029), .7, grain=('leather', 220, .0016))
    mat('Plate', (.60, .60, .59), .44, .1, 1.0, grain=('scratch', 260, .0004), wear=1.0, bare=(.30, .30, .31)); mat('PlateFront', (.6, .6, .59), .44, .1, 1.0, sheet='plate', wear=.9, bare=(.30, .30, .31)); mat('Shell', (.085, .088, .094), .5, .15, grain=('scratch', 260, .0004), wear=.9, bare=(.34, .34, .35))
    mat('Gunmetal', (.05, .052, .056), .42, .8, grain=('scratch', 300, .0003), wear=.8, bare=(.45, .45, .46)); mat('Steel', (.40, .41, .42), .3, .95, grain=('scratch', 400, .0003), vary=.2); mat('Core', (.016, .017, .019), .55, .4, grain=('scratch', 420, .0008)); mat('Rubber', (.018, .018, .019), .78, grain=('leather', 300, .0006)); mat('Glow', (.95, .95, .95), .4, glow=1.0, dirt=0); mat('Glass', (.008, .009, .012), .06, .3, dirt=.1, vary=0)
    mat('Hair', [(.02, .016, .013), (.55, .55, .55), (.012, .011, .011)][look], .5, paint=.9 if look == 1 else 0, grain=('scratch', 300, .004), vary=.35); mat('ArmA', (.3, .3, .3), .4, .55, sheet='armA', wear=.35); mat('LegA', (.3, .3, .3), .4, .55, sheet='legA', wear=.35)
    mat('CyberHand', (.085, .088, .093), .36, .85, grain=('scratch', 260, .0004), wear=1.0, bare=(.5, .5, .51))

def plated():
    k = Man(face=[('head/head-square', .7), ('chin/chin-width-incr', .6), ('chin/chin-prominent-incr', .4), ('nose/nose-hump-incr', .5), ('cheek/l-cheek-bones-incr', .5), ('cheek/r-cheek-bones-incr', .5), ('head/head-age-incr', .35)], muscle=1.0)
    sheets.face(TMP, 'face', landmarks(k), (30, 25, 22), 'jaw'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (70, 92, 104), 0); sheets.arm(TMP, 'armA', 4); sheets.leg(TMP, 'legA', 4); sheets.vest(TMP, 'vest', 'VOSS', 'BLOOD O NEG / SECTOR 7'); sheets.plate(TMP, 'plate', '07', 'UNIT'); sheets.circuits(TMP, 'circuits', 3); materials(0)
    head(k, 'Face'); pants(k); [boots(k, s, plate_='Plate') for s in 'RL']; [knee(k, s) for s in 'RL']; [shin(k, s, 'Shell') for s in 'RL']
    cut = [(Jv['armL'] + (Jv['foreL'] - Jv['armL']) * 1.0, Jv['foreL'] - Jv['armL'], zone('foreL', 'armL')), (Jv['armR'] + (Jv['foreR'] - Jv['armR']) * .3, Jv['foreR'] - Jv['armR'], zone('foreR', 'armR'))]
    k.cloth('Shirt', lambda w, p: w[1] + w[3] + w[5] > .1 and p[2] < 1.285, cut + [((0, 0, .93), (0, 0, -1), lambda w: True)], off=.006, smooth=4, fold=.003); fore(k, 'L', 'Shirt', -.3, .8, off=.008, smooth=3, fold=.003); hand(k, 'L', 'Glove', -.06)
    cyber_arm(k, 'R', 'ArmA'); pauldron(k, 'R'); pauldron(k, 'L'); k.panel('foreL', 'foreL', 'Plate', (Jv['foreL'] + Jv['handL']) / 2, (-.2, 1, .1), Jv['handL'] - Jv['foreL'], .085, .17, off=.014, thick=.01, nx=6, ny=6); k.wrap('foreL', 'foreL', 'Webbing', Jv['foreL'], Jv['handL'], .3, .36, (0, 1, 0), 0, 360, off=.012, thick=.004, n=14, rows=1); k.wrap('foreL', 'foreL', 'Webbing', Jv['foreL'], Jv['handL'], .68, .74, (0, 1, 0), 0, 360, off=.012, thick=.004, n=14, rows=1)
    # the carrier
    k.wrap('torso', 'chest', 'Vest', (0, 0, .985), (0, 0, 1.13), 0, 1, (1, 0, 0), 0, 360, off=.014, thick=.014, n=32, rows=4, smooth=5)
    k.panel('torso', 'chest', 'Vest', (0, 0, 1.115), (1, 0, 0), (0, 0, 1), .27, .27, off=.018, thick=.02, shape=lambda t: 1 - .30 * max(0, t - .62) / .38, nx=10, ny=10, smooth=8); k.panel('torso', 'chest', 'PlateFront', (0, 0, 1.155), (1, 0, 0), (0, 0, 1), .225, .17, off=.040, thick=.014, shape=lambda t: 1 - .34 * max(0, t - .5) / .5, nx=10, ny=8, smooth=10, bevel=.005)
    k.panel('torso', 'chest', 'Vest', (0, 0, 1.115), (-1, 0, 0), (0, 0, 1), .28, .27, off=.018, thick=.02, shape=lambda t: 1 - .30 * max(0, t - .62) / .38, nx=10, ny=10, smooth=8); pack(1.13)
    for y in (-.088, .088): hose('chest', 'Webbing', [(.135, y * .9, 1.20), (.085, y, 1.262), (.01, y * 1.03, 1.285), (-.07, y, 1.265), (-.125, y * .95, 1.19)], .015, n=8)
    for i, y in enumerate((-.082, -.027, .028, .083)): x = .175 - abs(y) * .25; box('chest', 'Pouch', (x, y, 1.03), (.034, .048, .085), (0, 0, y * 130), bevel=.006); box('chest', 'Gunmetal', (x, y, 1.082), (.02, .036, .035), (0, 0, y * 130), bevel=.003)
    belt(k, pouches=((62, .07, .10, .04, 'Pouch'), (100, .08, .11, .045, 'Pouch'), (-70, .06, .12, .04, 'Pouch'), (-115, .09, .10, .05, 'Pouch'), (180, .14, .09, .05, 'Pouch'))); neck_cover(k, 'Shirt'); helmet(k)
    for s in 'RL': k.panel('leg' + s, 'leg' + s, 'Shell', Jv['leg' + s] + V((.0, 0, -.13)), (.55, side(s), 0), (0, 0, 1), .12, .17, off=.020, thick=.011, shape=lambda t: .72 + .28 * t, nx=6, ny=7); k.wrap('leg' + s, 'leg' + s, 'Webbing', Jv['leg' + s], Jv['shin' + s], .42, .5, (1, 0, 0), 0, 360, off=.016, thick=.004, n=18, rows=1)

def runner():
    k = Man(gender='female', race='african', muscle=.9, face=[('head/head-oval', .5), ('cheek/l-cheek-bones-incr', .6), ('cheek/r-cheek-bones-incr', .6), ('chin/chin-prominent-incr', .2)])
    sheets.face(TMP, 'face', landmarks(k), (24, 18, 18), 'her'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (250, 250, 250), 255); sheets.arm(TMP, 'armA', 11); sheets.leg(TMP, 'legA', 11); sheets.vest(TMP, 'vest', 'K.ADE', 'COURIER / NO RETURN'); sheets.plate(TMP, 'plate', '19', 'FAST'); sheets.circuits(TMP, 'circuits', 8); materials(1)
    head(k, 'Face'); pants(k, off=.006, fold=.0035, hem=.40)
    for s in 'RL':                                              # legs of the machine from the knee down
        a, b = Jv['shin' + s], Jv['foot' + s]; u = limb_uv(a, b, (-1, 0, 0)); k.cloth('LegA', lambda w, p: w[BONES.index('shin' + s)] > .3, [(a + (b - a) * .97, b - a, lambda w: True), (a + (b - a) * .14, a - b, lambda w: True)], off=.006, smooth=2, uv=u); ax = V((0, 1, 0))
        for r, l, m in ((.052, .098, 'Gunmetal'), (.034, .112, 'Steel'), (.014, .118, 'Glow')): tube('shin' + s, m, a - ax * l / 2, a + ax * l / 2, r, n=20, bevel=.003 if m != 'Glow' else 0)
        k.panel('shin' + s, 'shin' + s, 'Plate', a + V((0, 0, -.0)), (1, 0, 0), (0, 0, 1), .085, .12, off=.02, thick=.011, shape=lambda t: .6 + .7 * math.sin(t * math.pi) * .6, nx=6, ny=6)
        k.wrap('leg' + s, 'leg' + s, 'Webbing', Jv['leg' + s], a, .84, .93, (1, 0, 0), 0, 360, off=.010, thick=.007, n=18, rows=1)
        y = b.y; x = b.x; tube('shin' + s, 'Steel', (x - .045, y, .25), (x - .05, y, .1), .007, n=8); tube('shin' + s, 'Gunmetal', (x - .04, y, .31), (x - .046, y, .2), .012, n=10)
        # a foot of two toes, sprung at the heel
        for d in (-.021, .021): loft('foot' + s, 'ArmA' if False else 'Shell', [[V((x + q, y + d * f + c1 * w, z + c2 * h)) for c1, c2 in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for q, z, w, h, f in ((-.02, .072, .016, .03, .6), (.05, .055, .018, .026, .9), (.12, .03, .019, .02, 1.1), (.185, .016, .014, .011, 1.15))], bevel=.005)
        loft('foot' + s, 'Plate', [[V((x + q + c2 * t, y + c1 * w, z + c2 * .006)) for c1, c2 in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for q, z, w, t in ((-.03, .115, .03, 0), (.035, .098, .034, .004), (.09, .068, .03, .006), (.115, .054, .018, .006))], bevel=.003); loft('foot' + s, 'Gunmetal', [[V((x + q, y + c1 * w, z + c2 * .008)) for c1, c2 in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for q, z, w in ((-.0, .075, .02), (-.05, .045, .018), (-.075, .014, .02), (-.06, .008, .02))], bevel=.003); tube('foot' + s, 'Steel', (x, y - .038, .088), (x, y + .038, .088), .018, n=14, bevel=.002)
        for d in (-.021, .021): box('foot' + s, 'Rubber', (x + .13, y + d * 1.1, .006), (.11, .036, .012), bevel=.003)
    # a short top, bare arms: one hers, one not
    cut = [(Jv['arm' + s] + (Jv['fore' + s] - Jv['arm' + s]) * .06 + V((0, 0, .0)), (0, side(s), -.25), lambda w: True) for s in 'RL']
    k.cloth('Shirt', lambda w, p: w[1] + w[0] + w[3] + w[5] > .1 and p[2] < 1.33, cut + [((0, 0, 1.262), (0, 0, 1), lambda w: True)] + [((0, 0, 1.055), (0, 0, -1), lambda w: True)], off=.005, smooth=3, fold=.0015); k.cloth('Skin', lambda w, p: w[1] + w[0] + w[2] + w[3] + w[5] > .2 and p[2] < 1.36, [((0, 0, 1.289), (0, 0, 1), lambda w: True), (Jv['armR'] + (Jv['foreR'] - Jv['armR']) * .22, Jv['foreR'] - Jv['armR'], zone('armR', 'foreR')), (Jv['armL'] + (Jv['foreL'] - Jv['armL']) * .2, Jv['foreL'] - Jv['armL'], zone('armL', 'foreL')), ((0, 0, .93), (0, 0, -1), lambda w: True)], off=0)
    a, e, h = Jv['armL'], Jv['foreL'], Jv['handL']; ua = limb_uv(a, e, (0, 1, 0)); uf = limb_uv(e, h, (0, 1, 0)); k.cloth('Inked', lambda w, p: w[5] + w[6] > .1, [(a + (e - a) * .2, a - e, zone('armL', 'chest')), (e + (h - e) * .98, h - e, zone('foreL'))], off=0, uv=lambda v, c: (ua(v, c)[0], .5 + ua(v, c)[1] * .5) if (V(c) - e).dot(h - e) < 0.0 else (uf(v, c)[0], uf(v, c)[1] * .5)); hand(k, 'L', 'Glove', -.01); k.wrap('foreL', 'foreL', 'Webbing', e, h, .8, .98, (0, 1, 0), 0, 360, off=.004, thick=.005, n=14, rows=2)
    cyber_arm(k, 'R', 'ArmA'); pauldron(k, 'R', big=.9)
    k.wrap('torso', 'chest', 'Webbing', (0, 0, 1.055), (0, 0, 1.085), 0, 1, (1, 0, 0), 0, 360, off=.008, thick=.006, n=30, rows=1, smooth=4); k.panel('torso', 'chest', 'PlateFront', (0, 0, 1.175), (1, 0, .1), (0, 0, 1), .17, .12, off=.016, thick=.012, shape=lambda t: 1 - .4 * max(0, t - .5) / .5, nx=8, ny=6, smooth=10)
    for y in (-.07, .07): hose('chest', 'Webbing', [(.125, y, 1.20), (.075, y * 1.05, 1.262), (.005, y * 1.15, 1.285), (-.07, y, 1.262), (-.115, y * .5, 1.17), (-.12, y * .2, 1.1)], .010, n=8)
    box('chest', 'Shell', (-.135, 0, 1.15), (.05, .12, .17), top=(.8, .8), bevel=.01); box('chest', 'Glow', (-.1615, 0, 1.16), (.004, .02, .10), bevel=.001); [box('chest', 'Gunmetal', (-.155, y, 1.15), (.02, .025, .12), bevel=.004) for y in (-.045, .045)]
    for i in range(7): z = .95 + i * .027; p = k.cast('torso', [[(V((-.4, 0, z)), V((1, 0, 0)))]], 0)[0][0]; box('chest' if z > .99 else 'hips', 'Steel' if i % 2 else 'Gunmetal', p + V((-.004, 0, 0)), (.018, .034, .019), bevel=.004)     # the spine shows
    belt(k, pouches=((75, .06, .08, .03, 'Pouch'), (-80, .07, .09, .035, 'Pouch'), (-130, .06, .07, .03, 'Pouch')))
    for s in 'R': k.wrap('leg' + s, 'leg' + s, 'Webbing', Jv['leg' + s], Jv['shin' + s], .3, .36, (1, 0, 0), 0, 360, off=.010, thick=.004, n=18, rows=1); box('leg' + s, 'Shell', Jv['leg' + s] + V((.01, side(s) * .098, -.09)), (.07, .03, .13), bevel=.006); box('leg' + s, 'Gunmetal', Jv['leg' + s] + V((.0, side(s) * .1, -.015)), (.035, .024, .05), (0, 18, 0), bevel=.005)
    crest(k)

def coated():
    k = Man(race='asian', muscle=.7, face=[('head/head-diamond', .5), ('cheek/l-cheek-bones-incr', .7), ('cheek/r-cheek-bones-incr', .7), ('head/head-age-incr', .3)])
    sheets.face(TMP, 'face', landmarks(k), (18, 16, 16), 'half'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (58, 40, 26), 0); sheets.arm(TMP, 'armA', 21); sheets.leg(TMP, 'legA', 21); sheets.vest(TMP, 'vest', 'NINE', 'LONG RANGE / DO NOT WAKE'); sheets.plate(TMP, 'plate', '33', 'QUIET'); sheets.circuits(TMP, 'circuits', 13); materials(2)
    head(k, 'Face'); pants(k); [boots(k, s, top=.33) for s in 'RL']; [knee(k, s, 'Shell') for s in 'RL']
    cut = [(Jv['armL'] + (Jv['foreL'] - Jv['armL']) * 1.0, Jv['foreL'] - Jv['armL'], zone('foreL', 'armL')), (Jv['armR'] + (Jv['foreR'] - Jv['armR']) * 1.0, Jv['foreR'] - Jv['armR'], zone('foreR', 'armR'))]
    k.cloth('Coat', lambda w, p: w[0] + w[1] + w[3] + w[5] > .1 and p[2] < 1.285, cut + [((0, 0, .93), (0, 0, -1), lambda w: True)], off=.016, smooth=7, fold=.004)
    fore(k, 'L', 'Coat', -.3, .74, off=.014, smooth=4, fold=.003); fore(k, 'R', 'Coat', -.3, .45, off=.014, smooth=4, fold=.003); hand(k, 'L', 'CyberHand', -.05, .001)
    e, h = Jv['foreR'], Jv['handR']; fo = limb_uv(e, h, (-.2, -1, 0), -1); fore(k, 'R', 'ArmA', .4, .95, off=.002, smooth=1, uv=lambda v, c: (fo(v, c)[0], fo(v, c)[1] * .5)); k.wrap('foreR', 'foreR', 'Gunmetal', e, h, .93, 1.0, (0, 0, 1), 0, 360, off=.005, thick=.006, n=16, rows=1); hand(k, 'R', 'CyberHand', -.01, .001)
    for s, t in (('L', .72), ('R', .42)): k.wrap('fore' + s, 'fore' + s, 'Lining', Jv['fore' + s], Jv['hand' + s], t, t + .09, (0, side(s), 0), 0, 360, off=.014, thick=.006, n=16, rows=1)
    # skirts of the coat: open in front, the legs push them
    def skirt(a0, a1, n=22, rows=9):
        R = []
        for i in range(rows + 1):
            t = i / rows; z = .965 - t * .56; row = []
            for j in range(n + 1):
                q = math.radians(a0 + (a1 - a0) * j / n); f = 1 + .05 * math.sin(j * 1.35) * t + .03 * math.sin(j * 2.9 + 1) * t; row.append(V((math.cos(q) * (.125 + .062 * t) * f - .012 - .035 * t, math.sin(q) * (.168 + .068 * t) * f, z + .012 * math.sin(j * 1.1) * t)))
            R.append(row)
        o = loft(None, 'Coat', R, closed=False, solid=.006, bevel=0); g = {b: o.vertex_groups.new(name=b) for b in ('hips', 'legR', 'legL')}
        for v in o.data.vertices:
            t = min(1, max(0, (.94 - v.co.z) / .5)); s = min(1, max(0, .5 + v.co.y / .16)); w = .62 * t ** .8; g['hips'].add([v.index], 1 - w, 'REPLACE'); g['legL'].add([v.index], w * s, 'REPLACE'); g['legR'].add([v.index], w * (1 - s), 'REPLACE')
    skirt(38, 322)
    k.wrap('torso', 'hips', 'Webbing', (0, 0, .945), (0, 0, .985), 0, 1, (1, 0, 0), 0, 360, off=.024, thick=.007, n=28, rows=1, smooth=5); box('hips', 'Steel', (.157, 0, .965), (.014, .05, .04), bevel=.004)
    # a strapped plate, bandolier and roll on the back
    k.panel('torso', 'chest', 'Vest', (.0, 0, 1.11), (1, 0, 0), (0, 0, 1), .20, .22, off=.024, thick=.014, shape=lambda t: 1 - .3 * max(0, t - .6) / .4, nx=8, ny=8, smooth=8); k.panel('torso', 'chest', 'PlateFront', (.0, .0, 1.16), (1, 0, 0), (0, 0, 1), .15, .12, off=.040, thick=.011, shape=lambda t: 1 - .3 * max(0, t - .5) / .5, nx=8, ny=6, smooth=9)
    hose('chest', 'Leather', [(-.12, -.13, 1.03), (.06, -.15, 1.03), (.155, -.06, 1.085), (.15, .05, 1.175), (.06, .11, 1.27), (-.05, .1, 1.285), (-.13, .03, 1.2)], .013, n=8)
    for i in range(6): t = i / 5; p = V((.172 - .012 * abs(t - .4), -.065 + .115 * t, 1.078 + .092 * t)); tube('chest', 'Steel', p + V((.004, .012, -.016)), p + V((.004, -.012, .018)), .0065, n=8)
    tube('chest', 'Pouch', (-.165, -.15, 1.06), (-.165, .15, 1.06), .045, n=16, bevel=.01); [tube('chest', 'Webbing', (-.165, y - .012, 1.06), (-.165, y + .012, 1.06), .047, n=16) for y in (-.09, .09)]; box('chest', 'Shell', (-.155, 0, 1.18), (.05, .15, .13), top=(.8, .8), bevel=.01); [box('chest', 'Glow', (-.1815, y, 1.18), (.004, .01, .07), bevel=.001) for y in (-.03, 0, .03)]
    pauldron(k, 'L', big=.95)
    # collar and hood
    rows = []
    for i in range(6):
        t = i / 5; z = 1.245 + .115 * t; row = []
        for j in range(21): a = math.radians(42 + 276 * j / 20); row.append(V((-.012 + math.cos(a) * (.082 + .024 * t), math.sin(a) * (.088 + .018 * t), z + .02 * max(0, -math.cos(a)) * t - .03 * max(0, math.cos(a)) * (1 - t))))
        rows.append(row)
    loft('chest', 'Coat', rows, closed=False, solid=.007, bevel=0); hood(k)
NAMES = ['Plated', 'Runner', 'Coat']; MAKERS = [plated, runner, coated]

# ------------------------------------------------------------------ one mesh, one set of textures
def finish(name, big=('Face', 'EyeL', 'EyeR'), bones=BONES):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        for b in bones:
            if b not in o.vertex_groups: o.vertex_groups.new(name=b)
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.join(); o = bpy.context.object; o.name = o.data.name = name; parts.clear(); me = o.data
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT')
    me.uv_layers.new(name='UVMap'); me.uv_layers['UVMap'].active = True; me.uv_layers['UVMap'].active_render = True; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=.0, scale_to_bounds=False); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
    big = {i for i, m in enumerate(me.materials) if m.name.split('.')[0] in big}; uv = me.uv_layers['UVMap'].data
    for p in me.polygons:
        if p.material_index in big:
            for l in p.loop_indices: uv[l].uv = uv[l].uv * 1.9
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.0022, rotate=True, scale=True); bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.vertex_group_limit_total(limit=4); bpy.ops.object.vertex_group_normalize_all(lock_active=False); print(o.name, len(me.polygons), 'triangles', len(me.vertices), 'corners', flush=True); return o

def bake(o, n):
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.render.bake.margin = 10; s.render.bake.use_clear = True; made_ = {}
    for p, kind, sock, q_ in (('C', 'EMIT', 'C', 10), ('K', 'EMIT', 'K', 6), ('G', 'EMIT', 'G', 2), ('N', 'NORMAL', None, 12)):
        im = bpy.data.images.new(f'{n}_{p}', SIZE, SIZE, float_buffer=False); im.colorspace_settings.name = 'sRGB' if p == 'C' else 'Non-Color'; made_[p] = im
        for q in MATS.values():
            t = q['m'].node_tree; t.links.new((q['emit'] if sock else q['bsdf']).outputs[0], q['out'].inputs[0]); n_ = t.nodes.get('bakeinto') or t.nodes.new('ShaderNodeTexImage'); n_.name = 'bakeinto'; n_.image = im; t.nodes.active = n_
            if sock: t.links.new(q[sock], q['emit'].inputs[0])
        s.cycles.samples = q_; bpy.ops.object.bake(type=kind); print('baked', p, flush=True)
    px = {p: np.array(im.pixels[:], np.float32).reshape(SIZE, SIZE, 4) for p, im in made_.items()}
    def save(name, a, srgb):
        im = bpy.data.images.new(name, SIZE, SIZE, alpha=a.shape[2] == 4); im.colorspace_settings.name = 'Non-Color'; b = np.ones((SIZE, SIZE, 4), np.float32); b[..., :a.shape[2]] = a; im.alpha_mode = 'CHANNEL_PACKED'; im.pixels = b.ravel(); im.filepath_raw = f'{OUT}/{name}.png'; im.file_format = 'PNG'; im.save(); return im
    a = px['C'][..., :3]; C = save(f'T_{n}_C', np.dstack([a, px['G'][..., :1]]), True); K = save(f'T_{n}_M', px['K'][..., :3], False); Nn = px['N'][..., :3].copy(); save(f'T_{n}_N', Nn, False); return o

def rig(o):
    a = bpy.data.armatures.new('Armature'); r = bpy.data.objects.new('Armature', a); bpy.context.collection.objects.link(r); bpy.context.view_layer.objects.active = r; bpy.ops.object.mode_set(mode='EDIT')
    for b in BONES:
        e = a.edit_bones.new(b); e.head = Jv[b]; e.tail = Jv[b] + V((0, .08, 0)); e.roll = 0
        if PARENT[b]: e.parent = a.edit_bones[PARENT[b]]
    bpy.ops.object.mode_set(mode='OBJECT'); o.parent = r; k = o.modifiers.new('rig', 'ARMATURE'); k.object = r; return r

def plain(o, n, look):
    """One material that reads the baked textures, in the colours of a team."""
    m = bpy.data.materials.new('Man'); m.use_nodes = True; t = m.node_tree; L = t.links; b = t.nodes['Principled BSDF']; im = {}
    for p in 'CMN': q = t.nodes.new('ShaderNodeTexImage'); q.image = bpy.data.images.load(f'{OUT}/T_{n}_{p}.png'); q.image.colorspace_settings.name = 'sRGB' if p == 'C' else 'Non-Color'; q.image.alpha_mode = 'CHANNEL_PACKED'; im[p] = q
    s = t.nodes.new('ShaderNodeSeparateColor'); L.new(im['M'].outputs[0], s.inputs[0]); mx = t.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; L.new(s.outputs[2], mx.inputs[0]); L.new(im['C'].outputs[0], mx.inputs[6]); mx.inputs[7].default_value = ((.9, .22, .05, 1), (.75, .6, .05, 1), (.05, .5, .6, 1))[look]
    L.new(mx.outputs[2], b.inputs['Base Color']); L.new(s.outputs[0], b.inputs['Roughness']); L.new(s.outputs[1], b.inputs['Metallic']); nm = t.nodes.new('ShaderNodeNormalMap'); L.new(im['N'].outputs[0], nm.inputs[1]); L.new(nm.outputs[0], b.inputs['Normal']); b.inputs['Emission Color'].default_value = ((1, .25, .04, 1), (1, .8, .1, 1), (.1, .8, 1, 1))[look]; g = t.nodes.new('ShaderNodeMath'); g.operation = 'MULTIPLY'; g.inputs[1].default_value = 6; L.new(im['C'].outputs[1], g.inputs[0]); L.new(g.outputs[0], b.inputs['Emission Strength'])
    o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.material_index = 0

def loose(name, tint):
    """All pieces on their own with plain colours, for films of how it goes together: <name>_parts.glb, numbered in the order they were made."""
    from PIL import Image
    for n, q in MATS.items():
        m = q['m']; color, rough, metal, paint, glow, sheet = q['plain']; m.node_tree.nodes.clear(); t = m.node_tree; b = t.nodes.new('ShaderNodeBsdfPrincipled'); o = t.nodes.new('ShaderNodeOutputMaterial'); t.links.new(b.outputs[0], o.inputs[0]); c = tuple(a * (1 - paint + paint * k) for a, k in zip(color, tint)); b.inputs['Base Color'].default_value = (*c, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
        if glow: b.inputs['Emission Color'].default_value = (*[min(1, k * 1.6) for k in tint], 1); b.inputs['Emission Strength'].default_value = 8
        if sheet:
            d = Image.open(f'{TMP}/{sheet}_d.png'); g = Image.open(f'{TMP}/{sheet}_h.png').split(); srgb = lambda x: int(255 * (12.92 * x if x < .0031 else 1.055 * x ** (1 / 2.4) - .055)); flat = Image.new('RGBA', d.size, (*[srgb(x) for x in c], 255)); flat.alpha_composite(d); k = np.asarray(flat.convert('RGB'), np.float32); p = np.asarray(g[1].resize(d.size), np.float32)[..., None] / 255; l = np.asarray(g[2].resize(d.size), np.float32)[..., None] / 255; w = np.array([srgb(x) / 255 for x in tint]); k = k * (1 - p + p * w); k = k * (1 - l) + l * w * 255; f = f'{TMP}/{name}_{n}_flat.png'; Image.fromarray(k.astype('uint8')).resize((1024, 1024)).save(f)
            i = t.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f); u = t.nodes.new('ShaderNodeUVMap'); u.uv_map = 'draw'; t.links.new(u.outputs[0], i.inputs[0]); t.links.new(i.outputs[0], b.inputs['Base Color'])
    for i, o in enumerate(parts): o.name = '%03d_%s' % (i, o.data.materials[0].name); o.vertex_groups.clear()
    bpy.ops.export_scene.gltf(filepath=f'{OUT}/{name}_parts.glb', export_format='GLB', export_image_format='JPEG', export_animations=False); print(name, len(parts), 'pieces', flush=True)

def picture(name, d, at, scale, res=(620, 1000), samples=24):
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.use_denoising = False; s.render.resolution_x, s.render.resolution_y = res; s.render.film_transparent = False; s.view_settings.view_transform = 'AgX'
    if 'cam' not in bpy.data.objects:
        w = bpy.data.worlds.new('w'); w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.05, .06, .08, 1); s.world = w; c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); bpy.context.collection.objects.link(c); s.camera = c; c.data.type = 'ORTHO'
        for q, e, col, sz in (((2.2, -1.6, 2.6), 90, (1, .93, .85), 1.2), ((-1.8, -1.8, 2.0), 110, (.35, .7, 1), .8), ((-1.5, 2.2, 1.6), 110, (1, .3, .5), .8), ((2, 2, .6), 22, (.7, .8, 1), 2)):
            l = bpy.data.lights.new('l', 'AREA'); l.energy = e; l.color = col; l.size = sz; lo = bpy.data.objects.new('l', l); lo.location = q; lo.rotation_euler = (V(q) - V((0, 0, 1))).to_track_quat('Z', 'Y').to_euler(); bpy.context.collection.objects.link(lo)
    c = bpy.data.objects['cam']; d = V(d).normalized(); c.location = V(at) + d * 4; c.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); c.data.ortho_scale = scale; s.render.filepath = name; bpy.ops.render.render(write_still=True)

if __name__ == '__main__':
    for look in ONLY:
        bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); parts.clear(); MAKERS[look]()
        if '--parts' in sys.argv: loose(NAMES[look], ((.9, .22, .05), (.75, .6, .05), (.05, .5, .6))[look]); continue
        o = finish('SK_' + NAMES[look]); n = NAMES[look]
        if '--look-only' not in sys.argv: bake(o, n); plain(o, n, look)
        r = rig(o)
        if '--look-only' not in sys.argv:
            o.data.uv_layers.remove(o.data.uv_layers['draw']); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); r.select_set(True); bpy.context.view_layer.objects.active = r
            bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/{n}.blend', compress=True); bpy.ops.export_scene.fbx(filepath=f'{OUT}/SK_{n}.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=True, axis_forward='-Y', axis_up='Z', apply_scale_options='FBX_SCALE_ALL', path_mode='STRIP')
        for i, (d, at, sc, res) in enumerate((((1, -.35, .12), (.03, 0, .8), 1.72, (620, 1000)), ((-1, -.55, .2), (.03, 0, .8), 1.72, (620, 1000)), ((1, .35, .05), (.0, 0, 1.38), .46, (800, 1000)), ((.75, -1, .25), (.15, -.05, 1.1), .72, (800, 1000)))): picture(f'{OUT}/{n}_{i}.png', d, at, sc, res, 16 if '--look-only' in sys.argv else 32)
