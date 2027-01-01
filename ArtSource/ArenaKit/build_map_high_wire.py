"""HIGH WIRE, 80 x 48 m: a show for the towers that look down on it. A stage in the middle, four metres up under the cameras, a bridge
from it to a roof on either side, and chains of boards along both lanes that carry a runner from spawn to stage without touching the
ground. Each team has a glass house on one side and a stack of containers on the other (turned by 180 degrees). The layout is its own;
the ideas behind it, verticality and wall runs that link up, are what people praise in The Finals and Titanfall 2.
Rebuilds /Game/ArenaKit/Maps/L_HighWire as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_HighWire', 211)
shell(4000, 2400, lambda x, y: 'Pavers_Dark' if abs(x) < 800 and abs(y) < 800 else 'Asphalt_Wet',
      ['Plaster_Slate_Filthy', 'Concrete_Dark', 'Plaster_Purple_Filthy', 'Concrete', 'Plaster_Blue_Filthy'], ['Wall_Graf_Glitch', 'Wall_Graf_Cat', 'Wall_Graf_Grin', 'Concrete_Graf_Fly', 'Wall_Graf_Hand', 'Wall_Graf_Nine'],
      ((-1500, -1, 'Neo_Orbit', CYAN), (1500, -1, 'Neo_Kite', MAGENTA), (-1500, 1, 'Neo_Halo', MAGENTA), (1500, 1, 'Neo_Sleep', CYAN)))

def half(S):  # written for the west team
    own = 'Metal_' + S.c; neon = CYAN if S.west else MAGENTA; tube = 'Glow_Cyan' if S.west else 'Glow_Coral'
    # ---- spawn: the green room, four ways out
    f = 'Layout/Spawn'
    for y, m in ((-2200, '#'), (-1800, 'D'), (-1400, '#'), (-1000, '#'), (-600, 'D'), (-200, '#'), (200, '#'), (600, 'D'), (1000, '#'), (1400, '#'), (1800, 'D'), (2200, '#')):
        S.K('WallDoor_400x400' if m == 'D' else 'Wall_400x400', -3000, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent=own, Glow='Glow_' + S.c) if m == 'D' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    for y in (-600, 600): S.K('CoverWall_200x150', -3290, y, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('Case_200x200x200', -3380, -1560, 0, 0, f, Surface='Shell_' + S.c); S.K('Case_200x200x200', -3380, 1560, 0, 0, f, Surface='Shell_Slate'); S.K('Vending_100x90x200', -3940, -900, 0, -90, f)
    for y in (-200, 200): S.K('Floor_400x400', -3800, y, 400, 0, f, Surface='Concrete_Dark')
    for y in (-400, 400): S.K('Pillar_400', -3610, y, 0, 0, f)
    S.do(roomlamp, -3800, 0, col=S.col, glow='Glow_' + S.c, power=5, yaw=90); S.D('Sten_%s_White' % ('A' if S.west else 'B'), -3480, -1050, 1, 420, 420, 'up')
    # ---- the middle, the Stage: 4 m up, a ramp from either side, cameras and screens above
    f = 'Layout/Stage'
    for y in (-200, 200): S.K('Block_400x400x400', -200, y, 0, 0, f, Surface='Concrete_Dark')
    S.K('Ramp_800x400x400', -800, 200, 0, 0, f, Accent='Metal_Orange'); S.K('Parapet_400x100', -396, -200, 400, 90, f)
    S.K('CoverWall_200x150', -190, 250, 400, 90, f, Surface='Shell_Ink', Accent=own); S.K('CRTStack_200x100x230', -560, -470, 0, 0, f, Surface='Shell_Purple', Glow='Screen_Bars')
    S.K('Case_200x200x200', -540, -180, 0, 0, f, Surface='Shell_Ink')                      # a step up for those who will not take the ramp
    # ---- the bridge from the stage to the roof of the glass house
    f = 'Layout/Bridge'
    for y in (-600, -1000, -1400): S.K('Catwalk_400x400', -200, y, 400, 0, f, Accent='Metal_Orange'); S.K('Railing_400', -396, y, 400, 90, f, Accent='Metal_Orange')
    for y in (-780, -1220): S.K('Pillar_400', -30, y, 0, 0, f)
    # ---- the glass house: two rooms and a roof
    f = 'Layout/Glass house'
    building(S, -1600, -2400, 4, 2, 0, ('....', 'DGGD', '#D', 'GW'), f, roof='Concrete_Dark')
    S.K('WallDoor_400x400', -800, -1800, 0, 90, f, Surface='Plaster_Purple_Filthy', Accent='Metal_Ink', Glow=tube); S.K('WallWindow_400x400', -800, -2200, 0, 90, f, Surface='Plaster_Purple_Filthy')
    S.K('Ramp_800x200x400', -2000, -2290, 0, 0, f); S.K('Parapet_400x100', -1400, -1616, 400, 0, f); S.K('Parapet_400x100', -600, -1616, 400, 0, f)
    S.K('HVAC_200x200x150', -1050, -2120, 400, 0, f); S.K('CoverWall_200x150', -560, -1950, 400, 90, f, Surface='Shell_Slate', Accent=own); S.K('Mast_800', -1480, -2280, 400, 0, f, Accent='Metal_Coral')
    S.K('Case_160x100x100', -1240, -2180, 0, 90, f, Surface='Shell_Coral'); S.K('Server_100x100x220', -690, -2330, 0, 0, f); S.K('Vending_100x90x200', -250, -2330, 0, 0, f); S.K('Case_160x100x100', -420, -1900, 0, 20, f, Surface='Shell_Mint')
    S.do(roomlamp, -1200, -2000, col=neon, glow=tube, power=13, shadows=True, yaw=90); S.do(roomlamp, -400, -2000, col=PURPLE, glow='Glow_Purple', power=11, yaw=0)
    # ---- the boards: run one, jump to the next. North lane to the bridge, south lane to the stage
    f = 'Layout/Boards'
    for x, y, m in ((-2300, -1240, 'Board_Chevron'), (-1300, -800, 'Neo_Orbit' if S.west else 'Neo_Kite'), (-2300, 820, 'Neo_Halo' if S.west else 'Neo_Sleep'), (-1300, 1260, 'Board_Chevron')):
        S.K('BoardLegs_800x100', x, y, 0, 0, f); S.K('WallRun_800x400', x, y, 100, 0, f, Sign=m, Accent='Metal_Orange')
    # ---- the stack: containers to climb, with a seat at the top
    f = 'Layout/Stack'
    S.K('Container_600x240x260', -1800, 2140, 0, 0, f, Surface='Metal_Rust'); S.K('Container_600x240x260', -1060, 1960, 0, 90, f, Surface=own); S.K('Container_600x240x260', -520, 2200, 0, 0, f, Surface='Metal_Purple'); S.K('Container_600x240x260', -640, 2200, 260, 0, f, Surface='Metal_Blue' if S.west else 'Metal_Coral')
    S.K('Case_200x200x200', -1390, 2250, 0, 0, f, Surface='Shell_Orange'); S.K('Case_100x100x100', -1390, 2080, 0, 0, f, Surface='Shell_Bone'); S.K('Case_200x200x200', -430, 1740, 0, 10, f, Surface='Shell_Bone')
    # ---- the open ground
    f = 'Layout/Ground'
    S.K('Container_600x240x260', -2150, -160, 0, 90, f, Surface='Metal_Tin'); S.K('Case_160x100x100', -1960, 40, 0, 90, f, Surface='Shell_Slate'); S.K('CarWreck_440x190x140', -1500, 250, 0, 60, f); S.K('Barrier_200x110', -1500, -330, 0, 90, f)
    S.K('Barricade_300x100x130', -2650, 1400, 0, 90, f, Surface='Metal_Tin', Accent=own); S.K('Barrier_200x110', -820, 820, 0, 90, f); S.K('Wall_400x200', -700, 1420, 0, 90, f, Surface='Concrete_Mossy'); S.K('Planter_400x100x100', -1700, -1560, 0, 0, f); S.K('Barrier_200x110', -2620, -1500, 0, 90, f); S.K('CoverWall_200x150', -900, -560, 0, 90, f, Surface='Shell_Slate', Accent=own)
    # ---- things that react
    S.do(pole, -2640, 260, yaw=-90, shadows=True); S.do(walllamp, -2400, -2380, yaw=0); S.do(walllamp, -2200, 2380, yaw=180, col=COLD, power=18); S.do(fire, -1800, 620)
    S.do(barrel, -2420, -420); S.do(barrel, -1060, 420); S.do(barrel, -1480, 1700); S.do(barrel, -1720, -1900); S.do(barrel, -260, 1500); S.do(fusebox, -2500, 2378, yaw=180, pool=(*S.at(-2500, 2180), 0))
    S.do(light, -700, -350, 380, neon, 20, 1300); S.do(light, -1300, -1050, 420, MAGENTA if S.west else CYAN, 20, 1300); S.do(light, -1800, 1040, 420, PURPLE, 18, 1300); S.do(light, -2150, 350, 380, S.col, 12, 1100)
    K('Neon_Bolt' if S.west else 'Neon_Wave', *S.at(-2300, -2378), 560, S.yaw(0), 'Dressing/Neon', Glow=tube, solid=False)
    for x, y in ((-1900, -950), (-2700, 100), (-650, 1000), (-900, -1900), (-2100, 1700), (-500, 120)): S.do(loose, x, y)
    # ---- dressing: murals where a runner comes past, cables between the lamps
    S.D('Graf_Runner', -1800, 2016, 130, 480, 240, '-y'); S.D('Graf_Loud', -2018, -160, 130, 480, 240, '+x'); S.D('Graf_Wake', -396 - 6, -200, 205, 380, 190, '-x')
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2780, -600, 1, 260, 260, 'up', roll=0); S.D('Sten_Hazard_White', -200, -396, 401, 360, 60, 'up'); S.D('Sten_Hazard_White', -1200, 400, 1, 760, 70, 'up')
    for x, y, z, r, k in ((-2200, -1000, 660, 85, 1.6), (-1900, 1000, 700, 75, 1.7), (-900, 0, 860, 95, 2.2)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.5), solid=False)
    S.K('Tent_200', -2720, 2150, 0, 30, 'Dressing/Camp', Rubber='Bag_Blue'); S.K('Tarp_400x300', -2250, 1560, 0, 0, 'Dressing/Camp', Rubber='Cloth_Plain_' + ('Slate' if S.west else 'Coral'))
    # ---- the show: screens that hang over the stage, a camera drone
    S.K('Screen_300x170', -420, 0, 760, 90, 'Dressing/Show', s=1.9, solid=False, Sign='Screen_Hello'); S.K('Screen_300x170', 0, -420, 760, 180, 'Dressing/Show', s=1.9, solid=False, Sign='Screen_Bars')
both('turn', half)
N('Holo_300x400', 0, 0, 640, 0, 'Dressing/Show', s=1.2, Holo='Holo_Tatt', Glow='Glow_Coral'); light(0, 0, 640, (1, .2, .5), 26, 1500); D('Graf_Glitch', 0, 0, 401, 620, 310, 'up', 'Paint', roll=90)
N('Mil_Drone', -900, 0, 980, 0, 'Dressing/Show', s=1.1, speed=200, span=900, Surface='Metal_Gun', Glow='Glow_Coral', Accent='Metal_Orange')
finish(((-3650, -100), (-3650, 150), (-3650, -1130), (-3650, 1080), (-3780, -1300), (-3780, 1250)), ((-200, -230, 400), (-900, -1850, 400)), (-2700, 430, -4), haze=(.0095, .0070, .0150), turn='turn')
