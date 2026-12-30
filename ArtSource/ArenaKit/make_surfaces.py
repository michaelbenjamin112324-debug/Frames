"""Tiling surface textures. One tile covers 400 cm. Needs numpy only (Blender's Python has it):
blender --background --factory-startup --python make_surfaces.py -- <output folder>

For each set: _BC colour, alpha = where the tint colour applies (paint) and where not (chips, grout).
_N normal (DirectX), _ORM occlusion / roughness / metal. T_AK_Masks: R leaks, G blotches, B scratches, A moss.
T_AK_Masks2: R mud splashes, G long scratches, B where water stands. T_AK_Detail_N: fine grain for close up.
"""
import numpy as np, os, struct, sys, zlib
OUT = sys.argv[sys.argv.index('--') + 1]; os.makedirs(OUT, exist_ok=True)
S = 2048
R = np.random.default_rng(11)

def png(name, a):
    a = (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8); h, w, c = a.shape
    raw = np.empty((h, w * c + 1), np.uint8); raw[:, 0] = 1  # sub filter
    f = a.reshape(h, w * c).astype(np.int16); d = f.copy(); d[:, c:] -= f[:, :-c]; raw[:, 1:] = (d & 255).astype(np.uint8)
    ch = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    open(os.path.join(OUT, name + '.png'), 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, {3: 2, 4: 6}[c], 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw.tobytes(), 6)) + ch(b'IEND', b''))

FX, FY = np.meshgrid(np.fft.fftfreq(S) * S, np.fft.fftfreq(S) * S)
def noise(lo, hi, slope=1.0, sx=1.0, sy=1.0):
    """Periodic noise with waves lo..hi per tile, 0..1, mean .5"""
    r = np.sqrt((FX * sx) ** 2 + (FY * sy) ** 2); band = (r >= lo) & (r <= hi)
    f = np.fft.fft2(R.standard_normal((S, S))) * np.where(band, 1 / np.maximum(r, 1) ** slope, 0)
    n = np.real(np.fft.ifft2(f)); return np.clip(n / (n.std() * 5) + .5, 0, 1)
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def warp(n, a, k):
    y, x = np.mgrid[0:S, 0:S]; return n[(y + ((a - .5) * k)).astype(int) % S, (x + ((np.roll(a, 700, 0) - .5) * k)).astype(int) % S]
def cracks(lo, width, keep):
    n = warp(noise(lo, lo * 4, 1.2), noise(8, 200, 1.0), 60); m = noise(2, 6, 1)
    gx = np.roll(n, -1, 1) - np.roll(n, 1, 1); gy = np.roll(n, -1, 0) - np.roll(n, 1, 0)
    d = np.abs(n - .5) / (np.hypot(gx, gy) / 2 + 1e-5); return (1 - step(width * .5, width * 1.5, d)) * step(keep, keep + .08, m)
def normal(h, k):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k
    n = np.dstack([-dx, -dy, np.ones_like(h)]); return n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
def mix(a, b, t): return a + (b - a) * t[..., None]
def save(name, col, tint, h, k, rough, metal, ao):
    png('T_AK_%s_BC' % name, np.dstack([col, tint])); png('T_AK_%s_N' % name, normal(h, k)); png('T_AK_%s_ORM' % name, np.dstack([ao, rough, metal])); print('SET', name)
V = lambda *c: np.array(c, float)
Y, X = np.mgrid[0:S, 0:S] / S
def lines(coord, n, w): d = np.abs((coord * n + .5) % 1 - .5) / n * S; return 1 - step(w, w + 2, d)

# concrete: cast in boards, pitted, hairline cracks
big, mid, fine = noise(1, 8, 1.2), noise(8, 90, 1.0), noise(90, 900, .4)
pits = step(.70, .78, noise(60, 260, .6)); ck = cracks(3, 1.6, .55)
board = lines(Y, 4, 1.5) * .8; ties = np.zeros((S, S))
for i in range(4):
    for j in range(4):
        d = np.hypot((X - (i + .5) / 4 + .5) % 1 - .5, (Y - (j + .5) / 4 + .5) % 1 - .5) * S; ties = np.maximum(ties, 1 - step(9, 13, d))
h = .5 + (mid - .5) * .22 + (fine - .5) * .16 - pits * .16 - ck * .5 - board * .16 - ties * .5
g = .60 + (big - .5) * .26 + (mid - .5) * .24 + (fine - .5) * .12 - pits * .12 - ck * .32 - board * .10 - ties * .25
col = np.dstack([g * 1.0, g * .985, g * .95]); col = mix(col, V(.42, .36, .28), step(.6, .85, noise(2, 30, 1.2)) * .3)
save('Concrete', col, 1 - np.clip(ck + ties, 0, 1) * .8, h, 5, np.clip(.82 + (fine - .5) * .2 - (big - .5) * .15, 0, 1), np.zeros((S, S)), 1 - np.clip(pits * .3 + ck * .6 + ties * .6, 0, 1))

# plaster: painted render, chipped down to concrete
big, mid, fine = noise(1, 6, 1.1), noise(10, 120, 1.0), noise(120, 1000, .3)
chipn = noise(3, 160, 1.15); chip = step(.66, .675, chipn); rim = step(.62, .66, chipn) - chip; ck = cracks(2, 1.2, .5)
under = .42 + (mid - .5) * .5 + (fine - .5) * .3; paint = .86 + (big - .5) * .14 + (fine - .5) * .06 + rim * .06 - ck * .4
col = mix(np.dstack([paint, paint * .995, paint * .98]), np.dstack([under, under * .96, under * .9]), chip)
h = .6 + (mid - .5) * .06 + (fine - .5) * .05 - chip * (.22 - (mid - .5) * .3) - ck * .3
save('Plaster', col, (1 - chip) * (1 - ck * .7), h, 6, np.clip(.62 + chip * .28 + (big - .5) * .2, 0, 1), np.zeros((S, S)), 1 - chip * .2 - ck * .5)

# metal: painted steel plate, scratched and rust-spotted
big, fine = noise(1, 10, 1.1), noise(150, 1000, .2); brushed = noise(20, 900, .4, sx=.06, sy=1)
sc = step(.90, .97, noise(60, 400, .7, sx=.4, sy=4)) * .6
rn = noise(3, 220, 1.05); rust = step(.75, .79, rn); halo = step(.64, .77, rn)
p = .82 + (big - .5) * .12 + (brushed - .5) * .06; bare = .55 + (brushed - .5) * .4
col = mix(np.dstack([p, p, p]), np.dstack([bare, bare * 1.0, bare * 1.02]), sc); col = mix(col, V(.44, .25, .13), halo * .22); col = mix(col, np.dstack([.34 + (fine - .5) * .3, .17 + (fine - .5) * .16, .08 + (fine - .5) * .08]), rust)
save('Metal', col, (1 - sc) * (1 - rust) , .6 - sc * .10 - rust * (.12 + (fine - .5) * .3) + (fine - .5) * .02, 5, np.clip(.42 + (big - .5) * .25 + rust * .45 + (brushed - .5) * .12, 0, 1), np.clip(sc * .9, 0, 1), 1 - rust * .25)

# pavers: 8 x 8 slabs of 50 cm, a few broken, moss in the joints
n = 8; ix, iy = (X * n).astype(int), (Y * n).astype(int); rv = R.random((n, n)); rt = R.random((n, n)); tone = rv[iy, ix]
joint = np.maximum(lines(X, n, 5), lines(Y, n, 5)); mid, fine = noise(10, 150, .9), noise(150, 1000, .3)
ck = cracks(5, 1.8, .42) * (rt[iy, ix] > .55); worn = step(.55, .7, noise(2, 40, 1.1)); moss = np.clip(joint * step(.45, .55, noise(2, 30, 1)) + ck * worn, 0, 1)
g = .55 + (tone - .5) * .16 + (mid - .5) * .24 + (fine - .5) * .16 - ck * .3
col = np.dstack([g, g * .98, g * .94]); col = mix(col, V(.22, .20, .18), joint); col = mix(col, np.dstack([.17 + (fine - .5) * .2, .25 + (fine - .5) * .3, .07 + fine * .04]), moss)
h = .6 + (tone - .5) * .04 + (mid - .5) * .08 + (fine - .5) * .08 - joint * .25 - ck * .3 + moss * .1 * fine
save('Pavers', col, 1 - np.clip(joint + moss, 0, 1), h, 5, np.clip(.78 - (mid - .5) * .25 + moss * .15, 0, 1), np.zeros((S, S)), 1 - joint * .5 - ck * .4)

# masks shared by every material
drip = noise(6, 300, .8, sx=1, sy=9); leaks = step(.55, .78, drip) * step(.4, .65, noise(2, 9, 1))
png('T_AK_Masks', np.dstack([leaks, noise(2, 60, 1.25), step(.72, .84, noise(60, 700, .6, sx=.4, sy=3)), np.clip(step(.45, .7, noise(3, 90, 1.1)) * (.6 + noise(100, 900, .3) * .8), 0, 1)])); print('SET Masks')

# ------------------------------------------------------------------ second set; own random numbers, so the first set never changes
R = np.random.default_rng(23)
# asphalt: stones in tar, long cracks, a repaired trench
big, fine = noise(1, 8, 1.2), noise(200, 1000, .1); stone = step(.52, .66, noise(110, 420, .2)); ck = cracks(2, 2.4, .45); seam = lines(X + (big - .5) * .02, 2, 3) * step(.45, .5, noise(1, 3, 1))
g = .15 + (big - .5) * .08 + stone * (.10 + (fine - .5) * .16) - ck * .11 - seam * .09
save('Asphalt', np.dstack([g, g * .99, g * .97]), 1 - ck, .5 + stone * .16 + (fine - .5) * .10 - ck * .5 - seam * .1, 5, np.clip(.86 - stone * .12 + (big - .5) * .1 - seam * .2, 0, 1), np.zeros((S, S)), 1 - ck * .5 - (1 - stone) * .15)
# brushed steel: hair lines along U, so the highlight stretches across them
hair, big = noise(60, 1000, .15, sx=30, sy=1), noise(1, 8, 1.2); g = .60 + (hair - .5) * .16 + (big - .5) * .05
save('Brushed', np.dstack([g, g * .985, g * .96]), np.ones((S, S)), .5 + (hair - .5) * .12, 3, np.clip(.30 + (hair - .5) * .18 + (big - .5) * .16, 0, 1), np.ones((S, S)), np.ones((S, S)))
# canvas: plain weave, 64 threads a tile (use a tile of about 40 cm)
n = 64; u, v = X * n, Y * n; iu, iv = u.astype(int), v.astype(int); wave = .5 + .5 * np.cos(np.pi * (v - .5 + iu)); thick = .8 + .2 * R.random(n)[iu]; thin = .8 + .2 * R.random(n)[iv]
warpt = np.sin(np.pi * (u % 1)) * wave * thick; weft = np.sin(np.pi * (v % 1)) * (1 - wave) * thin; h = np.maximum(warpt, weft); fuzz = noise(150, 1000, .2)
g = .62 + h * .28 + (fuzz - .5) * .10; save('Canvas', np.dstack([g, g, g * .98]), np.ones((S, S)), h + (fuzz - .5) * .2, 4, np.clip(.88 + (fuzz - .5) * .1, 0, 1), np.zeros((S, S)), .55 + .45 * h)
# grain for close up
png('T_AK_Detail_N', normal(noise(90, 1000, .35) - step(.72, .8, noise(80, 400, .4)) * .35, 5)); print('SET Detail')
# mud thrown up in drops, long scratches, low places where water stands
def stamp(a, cx, cy, r):
    k = int(r) + 2; yy, xx = np.mgrid[-k:k + 1, -k:k + 1]; iy, ix = (yy + int(cy)) % S, (xx + int(cx)) % S; a[iy, ix] = np.maximum(a[iy, ix], 1 - np.hypot(xx, yy) / r)
drops = np.zeros((S, S))
for i in range(260):
    cx, cy, r = R.random() * S, R.random() * S, 6 + 34 * R.random() ** 3; stamp(drops, cx, cy, r)
    for j in range(14):
        a, q = R.random() * 6.283, r * (1 + 2.2 * R.random() ** 1.5); stamp(drops, cx + np.cos(a) * q, cy + np.sin(a) * q, 1.5 + r * .22 * R.random())
mud = step(.18, .34, drops + (noise(40, 500, .6) - .5) * .5 * (drops > 0))
long = np.zeros((S, S))
for i in range(420):
    q = np.arange(int(40 + 420 * R.random() ** 2)); a = R.random() * 6.283 + q * (R.random() - .5) * .002; x = (R.random() * S + np.cumsum(np.cos(a))).astype(int) % S; y = (R.random() * S + np.cumsum(np.sin(a))).astype(int) % S
    long[y, x] = np.maximum(long[y, x], np.sin(np.pi * (q + 1) / (len(q) + 1)) ** .5 * (.4 + .6 * R.random()))
long = np.clip(long + .45 * np.roll(long, 1, 1) + .45 * np.roll(long, 1, 0), 0, 1)
png('T_AK_Masks2', np.dstack([mud, long, noise(2, 14, 1.3)])); print('SET Masks2')
