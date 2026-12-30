"""HIGH RENT, 80 x 48 m: four tenements tied together by skybridges, streets underneath. One half is the other, turned by 180 degrees.
Lessons taken from the best liked arenas of THE FINALS: different districts in one map, roofs and bridges worth holding,
open streets round them, and, against the usual complaint about tall maps, several ways up everywhere. The layout is its own.
Rebuilds /Game/ArenaKit/Maps/L_HighRent as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_HighRent', 13)
shell(4000, 2400, lambda x, y: 'Asphalt_Wet' if abs(y) > 1500 or abs(x) > 2900 else 'Pavers_Mossy' if abs(x) < 900 and abs(y) < 700 else 'Pavers_Dark',
      ['Plaster_Mint_Filthy', 'Plaster_Slate_Filthy', 'Concrete', 'Plaster_Orange_Filthy', 'Plaster_Bone_Filthy'], ['Wall_Graf_Rent', 'Wall_Graf_Mama', 'Wall_Graf_Who', 'Concrete_Graf_Khz', 'Concrete_Graf_TvHead', 'Wall_Graf_DeadAir'],
      ((-2300, -1, 'Neo_Debt', RED), (600, -1, 'Neo_Fine', (1, .2, .45)), (-600, 1, 'Neo_God', (.5, .15, 1)), (2300, 1, 'Neo_Noodle', SODIUM)))

def tower(S, y0, q, name, neon, col, room, glow):
    """Two floors and a roof, 8 x 8 m, x -1800 to -1000. q: 1 when its street side is north, -1 when it is south."""
    f = 'Layout/' + name; N, So = ('D#', 'W#') if q > 0 else ('#W', '#D')
    building(S, -1800, y0, 2, 2, 0, (N, So, 'D#' if q > 0 else '#D', '#D' if q > 0 else 'D#'), f, roof='Concrete_Dark')
    # upper floor: the door in the west meets the ramp, the ones in the east and towards the other tower meet the bridges
    building(S, -1800, y0, 2, 2, 400, ('WW' if q > 0 else 'DR', 'DR' if q > 0 else 'WW', '#D' if q > 0 else 'D#', 'D#' if q > 0 else '#D'), f, roof=None)
    # the roof, with a slot over the inner ramp
    ry = y0 + 100 if q > 0 else y0 + 700; my = y0 + 600 if q > 0 else y0 + 200; sy = y0 + 300 if q > 0 else y0 + 500
    for x in (-1600, -1200): S.K('Floor_400x400', x, my, 800, 0, f, Surface='Concrete_Mossy'); S.K('Floor_200x400', x, sy, 800, 90, f, Surface='Concrete_Mossy')
    S.K('Ramp_800x200x400', -1400, ry, 400, 180, f)
    for x in (-1600, -1200): S.K('Parapet_400x100', x, y0 + (800 if q > 0 else 0), 800, 0, f)
    S.K('Railing_400', -1794, my, 800, 90, f); S.K('HVAC_200x200x150', -1230, my, 800, 0, f); S.K('Mast_800' if q > 0 else 'Dish_200', -1650, my + q * 80, 800, 30, f)
    # the way up from the street
    ramp = y0 + 600 if q > 0 else y0 + 200
    S.K('Ramp_800x400x400', -2200, ramp, 0, 0, f)
    # inside
    S.K('Server_100x100x220', -1720, y0 + (720 if q > 0 else 80), 0, 0, f); S.K('Case_160x100x100', -1330, y0 + 400, 0, 90, f, Surface='Shell_Slate'); S.K('CoverWall_200x150', -1350, y0 + (560 if q > 0 else 240), 400, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('Mattress', -1690, y0 + 430, 400, 90, 'Dressing/Camp'); S.K('TrashPile_300', -1200, y0 + (790 if q > 0 else 10), 0, 180 if q > 0 else 0, 'Dressing/Trash', s=.6)
    S.do(roomlamp, -1400, y0 + 400, col=room, glow=glow, power=12, yaw=90); S.do(roomlamp, -1400, y0 + (600 if q > 0 else 200), 756, col=SODIUM, power=10, yaw=0)
    # its sign over the street
    out = y0 - 26 if q > 0 else y0 + 826
    S.K('Sign_400x200', -1200, out, 270, 180 if q > 0 else 0, 'Dressing/Signs', Sign=neon, solid=False)
    S.do(light, -1200, out - q * 120, 420, col, 20, 1300); S.K('SignBlade_100x300', -1840, y0 + 400, 440, 0, 'Dressing/Signs', Sign='Neo_Hotel' if q > 0 else 'Neo_Live', solid=False); S.do(light, -1950, y0 + 400, 560, CYAN if q > 0 else MAGENTA, 16, 1000)
    for x, z in ((-1700, 610), (-1450, 610)): S.K('ACUnit_90', x, y0 - 22 if q > 0 else y0 + 822, z + 170, 180 if q > 0 else 0, 'Dressing')

def half(S):  # written for the west team: the tower north and the tower south of its street
    # ---- spawn: a bus yard behind a row of wrecked fronts
    f = 'Layout/Spawn'
    for y, m in ((-2200, '.'), (-1800, '#'), (-1400, 'D'), (-1000, '#'), (-600, '#'), (-200, '#'), (200, 'D'), (600, '#'), (1000, '#'), (1400, '#'), (1800, 'D'), (2200, '#')):
        if m != '.': S.K('WallDoor_400x400' if m == 'D' else 'Wall_400x400', -3000, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent='Metal_' + S.c, Glow='Glow_' + S.c) if m == 'D' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    S.K('Pillar_400', -3000, -2000, 0, 0, f); S.K('Container_600x240x260', -3250, -2000, 0, 90, f, Surface='Metal_' + S.c)
    for y in (200, 1800): S.K('CoverWall_200x150', -3240, y, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('Case_200x200x200', -3230, -1400, 0, 0, f, Surface='Shell_' + S.c); S.K('CarWreck_440x190x140', -3500, 1600, 0, 90, f); S.K('ShackRow_600x240x260', -3850, -1300, 0, -90, f, Sign='Win_Alone')
    for y in (-400, 0, 400): S.K('Floor_400x400', -3800, y, 400, 0, f, Surface='Concrete_Dark')
    for y in (-600, 600): S.K('Pillar_400', -3620, y, 0, 0, f)
    S.do(roomlamp, -3800, 0, col=S.col, glow='Glow_' + S.c, power=5, yaw=90); S.D('Sten_%s_White' % ('A' if S.west else 'B'), -3500, 0, 1, 420, 420, 'up')
    # ---- the towers
    tower(S, -1400, 1, 'Tower north', 'Neo_Pawn', LIME, PURPLE, 'Glow_Purple'); tower(S, 600, -1, 'Tower south', 'Neo_Noodle', SODIUM, SICK, 'Glow_Sick')
    # ---- the skyway at 4 m: along the north between the towers, and a broken one across this side's street
    f = 'Layout/Skyway'
    for x in (-800, -400, 0, 400, 800): S.K('Catwalk_400x400', x, -1200, 400, 0, f)
    for x in (-800, -400, 0, 400, 800): S.K('Railing_400', x, -1394, 400, 0, f)
    for x in (-800, 400, 800): S.K('Railing_400', x, -1006, 400, 0, f)
    for x in (-600, 600): S.K('Pillar_400', x, -1370, 0, 0, f, s=(.8, .8, .94)); S.K('Pillar_400', x, -1030, 0, 0, f, s=(.8, .8, .94))
    S.K('Ramp_800x200x400', -300, -900, 0, 0, f)                                        # up from the square
    S.K('CoverWall_200x150', 250, -1200, 400, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    for y in (-400, 400): S.K('Catwalk_400x400', -1600, y, 400, 0, f); S.K('Railing_400', -1794, y, 400, 90, f)
    S.K('Railing_400', -1406, -400, 400, 90, f)
    # ---- the square: a dead garden round the pay machine
    f = 'Layout/Square'
    S.K('Planter_400x200x100', -560, -380, 0, 30, f); S.K('Shrub_Row_400', -560, -380, 82, 30, 'Dressing/Plants', s=.6, Leaf='Leaf_Shrub_Dry'); S.K('Tree_Small', -560, -380, 82, 80, 'Dressing/Plants', Leaf='Leaf_Shrub_Dry')
    S.K('Barrier_200x110', -760, 260, 0, 90, f); S.K('Case_200x200x200', -380, 330, 0, 12, f, Surface='Shell_' + S.c); S.K('CoverWall_200x150', -1150, 0, 0, 90, f, Surface='Shell_Bone', Accent='Metal_' + S.c)
    # ---- the street in front of the towers, and the two back streets
    f = 'Layout/Streets'
    S.K('CarWreck_440x190x140', -2150, 60, 0, 20, f); S.K('Barricade_300x100x130', -2600, -300, 0, 90, f); S.K('Case_200x200x200', -2620, 760, 0, 0, f, Surface='Shell_Blue')
    S.K('ShackRow_600x240x260', -2300, -2250, 0, 0, f, Sign='Win_Argue'); S.K('Barricade_300x100x130', -1500, -1900, 0, 90, f); S.K('CarWreck_440x190x140', -500, -2050, 0, 8, f); S.K('Barrier_200x110', -900, -1620, 0, 90, f); S.K('Container_600x240x260', 550, -1800, 0, 0, f, Surface='Metal_Rust')
    S.K('Case_100x100x100', 190, -1800, 0, 0, f, Surface='Shell_Orange'); S.K('Case_160x100x100', -2250, 1700, 0, 90, f, Surface='Shell_Purple')
    S.K('BoardLegs_800x100', -1700, 2000, 0, 0, f); S.K('WallRun_800x400', -1700, 2000, 100, 0, f, Sign='Board_Chevron', Accent='Metal_Orange')
    # ---- things that react
    S.do(pole, -2520, 330, yaw=-90, shadows=True); S.do(pole, -760, -760, yaw=-30, shadows=True, power=30); S.do(walllamp, -1100, -2380, yaw=0); S.do(walllamp, 1300, -2380, yaw=0, col=COLD, power=18); S.do(walllamp, -2500, -2380, yaw=0)
    S.do(fire, -900, 560); S.do(fire, -2600, -1700); S.do(barrel, -1900, -200); S.do(barrel, -1950, -260); S.do(barrel, -1120, -300); S.do(barrel, 120, -2000); S.do(barrel, -2800, 950); S.do(barrel, -930, -1250, 400)
    S.do(fusebox, -700, -2378, yaw=0, pool=(*S.at(-700, -2200), 0))
    for x, y in ((-2050, -350), (-1200, 200), (-600, 700), (-300, -1650), (-2700, 1500), (-1500, -1700)): S.do(loose, x, y)
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2750, 200, 1, 260, 260, 'up', roll=0); S.D('Sten_Crosses_White', -2300, 300, 1, 700, 700, 'up')
    for x, y, z, r, k in ((-2300, -1500, 700, 80, 1.6), (-600, -1700, 700, 85, 1.6), (-700, -300, 830, 60, 2.0), (-2300, 1600, 700, 95, 1.6)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.5), solid=False)
    S.K('Laundry_400', -1000, 0, 760, 90, 'Dressing/Cables'); S.K('Laundry_400', -1400, -1700, 660, 0, 'Dressing/Cables'); S.K('Tent_200', -2700, -2150, 0, 60, 'Dressing/Camp', Rubber='Bedding'); S.K('Tarp_400x300', -2250, -1970, 0, 0, 'Dressing/Camp')
both('turn', half)

f = 'Layout/Square'
K('Block_400x400x200', 0, 0, 0, 0, f, Surface='Concrete_Dark'); K('Vending_100x90x200', 0, 50, 200, 0, f); K('Vending_100x90x200', 0, -50, 200, 180, f); K('Ramp_400x400x200', -400, 0, 0, 0, f); K('Ramp_400x400x200', 400, 0, 0, 180, f)
light(0, 0, 520, SICK, 20, 1300); D('Sten_97_White', 0, 330, 1, 260, 260, 'up')
# =================================================================== who was here
f = 'Stories'
K('Belongings', -2450, 1050, 0, 20, f); K('Belongings', -2380, 1330, 0, 120, f); D('Poster_Eviction', -1822, 800, 130, 90, 130, '-x', f, depth=10)       # put out of the south tower this week
K('Shrine_160', 760, -2378, 0, 0, f); K('Candles', 850, -2300, 0, 20, f, solid=False); light(760, -2290, 90, (1, .5, .18), 4, 520, 'Light/Candles'); D('Graf_Niko', 760, -2378, 270, 240, 240, '+y', f)
D('Mark_Chalk', -950, -780, 1, 190, 190, 'up', f, roll=70); D('Mark_Blood', -960, -790, 1, 230, 230, 'up', f)                                               # off the skybridge
K('Bear_30', -820, -1330, 400, 40, f); D('Poster_Juno', 1822, 950, 190, 120, 180, '+x', f); D('Poster_Juno', -3022, -600, 190, 120, 180, '-x', f)
D('Mark_Holes', 1500, 2378, 160, 420, 210, '-y', f); D('Mark_Blood', 1500, 2378, 110, 240, 240, '-y', f); D('Mark_Drag', 1420, 2180, 1, 520, 180, 'up', f, roll=70)
finish(((-3780, 0), (-3780, 300), (-3780, -300), (-3650, 150), (-3650, -150), (-3780, 800)), ((-600, -1200, 400), (-1430, 680, 800)), (-2850, 1250, -4), haze=(.0085, .0105, .0095), turn='turn')
