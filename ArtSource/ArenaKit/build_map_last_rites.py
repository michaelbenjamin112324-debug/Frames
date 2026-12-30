"""LAST RITES, 72 x 48 m: a street church round an altar of dead televisions. One half is the other, turned by 180 degrees.
Lessons taken from Destiny 2's best liked Crucible maps: three clear lanes, a fight worth having over the middle,
long lines for rifles beside rooms for shotguns, and corners that break every line. The layout is its own.
Rebuilds /Game/ArenaKit/Maps/L_LastRites as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_LastRites', 66)
shell(3600, 2400, lambda x, y: 'Pavers_Mossy' if abs(x) < 1000 and abs(y) < 1200 else 'Asphalt_Wet' if abs(y) > 1500 else 'Pavers_Dark',
      ['Plaster_Bone_Filthy', 'Plaster_Coral_Filthy', 'Concrete', 'Plaster_Purple_Filthy', 'Plaster_Slate_Filthy'], ['Wall_Graf_Still', 'Wall_Graf_Run', 'Wall_Graf_Niko', 'Wall_Graf_Eye', 'Concrete_Graf_Static', 'Concrete_Graf_Crown'],
      ((-1900, -1, 'Neo_God', (.5, .15, 1)), (1700, -1, 'Neo_Debt', RED), (-1700, 1, 'Neo_Noodle', SODIUM), (1900, 1, 'Neo_God', (.5, .15, 1))))

def half(S):  # written for the west team; the north lane is its open one, the south lane its closed one
    # ---- spawn: a yard behind a wall with three doors and one gap
    f = 'Layout/Spawn'
    for y, m in ((-2200, '#'), (-1800, 'D'), (-1400, '#'), (-1000, '#'), (-600, 'D'), (-200, '#'), (200, '#'), (600, '#'), (1000, 'D'), (1400, '#'), (1800, '#')):
        S.K('WallDoor_400x400' if m == 'D' else 'Wall_400x400', -2700, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent='Metal_' + S.c, Glow='Glow_' + S.c) if m == 'D' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    S.K('Pillar_400', -2700, 2000, 0, 0, f); S.K('CoverWall_200x150', -2960, 2200, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    for y in (-600, 1000): S.K('CoverWall_200x150', -3020, y + 10, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('Case_200x200x200', -3050, -1500, 0, 0, f, Surface='Shell_' + S.c); S.K('Vending_100x90x200', -3540, 700, 0, -90, f)
    for y in (0, 400): S.K('Floor_400x400', -3400, y, 400, 0, f, Surface='Concrete_Dark');
    for y in (-200, 600): S.K('Pillar_400', -3210, y, 0, 0, f)
    S.do(roomlamp, -3400, 200, col=S.col, glow='Glow_' + S.c, power=5, yaw=90); S.D('Sten_%s_White' % ('A' if S.west else 'B'), -3200, -1000, 1, 420, 420, 'up')
    # ---- the Nave: the walled court in the middle, with a gallery on two sides
    f = 'Layout/Nave'
    for y, m in ((-800, 'W'), (-400, 'D'), (0, '#'), (400, 'D'), (800, 'W')): S.K({'W': 'WallWindow_400x400', 'D': 'WallDoor_400x400', '#': 'Wall_400x400'}[m], -1000, y, 0, 90, f, Surface='Plaster_Bone_Filthy' if m != '#' else 'Wall_Graf_Still', **(dict(Accent='Metal_' + S.c, Glow='Glow_' + S.c) if m == 'D' else {}))
    for x in (-800, -400, 0, 400, 800): S.K('Floor_400x400', x, -1200, 400, 0, f, Surface='Concrete_Dark')
    for x in (-990, -400, 400, 990): S.K('Pillar_400', x, -1030, 0, 0, f)
    for x, m in ((-800, '#'), (-400, 'D'), (0, 'W'), (400, 'D'), (800, '#')): S.K({'W': 'WallWindow_400x400', 'D': 'WallDoor_400x400', '#': 'Wall_400x400'}[m], x, -1400, 0, 180, f, Surface='Plaster_Purple_Filthy' if m != '#' else 'Concrete_Graf_Crown', **(dict(Accent='Metal_Purple', Glow='Glow_Purple') if m == 'D' else {}))
    S.K('Ramp_800x400x400', -1400, -1200, 0, 0, f)                                       # up to the gallery from its own side
    for x in (-800, 0, 800): S.K('Railing_400', x, -1006, 400, 0, f)
    for x in (-400, 0, 800): S.K('Parapet_400x100', x, -1384, 400, 0, f)
    S.K('CoverWall_200x150', 150, -1200, 400, 90, f, Surface='Shell_Purple', Accent='Metal_Ink'); S.K('Case_200x200x200', 1110, -1175, 0, 0, f, Surface='Shell_Bone')   # and from the far end, over a crate
    S.K('Ramp_400x400x200', -400, 0, 0, 0, f)
    S.K('Bench_200', -650, -620, 0, 0, f); S.K('Bench_200', -650, 640, 0, 0, f)
    S.K('Barrier_200x110', -420, 620, 0, 0, f); S.K('CoverWall_200x150', -700, -330, 0, 90, f, Surface='Shell_Bone', Accent='Metal_' + S.c)
    S.do(roomlamp, -200, -1200, col=MAGENTA, glow='Glow_Coral', power=12, yaw=0); S.K('Banner_150x400', -600, -990, 398, 180, 'Dressing/Signs', Sign='Cloth_StayLoud', s=(1, 1, .75), solid=False)
    # ---- the yards between spawn and court
    f = 'Layout/Yards'
    S.K('Container_600x240x260', -1950, -250, 0, 90, f, Surface='Metal_' + S.c); S.K('CarWreck_440x190x140', -1500, 700, 0, 100, f); S.K('Barricade_300x100x130', -2350, 700, 0, 90, f); S.K('Case_200x200x200', -1720, -560, 0, 8, f, Surface='Shell_Slate')
    S.K('Case_100x100x100', -1950, 110, 0, 0, f, Surface='Shell_Orange'); S.K('CoverWall_200x150', -1300, 60, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    # ---- north lane, west half: the Long Walk. A clean line for rifles, with steps of cover along it
    f = 'Layout/Long Walk'
    S.K('Barricade_300x100x130', -2300, -1700, 0, 90, f); S.K('Barricade_300x100x130', -1500, -2130, 0, 90, f, Surface='Metal_Tin', Accent='Metal_' + S.c); S.K('Planter_400x200x100', -750, -1800, 0, 90, f); S.K('Barrier_200x110', -150, -2180, 0, 90, f)
    S.K('ShackRow_600x240x260', -2000, -2250, 0, 0, f, Sign='Win_Alone'); S.K('Shrub_Row_400', -750, -1800, 82, 90, 'Dressing/Plants', s=.6, Leaf='Leaf_Shrub_Dry')
    # ---- north lane, east half: the Vestry. Rooms, for whoever wants to be close
    f = 'Layout/Vestry'
    for x, q in ((600, '#'), (1000, 'D'), (1400, 'D'), (1800, '#')): S.K({'W': 'WallWindow_400x400', 'D': 'WallDoor_400x400', '#': 'Wall_400x400'}[q], x, -1600, 0, 0, f, Surface='Plaster_Coral_Filthy' if q != '#' else 'Wall_Graf_Eye', **(dict(Accent='Metal_Rust', Glow='Glow_Sick') if q == 'D' else {}))
    for x, r in ((400, 90), (2000, -90)): S.K('WallDoor_400x400', x, -1800, 0, r, f, Surface='Plaster_Coral_Filthy', Accent='Metal_Rust', Glow='Glow_Sick'); S.K('WallWindow_400x400', x, -2200, 0, r, f, Surface='Plaster_Coral_Filthy')
    for x in (600, 1000, 1400, 1800):
        for y in (-1800, -2200): S.K('Floor_400x400', x, y, 400, 0, f, Surface='Concrete_Mossy')
    S.K('Wall_400x400', 1200, -2200, 0, 90, f, Surface='Concrete_Graf_Static'); S.K('Server_100x100x220', 1500, -2330, 0, 0, f); S.K('Case_160x100x100', 1550, -1980, 0, 20, f, Surface='Shell_Slate'); S.K('Case_160x100x100', 820, -2050, 0, 90, f, Surface='Shell_Coral'); S.K('Case_200x200x200', 2130, -2230, 0, 0, f, Surface='Shell_Mint')
    S.do(roomlamp, 800, -2000, col=SICK, glow='Glow_Sick', power=12, shadows=True, yaw=90); S.do(roomlamp, 1600, -1950, col=SODIUM, power=11, yaw=0)
    S.K('Mattress', 1420, -2330, 0, 0, 'Dressing/Camp'); S.K('Belongings', 1650, -2250, 0, 180, 'Dressing/Camp')
    # ---- things that react
    S.do(pole, -2200, 200, yaw=-90, shadows=True); S.do(walllamp, -1100, -2380, yaw=0); S.do(walllamp, -2500, -2380, yaw=0, col=COLD, power=18); S.do(fire, -1250, -1700); S.do(fire, -2450, 1300)
    S.do(barrel, -1800, 160); S.do(barrel, -1740, 180); S.do(barrel, -820, -900); S.do(barrel, -640, -1500); S.do(barrel, 1880, -1520); S.do(barrel, 2330, -2300)
    S.do(fusebox, -500, -2378, yaw=0, pool=(*S.at(-500, -2180), 0)); S.do(fusebox, -976, 0, yaw=-90, pool=(*S.at(-780, 60), 0), reach=280)
    K('Neon_Wave' if S.west else 'Neon_Bolt', *S.at(-1750, -2378), 330, S.yaw(0), 'Dressing/Neon', Glow='Glow_Coral' if S.west else 'Glow_Cyan', solid=False); S.do(light, -1600, -2280, 330, RED if S.west else CYAN, 20, 1100)
    for x, y in ((-1300, -700), (-2500, -300), (-600, 300), (900, -1850), (-1900, 1100), (-300, -1650)): S.do(loose, x, y)
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2500, -600, 1, 260, 260, 'up', roll=0)
    for x, y, z, r, k in ((-1700, -1500, 640, 85, 1.6), (-1700, 300, 660, 75, 1.7), (-600, 0, 640, 95, 2.2)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.5), solid=False)
    S.K('Laundry_400', -1500, -2000, 420, 90, 'Dressing/Cables'); S.K('SignBlade_100x300', -1040, -620, 380, 0, 'Dressing/Signs', Sign='Neo_Live', solid=False); S.do(light, -1130, -620, 500, MAGENTA, 16, 1000)
both('turn', half)

# =================================================================== the altar: everybody's dead, on every channel
f = 'Layout/Altar'
K('Block_400x400x200', 0, 0, 0, 0, f, Surface='Concrete_Dark')
K('CRTStack_200x100x230', 0, 0, 200, 90, f, Glow='Screen_Static'); K('CRTStack_200x100x230', 0, 0, 430, 90, f, Surface='Shell_Ink', Glow='Screen_Hello')
for x, y, r in ((0, 212, 0), (0, -212, 180)): K('Shrine_160', x, y, 0, r, f)
for i in range(14):
    a = i * math.pi / 7; r = 250 + 40 * (i % 3); x, y = r * math.cos(a), r * math.sin(a)
    if abs(y) > 200: K('Candles', x, y, 0, i * 40, 'Dressing/Candles', solid=False)
for x, y in ((90, 120), (-90, -120), (110, -130), (-110, 130)): K('Candles', x, y, 200, x, 'Dressing/Candles', solid=False)
for y in (-330, 330): light(0, y, 110, (1, .45, .15), 13, 900, 'Light/Candles', shadows=True)
light(0, 0, 700, RED, 20, 1500)
D('Graf_Niko', -800, -1378, 220, 280, 280, '+y', 'Stories'); D('Graf_Mama', 800, 1378, 220, 330, 165, '-y', 'Stories')
# =================================================================== who was here
f = 'Stories'
D('Mark_Blood', 360, 330, 1, 260, 260, 'up', f, roll=20); D('Mark_Drag', 620, 420, 1, 560, 170, 'up', f, roll=20); D('Mark_Chalk', -330, -420, 1, 190, 190, 'up', f, roll=100)
D('Mark_Holes', -978, 30, 170, 420, 210, '+x', f); D('Mark_Blood', -978, 40, 110, 240, 240, '+x', f)                       # they were lined up in a church
D('Mark_Tally', 1222, -2200, 150, 150, 75, '+x', f); K('Bear_30', 1330, -2290, 30, 30, f)                                      # somebody waited in the vestry
D('Poster_Eviction', 980, -40, 190, 150, 225, '-x', f); D('Poster_Juno', 422, -2200, 60, 110, 90, '+x', f)
K('Tape_400', -1500, 960, 96, 10, f, solid=False); D('Mark_Burn', -1500, 700, 1, 700, 700, 'up', f); D('Mark_Burn', 1500, -700, 1, 700, 700, 'up', f)
finish(((-3400, 200), (-3400, -100), (-3400, 480), (-3330, 1300), (-3330, -900), (-3500, 1600)), ((-200, -1200, 400), (-1950, -250, 260)), (-2570, 1720, 4), haze=(.0110, .0070, .0110), turn='turn')
