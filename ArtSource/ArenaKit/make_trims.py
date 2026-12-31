"""The trim sheet of the kit: one 2048 picture with seven strips of metal work, shared by every edge, plinth, frame and cap.
python3 make_trims.py  (numpy and OpenCV). make_kit.py lays the faces of the Trim slot onto these strips: ROWS must match TRIMS there.
_BC colour, alpha = paint. _N normal (DirectX). _ORM occlusion, roughness, metal."""
import os
import cv2, numpy as np
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Textures'); S = 2048; rng = np.random.default_rng(21)
ROWS = [('edge', 0, 128), ('bolts', 128, 320), ('vents', 320, 576), ('pipes', 576, 832), ('panel', 832, 1216), ('plate', 1216, 1728), ('tread', 1728, 2048)]
H = np.full((S, S), .5, np.float32); RO = np.full((S, S), .46, np.float32); PA = np.ones((S, S), np.float32); CO = np.full((S, S), .80, np.float32)
def layer(n, m): return cv2.resize(rng.random((n, m)).astype(np.float32), (S, S), interpolation=cv2.INTER_CUBIC)
def tile(a): k = 200; w = np.linspace(0, 1, k, dtype=np.float32)[None]; a = a.copy(); a[:, -k:] = a[:, -k:] * (1 - w) + a[:, :k][:, ::-1] * w; return a
def rect(x0, y0, x1, y1, h, soft=5, r=8):
    """A raised (h > 0) or sunken plate with soft edges. It goes round the sides."""
    m = np.zeros((S, S * 3), np.uint8); cv2.rectangle(m, (int(x0) + S + r, int(y0)), (int(x1) + S - r, int(y1)), 255, -1); cv2.rectangle(m, (int(x0) + S, int(y0) + r), (int(x1) + S, int(y1) - r), 255, -1)
    for cx in (x0 + r, x1 - r):
        for cy in (y0 + r, y1 - r): cv2.circle(m, (int(cx) + S, int(cy)), r, 255, -1)
    m = np.maximum(np.maximum(m[:, :S], m[:, S:2 * S]), m[:, 2 * S:]); d = np.clip(cv2.distanceTransform(m, cv2.DIST_L2, 5) / soft, 0, 1); H[:] += h * d; return m > 0
def dot(x, y, r, h=.16):
    yy, xx = np.mgrid[max(0, int(y - r - 3)):min(S, int(y + r + 3)), int(x - r - 3):int(x + r + 3)]; q = np.sqrt((xx - x) ** 2 + (yy - y) ** 2); v = np.clip((r - q) / 3, 0, 1) * h; slot = (np.abs((xx - x) * .7 + (yy - y) * .7) < 1.4) & (q < r * .7)
    H[yy, xx % S] += np.where(slot, v * .3, v); PA[yy, xx % S] = np.minimum(PA[yy, xx % S], np.where(q < r - 1, .25, 1)); RO[yy, xx % S] = np.where(q < r, .32, RO[yy, xx % S])
for name, a, b in ROWS:
    H[a:a + 5] -= .16; H[b - 5:b] -= .16; h = b - a; m = (a + b) / 2
    if name == 'edge':
        rect(-10, a + 26, S + 10, b - 26, .07, 8, 4); [dot(x, a + 64, 9) for x in range(64, S, 256)]
    if name == 'bolts':
        for x in range(0, S, 512): rect(x + 8, a + 16, x + 504, b - 16, .10); [dot(x + q, y, 11) for q in (40, 256, 472) for y in (a + 44, b - 44)]
        for x in range(128, S, 512): rect(x, m - 14, x + 90, m + 14, -.12, 4, 6)
    if name == 'vents':
        for x in range(0, S, 512):
            rect(x + 10, a + 14, x + 502, b - 14, .06); k = rect(x + 40, a + 44, x + 330, b - 44, -.20, 6); RO[k] = .7
            for i in range(9): rect(x + 52 + i * 31, a + 54, x + 70 + i * 31, b - 54, .20, 7, 4)
            rect(x + 372, a + 60, x + 470, b - 60, .09); [dot(x + q, y, 8) for q in (386, 456) for y in (a + 76, b - 76)]
    if name == 'pipes':
        for i, (y, r) in enumerate(((a + 50, 24), (a + 116, 34), (a + 190, 26))):
            yy = np.arange(S)[:, None]; H[:] += np.where(np.abs(yy - y) < r, np.sqrt(np.clip(1 - ((yy - y) / r) ** 2, 0, 1)) * .30, 0); PA[y - r:y + r] *= (1, .55, .9)[i]; RO[y - r:y + r] = (.5, .30, .62)[i]
        for x in range(200, S, 512): rect(x, a + 14, x + 46, b - 14, .22, 6); dot(x + 23, a + 34, 8); dot(x + 23, b - 34, 8)
    if name == 'panel':
        for x in range(0, S, 1024):
            rect(x + 10, a + 14, x + 620, b - 14, .08); rect(x + 60, a + 64, x + 570, b - 64, -.10, 10, 26); rect(x + 640, a + 14, x + 1014, m - 8, .08); rect(x + 640, m + 8, x + 1014, b - 14, .08)
            [dot(x + q, y, 11) for q in (36, 594) for y in (a + 40, m, b - 40)]; rect(x + 690, a + 60, x + 800, a + 110, .12); [rect(x + 700 + i * 44, m + 50, x + 722 + i * 44, b - 60, -.16, 5, 6) for i in range(6)]; rect(x + 250, m - 26, x + 380, m + 26, .14, 6)
    if name == 'plate':
        for x in range(0, S, 1024):
            rect(x + 12, a + 16, x + 1012, b - 16, .08); rect(x + 60, a + 70, x + 480, b - 70, .08, 14, 30); rect(x + 544, a + 70, x + 964, b - 70, .08, 14, 30)
            [dot(x + q, y, 13) for q in (36, 512, 988) for y in (a + 44, m, b - 44)]; rect(x + 110, m - 20, x + 430, m + 20, -.12, 8, 12); rect(x + 600, a + 130, x + 720, a + 250, -.14, 8, 14)
    if name == 'tread':
        for j, y in enumerate(range(a + 24, b - 10, 34)):
            for x in range((j % 2) * 34, S, 68):
                c = np.zeros((60, 60), np.uint8); cv2.ellipse(c, (30, 30), (22, 6), 45 if j % 2 else -45, 0, 360, 255, -1); d = np.clip(cv2.distanceTransform(c, cv2.DIST_L2, 3) / 4, 0, 1) * .16; ys = slice(max(a, y - 30), min(b, y + 30)); xs = (np.arange(x - 30, x + 30)) % S; H[ys, xs] = np.maximum(H[ys][:, xs], .5 + d[:ys.stop - ys.start])
grain = tile(layer(512, 512)); blot = tile(layer(12, 12) * .6 + layer(40, 40) * .4); H += (grain - .5) * .012 + (blot - .5) * .03
soft = cv2.GaussianBlur(H, (0, 0), 14); cav = np.clip((soft - H) * 6, 0, 1); ridge = np.clip((H - soft) * 7, 0, 1)
chip = np.clip((ridge * .9 + (tile(layer(220, 220)) - .5) * .9 + (blot - .5) * .9 - .52) * 6, 0, 1); PA *= 1 - chip
AO = np.clip(1 - cav * .75, 0, 1); C = (CO + (blot - .5) * .18 + (grain - .5) * .06) * (1 - cav * .35); RO = np.clip(RO + (blot - .5) * .30 + (grain - .5) * .10 - chip * .16 + cav * .22, .12, .95); ME = np.clip(.35 + chip * .6 - cav * .3, 0, 1)
dx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) * 5.5; dy = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) * 5.5; n = np.dstack([-dx, -dy, np.ones_like(H)]); n = n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
u8 = lambda a: (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)
cv2.imwrite(OUT + '/T_AK_Trims_BC.png', u8(np.dstack([C * .96, C * .98, C, PA]))); cv2.imwrite(OUT + '/T_AK_Trims_N.png', u8(n[..., ::-1])); cv2.imwrite(OUT + '/T_AK_Trims_ORM.png', u8(np.dstack([ME, RO, AO])))
light = np.clip((n[..., 0] - .5) * -1.2 + (n[..., 1] - .5) * -1.2 + .55, 0, 1); cv2.imwrite('/tmp/trims.jpg', cv2.resize(u8(np.dstack([C * light] * 3) * (.45 + .55 * PA[..., None])), (1024, 1024)))
print('trim sheet ready')
