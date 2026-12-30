"""Makes the sounds of the street from nothing but numbers: rain, the city at night, a bullet passing, a short circuit, breaking glass.
python make_sounds.py <output folder>      needs numpy. Loops join without a click. 44.1 kHz mono, except the two beds, which are stereo."""
import os, sys, wave
import numpy as np
OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); SR = 44100; R = np.random.default_rng(97)
def t(s): return np.arange(int(s * SR)) / SR
def band(n, lo, hi, tilt=0.0):  # noise between two frequencies; made in the spectrum, so it loops by itself
    f = np.fft.rfftfreq(n, 1 / SR); a = (1 / (1 + (lo / np.maximum(f, 1)) ** 6)) * (1 / (1 + (f / hi) ** 6)) * np.maximum(f, 20) ** tilt; x = np.fft.irfft(a * np.exp(2j * np.pi * R.random(len(f))), n); return x / np.abs(x).max()
def save(name, x, peak):
    x = np.atleast_2d(x); x = x / np.abs(x).max() * peak
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w: w.setnchannels(len(x)); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x.T * 32767).astype('<i2').tobytes())
    print(name, '%.1f s, seam %.4f' % (x.shape[1] / SR, np.abs(x[:, 0] - x[:, -1]).max()))
def add(bed, x, at):  # wraps round the end, so the loop has no seam
    i = (int(at * SR) + np.arange(len(x))) % len(bed); np.add.at(bed, i, x)

def rain(n):
    x = band(n, 500, 9000, -.35) * .55 + band(n, 90, 500, -.3) * .16
    for _ in range(900): k = t(.03); add(x, np.sin(2 * np.pi * R.uniform(700, 3200) * k * (1 + 4 * k)) * np.exp(-k * R.uniform(160, 420)) * R.uniform(.03, .28), R.random() * n / SR)
    return x
n = 8 * SR; save('Rain', np.stack([rain(n), rain(n)]), .55)

n = 24 * SR; k = np.arange(n) / SR; beds = []
for side in (0, 1):
    x = band(n, 25, 110, -.6) * .75 + band(n, 110, 900, -.5) * .10 * (1 + .4 * np.sin(2 * np.pi * 2 / 24 * k + side))
    for f, a in ((55, .20), (82.5, .10), (110.25, .05)): x += a * np.sin(2 * np.pi * round(f * 24) / 24 * k + side) * (1 + .3 * np.sin(2 * np.pi * 3 / 24 * k))  # a transformer somewhere
    for at, long, high in ((3, 7, 620), (15, 6, 540)):  # sirens, far away, behind houses
        q = t(long); e = np.sin(np.pi * q / long) ** 2; f = high + 150 * np.sin(2 * np.pi * .28 * q); add(x, np.sin(2 * np.pi * np.cumsum(f) / SR) * e * (.035 if side == at % 2 else .05), at)
    for i in range(48):  # a party through three walls
        q = t(.22); add(x, np.sin(2 * np.pi * (46 * q - 9 * np.exp(-q * 40) / 40 * -1)) * np.exp(-q * 15) * .16 * (.6 + .4 * np.sin(2 * np.pi * i / 48)), i * .5)
    q = t(2.4); add(x, band(len(q), 60, 1400, -.7) * np.exp(-q * 2.2) * .22, 10.5 + side * .03)  # one shot, streets away
    beds.append(x)
save('City', np.stack(beds), .6)

k = t(.26); f = 2600 * np.exp(-k * 7) + 500; save('Whiz', (band(len(k), 900, 7000) * .7 + np.sin(2 * np.pi * np.cumsum(f) / SR) * .22) * np.exp(-((k - .055) / .045) ** 2) + band(len(k), 300, 1500) * .15 * np.exp(-((k - .1) / .07) ** 2), .8)
k = t(1.3); g = np.repeat(R.random(len(k) // 400 + 1) > .45, 400)[:len(k)]; saw = 2 * ((k * 100) % 1) - 1; save('Zap', (saw * .5 + band(len(k), 1500, 12000) * .8) * (.15 + .85 * g) * np.exp(-k * 1.9) * np.minimum(1, k * 300) + band(len(k), 60, 500) * np.exp(-k * 25), .85)
k = t(1.1); x = band(len(k), 2500, 14000) * np.exp(-k * 28)
for _ in range(46): q = t(.28); add(x, np.sin(2 * np.pi * R.uniform(2200, 9500) * q) * np.exp(-q * R.uniform(18, 60)) * R.uniform(.04, .2), min(.75, R.exponential(.16)))
save('Glass', x * np.minimum(1, (1.1 - k) * 20), .8)
