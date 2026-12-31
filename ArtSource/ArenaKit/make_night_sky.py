"""The night over the city as one HDR panorama: low rain clouds, lit from below by the streets. python make_night_sky.py
Unreal turns it into a cube: it is the picture behind the towers and the light and reflections of the whole street."""
import os
import cv2, numpy as np
W, H = 2048, 1024; rng = np.random.default_rng(2077)
lon, lat = np.meshgrid(np.linspace(-np.pi, np.pi, W, endpoint=False), np.linspace(np.pi / 2, -np.pi / 2, H))
d = np.stack([np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.sin(lat)], -1)
P = rng.random((64, 64, 64), np.float32)
def noise(p):
    i = np.floor(p).astype(int); f = p - i; f = f * f * (3 - 2 * f); out = 0
    for k in range(8):
        o = np.array([k & 1, k >> 1 & 1, k >> 2]); w = np.prod(np.where(o, f, 1 - f), -1); q = (i + o) % 64; out = out + w * P[q[..., 0], q[..., 1], q[..., 2]]
    return out
def fbm(p, n=6): return sum(noise(p * 2.03 ** k + 9.1 * k) * .5 ** (k + 1) for k in range(n))
up = np.clip(d[..., 2], 0, 1); plane = np.stack([d[..., 0] / (up + .16), d[..., 1] / (up + .16), np.zeros_like(up)], -1)  # clouds lie on a ceiling, so they get closer together far away
warp = np.stack([fbm(plane * .9 + 3), fbm(plane * .9 + 17), np.zeros_like(up)], -1); c = fbm(plane * 1.15 + warp * 1.6 + 30)
s = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
belly, gap = s(.38, .66, c), s(.50, .34, c)
low = np.exp(-up * 5.5)
def glow(at, wide, col): return (np.exp(-(((lon - at + np.pi) % (2 * np.pi) - np.pi) / wide) ** 2))[..., None] * np.array(col)
city = np.array([.010, .012, .015]) + glow(.5, .75, (.075, .034, .012)) + glow(2.6, .6, (.010, .045, .052)) + glow(-1.9, .7, (.055, .022, .010)) + glow(-.45, .4, (.012, .040, .048)) + glow(-2.9, .35, (.045, .010, .030))
sky = np.array([.0022, .0034, .0052]) * (1 + 1.5 * gap)[..., None]                      # above the clouds
sky = sky + city * (low * (.35 + .95 * belly))[..., None] + city * (.10 * belly * (1 - low))[..., None]
m = np.array([-.35, .55, .62]); m /= np.linalg.norm(m); a = np.arccos(np.clip(d @ m, -1, 1))  # a moon that hardly makes it through
sky += (np.exp(-(a / .16) ** 2) * (.02 + .05 * gap) + s(.028, .022, a) * .5 * (.12 + .88 * gap))[..., None] * np.array([.62, .78, 1.0])
star = (rng.random((H, W)) > .99965) * gap * s(.25, .6, up) * rng.random((H, W)) * .25; sky += star[..., None]
sky = np.where((d[..., 2] < 0)[..., None], (np.array([.008, .009, .012]) + city * .35) * np.exp(np.minimum(d[..., 2], 0) * 4)[..., None], sky)
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Textures', 'T_AK_NightSky.hdr'); cv2.imwrite(out, sky[..., ::-1].astype(np.float32))
print(out, os.path.getsize(out) // 1024, 'KB  mean', sky[:H // 2].mean((0, 1)).round(4))
if os.environ.get('SEE'): cv2.imwrite(os.environ['SEE'], (np.clip(sky[..., ::-1] * 9, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8))
