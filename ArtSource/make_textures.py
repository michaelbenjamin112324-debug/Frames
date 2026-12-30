"""Makes the three tileable surface sets. Original, nothing downloaded. C = brightness detail, M = normal X, normal Y, roughness."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
N = 1024
rng = np.random.default_rng(7)
def noise(beta, ax=1.0, ay=1.0):
    f = np.fft.fftfreq(N)[:, None] * ay, np.fft.fftfreq(N)[None, :] * ax
    k = np.hypot(*f); k[0, 0] = 1
    a = np.fft.ifft2(np.fft.fft2(rng.normal(size=(N, N))) * k ** -beta).real
    a -= a.mean(); return a / a.std()
def blur(a, r):
    k = np.exp(-2 * (np.pi * r) ** 2 * (np.fft.fftfreq(N)[:, None] ** 2 + np.fft.fftfreq(N)[None, :] ** 2))
    return np.fft.ifft2(np.fft.fft2(a) * k).real
def draw(fn):
    im = Image.new('L', (N, N), 0); fn(ImageDraw.Draw(im)); return np.asarray(im, float) / 255
def save(name, c, h, rough, strength):
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * strength; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * strength
    n = np.sqrt(gx ** 2 + gy ** 2 + 1)
    Image.fromarray((np.clip(np.stack([c] * 3, -1) if c.ndim == 2 else c, 0, 1) * 255).astype('uint8')).save(f'T_{name}_C.png')
    Image.fromarray((np.clip(np.stack([-gx / n * .5 + .5, -gy / n * .5 + .5, rough], -1), 0, 1) * 255).astype('uint8')).save(f'T_{name}_M.png')
sm = lambda a, lo, hi: np.clip((a - lo) / (hi - lo), 0, 1)
# concrete: cast panels, tie holes, pores, water stains
def seams(d):
    for p in (0, 512): d.rectangle([p - 2, 0, p + 2, N], fill=255); 
    d.rectangle([0, 0, N, 2], fill=255); d.rectangle([N - 3, 0, N, N], fill=0); d.rectangle([N - 2, 0, N, N], fill=255); d.rectangle([0, N - 2, N, N], fill=255)
def holes(d):
    for x in (128, 384, 640, 896):
        for y in (170, 512, 854): d.ellipse([x - 11, y - 11, x + 11, y + 11], fill=255)
s, o = blur(draw(seams), 1), blur(draw(holes), 1.5)
big, mid, fine = noise(1.7), noise(1.1), noise(.4)
pores = blur(sm(noise(.75), 2.5, 3.0), .8)
stain = sm(noise(1.5, 4.5, .5), .4, 2.2)
panel = np.where((np.arange(N) < 512)[None, :], .02, -.02)
c = .5 + .045 * big + .03 * mid + .018 * fine + panel - .22 * s - .26 * o - .2 * pores - .1 * stain
save('Concrete', c, -1.4 * s - 2.2 * o - .8 * pores + .10 * mid + .035 * fine, .82 + .03 * mid - .1 * stain, 1.0)
# painted panel: plates with stepped seams, bolts, chips
def plates(d):
    for y0, y1, xs in ((0, 384, (0, 640)), (384, 640, (256, 832)), (640, 1024, (0, 448))):
        d.rectangle([0, y0 - 3, N, y0 + 3], fill=255)
        for x in xs: d.rectangle([x - 3, y0, x + 3, y1], fill=255); d.rectangle([x - 3 + N, y0, x + 3 + N, y1], fill=255)
    d.rectangle([0, N - 3, N, N], fill=255)
def bolts(d):
    for y0, y1, xs in ((0, 384, (0, 640)), (384, 640, (256, 832)), (640, 1024, (0, 448))):
        for x in xs:
            for dx in (-26, 26):
                for y in (y0 + 26, y1 - 26): q = (x + dx) % N; d.ellipse([q - 7, y - 7, q + 7, y + 7], fill=255)
s, b = blur(draw(plates), 1), blur(draw(bolts), 1.2)
scr = blur(sm(noise(.9, .18, 3.2), 2.3, 2.9), .5)
c = .52 + .03 * noise(1.6) + .01 * noise(.5) - .33 * s - .06 * b + .10 * scr - .07 * sm(noise(1.4, 4, .6), .6, 2.2) - .08 * sm(blur(s, 14), .05, .5)
save('Panel', c, -2.6 * s + 1.8 * b - .3 * scr + .02 * noise(.9), .47 + .05 * noise(1.5) + .25 * s, 1.0)
# steel: brushed, scratched
br = noise(.55, .06, 1.6)
scr = blur(sm(noise(.8, .3, 2.6), 2.4, 3.0), .5)
c = .5 + .035 * br + .05 * noise(1.6) + .16 * scr
save('Steel', c, .035 * br - .25 * scr, .42 + .05 * br + .06 * noise(1.5), 1.0)
