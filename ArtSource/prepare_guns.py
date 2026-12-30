"""Turns the Quaternius models into one clean GLB per gun (real size, barrel along +X, grip at a fixed spot) and measures
where attachments go. python3 prepare_guns.py <folder with the pack's .glb files>"""
import json, struct, sys, os
import numpy as np
# our name: (file, length cm, where the hand holds it as a fraction of length and height, optic at, foregrip at, magazine at or None)
GUNS = {
    'AR':      ('AR_4',     80, .345, .42, .46, .86, .665),
    'Shotgun': ('Pistol_3', 50, .345, .33, .72, .78, None),
    'SMG':     ('SMG_2',    68, .420, .32, .52, .87, .70),
    'Sniper':  ('Sniper_2', 120, .345, .30, .42, .62, None),
    'DMR':     ('Sniper_1', 104, .270, .45, .42, .62, .42),
    'Compact': ('SMG_1',    52, .490, .45, .68, .70, .86),
    'Pistol':  ('Pistol_1', 34, .160, .28, .55, .72, None),
}
HAND = np.array([-12.0, -7.0])  # where the right glove is, X and Z in cm
def read(path):
    d = open(path, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + n]); b = d[28 + n:]
    def acc(i):
        a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = {5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: 'u1'}[a['componentType']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        o = v.get('byteOffset', 0) + a.get('byteOffset', 0); s = v.get('byteStride')
        if s and s != np.dtype(t).itemsize * k: return np.array([np.frombuffer(b, t, k, o + r * s) for r in range(a['count'])])
        return np.frombuffer(b, t, a['count'] * k, o).reshape(-1, k)
    def mat(n):
        x, y, z, w = n.get('rotation', [0, 0, 0, 1]); m = np.eye(4)
        m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(n.get('scale', [1, 1, 1])); m[:3, 3] = n.get('translation', [0, 0, 0])
        return np.array(n['matrix']).reshape(4, 4).T if 'matrix' in n else m
    out = {}
    def walk(i, m):
        n = j['nodes'][i]; m = m @ mat(n)
        if 'mesh' in n:
            for p in j['meshes'][n['mesh']]['primitives']:
                P = acc(p['attributes']['POSITION']) @ m[:3, :3].T + m[:3, 3]; R = np.linalg.inv(m[:3, :3]).T; N = acc(p['attributes']['NORMAL']) @ R.T; N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
                out.setdefault(j['materials'][p['material']]['name'], []).append((P, N, acc(p['indices']).ravel().astype('u4')))
        for c in n.get('children', []): walk(c, m)
    for i in j['scenes'][j.get('scene', 0)]['nodes']: walk(i, np.eye(4))
    r = {}
    for k, parts in out.items():
        o = 0; I = []
        for P, N, ix in parts: I.append(ix + o); o += len(P)
        r[k] = [np.concatenate([p[0] for p in parts]), np.concatenate([p[1] for p in parts]), np.concatenate(I)]
    return r
COLOR = {'Main': [.9, .35, .08, 1], 'Black': [.03, .03, .035, 1], 'Grey': [.12, .13, .14, 1], 'White': [.42, .42, .40, 1], 'Glass': [.3, .7, .9, 1]}
def write(path, name, prims):
    buf = b''; views = []; accs = []; pr = []; mats = []
    def put(a, ct, ty, target, mm=False):
        nonlocal buf
        views.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes, target=target)); accs.append(dict(bufferView=len(views) - 1, componentType=ct, count=len(a), type=ty, **(dict(min=a.min(0).tolist(), max=a.max(0).tolist()) if mm else {}))); buf += a.tobytes(); buf += b'\0' * (-len(buf) % 4); return len(accs) - 1
    for k, (P, N, I) in prims.items():
        P = P.astype('<f4'); uv = (P[:, :2] * 4).astype('<f4')
        pr.append(dict(attributes=dict(POSITION=put(P, 5126, 'VEC3', 34962, True), NORMAL=put(N.astype('<f4'), 5126, 'VEC3', 34962), TEXCOORD_0=put(uv, 5126, 'VEC2', 34962)), indices=put(I.astype('<u4'), 5125, 'SCALAR', 34963), material=len(mats))); mats.append(dict(name=k, pbrMetallicRoughness=dict(baseColorFactor=COLOR[k], metallicFactor=.3, roughnessFactor=.5)))
    j = json.dumps(dict(asset=dict(version='2.0', generator='Frames prepare_guns.py', copyright='CC0, Quaternius'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0, name=name)], meshes=[dict(name=name, primitives=pr)], materials=mats, accessors=accs, bufferViews=views, buffers=[dict(byteLength=len(buf))])).encode(); j += b' ' * (-len(j) % 4)
    open(path, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(buf)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(buf), 0x004E4942) + buf)
def main(src):
    here = os.path.dirname(os.path.abspath(__file__)); rows = []
    for name, (f, length, hx, hz, ox, gx, mx) in GUNS.items():
        g = read(os.path.join(src, f + '.glb')); A = np.concatenate([p[0] for p in g.values()]); lo, hi = A.min(0), A.max(0); s = length / (hi[0] - lo[0])
        off = np.array([HAND[0] - (lo[0] + hx * (hi[0] - lo[0])) * s, HAND[1] - (lo[1] + hz * (hi[1] - lo[1])) * s, -(lo[2] + hi[2]) / 2 * s])
        for p in g.values(): p[0] = (p[0] * s + off) / 100
        # every triangle sampled, so long flat faces count too
        T = np.concatenate([p[0][p[2]].reshape(-1, 3, 3) for p in g.values()]) * 100; w = np.random.default_rng(1).dirichlet([1, 1, 1], 40); Q = np.concatenate([np.einsum('kc,tcd->tkd', w, T).reshape(-1, 3), T.reshape(-1, 3)])
        x0, x1 = Q[:, 0].min(), Q[:, 0].max(); at = lambda q: x0 + q * length
        def band(q, r=2.2): x = at(q); return Q[abs(Q[:, 0] - x) < r]
        front = Q[Q[:, 0] > x1 - 0.5]
        rows.append((name, x0, Q[:, 1].min(), length, x1, (front[:, 1].min() + front[:, 1].max()) / 2, at(ox), band(ox, 3)[:, 1].max(), at(gx), band(gx)[:, 1].min(), at(mx) if mx else 0, band(mx)[:, 1].min() if mx else 0))
        write(os.path.join(here, 'Guns', f'SM_{name}.glb'), f'SM_{name}', g)
    for name, f, length in (('Scope2x', 'Scope_1', 15), ('Scope4x', 'Scope_2', 21)):
        g = read(os.path.join(src, f + '.glb')); A = np.concatenate([p[0] for p in g.values()]); lo, hi = A.min(0), A.max(0); s = length / (hi[0] - lo[0])
        for p in g.values(): p[0] = (p[0] - [(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]) * s / 100
        write(os.path.join(here, 'Guns', f'SM_{name}.glb'), f'SM_{name}', g)
    with open(os.path.join(here, '../Source/Frames/BLGunModels.inl'), 'w') as o:
        o.write('// Made by ArtSource/prepare_guns.py, in centimetres and in the order of BLWeapons::Guns.\n// back, bottom, length | muzzle X Z | optic X, top Z | foregrip X, underside Z | magazine X, bottom Z (0 = none)\nstatic const FBLGunFit GGunFits[] =\n{\n')
        for r in rows: o.write('\t{ ' + ', '.join(f'{v:.1f}' for v in r[1:4]) + ',  ' + ',  '.join(f'{r[i]:.1f}, {r[i+1]:.1f}' for i in (4, 6, 8, 10)) + ' }, // ' + r[0] + '\n')
        o.write('};\n')
    json.dump({r[0]: r[1:] for r in rows}, open('/tmp/pv/fits.json', 'w'), default=float)
main(sys.argv[1])
