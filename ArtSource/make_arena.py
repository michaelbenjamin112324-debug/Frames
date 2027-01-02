"""Writes Source/Frames/Game/BLArenaPieces.inl. Run it again after changing the layout. Centimetres, X forward, Y right, Z up."""
import json, os, random
rnd = random.Random(4)
CONC, PAINT, STEEL, GLOW = 'Concrete', 'Panel', 'Steel', 'Glow'
C = dict(conc=(.30, .295, .28), dark=(.075, .085, .10), sand=(.40, .33, .235), orange=(.80, .20, .02), teal=(.03, .30, .34), white=(.62, .61, .57),
         gun=(.05, .055, .062), far=(.17, .18, .20), g_or=(1., .30, .05), g_te=(.10, .80, 1.), g_wh=(1., .86, .66))
P, L = [], []
def add(c, s, col, k, solid=1, pitch=0, wear=.6): P.append(dict(c=c, s=s, col=C[col], k=k, solid=solid, pitch=pitch, wear=wear))
def solid(c, s, col, k=PAINT, **o): add(c, s, col, k, 1, **o)
def trim(c, s, col='dark', k=STEEL, **o): add(c, s, col, k, 0, **o)
def glow(c, s, col, power=6): add(c, s, col, GLOW, 0, wear=power)
def light(c, col, power, radius): L.append(dict(c=c, col=C[col], power=power, radius=radius))

# yard and outer walls
solid((0, 0, -50), (8000, 5000, 100), 'conc', CONC, wear=.15)
for y in (2550, -2550):
    s = 1 if y > 0 else -1
    solid((0, y, 500), (8200, 100, 1000), 'dark', PAINT, wear=.35)
    for x in range(-3800, 3801, 950):
        trim((x, y - s * 62, 500), (110, 46, 1000), 'gun'); trim((x, y - s * 88, 60), (150, 90, 120), 'conc', CONC)
    trim((0, y - s * 56, 990), (8100, 36, 50), 'orange', PAINT); trim((0, y - s * 56, 330), (8100, 16, 26), 'gun')
    glow((0, y - s * 56, 356), (8000, 8, 7), 'g_te' if s > 0 else 'g_or', 5)
for x in (4050, -4050):
    s = 1 if x > 0 else -1
    solid((x, 0, 500), (100, 5200, 1000), 'dark', PAINT, wear=.35)
    for y in range(-2100, 2101, 1050): trim((x - s * 62, y, 500), (46, 110, 1000), 'gun')
    trim((x - s * 56, 0, 990), (36, 5000, 50), 'orange', PAINT); glow((x - s * 56, 0, 356), (8, 4900, 7), 'g_wh', 5)
# wall-run lane: trim stays off the running surface except thin flush strips
for i, (x, y, z) in enumerate(((-1900, -1700, 330), (-300, -1250, 360), (1350, -1700, 390))):
    solid((x, y, z), (1700, 60, z * 2), 'teal', PAINT, wear=.75)
    trim((x, y, z * 2 + 12), (1730, 84, 24), 'gun'); trim((x, y, 14), (1730, 96, 28), 'conc', CONC)
    for e in (-1, 1): trim((x + e * 852, y, z), (28, 84, z * 2), 'gun')
    for f in (-1, 1): glow((x, y + f * 31, z * 2 - 60), (1640, 3, 5), 'g_te', 7); trim((x, y + f * 31, 150), (1690, 3, 16), 'white', PAINT, wear=.9)
    light((x, y + (90 if y < -1500 else -90), z * 2 - 60), 'g_te', 2600, 800)
solid((2700, -1500, 170), (800, 900, 340), 'conc', CONC); trim((2700, -1500, 344), (824, 924, 14), 'gun'); trim((2296, -1500, 300), (8, 900, 34), 'orange', PAINT)
# start platform, slide ramp and the bar to slide under
solid((-3400, 900, 200), (900, 1400, 400), 'conc', CONC); trim((-3400, 900, 402), (912, 1412, 8), 'gun')
trim((-2946, 900, 370), (8, 1400, 34), 'orange', PAINT); glow((-3830, 900, 520), (6, 700, 60), 'g_or', 4); light((-3700, 900, 560), 'g_or', 2400, 900)
solid((-2230, 900, 176), (1550, 1000, 40), 'sand', STEEL, pitch=-15)
solid((-900, 900, 210), (500, 1200, 120), 'orange', PAINT, wear=.8); trim((-1153, 900, 210), (6, 1200, 22), 'white', PAINT, wear=.9)
glow((-900, 900, 148), (420, 900, 4), 'g_wh', 8); light((-900, 900, 130), 'g_wh', 1800, 600)
for y in (330, 1470): solid((-900, y, 75), (500, 60, 150), 'dark', STEEL)
# towers and bridge
for x, h in ((900, 1200), (2600, 1400)):
    solid((x, 1500, h / 2), (500, 500, h), 'far', PAINT, wear=.5)
    for z in range(300, h, 300): trim((x, 1500, z), (520, 520, 22), 'gun')
    trim((x, 1500, h - 8), (540, 540, 30), 'orange', PAINT)
    for sx in (-1, 1):
        for sy in (-1, 1): trim((x + sx * 244, 1500 + sy * 244, h / 2), (36, 36, h), 'gun')
    for z in range(430, h - 100, 300):
        glow((x - 252, 1420, z), (4, 120, 40), 'g_wh', 3); glow((x - 100, 1248, z), (150, 4, 40), 'g_wh', 3)
    light((x - 330, 1300, 420), 'g_wh', 2600, 900)
solid((1750, 1500, 1080), (1250, 220, 40), 'orange', PAINT, wear=.7)
for y in (1396, 1604): trim((1750, y, 1062), (1250, 14, 70), 'gun')
glow((1750, 1500, 1057), (1100, 30, 5), 'g_or', 6)
solid((1750, 200, 1400), (300, 300, 60), 'orange', PAINT); trim((1750, 200, 1364), (200, 200, 20), 'gun'); glow((1750, 200, 1351), (150, 150, 6), 'g_te', 9); light((1750, 200, 1300), 'g_te', 3000, 900)
# cover
solid((400, 0, 120), (300, 700, 240), 'conc', CONC); trim((400, 0, 243), (320, 720, 14), 'gun'); trim((246, 0, 190), (8, 700, 26), 'teal', PAINT)
solid((1500, -300, 70), (500, 160, 140), 'sand', PAINT, wear=.9)
solid((2300, 350, 120), (260, 260, 240), 'teal', PAINT, wear=.9); solid((2300, 350, 252), (180, 180, 24), 'gun', STEEL)
solid((3200, 0, 150), (500, 1100, 300), 'conc', CONC); trim((3200, 0, 303), (520, 1120, 14), 'gun'); glow((2947, 0, 240), (4, 900, 8), 'g_or', 6); light((2850, 0, 230), 'g_or', 2200, 700)
solid((-700, -300, 70), (160, 600, 140), 'sand', PAINT, wear=.9)
# vault and climb pieces
for c, s in (((-2300, -300, 55), (60, 500, 110)), ((-1500, 60, 65), (60, 420, 130))):
    solid(c, s, 'orange', PAINT, wear=.9)
    for e in (-1, 1): trim((c[0], c[1] + e * (s[1] / 2 - 20), c[2]), (84, 40, s[2] + 4), 'gun')
solid((300, -1950, 100), (400, 400, 200), 'sand', PAINT, wear=.9); solid((560, -1950, 200), (300, 400, 400), 'conc', CONC)
# crates along the walls
for x, y, s in ((-3300, -2250, 150), (-3130, -2270, 110), (-3290, -2240, 0), (3750, 2150, 160), (3560, 2200, 120), (-500, 2250, 150), (-330, 2270, 100), (3700, -2200, 170)):
    if s: solid((x, y, s / 2), (s, s, s), rnd.choice(('teal', 'sand', 'dark')), PAINT, wear=1); trim((x, y, s / 2), (s * .3, s + 6, s + 6), 'gun')
# floor paint
for x in range(-2800, 3000, 600): trim((x, 0, .6), (300, 14, 1.2), 'white', PAINT, wear=1)
for y in (-1980, -980): trim((0, y, .6), (5600, 10, 1.2), 'orange', PAINT, wear=1)
# skyline beyond the walls
for i in range(46):
    side = i % 4; d = rnd.uniform(5200, 12000); a = rnd.uniform(-9000, 9000)
    x, y = ((a, d), (a, -d), (d + 1500, a), (-d - 1500, a))[side]
    w, q, h = rnd.uniform(700, 1700), rnd.uniform(700, 1700), rnd.uniform(1700, 5200)
    trim((x, y, h / 2 - 200), (w, q, h), 'far', PAINT, wear=0)
    if rnd.random() < .8:
        z = h * rnd.uniform(.55, .85) - 200
        inw = -1 if (y > 0 if side < 2 else x > 0) else 1
        glow((x, y + inw * (q / 2 + 6), z), (w * .7, 12, 40), rnd.choice(('g_wh', 'g_te', 'g_or')), 4) if side < 2 else glow((x + inw * (w / 2 + 6), y, z), (12, q * .7, 40), rnd.choice(('g_wh', 'g_te', 'g_or')), 4)

here = os.path.dirname(os.path.abspath(__file__))
f = lambda v: f'{v:.4g}f' if ('.' in f'{v:.4g}' or 'e' in f'{v:.4g}') else f'{v:.4g}.f'
n = lambda v: f'{v:.1f}f'
with open(os.path.join(here, '../Source/Frames/Game/BLArenaPieces.inl'), 'w') as o:
    o.write('// Made by ArtSource/make_arena.py. Change the layout there, not here.\n')
    o.write('// centre, size, pitch, colour, surface, blocks players?, wear (or glow strength)\nstatic const FBLPiece GPieces[] =\n{\n')
    for p in P: o.write('\t{ ' + ', '.join(['{ ' + ', '.join(map(n, p['c'])) + ' }', '{ ' + ', '.join(map(n, p['s'])) + ' }', n(p['pitch']), '{ ' + ', '.join(map(f, p['col'])) + ' }', 'EBLSurface::' + p['k'], 'true' if p['solid'] else 'false', f(p['wear'])]) + ' },\n')
    o.write('};\n\n// centre, colour, strength, radius\nstatic const FBLLamp GLamps[] =\n{\n')
    for l in L: o.write('\t{ { ' + ', '.join(map(n, l['c'])) + ' }, { ' + ', '.join(map(f, l['col'])) + ' }, ' + n(l['power']) + ', ' + n(l['radius']) + ' },\n')
    o.write('};\n')
json.dump(dict(p=P, l=L), open('/tmp/arena.json', 'w'))
print(len(P), 'pieces', len(L), 'lamps')
