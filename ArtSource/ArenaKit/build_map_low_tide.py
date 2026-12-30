"""LOW TIDE, 64 x 40 m: a night market beside a flooded road. Small, fast, three lanes, the same for both teams (mirrored).
Lessons taken from Black Ops 3's best liked maps: an open middle with cover, a narrow covered lane on one side,
a wall-run flank on the other, and short walks to the fight. The layout is its own.
Rebuilds /Game/ArenaKit/Maps/L_LowTide as a whole: changes made by hand are lost."""
import sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) if '__file__' in globals() else None
import street; importlib.reload(street)
from street import *
begin('L_LowTide', 41)
# the flooded road: the wet asphalt with the water standing higher
if 'Asphalt_Flood' not in MI:
    FLOOD = MI['Asphalt_Wet'].rsplit('/', 1)[0] + '/MI_AK_Asphalt_Flood'; EAL.duplicate_asset(MI['Asphalt_Wet'], FLOOD); MI['Asphalt_Flood'] = FLOOD
m = unreal.load_asset(MI['Asphalt_Flood']); L = unreal.MaterialEditingLibrary; low = L.get_material_instance_scalar_parameter_value(unreal.load_asset(MI['Asphalt_Wet']), 'PuddleLevel'); print('puddle level before', low)
L.set_material_instance_scalar_parameter_value(m, 'PuddleLevel', low + .14); L.set_material_instance_scalar_parameter_value(m, 'Wet', 1.0); EAL.save_loaded_asset(m)
shell(3200, 2000, lambda x, y: 'Asphalt_Flood' if y > 700 else 'Pavers_Dark',
      ['Plaster_Bone_Filthy', 'Plaster_Blue_Filthy', 'Concrete', 'Plaster_Slate_Filthy', 'Plaster_Mint_Filthy'], ['Wall_Graf_Water', 'Wall_Graf_Khz', 'Wall_Graf_Who', 'Concrete_Graf_Tags', 'Concrete_Graf_NoSignal'],
      ((-1300, -1, 'Neo_Noodle', SODIUM), (1500, -1, 'Neo_Fine', (1, .2, .45)), (-1700, 1, 'Neo_God', (.5, .15, 1)), (1300, 1, 'Neo_Debt', RED)))

def half(S):  # written for the west side, x below zero
    # ---- the wall in front of the spawn: three ways out
    f = 'Layout/Spawn'
    for y, m in ((-1800, 'Wall'), (-1400, 'Door'), (-1000, 'Wall'), (-600, 'Wall'), (-200, 'Wall'), (200, 'Door'), (600, 'Wall'), (1000, 'Wall')):
        S.K('WallDoor_400x400' if m == 'Door' else 'Wall_400x400', -2400, y, 0, 90, f, **(dict(Surface='Plaster_Bone_Filthy', Accent='Metal_' + S.c, Glow='Glow_' + S.c) if m == 'Door' else dict(Surface=street.rnd.choice(street.PAL + street.GRAF))))
    S.K('Container_600x240x260', -2560, 1420, 0, 90, f, Surface='Metal_' + S.c); S.K('Pillar_400', -2400, 1200, 0, 0, f)
    S.K('CoverWall_200x150', -2690, 200, 0, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink'); S.K('Case_200x200x200', -2620, -1000, 0, 0, f, Surface='Shell_' + S.c); S.K('ShackRow_600x240x260', -3040, 1500, 0, -90, f, Sign='Win_Alone')
    for y in (-800, -400, 0, 400, 800): S.K('Floor_400x400', -3000, y, 400, 0, f, Surface='Concrete_Dark')
    for y in (-900, -600, 0, 600, 900): S.K('Pillar_400', -2830, y, 0, 0, f)
    S.do(roomlamp, -2990, -200, col=S.col, glow='Glow_' + S.c, power=4.5, yaw=90)
    S.D('Sten_%s_White' % ('A' if S.west else 'B'), -2900, 0, 1, 420, 420, 'up')
    # ---- north lane, the Underpass: a low hall you can also cross on the roof
    f = 'Layout/Underpass'
    for x, m in ((-1000, 'Wall'), (-600, 'Window'), (-200, 'Door')): S.K({'Wall': 'Wall_400x400', 'Window': 'WallWindow_400x400', 'Door': 'WallDoor_400x400'}[m], x, -1200, 0, 0, f, Surface='Plaster_Blue_Filthy' if m != 'Wall' else 'Wall_Graf_Water', **(dict(Accent='Metal_Ink', Glow='Glow_Cyan') if m == 'Door' else {}))
    S.K('Wall_400x400', -1200, -1800, 0, 90, f, Surface='Concrete'); S.K('WallDoor_400x400', -1200, -1400, 0, 90, f, Surface='Plaster_Blue_Filthy', Accent='Metal_Ink', Glow='Glow_Cyan'); S.K('Pillar_400', -1200, -1200, 0, 0, f)
    for x in (-1000, -600, -200):
        for y in (-1800, -1400): S.K('Floor_400x400', x, y, 400, 0, f, Surface='Concrete_Mossy')
    S.K('Ramp_800x400x400', -1600, -1800, 0, 0, f); S.K('Railing_400', -1000, -1206, 400, 0, f); S.K('Parapet_400x100', -200, -1216, 400, 0, f)
    S.K('HVAC_200x200x150', -700, -1650, 400, 0, f); S.K('CoverWall_200x150', -320, -1420, 400, 90, f, Surface='Shell_Slate', Accent='Metal_' + S.c)
    S.K('Server_100x100x220', -780, -1860, 0, 0, f); S.K('Server_100x100x220', -680, -1860, 0, 0, f); S.K('Case_160x100x100', -520, -1350, 0, 90, f, Surface='Shell_' + S.c); S.K('Case_100x100x100', -930, -1300, 0, 12, f, Surface='Shell_Slate')
    S.do(roomlamp, -600, -1600, col=CYAN if S.west else MAGENTA, glow='Glow_Cyan' if S.west else 'Glow_Coral', power=12, shadows=True, yaw=0)
    # ---- the middle, the Market: stalls round a raised stage
    f = 'Layout/Market'
    S.K('Ramp_400x400x200', -400, -200, 0, 0, f); S.K('CoverWall_200x150', -110, -200, 200, 90, f, Surface='Shell_' + S.c, Accent='Metal_Ink')
    S.K('ShackRow_600x240x260', -1250, -330, 0, 90, f, Sign='Win_Argue', Accent='Metal_' + S.c); S.K('ShackRow_600x240x260', -950, 540, 0, 0, f, Surface='Metal_Tin', Accent='Metal_Rust', Sign='Win_Tv')
    S.K('Barricade_300x100x130', -1900, -620, 0, 90, f); S.K('CarWreck_440x190x140', -1800, 480, 0, 80, f); S.K('Barrier_200x110', -520, -800, 0, 0, f); S.K('Vending_100x90x200', -610, 470, 0, 0, f)
    S.K('Tarp_400x300', -960, 270, 0, 0, 'Dressing/Camp', Rubber='Cloth_Plain_' + ('Slate' if S.west else 'Coral')); S.K('Tent_200', -1960, -980, 0, 40, 'Dressing/Camp', Rubber='Bag_Blue'); S.K('Mattress', -1800, -1080, 0, 10, 'Dressing/Camp')
    S.do(pole, -1660, 60, yaw=-60, shadows=True); S.do(fire, -1500, -900); S.do(barrel, -830, -190); S.do(barrel, -1560, 330); S.do(barrel, -2150, 700)
    # ---- south lane, the Tide: flooded road with boards to run along. The fuse boxes put the water under current
    f = 'Layout/Tide'
    for x, m in ((-1800, 'Neo_Live'), (-600, 'Board_Hiss')): S.K('BoardLegs_800x100', x, 900, 0, 0, f); S.K('WallRun_800x400', x, 900, 100, 0, f, Sign='Board_Chevron' if x < -1000 else m, Accent='Metal_Orange')
    S.K('Container_600x240x260', -820, 1480, 0, 0, f, Surface='Metal_Blue' if S.west else 'Metal_Rust'); S.K('Case_100x100x100', -1190, 1480, 0, 0, f, Surface='Shell_Orange')
    S.K('Barricade_300x100x130', -1650, 1260, 0, 90, f, Surface='Metal_Tin', Accent='Metal_' + S.c); S.K('Case_160x100x100', -2050, 1820, 0, 0, f, Surface='Shell_Slate'); S.K('Barrier_200x110', -230, 1800, 0, 90, f)
    S.do(fusebox, -1350, 1978, yaw=180, pool=(*S.at(-1350, 1780), 0)); S.do(walllamp, -1900, 1980, yaw=180); S.do(barrel, -480, 1300); S.do(barrel, -1720, 1880)
    K('Neon_Bolt' if S.west else 'Neon_Wave', *S.at(-700, 1978), 270, 180, 'Dressing/Neon', Glow='Glow_Cyan' if S.west else 'Glow_Mint', solid=False); S.do(light, -700, 1900, 270, CYAN if S.west else MINT, 20, 1100)
    for x, y in ((-1420, 700), (-700, -950), (-1950, 100), (-300, 700), (-2200, 1600)): S.do(loose, x, y)
    S.D('Sten_Arrow_' + ('Lime' if S.west else 'Orange'), -2050, 200, 1, 260, 260, 'up', roll=0); S.D('Sten_Hazard_White', -1200, 900, 1, 380, 80, 'up')
    for x, y, z, r, k in ((-1700, -900, 640, 80, 1.6), (-700, 200, 600, 92, 1.8), (-2100, 1000, 620, 70, 1.6)): S.K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(k, 1, 1.4), solid=False)
both('mirror', half)

# =================================================================== the middle line
f = 'Layout/Market'
K('Block_400x400x200', 0, -200, 0, 0, f, Surface='Concrete_Mossy'); K('CRTStack_200x100x230', 0, -330, 200, 0, f, Glow='Screen_Hello'); K('Sign_800x400_Legs', 0, 640, 0, 0, f, Sign='Neo_Noodle'); light(0, 500, 380, SODIUM, 26, 1500); light(0, -200, 420, PURPLE, 16, 1000)
K('CRTStack_200x100x230', 0, -1600, 0, 90, 'Layout/Underpass', Glow='Screen_Terminal'); K('CRTStack_200x100x230', 0, -1880, 0, 90, 'Layout/Underpass', Surface='Shell_Slate'); K('HVAC_200x200x150', 0, -1850, 400, 0, 'Layout/Underpass')
for y in (105, 312): K('CRTStack_200x100x230', 0, y, 0, 90, f, Surface='Shell_Purple', Glow='Screen_Bars')  # no line from door to door
K('CRTStack_200x100x230', 0, 1420, 0, 90, 'Layout/Tide', Glow='Screen_Bars')
K('Sign_400x200', 0, -1185, 420, 0, 'Dressing/Signs', Sign='Neo_Pawn', solid=False); light(0, -1080, 480, LIME, 12, 1000)
K('Laundry_400', 0, -700, 560, 0, 'Dressing/Cables')
# =================================================================== who was here
f = 'Stories'
K('Shrine_160', 300, 1978, 0, 180, f); K('Candles', 380, 1910, 0, 20, f, solid=False); K('Bear_30', 210, 1920, 0, 190, f); light(300, 1880, 90, (1, .5, .18), 4, 520, 'Light/Candles'); D('Poster_Juno', 300, 1978, 260, 120, 180, '-y', f)
K('Belongings', -1950, -1130, 0, 30, f); K('Belongings', 2120, 760, 0, 200, f)
D('Mark_Blood', 900, -1500, 1, 230, 230, 'up', f, roll=30); D('Mark_Drag', 620, -1420, 1, 520, 170, 'up', f, roll=170); D('Mark_Holes', 1000, -1222, 190, 300, 150, '-y', f)
D('Mark_Chalk', -350, 760, 1, 190, 190, 'up', f, roll=50); K('Tape_400', -360, 700, 96, 8, f, s=(.8, 1, 1), solid=False)
D('Graf_Mama', -1222, -1800, 220, 300, 150, '-x', f); D('Graf_Rent', 1222, -1800, 220, 300, 150, '+x', f)
finish(((-2950, 0), (-2950, 330), (-2950, -330), (-3080, 160), (-3080, -170), (-3080, 520)), ((-900, -1420, 400), (-820, 1480, 260)), (-2150, 1500, -14), haze=(.0070, .0095, .0125))
