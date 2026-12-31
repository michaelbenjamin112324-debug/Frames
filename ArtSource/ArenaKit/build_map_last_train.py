"""LAST TRAIN, 64 x 40 m: two trains that never left, in an open station. Small and fast, the same for both teams (mirrored).
Made for speed: the trains are long walls to run along with roofs at 2.6 m to hang from, the track bed between them is
flat and open for the frame grapple, the platform is a ledge to launch off. The layout is its own.
Rebuilds /Game/ArenaKit/Maps/L_LastTrain as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_LastTrain', 107)
shell(3200, 2000, lambda x, y: 'Asphalt_Wet' if abs(y) < 800 else 'Pavers_Dark',
      ['Plaster_Purple_Filthy', 'Plaster_Slate_Filthy', 'Concrete', 'Plaster_Blue_Filthy', 'Concrete_Dark'], ['Wall_Graf_Run', 'Wall_Graf_Niko', 'Concrete_Graf_Static', 'Concrete_Graf_Khz', 'Wall_Graf_Still'],
      ((-1300, -1, 'Neo_Halo', MAGENTA), (1500, -1, 'Neo_Sleep', CYAN), (-1700, 1, 'Neo_Kite', SODIUM), (1300, 1, 'Neo_Noodle', SODIUM)))

def half(S):  # written for the west side, x below zero
    own = 'Metal_' + S.c
    # ---- the ticket hall: three ways out
    f = 'Layout/Ticket hall'
    for y, m in ((-1800, '#'), (-1400, 'D'), (-1000, '#'), (-600, '#'), (-200, '#'), (200, 'D'), (600, '#'), (1000, '#'), (1400, 'D'), (1800, '#')):
        S.K('WallDoor_400x400' if m == 'D' else 'Wall_400x400', -2400, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent=own, Glow='Glow_' + S.c) if m == 'D' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    S.K('CoverWall_200x150', -2690, 200, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink'); S.K('Case_200x200x200', -2650, -1050, 0, 0, f, Surface='Shell_' + S.c); S.K('Vending_100x90x200', -3140, 1050, 0, -90, f); S.K('Vending_100x90x200', -3140, 940, 0, -90, f)
    for y in (-800, -400, 0, 400, 800): S.K('Floor_400x400', -3000, y, 400, 0, f, Surface='Concrete_Dark')
    for y in (-900, -600, 600, 900): S.K('Pillar_400', -2830, y, 0, 0, f)
    S.do(roomlamp, -2990, -200, col=S.col, glow='Glow_' + S.c, power=4.5, yaw=90); S.D('Sten_%s_White' % ('A' if S.west else 'B'), -2900, 0, 1, 420, 420, 'up')
    # ---- the trains: one along the north of the track bed, one along the south, with a gap to cross
    f = 'Layout/Trains'
    for x, y, c in ((-1700, -640, own), (-1090, -640, own), (-1500, 640, 'Metal_Tin'), (-470, 640, 'Metal_Tin')): S.K('Container_600x240x260', x, y, 0, 0, f, Surface=c)
    S.K('Case_100x100x100', -760, -700, 0, 0, f, Surface='Shell_Orange')
    # ---- the track bed between them: open ground, a little cover
    f = 'Layout/Track bed'
    S.K('Barrier_200x110', -1750, -160, 0, 90, f); S.K('Barrier_200x110', -1150, 190, 0, 90, f); S.K('Barrier_200x110', -620, -250, 0, 90, f); S.K('Wall_400x200', -2050, 250, 0, 90, f, Surface='Concrete_Mossy')
    # ---- north lane, the Platform: 2 m up, a roof over half of it
    f = 'Layout/Platform'
    S.K('Ramp_400x400x200', -1800, -1800, 0, 0, f)
    for x in (-1400, -1000, -600, -200): S.K('Block_400x400x200', x, -1800, 0, 0, f, Surface='Concrete_Mossy')
    S.K('CRTStack_200x100x230', -900, -1880, 200, 0, f, Glow='Screen_Bars'); S.K('CoverWall_200x150', -480, -1780, 200, 90, f, Surface='Shell_Purple', Accent=own); S.K('Bench_200', -1300, -1920, 200, 0, f)
    S.K('Wall_400x200', -1500, -1180, 0, 0, f, Surface='Concrete'); S.K('Case_200x200x200', -640, -1180, 0, 0, f, Surface='Shell_Bone'); S.K('Barricade_300x100x130', -2050, -1240, 0, 90, f, Surface='Metal_Tin', Accent=own)
    # ---- south lane, the Arcade: low rooms with a roof you can cross
    f = 'Layout/Arcade'
    building(S, -1600, 1200, 3, 2, 0, ('D##', '...', 'D#', '..'), f, roof='Concrete_Mossy')
    S.K('WallDoor_400x400', -400, 1400, 0, -90, f, Surface='Plaster_Purple_Filthy', Accent='Metal_Purple', Glow='Glow_Purple'); S.K('WallWindow_400x400', -400, 1800, 0, -90, f, Surface='Plaster_Purple_Filthy')
    S.K('Ramp_800x200x400', -2000, 1890, 0, 0, f)
    S.K('Vending_100x90x200', -1100, 1930, 0, 180, f); S.K('Vending_100x90x200', -980, 1930, 0, 180, f); S.K('Server_100x100x220', -700, 1920, 0, 180, f); S.K('Case_160x100x100', -900, 1480, 0, 90, f, Surface='Shell_Coral')
    S.K('CoverWall_200x150', -900, 1600, 400, 90, f, Surface='Shell_Slate', Accent=own); S.K('HVAC_200x200x150', -550, 1800, 400, 0, f)
    for x in (-1400, -600): S.K('Parapet_400x100', x, 1216, 400, 0, f)
    S.do(roomlamp, -1300, 1600, col=MAGENTA if S.west else CYAN, glow='Glow_Coral' if S.west else 'Glow_Cyan', power=13, shadows=True, yaw=0); S.do(roomlamp, -650, 1500, col=PURPLE, glow='Glow_Purple', power=10, yaw=90)
    # ---- things that react
    S.do(pole, -2180, -420, yaw=-60, shadows=True); S.do(walllamp, -1500, -1980, yaw=0, col=COLD, power=18); S.do(fire, -2150, 900); S.do(barrel, -1350, -430); S.do(barrel, -820, 860); S.do(barrel, -2200, -1750); S.do(barrel, -300, -1330)
    S.do(light, -900, 0, 420, S.col, 12, 1200); S.do(light, -700, -1500, 420, MAGENTA if S.west else CYAN, 18, 1200); S.do(light, -1500, 950, 380, PURPLE, 14, 1000)
    K('Neon_Wave' if S.west else 'Neon_Bolt', *S.at(-600, -1978), 480, 0, 'Dressing/Neon', Glow='Glow_Coral' if S.west else 'Glow_Cyan', solid=False)
    for x, y in ((-1450, 100), (-700, -950), (-1950, 1100), (-300, 250), (-2200, -1000)): S.do(loose, x, y)
    # ---- dressing
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2150, 200, 1, 260, 260, 'up', roll=0); S.D('Sten_Hazard_White', -1000, -1540, 1, 1100, 70, 'up'); S.D('Sten_97_White', -900, -1700, 201, 240, 240, 'up')
    for x, y, z, r, k in ((-1700, -900, 660, 80, 1.6), (-700, 200, 640, 92, 1.8), (-2100, 1000, 640, 70, 1.6)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.4), solid=False)
    S.K('Mattress', -2250, 1850, 0, 10, 'Dressing/Camp'); S.K('Belongings', -1950, 1500, 0, 30, 'Dressing/Camp'); S.K('Awning_400x150', -1000, 1180, 330, 180, 'Dressing/Signs')
both('mirror', half)

# =================================================================== the middle line
K('Container_600x240x260', 0, -640, 0, 0, 'Layout/Trains', Surface='Metal_Purple'); K('Sign_400x200', 0, -500, 270, 0, 'Dressing/Signs', Sign='Neo_Fine', solid=False); light(0, -380, 380, (1, .2, .45), 18, 1200)
K('CRTStack_200x100x230', 0, 0, 0, 90, 'Layout/Track bed', Surface='Shell_Purple', Glow='Screen_Hello'); K('CRTStack_200x100x230', 0, 0, 230, 90, 'Layout/Track bed', Surface='Shell_Ink', Glow='Screen_Static'); K('Case_100x100x100', 0, 170, 0, 0, 'Layout/Track bed', Surface='Shell_Orange')
K('CRTStack_200x100x230', 0, 1500, 0, 90, 'Layout/Arcade', Glow='Screen_Bars'); K('CRTStack_200x100x230', 0, -1780, 200, 90, 'Layout/Platform', Glow='Screen_Terminal')
K('Sign_800x400_Legs', 0, 1000, 0, 180, 'Layout/Arcade', Sign='Neo_Orbit'); light(0, 860, 380, SODIUM, 22, 1400); K('Laundry_400', 0, 250, 620, 0, 'Dressing/Cables')
f = 'Stories'
K('Shrine_160', 0, 1978, 0, 180, f); K('Candles', 80, 1900, 0, 20, f, solid=False); K('Bear_30', -90, 1920, 0, 190, f); light(0, 1870, 90, (1, .5, .18), 4, 520, 'Light/Candles'); D('Poster_Missing', 0, 1978, 260, 120, 180, '-y', f)
D('Mark_Drag', 420, 60, 1, 700, 200, 'up', f, roll=4); D('Mark_Chalk', -350, 420, 1, 190, 190, 'up', f, roll=50)
finish(((-2950, 60), (-2950, 420), (-2950, -330), (-3080, 240), (-3080, -170), (-3080, 700)), ((-1000, -1720, 200), (-1250, 1700, 400)), (-2150, 560, -20), haze=(.0085, .0070, .0135))
