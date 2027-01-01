"""A man from MakeHuman's open data (base mesh, targets, rig and weights are CC0), brought into the pose that the game's soldier has at rest.
numpy only. Metres, faces +X, Z up, +Y is his left."""
import json, os, math
import numpy as np
DATA = os.environ.get('MAKEHUMAN', '/home/claude/third/makehuman/makehuman/data')
J = dict(hips=(0, 0, .84), chest=(0, 0, 1.0), head=(.01, 0, 1.30), armR=(0, -.225, 1.20), foreR=(.06, -.30, .985), handR=(.25, -.13, 1.03), armL=(.02, .225, 1.20), foreL=(.20, .27, 1.0), handL=(.43, .01, 1.04),
         legR=(0, -.10, .82), shinR=(.025, -.115, .46), footR=(-.02, -.12, .09), legL=(0, .10, .82), shinL=(.025, .115, .46), footL=(-.02, .12, .09), gun=(.25, -.10, 1.08))
J = {k: np.array(v, float) for k, v in J.items()}
BONES = 'hips chest head armR foreR armL foreL legR shinR footR legL shinL footL gun'.split()

def load():
    v, faces, groups, g = [], [], [], None
    for line in open(DATA + '/3dobjs/base.obj'):
        if line.startswith('v '): v.append([float(a) for a in line.split()[1:4]])
        elif line.startswith('g '): g = line.split()[1]
        elif line.startswith('f '): faces.append([int(a.split('/')[0]) - 1 for a in line.split()[1:]]); groups.append(g)
    return np.array(v), faces, groups
def target(v, name, k):
    for line in open(DATA + '/targets/' + name + '.target'):
        if line.startswith('#') or not line.strip(): continue
        i, x, y, z = line.split(); v[int(i)] += k * np.array([float(x), float(y), float(z)])

def rot(a, b):
    """The shortest turn that takes a to b."""
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b); c = np.cross(a, b); d = a @ b
    K = np.array([[0, -c[2], c[1]], [c[2], 0, -c[0]], [-c[1], c[0], 0]]); return np.eye(3) + K + K @ K / (1 + d)
def about(axis, deg):
    a = axis / np.linalg.norm(axis); t = math.radians(deg); K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]]); return np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * K @ K
def frame(x, y):
    """Columns: x, y made square to it, and the third."""
    x = x / np.linalg.norm(x); y = y - x * (x @ y); y /= np.linalg.norm(y); return np.stack([x, y, np.cross(x, y)], 1)

def man(face=(), gender='male', race='caucasian', muscle=1.0, old=0.0):
    """Returns vertices at rest, faces, groups, weights (n x 14), and the rest place of MakeHuman's joints after posing."""
    v, faces, groups = load()
    target(v, f'macrodetails/{race}-{gender}-young', 1 - old)
    if old: target(v, f'macrodetails/{race}-{gender}-old', old)
    target(v, f'macrodetails/universal-{gender}-young-maxmuscle-averageweight', muscle); target(v, f'macrodetails/universal-{gender}-young-averagemuscle-averageweight', 1 - muscle)
    for n, k in face: target(v, n, k)
    v = v[:, [2, 0, 1]] * .1                                   # decimetres, Y up, faces +Z  ->  metres, Z up, faces +X
    rig = json.load(open(DATA + '/rigs/default.mhskel')); W = json.load(open(DATA + '/rigs/default_weights.mhw'))['weights']
    at = lambda b, e='head': v[rig['joints'][rig['bones'][b][e]]].mean(0)
    v = v.copy(); S = {}                                       # MakeHuman bone -> 4x4
    def rigid(R, a, b, s=1.0):
        m = np.eye(4); m[:3, :3] = R * s; m[:3, 3] = b - R @ a * s; return m
    size = 1.60 / (v[:13380, 2].max() - v[:13380, 2].min())    # our soldiers are drawn 1.6 m tall, and the world fits them
    def along(a, b, ja, jb, extra=np.eye(3)):
        """a to b becomes ja to jb: turned, one size, and stretched along itself."""
        d = b - a; L = np.linalg.norm(d); u = d / L; want = jb - ja; k = np.linalg.norm(want) / L
        st = size * np.eye(3) + (k - size) * np.outer(u, u); m = np.eye(4); R = extra @ rot(d, want); m[:3, :3] = R @ st; m[:3, 3] = ja - m[:3, :3] @ a; return m
    neck = at('neck01'); hip = (at('upperleg01.L') + at('upperleg01.R')) / 2; waist = at('spine03')
    S['hips'] = rigid(np.eye(3), hip, (J['legR'] + J['legL']) / 2 + np.array([0, 0, .01]), size)
    lift = J['head'] + np.array([-.02, 0, -.015])
    m = along(hip, neck, (J['legR'] + J['legL']) / 2 + np.array([0, 0, .01]), lift); S['chest'] = m
    S['head'] = rigid(np.eye(3), at('head'), J['head'] + np.array([-.005, 0, .065]), size * 1.06); S['neck'] = rigid(np.eye(3), neck, lift, size * 1.04)
    ang = math.radians
    for s, k in (('R', -1), ('L', 1)):
        a, e, w = at('upperarm01.' + s), at('lowerarm01.' + s), at('wrist.' + s)
        S['clav' + s] = along(at('clavicle.' + s), a, (m @ np.append(at('clavicle.' + s), 1))[:3], J['arm' + s] + np.array([0, -k * .035, .0]))
        S['arm' + s] = along(a, e, J['arm' + s] + np.array([0, -k * .035, .0]), J['fore' + s])
        S['leg' + s] = along(at('upperleg01.' + s), at('lowerleg01.' + s), J['leg' + s], J['shin' + s]); S['shin' + s] = along(at('lowerleg01.' + s), at('foot.' + s), J['shin' + s], J['foot' + s] + np.array([0, 0, .005]))
        foot = at('foot.' + s); S['foot' + s] = rigid(np.eye(3), foot, J['foot' + s] + np.array([0, 0, .005]), size)
        # the hand: first where its fingers and palm point in MakeHuman, then how the gun wants them
        f = at('finger3-1.' + s) - w; back = np.cross(at('finger2-1.' + s) - at('finger5-1.' + s), f) * k   # out of the back of the hand
        old_ = frame(f, back)
        if s == 'R': new = frame(np.array([.86, .22, -.18]), np.array([.12, -1, .12]))     # round the grip: back of the hand to the right
        else: new = frame(np.array([.42, -.86, .30]), np.array([.35, -.12, -1]))           # under the barrel: palm up
        R = new @ old_.T; S['hand' + s] = rigid(R, w, J['hand' + s], size * 1.04)
        S['fore' + s] = along(e, w, J['fore' + s], J['hand' + s])
        for n in range(1, 6):
            M_ = S['hand' + s]
            for p in range(1, 4):
                b = f'finger{n}-{p}.{s}'; root, tip = at(b), at(b, 'tail'); d = tip - root
                if n == 1: axis = np.cross(d, f); deg = (8, 22, 30)[p - 1]; axis = np.cross(back, d) * .7 + axis * k * 0
                else: axis = np.cross(back, d); deg = -(62, 78, 45)[p - 1] if not (s == 'R' and n == 2) else -(18, 34, 20)[p - 1]   # the first finger lies on the trigger
                if n == 1: deg = -deg
                r = np.eye(4); r[:3, :3] = about(axis, -deg); r[:3, 3] = root - r[:3, :3] @ root; M_ = M_ @ r; S[b] = M_
    def owner(b):
        """(transform, bone of the game)"""
        s = b[-1] if b[-2:-1] == '.' else ''; n = b.split('.')[0]
        if n.startswith('finger'): return S[b], 'fore' + s
        if n.startswith(('wrist', 'metacarpal')): return S['hand' + s], 'fore' + s
        if n.startswith('lowerarm'): return S['fore' + s], 'fore' + s
        if n.startswith('upperarm'): return S['arm' + s], 'arm' + s
        if n.startswith(('clavicle', 'shoulder')): return S['clav' + s], 'chest'
        if n.startswith('upperleg'): return S['leg' + s], 'leg' + s
        if n.startswith('lowerleg'): return S['shin' + s], 'shin' + s
        if n.startswith(('foot', 'toe')): return S['foot' + s], 'foot' + s
        if n in ('root', 'pelvis', 'spine05', 'spine04'): return S['hips'], 'hips'
        if n.startswith(('spine', 'breast')): return S['chest'], 'chest'
        if n.startswith('neck01'): return S['neck'], 'chest'
        return S['neck'] if n.startswith('neck') else S['head'], 'head'
    n = len(v); out = np.zeros((n, 3)); w = np.zeros((n, 14)); tot = np.zeros(n); h = np.c_[v, np.ones(n)]; raw = {}
    for b, l in W.items():
        m, g = owner(b); i = np.array([a for a, _ in l], int); k = np.array([x for _, x in l], float)
        if not len(i): continue
        out[i] += k[:, None] * (h[i] @ m.T)[:, :3]; w[i, BONES.index(g)] += k; tot[i] += k; raw[b] = (i, k)
    tot[tot == 0] = 1; out /= tot[:, None]; w /= tot[:, None]
    return out, faces, groups, w, raw
