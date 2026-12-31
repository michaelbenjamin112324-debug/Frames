"""DRY DOCK, 72 x 48 m: a ship broken in two on a drained dock. One half is the other, turned by 180 degrees.
Made for the ledge moves: almost everything in the middle is 2 m or 2.6 m high, too high to see over and low enough to
hang from, look across and launch off. Bots keep to the ground, so every edge is yours. The layout is its own.
Rebuilds /Game/ArenaKit/Maps/L_DryDock as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_DryDock', 83)
shell(3600, 2400, lambda x, y: 'Asphalt_Wet' if abs(y) < 1200 else 'Concrete_Dark',
      ['Concrete', 'Plaster_Slate_Filthy', 'Plaster_Blue_Filthy', 'Plaster_Bone_Filthy', 'Concrete_Dark'], ['Wall_Graf_Water', 'Wall_Graf_Khz', 'Concrete_Graf_Tags', 'Concrete_Graf_NoSignal', 'Wall_Graf_Run'],
      ((-1900, -1, 'Neo_Halo', MAGENTA), (1700, -1, 'Neo_Fine', (1, .2, .45)), (-1700, 1, 'Neo_Kite', SODIUM), (1900, 1, 'Neo_Orbit', PURPLE)))

def half(S):  # written for the west team; the north lane is an open quay on its side and a workshop on the far side
    hull, own = 'Metal_Rust' if S.west else 'Metal_Blue', 'Metal_' + S.c
    # ---- spawn: the gatehouse, four ways out
    f = 'Layout/Spawn'
    for y, m in ((-2200, '#'), (-1800, 'D'), (-1400, '#'), (-1000, '#'), (-600, 'D'), (-200, '#'), (200, '#'), (600, 'D'), (1000, '#'), (1400, '#'), (1800, 'D'), (2200, '#')):
        S.K('WallDoor_400x400' if m == 'D' else 'Wall_400x400', -2700, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent=own, Glow='Glow_' + S.c) if m == 'D' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    for y in (-600, 600): S.K('CoverWall_200x150', -2980, y, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('Case_200x200x200', -3060, -1560, 0, 0, f, Surface='Shell_' + S.c); S.K('Case_200x200x200', -3060, 1560, 0, 0, f, Surface='Shell_Slate'); S.K('Vending_100x90x200', -3540, -900, 0, -90, f)
    for y in (-200, 200): S.K('Floor_400x400', -3400, y, 400, 0, f, Surface='Concrete_Dark')
    for y in (-400, 400): S.K('Pillar_400', -3210, y, 0, 0, f)
    S.do(roomlamp, -3400, 0, col=S.col, glow='Glow_' + S.c, power=5, yaw=90); S.D('Sten_%s_White' % ('A' if S.west else 'B'), -3150, -1050, 1, 420, 420, 'up')
    # ---- the middle, the Wreck: half a ship. Deck at 2 m, cargo on it, and a gangway over the break
    f = 'Layout/Wreck'
    for x in (-1000, -600):
        for y in (-200, 200): S.K('Block_400x400x200', x, y, 0, 0, f, Surface='Concrete_Mossy')
    S.K('Ramp_400x400x200', -1400, 200, 0, 0, f)
    S.K('Container_600x240x260', -700, -210, 200, 0, f, Surface=hull); S.K('Catwalk_400x400', -200, 0, 460, 0, f, Accent='Metal_Orange'); S.K('Railing_400', -200, -196, 460, 0, f, Accent='Metal_Orange')
    S.K('Case_100x100x100', -340, 330, 0, 0, f, Surface='Shell_Orange')                    # a step up to the deck from the break
    S.K('CoverWall_200x150', -930, 250, 200, 90, f, Surface='Shell_Slate', Accent=own)
    S.K('Server_100x100x220', -1130, -330, 200, 0, f)
    S.K('CRTStack_200x100x230', -200, -520, 0, 90, f, Surface='Shell_Slate', Glow='Screen_Terminal')
    # ---- both sides of the wreck, the Slips: low walls to hang from
    f = 'Layout/Slips'
    for x, y, r in ((-1500, -760, 90), (-750, -900, 0), (-1750, 520, 90), (-700, 860, 0)): S.K('Wall_400x200', x, y, 0, r, f, Surface='Concrete' if r else 'Concrete_Mossy')
    S.K('Container_600x240x260', -2200, -60, 0, 90, f, Surface=own); S.K('Case_160x100x100', -2010, 60, 0, 90, f, Surface='Shell_Slate')
    S.K('CarWreck_440x190x140', -1950, 1000, 0, 70, f); S.K('Barricade_300x100x130', -2150, -820, 0, 90, f, Surface='Metal_Tin', Accent=own)
    S.K('Barrier_200x110', -230, 780, 0, 90, f)
    # ---- boards between the slips and the quay: a wall run on either side of each
    for x, m in ((-1900, 'Board_Chevron'), (-500, 'Neo_Orbit' if S.west else 'Neo_Kite')): S.K('BoardLegs_800x100', x, -1240, 0, 0, 'Layout/Boards'); S.K('WallRun_800x400', x, -1240, 100, 0, 'Layout/Boards', Sign=m, Accent='Metal_Orange')
    # ---- north lane, west half: the Quay, 2 m up, with a street below its edge
    f = 'Layout/Quay'
    S.K('Ramp_400x400x200', -2400, -2200, 0, 0, f)
    for x in (-2000, -1600, -1200, -800, -400): S.K('Block_400x400x200', x, -2200, 0, 0, f, Surface='Concrete_Mossy')
    S.K('Container_600x240x260', -1400, -2270, 200, 0, f, Surface='Metal_Rust'); S.K('CoverWall_200x150', -560, -2200, 200, 90, f, Surface='Shell_Slate', Accent=own); S.K('Case_100x100x100', -1900, -2320, 200, 10, f, Surface='Shell_Orange')
    S.K('Ramp_400x400x200', 0, -2200, 0, 180, f)
    S.K('Container_600x240x260', -1500, -1680, 0, 0, f, Surface='Metal_Tin'); S.K('Barrier_200x110', -2250, -1650, 0, 90, f); S.K('Case_200x200x200', -640, -1680, 0, 0, f, Surface='Shell_Bone')
    # ---- north lane, east half: the Paint Shop. Two rooms and a roof
    f = 'Layout/Paint shop'
    building(S, 400, -2400, 4, 2, 0, ('....', '#DD#', 'DW', 'DW'), f, roof='Concrete_Mossy')
    S.K('WallDoor_400x400', 1200, -1800, 0, 90, f, Surface='Plaster_Blue_Filthy', Accent='Metal_Ink', Glow='Glow_Cyan'); S.K('Wall_400x400', 1200, -2200, 0, 90, f, Surface='Wall_Graf_Water')
    S.K('Ramp_800x400x400', 1800, -1390, 0, 180, f); S.K('Floor_400x400', 1200, -1390, 400, 0, f, Surface='Concrete_Dark'); S.K('Pillar_400', 1040, -1230, 0, 0, f); S.K('Pillar_400', 1360, -1230, 0, 0, f)
    for x in (600, 1600): S.K('Parapet_400x100', x, -1616, 400, 0, f)
    S.K('HVAC_200x200x150', 1150, -2100, 400, 0, f); S.K('CoverWall_200x150', 620, -1900, 400, 90, f, Surface='Shell_Slate', Accent=own)
    S.K('Case_160x100x100', 760, -2200, 0, 90, f, Surface='Shell_Coral'); S.K('Server_100x100x220', 1290, -2330, 0, 0, f); S.K('Case_160x100x100', 1830, -1720, 0, 20, f, Surface='Shell_Orange')
    S.K('Case_200x200x200', 2250, -2230, 0, 0, f, Surface='Shell_Mint')
    S.do(roomlamp, 800, -2000, col=CYAN, glow='Glow_Cyan', power=12, shadows=True, yaw=90); S.do(roomlamp, 1600, -2000, col=SODIUM, power=11, yaw=0)
    # ---- things that react
    S.do(pole, -2350, 420, yaw=-90, shadows=True); S.do(walllamp, -900, -2380, yaw=0); S.do(walllamp, -2150, -2380, yaw=0, col=COLD, power=18); S.do(fire, -1250, 640); S.do(fire, -2450, -1300)
    S.do(barrel, -1080, -640); S.do(barrel, -1150, -1540); S.do(barrel, -2060, -260); S.do(barrel, 1880, -1080); S.do(barrel, -420, -560)
    S.do(fusebox, -2300, 2378, yaw=180, pool=(*S.at(-2300, 2180), 0))
    S.do(light, -200, 0, 400, SODIUM if S.west else CYAN, 20, 1300); S.do(light, -1000, 700, 380, S.col, 12, 1000); S.do(light, -800, -1900, 420, (1, .2, .45), 14, 1100)
    K('Neon_Wave' if S.west else 'Neon_Bolt', *S.at(-1700, -2378), 560, S.yaw(0), 'Dressing/Neon', Glow='Glow_Cyan' if S.west else 'Glow_Coral', solid=False)
    for x, y in ((-1300, -1000), (-2450, 100), (-450, 650), (900, -1950), (-1900, 1500), (-300, -1450)): S.do(loose, x, y)
    # ---- dressing
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2480, -600, 1, 260, 260, 'up', roll=0); S.D('Sten_Hazard_White', -1200, -1960, 1, 700, 80, 'up'); S.D('Sten_Hazard_White', -800, 460, 1, 700, 80, 'up')
    for x, y, z, r, k in ((-1700, -1500, 660, 85, 1.6), (-1700, 300, 700, 75, 1.7), (-300, 0, 760, 95, 2.2)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.5), solid=False)
    S.K('Tent_200', -2420, 2150, 0, 30, 'Dressing/Camp', Rubber='Bag_Blue'); S.K('Mattress', -2200, 2300, 0, 0, 'Dressing/Camp'); S.K('Belongings', 1650, -2300, 0, 180, 'Dressing/Camp')
    S.K('Tarp_400x300', -2050, 1650, 0, 0, 'Dressing/Camp', Rubber='Cloth_Plain_' + ('Slate' if S.west else 'Coral'))
both('turn', half)
K('Mast_800', 0, 0, 0, 0, 'Layout/Wreck', Accent='Metal_Orange'); D('Mark_Drag', 0, 300, 1, 900, 300, 'up', 'Stories', roll=20); D('Mark_Burn', 60, -240, 1, 420, 420, 'up', 'Stories')
K('Candles', 60, 90, 0, 20, 'Stories', solid=False); K('Bear_30', -70, 80, 0, 190, 'Stories'); light(0, 90, 80, (1, .5, .18), 4, 520, 'Light/Candles')
finish(((-3300, -100), (-3300, 150), (-3300, -1130), (-3300, 1080), (-3420, -1300), (-3420, 1250)), ((-900, -2130, 200), (1500, -1800, 400)), (-2350, 1300, -24), haze=(.0070, .0092, .0130), turn='turn')
