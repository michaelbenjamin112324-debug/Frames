"""The soldiers on Epic's own bodies, Manny and Quinn, with the heads of people: same bones as the mannequin, so that its animations fit.
python make_people.py <out folder> [look 0..2] [texture size] [--look-only | --parts | --hands]
Needs Manny.fbx and Quinn.fbx (Tools\\frames people exports them from Unreal into ArtSource/Humans/Epic; folder in EPIC). Those bodies and everything
made from them stay out of the public project: Epic allows them in Unreal games, not on the net. Heads: MakeHuman, CC0. Clothes, plates, paint: ours."""
import math, os, random, sys
ARGS = sys.argv[1:]; sys.argv = [sys.argv[0], ARGS[0]] + [a for a in ARGS[1:] if a.isdigit()][:0]
import bpy
import numpy as np
import make_humans as H
import human_sheets as sheets
import human_body
from make_humans import V, M, loft, box, tube, hose, made, mesh, limb_uv, side, zone, parts, MATS, BONES, Jv, TMP
EPIC = os.environ.get('EPIC', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Humans', 'Epic')); OUT = H.OUT
# our fourteen and where they sit on the mannequin
ON = dict(hips='pelvis', chest='spine_04', head='head', armR='upperarm_r', foreR='lowerarm_r', armL='upperarm_l', foreL='lowerarm_l', legR='thigh_r', shinR='calf_r', footR='foot_r', legL='thigh_l', shinL='calf_l', footL='foot_l', gun='spine_04')
KEEP = ['pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01', 'neck_02', 'head'] + [b + s for s in ('_l', '_r') for b in ['clavicle', 'upperarm', 'lowerarm', 'hand'] + [f + n for f in ('thumb', 'index', 'middle', 'ring', 'pinky') for n in ('_01', '_02', '_03')] + ['thigh', 'calf', 'foot', 'ball']]
UP = 1.12                                                       # our heads were made for a man of 1.6 m
def up(p): return V((p[0] * UP + .012, p[1] * UP, 1.803 + (p[2] - 1.508) * UP))

class Epic(H.Man):
    """Manny or Quinn, turned to face +X, his left +Y."""
    def __init__(self, name):
        had = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'{EPIC}/{name}.fbx'); new = [o for o in bpy.data.objects if o not in had]; a = next(o for o in new if o.type == 'ARMATURE'); o = next(o for o in new if o.type == 'MESH')
        turn = lambda p: np.array((-p[1], p[0], p[2])); self.at = {b.name: turn(a.matrix_world @ b.head_local) for b in a.data.bones}; up_ = {b.name: b.parent.name if b.parent else None for b in a.data.bones}
        me = o.data; self.v = np.array([turn(o.matrix_world @ v.co) for v in me.vertices]); self.n = len(self.v)
        # the file holds every corner once for each of its normals: join them
        key = {}; to = np.zeros(self.n, int); keep = []
        for i, p in enumerate(np.round(self.v * 20000).astype(int)):
            t = tuple(p)
            if t not in key: key[t] = len(keep); keep.append(i)
            to[i] = key[t]
        self.names = KEEP; home = {}
        for b in up_:
            q = b
            while q and q not in KEEP: q = up_[q]
            home[b] = KEEP.index(q) if q else 0
        full = np.zeros((self.n, len(KEEP))); g = {x.index: x.name for x in o.vertex_groups}
        for v in me.vertices:
            for x in v.groups: full[v.index, home[g[x.group]]] += x.weight
        self.v = self.v[keep]; self.skin = full[keep]; self.skin /= np.maximum(1e-6, self.skin.sum(1, keepdims=True)); self.n = len(self.v); self.near = [[int(b) for b in np.argsort(-w)[:5] if w[b] > .004] for w in self.skin]
        self.faces = [f for f in (list(dict.fromkeys(int(to[i]) for i in p.vertices)) for p in me.polygons) if len(f) > 2]; self.groups = ['body'] * len(self.faces); self.body = self.faces; self.trees = {}
        mine = {}                                               # which of our fourteen looks after each of his
        for i, b in enumerate(KEEP):
            s = 'L' if b.endswith('_l') else 'R'; n = b.split('_')[0]; mine[i] = dict(pelvis='hips', neck='head', head='head', clavicle='chest', upperarm='arm' + s, lowerarm='fore' + s, hand='fore' + s, thumb='fore' + s, index='fore' + s, middle='fore' + s, ring='fore' + s, pinky='fore' + s, thigh='leg' + s, calf='shin' + s, foot='foot' + s, ball='foot' + s).get(n) or ('hips' if b in ('spine_01', 'spine_02') else 'chest')
        self.w = np.zeros((self.n, 14))
        for i, b in mine.items(): self.w[:, BONES.index(b)] += self.skin[:, i]
        self.arms = self.w[:, [BONES.index(b) for b in ('armR', 'foreR', 'armL', 'foreL')]].sum(1); self.finger = np.zeros(self.n); self.raw = {}
        for x in new: bpy.data.objects.remove(x)
        for b, e in ON.items(): human_body.J[b] = self.at[e].copy()
        for s, e in (('R', '_r'), ('L', '_l')): human_body.J['hand' + s] = self.at['hand' + e].copy()
        for b, p in human_body.J.items(): Jv[b] = V(p)
    def spot(self, deg, z, off=0.0, zone_='torso'):
        """A point on him, looking from `deg` (0 in front, 90 his left) at height z, and the way out."""
        d = V((math.cos(math.radians(deg)), math.sin(math.radians(deg)), 0)); m = V((.02, 0, z)); return self.cast(zone_, [[(m + d * .4, -d)]], 0)[0][0] + d * off, d

def heads(make, face, neck=.072):
    """Runs `make` on a MakeHuman head in its old place, then lifts all of it onto the mannequin's neck."""
    first = len(parts); k = H.Man(**face); make(k)
    for o in parts[first:]:
        for v in o.data.vertices:
            v.co = up(v.co); q = math.hypot(v.co.x + .012, v.co.y); t = neck + max(0, v.co.z - 1.556) * .45
            if v.co.z < 1.60 and v.co.x < .052 and q > t and o.data.materials[0].name.startswith('Face'): v.co.x, v.co.y = (v.co.x + .012) * t / q - .012, v.co.y * t / q   # no shoulders of its own
def basic(k, what, suit='Suit', dec=.34):
    """His own surface. what: {material: keep(w, p)}"""
    for m, f in what.items(): k.cloth(m, f, [((0, 0, 1.560), (0, 0, 1), lambda w: True)], off=0, decimate=dec)
w_ = lambda w, *b: sum(w[BONES.index(x)] for x in b)
def belt(k, z, pouches, m='Webbing'):
    k.wrap('torso', 'hips', m, (.02, 0, z - .026), (.02, 0, z + .026), 0, 1, (1, 0, 0), 0, 360, off=.006, thick=.008, n=32, rows=1); p, d = k.spot(0, z, .016); box('hips', 'Steel', p, (.014, .052, .038), bevel=.004)
    for q, w, h, deep, mm in pouches:
        p, d = k.spot(q, z, .016 + deep / 2); t = M((d, V((-d.y, d.x, 0)), V((0, 0, 1)))).transposed(); box('hips', mm, p + V((0, 0, -.035)), (deep, w, h), turn=t, bevel=.008); box('hips', mm, p + d * .004 + V((0, 0, h * .5 - .05)), (deep + .008, w + .006, h * .34), turn=t, bevel=.006); box('hips', 'Steel', p + d * (deep / 2 + .006) + V((0, 0, h * .5 - .068)), (.005, .016, .012), turn=t, bevel=.001)
def plate(k, zone_, bone, m, at, out, w, h, off=.008, thick=.012, shape=lambda t: 1, **q): return k.panel(zone_, bone, m, at, out, (0, 0, 1), w, h, off=off, thick=thick, shape=shape, **q)
def leg_plates(k, s, thigh='Shell', knee='Plate', shin='Shell'):
    a, b, c = Jv['leg' + s], Jv['shin' + s], Jv['foot' + s]; o = side(s)
    if thigh: plate(k, 'leg' + s, 'leg' + s, thigh, a + (b - a) * .42, (.45, o, 0), .13, .20, .012, .012, lambda t: .70 + .30 * t, nx=6, ny=7); [k.wrap('leg' + s, 'leg' + s, 'Webbing', a, b, t, t + .055, (1, 0, 0), 0, 360, off=.006, thick=.005, n=20, rows=1) for t in (.28, .56)]
    if knee: plate(k, 'shin' + s, 'shin' + s, knee, b + V((0, 0, .002)), (1, o * .10, 0), .108, .14, .014, .013, lambda t: .66 + .62 * math.sin(t * math.pi) * .55, nx=7, ny=7, smooth=4); k.wrap('shin' + s, 'shin' + s, 'Webbing', b, c, .12, .17, (1, 0, 0), 0, 360, off=.006, thick=.005, n=18, rows=1)
    if shin: plate(k, 'shin' + s, 'shin' + s, shin, b + (c - b) * .52, (1, o * .08, 0), .10, .24, .010, .012, lambda t: .62 + .38 * math.sin(min(1, t * 1.25) * math.pi * .62), nx=6, ny=8, smooth=4); k.wrap('shin' + s, 'shin' + s, 'Webbing', b, c, .70, .75, (1, 0, 0), 0, 360, off=.006, thick=.005, n=18, rows=1)
def boots(k, s):
    """Cuffs, soles and a toe cap round the feet he has."""
    a, b = Jv['foot' + s], Jv['shin' + s]; k.wrap('shin' + s, 'shin' + s, 'Leather', a, b, .02, .40, (1, 0, 0), 0, 360, off=.010, thick=.008, n=18, rows=5, smooth=3); k.wrap('shin' + s, 'shin' + s, 'Rubber', a, b, .37, .43, (1, 0, 0), 0, 360, off=.014, thick=.008, n=18, rows=1)
    x, y = a.x, a.y; out = [(-.075, .030), (-.055, .046), (.03, .048), (.11, .056), (.17, .056), (.215, .042), (.235, .02)]; lean = side(s) * .10
    L = [V((x + p, y + q + p * lean, 0)) for p, q in out] + [V((x + p, y - q + p * lean, 0)) for p, q in reversed(out)]; loft('foot' + s, 'Rubber', [[p + V((0, 0, -.004)) for p in L], [p + V((0, 0, .022)) for p in L]], bevel=.005)
    for i in range(4): z = .06 + i * .03; p = V((x + .088 - i * .022, y + .006 * side(s), z)); box('foot' + s, 'Webbing', p, (.010, .05, .008), (0, -40, 0), bevel=.002)
def carrier(k, sheet_plate='PlateFront'):
    """A plate carrier: band, front and back bag, ceramic plate, straps, magazines."""
    k.wrap('torso', 'chest', 'Vest', (.02, 0, 1.125), (.02, 0, 1.29), 0, 1, (1, 0, 0), 0, 360, off=.008, thick=.014, n=34, rows=4, smooth=5)
    cut = lambda t: 1 - .32 * max(0, t - .60) / .40
    plate(k, 'torso', 'chest', 'Vest', (0, 0, 1.285), (1, 0, .05), .30, .32, .010, .022, cut, nx=10, ny=10, smooth=9); plate(k, 'torso', 'chest', sheet_plate, (0, 0, 1.335), (1, 0, .05), .255, .20, .034, .015, lambda t: 1 - .36 * max(0, t - .45) / .55, nx=10, ny=8, smooth=11, bevel=.005); plate(k, 'torso', 'chest', 'Vest', (0, 0, 1.285), (-1, 0, 0), .31, .32, .010, .022, cut, nx=10, ny=10, smooth=9)
    for y in (-.098, .098): f, _ = k.spot(0, 1.43); b, _ = k.spot(180, 1.42); hose('chest', 'Webbing', [(f.x - .005, y * .9, 1.42), (f.x - .05, y, 1.478), (.0, y * 1.02, 1.508), (b.x + .05, y, 1.485), (b.x + .008, y * .95, 1.41)], .017, n=8)
    for y in (-.092, -.031, .031, .092): p = k.cast('torso', [[(V((.5, y, 1.185)), V((-1, 0, 0)))]], 0)[0][0]; box('chest', 'Pouch', p + V((.045, 0, 0)), (.036, .054, .10), (0, 0, y * 120), bevel=.007); box('chest', 'Gunmetal', p + V((.045, 0, .062)), (.022, .040, .04), (0, 0, y * 120), bevel=.004)
def pack(k, z=1.31):
    b, _ = k.spot(180, z); x = b.x - .055
    box('chest', 'Shell', (x, 0, z), (.085, .22, .28), top=(.8, .86), bevel=.014); box('chest', 'Gunmetal', (x - .042, 0, z + .02), (.03, .13, .19), bevel=.009); [box('chest', 'Glow', (x - .0585, y, z + .035), (.004, .013, .12), bevel=.001) for y in (-.036, .036)]
    for y in (-.095, .095): tube('chest', 'Steel', (x - .012, y, z - .15), (x - .012, y, z + .10), .024, n=14, bevel=.004); tube('chest', 'Gunmetal', (x - .012, y, z - .18), (x - .012, y, z - .15), .015, .027, n=14)
    tube('chest', 'Gunmetal', (x - .03, -.08, z + .11), (x - .045, -.10, z + .34), .004, n=6); tube('chest', 'Glow', (x - .045, -.10, z + .34), (x - .0455, -.101, z + .347), .006, n=6)
def machine_arm(k, s, sheet='ArmA'):
    """His arm as it is, in painted shells, with bearings and a cable."""
    a, e, h = Jv['arm' + s], Jv['fore' + s], Jv['hand' + s]; o = (.1, side(s), .7); ua, uf = limb_uv(a, e, o), limb_uv(e, h, o); near = lambda c: (V(c) - e).dot((h - a).normalized()) < 0
    k.cloth(sheet, lambda w, p: w_(w, 'arm' + s) + w_(w, 'fore' + s) > .35, [(h + (e - h) * .06, h - e, zone('fore' + s))], off=.003, uv=lambda v, c: ((ua(v, c)[0], .5 + .5 * ua(v, c)[1]) if near(c) else (uf(v, c)[0], .5 * uf(v, c)[1])), decimate=.45); k.cloth('CyberHand', lambda w, p: w_(w, 'fore' + s) > .5 and (V(p) - e).dot((h - e).normalized()) > (h - e).length * .8, [(h + (e - h) * .07, e - h, lambda w: True)], off=.001, decimate=.5)
    ax = (h - e).cross(a - e); ax = (ax if ax.length > .005 else V((1, 0, 0))).normalized()
    for r, l, m in ((.046, .094, 'Gunmetal'), (.030, .110, 'Steel'), (.014, .116, 'Glow')): tube('fore' + s, m, e - ax * l / 2, e + ax * l / 2, r, n=20, bevel=.003 if m != 'Glow' else 0)
    k.wrap('fore' + s, 'fore' + s, 'Gunmetal', e, h, .90, .99, (0, 0, 1), 0, 360, off=.006, thick=.007, n=16, rows=1); hose('arm' + s, 'Rubber', [a + V((-.055, side(s) * .0, .0)), a + (e - a) * .35 + V((-.075, 0, 0)), a + (e - a) * .75 + V((-.07, 0, 0)), e + V((-.045, 0, .01))], .008)
def shoulder(k, s, m='Plate', big=1.0):
    a, e = Jv['arm' + s], Jv['fore' + s]; o = V((.10, side(s), .75)); k.panel('arm' + s, 'arm' + s, m, a + V((0, side(s) * .03, .005)), o, (0, -side(s) * .7, 1), .155 * big, .15 * big, off=.016, thick=.014, shape=lambda t: .84 + .22 * math.sin(t * 3), nx=8, ny=7, smooth=6); k.panel('arm' + s, 'arm' + s, m, a + (e - a) * .50, (.15, side(s), .55), a - e, .115 * big, .10, off=.010, thick=.011, shape=lambda t: .78 + .22 * t, nx=6, ny=5, smooth=4); k.wrap('arm' + s, 'arm' + s, 'Webbing', a, e, .46, .53, (0, side(s), 0), 0, 360, off=.005, thick=.005, n=16, rows=1)
def materials(look):
    H.materials(look); H.mat('Suit', [(.040, .043, .048), (.030, .030, .036), (.032, .033, .036)][look], .50, .15, grain=('weave', 520, .0006), wear=.35, bare=(.16, .165, .17), vary=.2, dirt=.55); H.mat('SuitHard', (.075, .078, .084), .42, .35, grain=('scratch', 260, .0003), wear=.8, bare=(.34, .34, .35))

def plated():
    face = dict(face=[('head/head-square', .7), ('chin/chin-width-incr', .6), ('chin/chin-prominent-incr', .4), ('nose/nose-hump-incr', .5), ('cheek/l-cheek-bones-incr', .5), ('cheek/r-cheek-bones-incr', .5), ('head/head-age-incr', .35)], muscle=1.0)
    def top(k0):
        sheets.face(TMP, 'face', H.landmarks(k0), (30, 25, 22), 'jaw'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (70, 92, 104), 0); sheets.arm(TMP, 'armA', 4); sheets.leg(TMP, 'legA', 4); sheets.vest(TMP, 'vest', 'VOSS', 'BLOOD O NEG / SECTOR 7'); sheets.plate(TMP, 'plate', '07', 'UNIT'); sheets.circuits(TMP, 'circuits', 3); materials(0); H.head(k0, 'Face'); H.helmet(k0)
    heads(top, face); k = Epic('Manny'); legs = lambda w, p: w_(w, 'legR', 'legL', 'shinR', 'shinL') > .5 and p[2] > .30
    basic(k, {'Suit': lambda w, p: w_(w, 'armR', 'foreR') < .5 and not (legs(w, p) and p[2] < .84) and p[2] < 1.62 and w_(w, 'foreL') < .6, 'Glove': lambda w, p: w_(w, 'foreL') > .5})
    hem = [(Jv['foot' + s] + (Jv['shin' + s] - Jv['foot' + s]) * .32, (0, 0, -1), zone('shin' + s, 'foot' + s)) for s in 'RL'] + [((0, 0, 1.05), (0, 0, 1), lambda w: True)]; k.cloth('Trousers', lambda w, p: w_(w, 'hips', 'legR', 'legL', 'shinR', 'shinL') > .05 and p[2] < 1.08, hem, off=lambda c: .012 + .008 * max(0, math.sin((.92 - c.z) * 8)) + (.006 if c.z < .30 else 0), smooth=8, fold=.006, decimate=.42)
    for s in 'RL': boots(k, s); leg_plates(k, s)
    machine_arm(k, 'R'); shoulder(k, 'R'); shoulder(k, 'L'); a, b = Jv['foreL'], Jv['handL']; k.panel('foreL', 'foreL', 'Plate', a + (b - a) * .5, (.2, 1, .6), a - b, .09, .17, off=.010, thick=.011, shape=lambda t: .75 + .25 * t, nx=6, ny=6); [k.wrap('foreL', 'foreL', 'Webbing', a, b, t, t + .06, (0, 1, 0), 0, 360, off=.006, thick=.005, n=14, rows=1) for t in (.28, .68)]
    carrier(k); pack(k); belt(k, 1.035, ((62, .07, .11, .042, 'Pouch'), (98, .085, .12, .046, 'Pouch'), (-66, .06, .13, .042, 'Pouch'), (-112, .09, .11, .05, 'Pouch'), (180, .15, .10, .05, 'Pouch')))
def runner():
    face = dict(gender='female', race='african', muscle=.9, face=[('head/head-oval', .5), ('cheek/l-cheek-bones-incr', .6), ('cheek/r-cheek-bones-incr', .6), ('chin/chin-prominent-incr', .2)])
    def top(k0):
        sheets.face(TMP, 'face', H.landmarks(k0), (24, 18, 18), 'her'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (250, 250, 250), 255); sheets.arm(TMP, 'armA', 11); sheets.leg(TMP, 'legA', 11); sheets.vest(TMP, 'vest', 'K.ADE', 'COURIER / NO RETURN'); sheets.plate(TMP, 'plate', '19', 'FAST'); sheets.circuits(TMP, 'circuits', 8); materials(1); H.head(k0, 'Face'); H.crest(k0)
    heads(top, face, .054); k = Epic('Quinn'); shin_ = lambda w: w_(w, 'shinR', 'shinL', 'footR', 'footL')
    basic(k, {'Suit': lambda w, p: w_(w, 'armR', 'foreR', 'armL', 'foreL') < .5 and shin_(w) < .5 and p[2] < 1.62})
    for s in 'RL':
        a, b = Jv['shin' + s], Jv['foot' + s]; u = limb_uv(a, b, (-1, 0, 0)); k.cloth('LegA', lambda w, p: w_(w, 'shin' + s, 'foot' + s) > .45, [], off=.002, uv=u, decimate=.45); ax = V((0, 1, 0))
        for r, l, m in ((.050, .112, 'Gunmetal'), (.034, .128, 'Steel'), (.015, .134, 'Glow')): tube('shin' + s, m, a - ax * l / 2, a + ax * l / 2, r, n=20, bevel=.003 if m != 'Glow' else 0)
        plate(k, 'shin' + s, 'shin' + s, 'Plate', a + V((0, 0, .0)), (1, 0, 0), .088, .13, .016, .012, lambda t: .6 + .7 * math.sin(t * math.pi) * .6, nx=6, ny=6); k.wrap('leg' + s, 'leg' + s, 'SuitHard', Jv['leg' + s], a, .80, .90, (1, 0, 0), 0, 360, off=.004, thick=.009, n=20, rows=1); tube('shin' + s, 'Steel', b + V((-.055, 0, .17)), b + V((-.052, 0, .02)), .008, n=8); tube('shin' + s, 'Gunmetal', b + V((-.055, 0, .24)), b + V((-.054, 0, .12)), .013, n=10)
        k.wrap('leg' + s, 'leg' + s, 'Glow', Jv['leg' + s], a, .775, .782, (1, 0, 0), 0, 360, off=.004, thick=.003, n=20, rows=1)
    a, e, h = Jv['armL'], Jv['foreL'], Jv['handL']; ua, uf = limb_uv(a, e, (0, 1, 0)), limb_uv(e, h, (0, 1, 0)); near = lambda c: (V(c) - e).dot((h - a).normalized()) < 0
    k.cloth('Inked', lambda w, p: w_(w, 'armL', 'foreL') > .35, [(h, h - e, zone('foreL'))], off=0, smooth=3, uv=lambda v, c: ((ua(v, c)[0], .5 + .5 * ua(v, c)[1]) if near(c) else (uf(v, c)[0], .5 * uf(v, c)[1])), decimate=.5); k.cloth('Glove', lambda w, p: w_(w, 'foreL') > .5 and (V(p) - e).dot((h - e).normalized()) > (h - e).length * .75, [(h + (e - h) * .05, e - h, lambda w: True)], off=.002, decimate=.5); k.wrap('foreL', 'foreL', 'Webbing', e, h, .82, .99, (0, 1, 0), 0, 360, off=.004, thick=.006, n=14, rows=2)
    k.wrap('armL', 'armL', 'SuitHard', a, e, .16, .26, (0, 1, 0), 0, 360, off=.005, thick=.008, n=16, rows=1)
    machine_arm(k, 'R'); shoulder(k, 'R', big=.92)
    plate(k, 'torso', 'chest', 'PlateFront', (0, 0, 1.36), (1, 0, .12), .19, .13, .014, .013, lambda t: 1 - .4 * max(0, t - .5) / .5, nx=8, ny=6, smooth=10)
    for y in (-.078, .078): f, _ = k.spot(0, 1.40); b, _ = k.spot(180, 1.36); hose('chest', 'Webbing', [(f.x - .002, y, 1.385), (f.x - .05, y * 1.05, 1.455), (.0, y * 1.15, 1.483), (b.x + .045, y, 1.46), (b.x + .002, y * .5, 1.36), (b.x + .0, y * .2, 1.27)], .011, n=8)
    b, _ = k.spot(180, 1.32); box('chest', 'Shell', (b.x - .03, 0, 1.33), (.06, .13, .19), top=(.8, .8), bevel=.011); box('chest', 'Glow', (b.x - .0615, 0, 1.34), (.004, .022, .11), bevel=.001); [box('chest', 'Gunmetal', (b.x - .054, y, 1.33), (.022, .028, .135), bevel=.004) for y in (-.05, .05)]
    for i in range(7): z = 1.03 + i * .030; p, d = k.spot(180, z, .004); box('chest' if z > 1.13 else 'hips', 'Steel' if i % 2 else 'Gunmetal', p, (.018, .036, .021), bevel=.004)
    belt(k, 1.0, ((75, .065, .085, .032, 'Pouch'), (-80, .075, .095, .036, 'Pouch'), (-130, .065, .075, .032, 'Pouch')))
    p = k.cast('legR', [[(Jv['legR'] + V((0, -.4, -.13)), V((0, 1, 0)))]], 0)[0][0]; box('legR', 'Shell', p + V((.01, -.02, 0)), (.08, .034, .15), bevel=.007); box('legR', 'Gunmetal', p + V((0, -.022, .085)), (.038, .026, .055), (0, 18, 0), bevel=.005); k.wrap('legR', 'legR', 'Webbing', Jv['legR'], Jv['shinR'], .32, .37, (1, 0, 0), 0, 360, off=.005, thick=.005, n=20, rows=1)
SKIRT = dict(n=26, rows=12)
def coated():
    face = dict(race='asian', muscle=.7, face=[('head/head-diamond', .5), ('cheek/l-cheek-bones-incr', .7), ('cheek/r-cheek-bones-incr', .7), ('head/head-age-incr', .3)])
    def top(k0):
        sheets.face(TMP, 'face', H.landmarks(k0), (18, 16, 16), 'half'); sheets.eye(TMP, 'eyeL', (250, 250, 250), 255); sheets.eye(TMP, 'eyeR', (58, 40, 26), 0); sheets.arm(TMP, 'armA', 21); sheets.leg(TMP, 'legA', 21); sheets.vest(TMP, 'vest', 'NINE', 'LONG RANGE / DO NOT WAKE'); sheets.plate(TMP, 'plate', '33', 'QUIET'); sheets.circuits(TMP, 'circuits', 13); materials(2); H.head(k0, 'Face'); H.hood(k0)
    heads(top, face); k = Epic('Manny'); hand_ = lambda w, p, s: w_(w, 'fore' + s) > .5
    basic(k, {'Suit': lambda w, p: w_(w, 'hips', 'legR', 'legL', 'shinR', 'shinL', 'footR', 'footL') > .5 and p[2] < 1.05 or (p[2] > 1.44 and p[2] < 1.62 and math.hypot(p[0], p[1]) < .13)}); [boots(k, s) for s in 'RL']; [leg_plates(k, s, None, 'Shell', 'Shell') for s in 'RL']
    for s, t in (('L', .80), ('R', .46)):
        e, h = Jv['fore' + s], Jv['hand' + s]; k.cloth('CyberHand' if s == 'L' else 'ArmA', lambda w, p: w_(w, 'fore' + s) > .5 and (V(p) - e).dot((h - e).normalized()) > (h - e).length * (t - .2), [(e + (h - e) * (t - .1), e - h, lambda w: True)] + ([(h, h - e, lambda w: True)] if s == 'R' else []), off=.001, decimate=.5, uv=limb_uv(e, h, (.1, side(s), .7))); s == 'R' and k.cloth('CyberHand', lambda w, p: w_(w, 'foreR') > .5 and (V(p) - e).dot((h - e).normalized()) > (h - e).length * .8, [(h + (e - h) * .05, e - h, lambda w: True)], off=.001, decimate=.5)
        k.wrap('fore' + s, 'fore' + s, 'Lining', e, h, t, t + .09, (0, side(s), 0), 0, 360, off=.016, thick=.008, n=18, rows=1)
    ends = [(Jv['fore' + s] + (Jv['hand' + s] - Jv['fore' + s]) * t, Jv['hand' + s] - Jv['fore' + s], zone('fore' + s)) for s, t in (('L', .82), ('R', .48))]
    k.cloth('Coat', lambda w, p: w_(w, 'hips', 'chest', 'armR', 'foreR', 'armL', 'foreL') > .5 and .98 < p[2] < 1.60 and not (p[2] > 1.53 and math.hypot(p[0], p[1]) < .09), ends + [((0, 0, 1.00), (0, 0, -1), zone('hips', 'chest')), ((0, 0, 1.515), (0, 0, 1), zone('head', 'chest'))], off=.016, smooth=9, fold=.004, decimate=.5)
    k.wrap('torso', 'hips', 'Webbing', (.02, 0, 1.005), (.02, 0, 1.05), 0, 1, (1, 0, 0), 0, 360, off=.024, thick=.008, n=32, rows=1, smooth=5); p, _ = k.spot(0, 1.028, .036); box('hips', 'Steel', p, (.014, .055, .044), bevel=.004)
    plate(k, 'torso', 'chest', 'Vest', (0, 0, 1.30), (1, 0, .05), .23, .26, .022, .014, lambda t: 1 - .3 * max(0, t - .6) / .4, nx=8, ny=8, smooth=9); plate(k, 'torso', 'chest', 'PlateFront', (0, 0, 1.35), (1, 0, .05), .17, .14, .038, .012, lambda t: 1 - .3 * max(0, t - .5) / .5, nx=8, ny=6, smooth=10)
    q = lambda deg, z, off: k.spot(deg, z, off)[0]; hose('chest', 'Leather', [q(-135, 1.16, .03), q(-75, 1.15, .03), q(-28, 1.20, .052), q(18, 1.33, .055), (.05, .125, 1.49), (-.06, .12, 1.50), q(160, 1.40, .03)], .014, n=8)
    for i in range(7): t = i / 6; p = q(-28 + 46 * t, 1.20 + .13 * t, .070); tube('chest', 'Steel', p + V((.0, .012, -.018)), p + V((.0, -.012, .020)), .007, n=8)
    b, _ = k.spot(180, 1.22, .05); tube('chest', 'Pouch', (b.x, -.17, 1.20), (b.x, .17, 1.20), .050, n=16, bevel=.012); [tube('chest', 'Webbing', (b.x, y - .013, 1.20), (b.x, y + .013, 1.20), .052, n=16) for y in (-.10, .10)]; b, _ = k.spot(180, 1.35, .045); box('chest', 'Shell', (b.x, 0, 1.345), (.055, .17, .15), top=(.8, .8), bevel=.011); [box('chest', 'Glow', (b.x - .0285, y, 1.345), (.004, .011, .08), bevel=.001) for y in (-.034, 0, .034)]
    shoulder(k, 'L', big=.95); rows = []
    for i in range(6):                                          # the collar
        t = i / 5; z = 1.475 + .135 * t; rows.append([V((-.008 + math.cos(a) * (.098 + .028 * t), math.sin(a) * (.104 + .020 * t), z + .02 * max(0, -math.cos(a)) * t - .035 * max(0, math.cos(a)) * (1 - t))) for a in [math.radians(42 + 276 * j / 20) for j in range(21)]])
    loft('chest', 'Coat', rows, closed=False, solid=.008, bevel=0); skirt(k)
def skirt(k):
    """Hangs from the belt, open in front. In the game it is its own piece and moves as cloth; its rows run from the belt down."""
    R = []; n, m = SKIRT['n'], SKIRT['rows']
    for i in range(m + 1):
        t = i / m; z = 1.022 - t * .66; row = []
        for j in range(n + 1):
            a = math.radians(36 + 288 * j / n); p, d = k.spot(math.degrees(a), 1.022, .034); f = 1 + .04 * math.sin(j * 1.35) * t; row.append(V(((p.x - .02) * f + .02 + d.x * (.060 * t + .035 * t * (d.x < 0)), p.y * f + d.y * .075 * t, z)))
        R.append(row)
    vs = [p for r in R for p in r]; w = n + 1; o = made(mesh_plain(vs, [(i * w + j, i * w + j + 1, (i + 1) * w + j + 1, (i + 1) * w + j) for i in range(m) for j in range(n)]), 'Coat', None, name='skirt', uv=lambda v, c: (.5 + math.atan2(v[1], v[0]) / math.tau, 1 - (1.022 - v[2]) / .66))
    g = {b: o.vertex_groups.new(name=b) for b in ('hips', 'legR', 'legL')}
    for v in o.data.vertices: t = min(1, max(0, (.98 - v.co.z) / .5)); s = min(1, max(0, .5 + v.co.y / .2)); q = .6 * t ** .8; g['hips'].add([v.index], 1 - q, 'REPLACE'); g['legL'].add([v.index], q * s, 'REPLACE'); g['legR'].add([v.index], q * (1 - s), 'REPLACE')
def mesh_plain(vs, fs): me = bpy.data.meshes.new('m'); me.from_pydata([tuple(v) for v in vs], [], fs); return me   # keeps the order of its corners
NAMES, MAKERS = ['Plated', 'Runner', 'Coat'], [plated, runner, coated]

def rig(o, at, name='Armature'):
    """The mannequin's bones in the mannequin's places. Turned so that Unreal's axes fit: the game only asks where they are and how they move."""
    a = bpy.data.armatures.new(name); r = bpy.data.objects.new(name, a); bpy.context.collection.objects.link(r); bpy.context.view_layer.objects.active = r; bpy.ops.object.mode_set(mode='EDIT'); up_ = {}
    for b in KEEP:
        s = b[-2:] if b[-2:] in ('_l', '_r') else ''; n = b[:-2] if s else b; f = n.split('_'); up_[b] = dict(pelvis=None, spine_01='pelvis', neck_01='spine_05', head='neck_02', clavicle='spine_05', upperarm='clavicle', lowerarm='upperarm', hand='lowerarm', thigh='pelvis', calf='thigh', foot='calf', ball='foot').get(n, '?')
        if up_[b] == '?': up_[b] = (f[0] + '_0%d' % (int(f[1]) - 1)) if int(f[1]) > 1 else 'hand'
        if up_[b] and up_[b] + s in KEEP: up_[b] += s
        e = a.edit_bones.new(b); e.head = V(at[b]); e.tail = V(at[b]) + V((0, .05, 0)); e.roll = 0
    for b, p in up_.items():
        if p: a.edit_bones[b].parent = a.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT')
    for q in o: q.parent = r; k = q.modifiers.new('rig', 'ARMATURE'); k.object = r
    return r
def skirt_off(o):
    """Takes the skirt off the joined man and returns it as its own piece."""
    import bmesh
    last = len(o.data.vertices) - (SKIRT['n'] + 1) * (SKIRT['rows'] + 1); s = o.copy(); s.data = o.data.copy(); bpy.context.collection.objects.link(s); s.name = s.data.name = 'SK_CoatSkirt'
    for x, gone in ((o, lambda v: v.index >= last), (s, lambda v: v.index < last)):
        b = bmesh.new(); b.from_mesh(x.data); b.verts.ensure_lookup_table(); bmesh.ops.delete(b, geom=[v for v in b.verts if gone(v)], context='VERTS'); b.to_mesh(x.data); b.free()
    return s
def to_epic(o):
    """Our bone names become his."""
    for b, e in ON.items():
        if b == e or b not in o.vertex_groups: continue
        g = o.vertex_groups[b]; t = o.vertex_groups.get(e) or o.vertex_groups.new(name=e)
        for v in o.data.vertices:
            for x in v.groups:
                if x.group == g.index: t.add([v.index], x.weight, 'ADD'); break
        o.vertex_groups.remove(g)
def export(r, what, name):
    bpy.ops.object.select_all(action='DESELECT'); r.select_set(True); [o.select_set(True) for o in what]; bpy.context.view_layer.objects.active = r; bpy.ops.export_scene.fbx(filepath=f'{OUT}/SK_{name}.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=True, axis_forward='-Y', axis_up='Z', apply_scale_options='FBX_SCALE_ALL', path_mode='STRIP')
def aiming(k):
    """Where the bones are when Epic's rifleman aims: a turn and a place for each, in the frame of our soldiers."""
    R = M(((0, -1, 0, 0), (1, 0, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1))); had = set(bpy.data.objects); out = {}
    bpy.ops.import_scene.fbx(filepath=f'{EPIC}/Manny.fbx'); a = next(o for o in bpy.data.objects if o not in had and o.type == 'ARMATURE'); mid = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'{EPIC}/RifleIdle.fbx'); c = next(o for o in bpy.data.objects if o not in mid and o.type == 'ARMATURE'); bpy.context.scene.frame_set(int(c.animation_data.action.frame_range[0]))
    for b in KEEP: now = R @ c.matrix_world @ c.pose.bones[b].matrix; out[b] = ((now.to_quaternion() @ (R @ a.matrix_world @ a.data.bones[b].matrix_local).to_quaternion().inverted()).normalized(), now.to_translation())
    [bpy.data.objects.remove(o) for o in list(bpy.data.objects) if o not in had]; return out
def first_person(s):
    """What the player sees of himself: the same arms, in the pose of a man who aims, each around the middle of its palm."""
    def top(k0): sheets.face(TMP, 'face', H.landmarks(k0), (30, 25, 22), 'jaw'); [sheets.eye(TMP, e, (250, 250, 250), 255) for e in ('eyeL', 'eyeR')]; sheets.arm(TMP, 'armA', 4); sheets.leg(TMP, 'legA', 4); sheets.vest(TMP, 'vest', 'A', 'B'); sheets.plate(TMP, 'plate', '07', 'UNIT'); sheets.circuits(TMP, 'circuits', 3); materials(0)
    heads(top, dict(muscle=1.0)); k = Epic('Manny'); a, b = Jv['fore' + s], Jv['hand' + s]
    if s == 'R': machine_arm(k, s)
    else:
        cut = lambda w, p: w_(w, 'foreL') > .5 and (V(p) - a).dot((b - a).normalized()) > (b - a).length * .74; basic(k, {'Glove': cut, 'Suit': lambda w, p: w_(w, 'foreL', 'armL') > .5 and not cut(w, p)}, dec=.7)
        k.panel('foreL', 'foreL', 'Plate', a + (b - a) * .5, (.2, 1, .6), a - b, .09, .17, off=.010, thick=.011, shape=lambda t: .75 + .25 * t, nx=6, ny=6); [k.wrap('foreL', 'foreL', 'Webbing', a, b, t, t + .07, (0, 1, 0), 0, 360, off=.006, thick=.005, n=18, rows=1) for t in (.24, .72)]; k.wrap('foreL', 'foreL', 'Rubber', a, b, .88, .97, (0, 1, 0), 0, 360, off=.007, thick=.006, n=18, rows=1)
    for o in parts: to_epic(o)
    n = 'Hand' + s; o = H.finish('SM_' + n, bones=KEEP); '--bones' in ARGS or H.bake(o, n); H.plain(o, n, 0); at = aiming(k); e = '_' + s.lower(); home = lambda q: V(k.at[q]); long = home('middle_01' + e) - home('hand' + e); curl = home('middle_03' + e) - home('middle_01' + e); out = long.cross(home('index_01' + e) - home('pinky_01' + e)).normalized(); out = out if out.dot(curl) > 0 else -out
    elbow = at['lowerarm' + e][1]; along = (elbow - at['hand' + e][1]).normalized(); bone = home('upperarm' + e) - home('lowerarm' + e); at['upperarm' + e] = (bone.normalized().rotation_difference(along), elbow + along * bone.length)   # straight on past the elbow and out of the picture, or its sleeve hangs before your eyes
    palm = at['hand' + e][1] + at['hand' + e][0] @ (long * .85 + out * .032); names = {g.index: g.name for g in o.vertex_groups}; import bmesh; gone = []; was = [v.co.copy() for v in o.data.vertices]
    for v in o.data.vertices:
        w = [(names[g.group], g.weight) for g in v.groups if g.weight > 0]; t = sum(x for _, x in w); up_ = sum(x for q, x in w if q.startswith(('clavicle', 'spine'))); up_ > .5 * t and gone.append(v.index); v.co = sum(((at[q][1] + at[q][0] @ (v.co - home(q))) * (x / t) for q, x in w), V()) - palm
    if '--bones' in ARGS:                                       # on its bones, unposed: the game moves it (BLHands.cpp). Uses the pictures that are there
        for v in o.data.vertices: v.co = was[v.index]
    b_ = bmesh.new(); b_.from_mesh(o.data); b_.verts.ensure_lookup_table(); bmesh.ops.delete(b_, geom=[b_.verts[i] for i in gone], context='VERTS'); b_.to_mesh(o.data); b_.free()
    if '--bones' in ARGS:
        'draw' in o.data.uv_layers and o.data.uv_layers.remove(o.data.uv_layers['draw']); r = rig([o], k.at); export(r, [o], n); print(n, len(o.data.vertices), 'on bones', [tuple(round(x * 100, 1) for x in k.at[b]) for b in ('upperarm' + e, 'lowerarm' + e, 'hand' + e)]); return
    import make_guns as G, json; lo, hi = G.export(o, n); path = f'{G.OUT}/gun_fits.json'; fits = json.load(open(path)) if os.path.exists(path) else {}; fits[n] = dict(Low=lo, High=hi); json.dump(fits, open(path, 'w'), indent=1); print(n, lo, hi)
    H.picture(f'{OUT}/{n}_0.png', (-1, -.5 if s == 'R' else .5, .7), (-.1, 0, 0), .6, (700, 700), 20); H.picture(f'{OUT}/{n}_1.png', (.3, -1 if s == 'R' else 1, .3), (-.1, 0, 0), .6, (700, 700), 20)
if __name__ == '__main__':
    only = [int(a) for a in ARGS[1:] if a in '012'] or [0, 1, 2]; H.SIZE = next((int(a) for a in ARGS[1:] if a.isdigit() and int(a) > 100), 2048); look = '--look-only' in ARGS; old = {b: p.copy() for b, p in human_body.J.items()}; seen = {}
    if '--hands' in ARGS:
        for s in [a for a in ARGS if a in ('R', 'L')] or 'RL':
            for b, p in old.items(): human_body.J[b] = p.copy(); Jv[b] = V(p)
            bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); parts.clear(); first_person(s)
        only = []
    for i in only:
        for b, p in old.items(): human_body.J[b] = p.copy(); Jv[b] = V(p)
        bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); parts.clear(); make = Epic.__init__
        def keep(self, name, make=make): make(self, name); seen['k'] = self
        Epic.__init__ = keep; MAKERS[i](); Epic.__init__ = make; n = NAMES[i]; k = seen['k']
        if '--parts' in ARGS: H.loose(n, ((.9, .22, .05), (.75, .6, .05), (.05, .5, .6))[i]); continue
        for o in parts: to_epic(o)
        o = H.finish('SK_' + n, bones=KEEP)
        if not look: H.bake(o, n); H.plain(o, n, i)
        whole = [o]; cloth = o.vertex_groups.get('skirt')
        if n == 'Coat' and not look:                            # the skirt goes its own way: the last piece that was made
            s = skirt_off(o); whole.append(s); bpy.ops.object.select_all(action='DESELECT'); s.select_set(True); bpy.context.view_layer.objects.active = s; bpy.ops.export_scene.fbx(filepath=f'{OUT}/SM_CoatSkirt.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_tspace=True, axis_forward='-Y', axis_up='Z', apply_scale_options='FBX_SCALE_ALL', path_mode='STRIP'); print('skirt', len(s.data.vertices), 'corners', len(s.data.polygons), 'triangles')
        r = rig(whole, k.at)
        if not look:
            for q in whole: 'draw' in q.data.uv_layers and q.data.uv_layers.remove(q.data.uv_layers['draw'])
            export(r, whole[:1], n); len(whole) > 1 and export(r, whole[1:], 'CoatSkirt'); bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/{n}.blend', compress=True)
        else: print({b: [round(float(x) * 100, 2) for x in k.at[e]] for b, e in ON.items()})
        for j, (d, at, sc, res) in enumerate((((1, -.35, .12), (.03, 0, .92), 2.0, (620, 1000)), ((-1, -.55, .2), (.03, 0, .92), 2.0, (620, 1000)), ((1, .35, .05), (.0, 0, 1.66), .52, (800, 1000)), ((.75, -1, .25), (.05, -.1, 1.25), .95, (800, 1000)))): H.picture(f'{OUT}/{n}_{j}.png', d, at, sc, res, 14 if look else 32)
