"""Builds /Game/ArenaKit/Maps/L_DeadAir from the kit. X east, Y south, Z up, centimetres, grid 200.
UnrealEditor-Cmd Frames.uproject -run=pythonscript -script="<this file>"
It rebuilds the whole level: hand edits in L_DeadAir are lost, so work on a copy once you edit by hand."""
import math, random
import unreal
ROOT = '/Game/ArenaKit'; MAP = ROOT + '/Maps/L_DeadAir'
EAL = unreal.EditorAssetLibrary; rnd = random.Random(97)
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MESH = {p.split('/')[-1].split('.')[0][6:]: p.split('.')[0] for p in EAL.list_assets(ROOT + '/Meshes', True, False)}
MI = {p.split('/')[-1].split('.')[0][6:]: p.split('.')[0] for p in EAL.list_assets(ROOT + '/Materials', True, False)}
V, R = unreal.Vector, lambda yaw=0, pitch=0, roll=0: unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)

if EAL.does_asset_exist(MAP):
    LES.load_level(MAP)
    for a in EAS.get_all_level_actors():
        if not isinstance(a, (unreal.WorldSettings, unreal.Brush)) or isinstance(a, unreal.Volume): EAS.destroy_actor(a)
else: LES.new_level(MAP)
COUNT = {}; LOW = []

def spawn(cls, x, y, z, rot=None, folder='', label=None):
    a = EAS.spawn_actor_from_class(cls, V(x, y, z), rot or R()); a.set_folder_path(folder)
    if label: a.set_actor_label(label)
    return a
def K(mesh, x, y, z=0, yaw=0, folder='Layout', s=None, pitch=0, roll=0, solid=True, **mats):
    """A kit piece. mats: Slot='material without MI_AK_'."""
    a = spawn(unreal.StaticMeshActor, x, y, z, R(yaw, pitch, roll), folder); m = unreal.load_asset(MESH[mesh]); c = a.static_mesh_component
    c.set_static_mesh(m); COUNT[mesh] = COUNT.get(mesh, 0) + 1; a.set_actor_label('%s_%03d' % (mesh, COUNT[mesh]))
    if s: a.set_actor_scale3d(V(*s) if isinstance(s, tuple) else V(s, s, s))
    slots = [str(q.get_editor_property('material_slot_name')) for q in m.get_editor_property('static_materials')]
    for k, v in mats.items(): c.set_material(slots.index(k), unreal.load_asset(MI[v]))
    if not solid: c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return a
def both(fn, *a, **k):  # the same thing for the other side: turned by 180 degrees about the middle
    fn(1, *a, **k); fn(-1, *a, **k)
def D(mi, x, y, z, w, h, face, folder='Paint', roll=0, depth=30):
    """A decal of w x h, seen from `face`: +x -x +y -y or up."""
    # Unreal projects a decal along its X, with the picture's right along Z and its bottom along Y.
    # On a floor, roll is the way (yaw) someone looks who reads it upright.
    n = {'+x': (1, 0, 0), '-x': (-1, 0, 0), '+y': (0, 1, 0), '-y': (0, -1, 0), 'up': (0, 0, 1)}[face]
    right = (-math.sin(math.radians(roll)), math.cos(math.radians(roll)), 0) if face == 'up' else (n[1], -n[0], 0)
    rot = unreal.MathLibrary.make_rot_from_xz(V(-n[0], -n[1], -n[2]), V(*right))
    a = spawn(unreal.DecalActor, x, y, z, rot, folder, 'Decal_' + mi.replace('Decal_', '')); d = a.decal
    d.set_decal_material(unreal.load_asset(MI[mi])); d.set_editor_property('decal_size', V(depth, h / 2, w / 2)); d.set_editor_property('sort_order', len(LOW)); d.set_editor_property('fade_screen_size', .002); LOW.append(a); return a
def light(x, y, z, col, power, radius, folder='Light/Lamps', shadows=False):  # shadows only where they show: the lamps cost more frame rate than all other effects together
    a = spawn(unreal.PointLight, x, y, z, None, folder); c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units', unreal.LightUnits.UNITLESS); c.set_intensity(power * 450); c.set_light_color(unreal.LinearColor(*col, 1)); c.set_attenuation_radius(radius); c.set_cast_shadows(shadows); c.set_editor_property('source_radius', 4.0); c.set_editor_property('soft_source_radius', 12.0); c.set_editor_property('volumetric_scattering_intensity', 1.4)
def hazard(kind, mesh, x, y, z=0, yaw=0, at=(0, 0, 0), col=(1, .42, .1), power=0, radius=900, reach=None, pool=None, shadows=False, folder='Street', **mats):
    """Something that answers to bullets: Barrel, Fusebox, Lamp or Fire. `at` is where its light sits, seen from the mesh."""
    a = spawn(unreal.BLHazard, x, y, z, R(yaw), folder + '/' + kind); m = unreal.load_asset(MESH[mesh]); COUNT[mesh] = COUNT.get(mesh, 0) + 1; a.set_actor_label('%s_%03d' % (kind, COUNT[mesh]))
    a.set_editor_property('kind', getattr(HAZ, kind.upper())); c = a.get_editor_property('model'); c.set_static_mesh(m); slots = [str(q.get_editor_property('material_slot_name')) for q in m.get_editor_property('static_materials')]
    for k, v in mats.items(): c.set_material(slots.index(k), unreal.load_asset(MI[v]))
    l = a.get_editor_property('light'); l.set_relative_location(V(*at), False, False); l.set_editor_property('intensity_units', unreal.LightUnits.UNITLESS); l.set_intensity(power * 450); l.set_light_color(unreal.LinearColor(*col, 1)); l.set_attenuation_radius(radius); l.set_cast_shadows(shadows); l.set_editor_property('source_radius', 6.0); l.set_editor_property('volumetric_scattering_intensity', 1.5)
    a.set_editor_property('reach', float(reach if reach else radius * .75))
    if pool: a.set_editor_property('pool', V(*pool))
    return a
LIME, CORAL, PURPLE, WARM, MINT = (.62, 1, .08), (1, .16, .16), (.35, .12, 1), (1, .62, .32), (.2, 1, .6)
SODIUM, CYAN, MAGENTA, RED = (1, .42, .12), (.08, .72, 1), (1, .06, .42), (1, .05, .03)
HAZ = type(unreal.get_default_object(unreal.BLHazard).get_editor_property('kind'))

# =================================================================== ground, 80 x 48 m
for i in range(10):
    for j in range(6):
        x, y = -3600 + i * 800, -2000 + j * 800
        K('Floor_800x800', x, y, 0, rnd.choice((0, 90, 180, 270)), 'Layout/Ground', Surface='Pavers_Mossy' if j < 2 else (('Pavers_Dark' if j == 4 and x > 2700 else 'Asphalt_Wet') if j > 3 else 'Pavers_Dark'))
# ------------------------------------------------------------------- outer wall
def outer(line, n, axis, at, yaw, looks, tag):
    for i in range(n):
        t = (i - (n - 1) / 2) * 400; look = looks[i % len(looks)]
        x, y = (t, at) if axis == 'x' else (at, t)
        if look == 'glass': K('WallGlass_400x400', x, y, 0, yaw, 'Layout/Outer wall')
        else: K('Wall_400x400', x, y, 0, yaw, 'Layout/Outer wall', Surface=look)
outer(0, 20, 'x', -2400, 0, ['Plaster_Bone_Filthy', 'Wall_Graf_Water', 'Plaster_Bone_Filthy', 'Plaster_Mint_Filthy', 'glass', 'Concrete', 'Plaster_Bone_Filthy', 'Wall_Graf_Still', 'Plaster_Bone', 'Concrete', 'glass', 'Plaster_Bone_Filthy', 'Wall_Graf_DeadAir', 'Plaster_Bone_Filthy', 'glass', 'glass', 'Plaster_Mint_Filthy', 'Plaster_Bone_Filthy', 'Concrete_Graf_Khz', 'Concrete'], 'N')
outer(0, 20, 'x', 2400, 180, ['Concrete', 'Plaster_Orange_Filthy', 'Wall_Graf_Rent', 'Plaster_Slate', 'Concrete_Graf_NoSignal', 'Concrete', 'Plaster_Slate_Filthy', 'Wall_Graf_Who', 'Plaster_Slate', 'Concrete', 'Plaster_Orange_Filthy', 'Concrete', 'Concrete', 'Plaster_Slate_Filthy', 'Concrete_Graf_Crown', 'Plaster_Coral_Filthy', 'Plaster_Slate', 'Concrete_Graf_Tags', 'Concrete', 'Plaster_Coral_Filthy'], 'S')
outer(0, 12, 'y', -4000, -90, ['Plaster_Bone_Filthy', 'Plaster_Lime_Filthy', 'Concrete', 'Concrete', 'Concrete', 'Concrete', 'Plaster_Lime_Filthy', 'Wall_Graf_Eye', 'Plaster_Bone', 'Wall_Graf_Mama', 'Plaster_Slate_Filthy', 'Concrete'], 'W')
outer(0, 12, 'y', 4000, 90, ['Concrete', 'Plaster_Slate_Filthy', 'Wall_Graf_Run', 'Concrete', 'Plaster_Coral_Filthy', 'Plaster_Coral', 'Plaster_Coral_Filthy', 'Plaster_Coral', 'Plaster_Coral_Filthy', 'Plaster_Coral', 'Plaster_Slate_Filthy', 'Concrete'], 'E')
for x in (-4000, 4000):
    for y in (-2400, 2400): K('Pillar_400', x, y, 0, 0, 'Layout/Outer wall')
for i in range(20):  # a parapet on top
    x = -3800 + i * 400
    if i % 5 not in (4, 0) or i in (0, 5): K('Parapet_400x100', x, -2400, 400, 0, 'Layout/Outer wall')
    K('Parapet_400x100', x, 2400, 400, 0, 'Layout/Outer wall')

# =================================================================== RELAY: the middle, x +-800, y +-800, two floors
def relay(s):
    r = 0 if s > 0 else 180; f = 'Layout/Relay'; c = 'Lime' if s > 0 else 'Coral'; graf = 'Wall_Graf_Rent' if s > 0 else 'Wall_Graf_Still'
    W = lambda m, x, y, z, yaw, **k: K(m, s * x, s * y, z, yaw + r, f, **k)
    # west side for s = 1, east side for s = -1
    W('WallWindow_400x400', -800, -600, 0, 90, Surface='Plaster_Bone_Filthy'); W('WallDoor_400x400', -800, -200, 0, 90, Surface='Plaster_Bone', Accent='Metal_' + c, Glow='Glow_' + c)
    W('Wall_400x400', -800, 200, 0, 90, Surface='Plaster_Slate'); W('WallWindow_400x400', -800, 600, 0, 90, Surface='Plaster_Bone_Filthy')
    W('Wall_400x400', -600, -800, 0, 180, Surface=graf); W('WallWindow_400x400', -200, -800, 0, 0, Surface='Plaster_Bone_Filthy'); W('WallDoor_400x400', 200, -800, 0, 0, Surface='Plaster_Bone', Accent='Metal_Purple', Glow='Glow_Purple'); W('Wall_400x400', 600, -800, 0, 180, Surface='Plaster_Purple_Filthy')
    # upper floor
    W('WallDoor_400x400', -800, -600, 400, 90, Surface='Plaster_Purple', Accent='Metal_' + c, Glow='Glow_' + c); W('WallWindow_400x400', -800, -200, 400, 90, Surface='Plaster_Bone_Filthy')
    W('WallDoor_400x400', -800, 200, 400, 90, Surface='Plaster_Purple_Filthy', Accent='Metal_' + c, Glow='Glow_' + c); W('Parapet_400x100', -800, 600, 400, 90)
    W('WallWindow_400x400', -600, -800, 400, 0, Surface='Plaster_Bone'); W('Parapet_400x100', -200, -800, 400, 0); W('Parapet_400x100', 200, -800, 400, 0); W('WallWindow_400x400', 600, -800, 400, 0, Surface='Plaster_Bone_Filthy')
    for x in (-600, -200, 200, 600): W('Floor_400x400', x, -600, 400, 0, Surface='Concrete_Dark'); W('Floor_400x400', x, -600, 800, 0, Surface='Concrete_Mossy')
    W('Floor_400x400', -600, -200, 400, 0, Surface='Concrete_Dark'); W('Floor_400x400', -600, 200, 400, 0, Surface='Concrete_Dark')
    W('Railing_400', -200, -400, 400, 0, Accent='Metal_' + c); W('Railing_400', 200, -400, 400, 0, Accent='Metal_' + c)
    for x in (-800, 800): W('Pillar_400', x, -800, 0, 0); W('Pillar_400', x, -800, 400, 0)
    for x in (-400, 400): W('Pillar_400', x, -400, 400, 0)
    W('Ramp_800x400x400', -1200, 200, 0, 0)
    # signs, lamps and plants on the building
    W('Sign_800x400', 0, -812, 830, 180, Sign='Neo_Debt' if s > 0 else 'Neo_Noodle')
    W('SignBlade_100x300', -834, -400, 440, 0, Sign='Neo_Hotel' if s > 0 else 'Neo_Live'); W('Sign_200x100', -832, -200, 310, -90 + 180, Sign='Sign_Relay', solid=False)
    W('ACUnit_90', -330, -820, 610, 180); W('ACUnit_90', 740, -820, 560, 180); W('ACUnit_90', -820, -40, 600, 90); W('Laundry_400', -600, -900, 740, 180); W('Cables_800', 0, -1000, 790, 0, solid=False)
    W('Awning_400x150', 200, -820, 350, 180, Rubber='Cloth_Plain_%s' % c); W('Duct_400', -600, -740, 716, 0, solid=False); W('Pipes_400', 600, -770, 344, 0)
    W('CoverWall_200x150', -480, 480, 0, 45, Surface='Shell_' + c, Accent='Metal_Ink'); W('Server_100x100x220', -735, -735, 0, 0); W('Case_160x100x100', -640, -470, 400, 20, Surface='Shell_' + c)
    # lamps you can shoot out, the light of the big sign, and who sleeps here
    hazard('Lamp', 'Lamp_200', s * -500, s * -600, 356, r, (0, 0, -40), (.75, 1, .55), 12, 1000, shadows=True, Glow='Glow_Sick'); hazard('Lamp', 'Lamp_200', s * 200, s * -600, 756, r, (0, 0, -40), SODIUM, 11, 900); hazard('Lamp', 'Lamp_200', s * -600, 0, 356, 90, (0, 0, -40), PURPLE, 11, 950, Glow='Glow_Purple')
    light(0, s * -1010, 1010, RED if s > 0 else SODIUM, 24, 1700, 'Light/Neon'); light(s * -930, s * -400, 560, CYAN if s > 0 else MAGENTA, 18, 1000, 'Light/Neon')
    W('Mattress', 640, -640, 400, 70); W('Mattress', -600, 690, 0, 5); W('TrashPile_300', 560, -780, 400, 180, s=.7); W('Belongings', 420, -690, 400, 200)
    hazard('Fusebox', 'Fusebox', s * -784, s * 200, 200, -90 + r, pool=(s * -600, s * 200, 0), reach=300); hazard('Barrel', 'FuelBarrel', s * -690, s * 470)
both(relay)
K('CRTStack_200x100x230', 0, 0, 0, 90, 'Layout/Relay'); K('CRTStack_200x100x230', 0, 0, 230, 90, 'Layout/Relay', Surface='Shell_Slate', Glow='Screen_Terminal'); K('Case_100x100x100', 0, 0, 460, 12, 'Layout/Relay', Surface='Shell_Purple')
K('Mast_800', -600, -600, 800, 20, 'Layout/Relay'); K('HVAC_200x200x150', 560, 560, 800, 0, 'Layout/Relay'); K('Dish_200', 600, -600, 800, 200, 'Layout/Relay'); K('HVAC_200x200x150', -560, 560, 800, 90, 'Layout/Relay')

# =================================================================== WEST SPAWN "STUDIO": high, open, one long look down the garden
f = 'Layout/Studio (west spawn)'
for x in (-3800, -3400, -3000):
    for y in (-1400, -1000, -600, -200): K('Block_400x400x400', x, y, 0, 0, f, Surface='Concrete' if y > -900 else 'Concrete_Mossy')
for y in (-1400, -1000, -600, -200): K('WallGlass_400x400' if y in (-1000, -600) else 'Wall_400x400', -4000, y, 400, -90, f, **({} if y in (-1000, -600) else dict(Surface='Wall_Graf_DeadAir' if y == -200 else 'Plaster_Lime_Filthy')))
for y in (-1400, -1000, -600, -200): K('Floor_400x400', -3800, y, 800, 0, f, Surface='Concrete_Mossy'); K('Lamp_200', -3700, y, 756, 90, f, Glow='Glow_Lime') if y in (-1000, -600) else None
for y in (-1600, 0): K('Pillar_400', -3630, y + (30 if y else -30), 400, 0, f); K('Pillar_400', -3970, y + (30 if y else -30), 400, 0, f)
K('Pillar_400', -3630, -800, 400, 0, f)
for y in (-1400, -1000): K('Parapet_400x100', -2816, y, 400, 90, f)
K('Railing_400', -3000, -1594, 400, 0, f); K('Railing_400', -3400, -1594, 400, 0, f); K('Railing_400', -3800, -6, 400, 0, f); K('Railing_200', -3500, -6, 400, 0, f)
K('Ramp_800x400x400', -2400, -200, 0, 180, f)
K('CoverWall_200x150', -3250, -1050, 400, 90, f, Surface='Shell_Lime', Accent='Metal_Ink'); K('CoverWall_200x150', -3250, -560, 400, 90, f, Surface='Shell_Lime', Accent='Metal_Ink'); K('CoverWall_200x150', -3250, -180, 400, 90, f, Surface='Shell_Bone', Accent='Metal_Ink')
K('CRTStack_200x100x230', -3900, -800, 400, 90, f, Glow='Screen_Bars'); K('Planter_400x100x100', -3400, -1540, 400, 0, f); K('Shrub_Row_400', -3400, -1540, 482, 0, 'Dressing/Plants', s=.7, Leaf='Leaf_Shrub_Dry'); K('Mattress', -3930, -1330, 400, 90, f); K('TrashPile_300', -3560, -1580, 400, 180, f, s=.7); light(-3820, -800, 640, (.80, 1, .62), 5, 1100, shadows=True)
K('Case_200x200x200', -3890, 112, 0, 0, f, Surface='Shell_Lime'); K('Sign_400x200', -2790, -200 - 1000, 130, -90, f, Sign='Sign_Studio', solid=False)
K('Awning_400x150', -3590, -600, 780, -90, f, Rubber='Cloth_Plain_Slate')
# broken bridge from the studio to the relay's upper floor; 4 m gap
f = 'Layout/Bridge'
for x in (-2600, -2200, -1400, -1000): K('Catwalk_400x400', x, -600, 400, 0, f)
for x in (-2600, -2200, -1000): K('Railing_400', x, -794, 400, 0, f)
K('Railing_400', -2200, -406, 400, 0, f); K('Railing_400', -1400, -406, 400, 0, f)
for x in (-2040, -1560): K('Pillar_400', x, -770, 0, 0, f, s=(.8, .8, .94)); K('Pillar_400', x, -430, 0, 0, f, s=(.8, .8, .94))

# =================================================================== EAST SPAWN "DOCK": low, covered, three ways out
f = 'Layout/Dock (east spawn)'
for y, m, k in ((200, 'WallDoor_400x400', dict(Surface='Plaster_Coral', Accent='Metal_Ink', Glow='Glow_Coral')), (600, 'WallWindow_400x400', dict(Surface='Plaster_Coral_Filthy')), (1000, 'Wall_400x400', dict(Surface='Concrete_Graf_Static')), (1400, 'WallDoor_400x400', dict(Surface='Plaster_Coral_Filthy', Accent='Metal_Ink', Glow='Glow_Coral'))): K(m, 2800, y, 0, 90, f, **k)
for y, r, g in ((0, 0, 'Concrete_Graf_Tags'), (1600, 180, 'Wall_Graf_Khz')):
    K('Wall_200x400', 2900, y, 0, r, f, Surface='Plaster_Coral'); K('WallDoor_400x400', 3200, y, 0, r, f, Surface='Plaster_Coral_Filthy', Accent='Metal_Ink', Glow='Glow_Coral'); K('Wall_400x400', 3600, y, 0, 180 - r, f, Surface=g); K('Wall_200x400', 3900, y, 0, r, f, Surface='Plaster_Coral')
    K('Pillar_400', 2800, y, 0, 0, f)
for x in (3000, 3400, 3800):
    for y in (200, 600, 1000, 1400): K('Floor_400x400', x, y, 400, 0, f, Surface='Concrete_Dark')
for y in (200, 600): K('Parapet_400x100', 2816, y, 400, 90, f)
K('Sign_800x400', 3000, 600, 400, 90, f, Sign='Neo_Fine'); light(2830, 600, 620, (1, .18, .42), 30, 1500, 'Light/Neon'); K('Wall_400x400', 3000, 1200, 400, 90, f, Surface='Concrete_Graf_Eye')  # keeps the dock roof from looking into the studio
K('HVAC_200x200x150', 3700, 400, 400, 0, f); K('Dish_200', 3650, 1300, 400, 170, f); K('Case_200x200x200', 3890, 1712, 0, 0, f, Surface='Shell_Coral')
K('Case_200x200x200', 3180, 800, 0, 0, f, Surface='Shell_Coral'); K('Case_160x100x100', 2910, 780, 0, 90, f, Surface='Shell_Orange'); K('Case_100x100x100', 3190, 960, 0, 15, f, Surface='Shell_Slate')
for x in (3130, 3232, 3334): K('Server_100x100x220', x, 1190, 0, 0, f, Surface='Metal_Coral'); K('Server_100x100x220', x, 440, 0, 0, f, Surface='Metal_Coral')  # screens: no line from the doors to the starts; K('Server_100x100x220', 3930, 800, 0, 90, f); K('Vending_100x90x200', 3930, 640, 0, 90 + 180, f)
K('CoverWall_200x150', 2560, 200 - 330, 0, 90, f, Surface='Shell_Coral', Accent='Metal_Ink'); K('Sign_400x200', 2776, 800 + 200, 170, 90, f, Sign='Sign_Dock', solid=False)
K('Container_600x240x260', 2380, 960, 0, 90, f, Surface='Metal_Coral')
for y in (300, 800, 1300): K('Lamp_200', 3400, y, 354, 0, f, Glow='Glow_Coral'); light(3400, y, 300, CORAL if y == 800 else SODIUM, 5 if y == 800 else 14, 900 if y == 800 else 1000, shadows=y == 300)
K('Awning_400x150', 2776, 200, 350, 90, f, Rubber='Cloth_Plain_Coral')

# =================================================================== NORTH LANE "GARDEN": a public garden once. Now people live in it
f = 'Layout/Garden'
for x, y, m, r, k in ((-400, -1800, 'WallGlass_400x400', 90, {}), (-400, -1400, 'WallDoor_400x400', 90, dict(Surface='Plaster_Mint_Filthy', Accent='Metal_Rust', Glow='Glow_Sick')), (400, -1800, 'WallGlass_400x400', -90, {}), (400, -1400, 'WallDoor_400x400', -90, dict(Surface='Plaster_Mint_Filthy', Accent='Metal_Rust', Glow='Glow_Sick')), (-200, -2000, 'WallWindow_400x400', 0, dict(Surface='Plaster_Mint_Filthy')), (200, -2000, 'WallGlass_400x400', 0, {}), (-200, -1200, 'WallGlass_400x400', 0, {}), (200, -1200, 'WallWindow_400x400', 0, dict(Surface='Plaster_Mint_Filthy'))): K(m, x, y, 0, r, f, **k)
for x in (-200, 200):
    for y in (-1800, -1400): K('Floor_400x400', x, y, 400, 0, f, Surface='Concrete_Mossy')
for x in (-400, 400):
    for y in (-2000, -1200): K('Pillar_400', x, y, 0, 0, f, Surface='Concrete_Mossy')
K('Planter_200x200x100', 0, -1500, 0, 0, f); K('Tree_Small', 0, -1500, 82, 0, 'Dressing/Plants', s=.75, Leaf='Leaf_Shrub_Dry')
K('Sign_400x200', 200, -1186, 420, 0, f, Sign='Sign_Garden'); hazard('Lamp', 'Lamp_200', 0, -1650, 356, 0, (0, 0, -40), (.45, 1, .72), 11, 950, shadows=True, Glow='Glow_Sick')
for s in (-1, 1): K('Case_200x200x200', s * 520, -1800, 0, 0, f, Surface='Shell_Bone' if s < 0 else 'Shell_Mint')
def bed(x, y, yaw=0, tree=False):  # what is left of the flower beds
    K('Planter_400x200x100', x, y, 0, yaw, f); K('Shrub_Row_400', x, y, 82, yaw, 'Dressing/Plants', s=.6, Leaf='Leaf_Shrub_Dry')
    if tree: K('Tree_Small', x, y, 82, rnd.uniform(0, 360), 'Dressing/Plants', s=rnd.uniform(.9, 1.1), Leaf='Leaf_Shrub_Dry')
def heap(x, y, yaw=0, **k): K('Barricade_300x100x130', x, y, 0, yaw, 'Layout/Barricades', **k)
# west half: thin cover, because the studio looks down on it. East half: thicker, so the low side can cross.
heap(-2200, -1300, 90); bed(-1700, -2050, 0, True); heap(-1100, -1500, 90, Surface='Metal_Tin', Accent='Metal_Rust')
bed(950, -2000, 0, True); heap(1250, -1250, 90); bed(1750, -1750, 90, True); heap(2250, -1150, 0, Surface='Metal_Tin', Accent='Metal_Coral'); bed(2350, -2050, 90)
K('CoverWall_200x150', 1700, -1000, 0, 0, f, Surface='Shell_Mint', Accent='Metal_Ink'); K('CoverWall_200x150', 2850, -1500, 0, 90, f, Surface='Shell_Mint', Accent='Metal_Ink')
K('ShackRow_600x240x260', -2700, -2250, 0, 0, f); K('ShackRow_600x240x260', 1500, -2250, 0, 0, f, Surface='Metal_Tin', Accent='Metal_Rust', Sign='Win_Alone')

# =================================================================== SOUTH LANE "DUCT": tight, wet, containers and running boards
f = 'Layout/Duct'
K('Container_600x240x260', 0, 1320, 0, 0, f, Surface='Metal_Rust'); K('Container_600x240x260', 0, 1980, 0, 0, f, Surface='Metal_Blue')
K('Case_100x100x100', -370, 1300, 0, 0, f, Surface='Shell_Orange'); K('Case_100x100x100', 370, 2000, 0, 0, f, Surface='Shell_Orange')
def board(x, y, sign, leg=True, z=100, yaw=0):
    if leg: K('BoardLegs_800x100', x, y, 0, yaw, f)
    K('WallRun_800x400', x, y, z, yaw, f, Sign=sign, Accent='Metal_Orange')
board(1300, 1640, 'Neo_God'); board(2250, 1640, 'Board_Hiss'); board(-1900, 1640, 'Board_Chevron')
heap(-1150, 1200, 90); heap(-2500, 2050, 90, Surface='Metal_Tin', Accent='Metal_Orange'); heap(1150, 2100, 90)
K('Barrier_200x110', -850, 2000, 0, 90, f); K('Barrier_200x110', 900, 1150, 0, 90, f); K('ShackRow_600x240x260', -1650, 2250, 0, 180, f, Sign='Win_Argue'); K('CRTStack_200x100x230', 1500, 2300, 0, 90, f); K('Case_160x100x100', 1900, 2230, 0, 0, f, Surface='Shell_Slate'); K('Case_160x100x100', -2700, 1300, 0, 90, f, Surface='Shell_Purple')
K('Sign_400x200', 0, 1448, 262, 0, f, Sign='Sign_Duct')
for x, z, m, g, col in ((-2050, 280, 'Neon_Bolt', 'Glow_Cyan', CYAN), (-300, 262, 'Neon_DeadAir', 'Glow_Coral', RED), (1150, 240, 'Neon_Wave', 'Glow_Mint', MINT)):  # neon over the wet road
    K(m, x, 2378, z, 180, 'Dressing/Neon', Glow=g, solid=False); light(x, 2300, z, col, 18, 1050, 'Light/Neon')

# =================================================================== the yards beside the relay, and the four corners: turned copies
def yard(s):
    r = 0 if s > 0 else 180; f = 'Layout/Yards'; W = lambda m, x, y, z, yaw, **k: K(m, s * x, s * y, z, yaw + r, f, **k)
    c = 'Lime' if s > 0 else 'Coral'
    W('Barricade_300x100x130', -1850, 480, 0, 90); W('Case_200x200x200', -2350, 620, 0, 10, Surface='Shell_' + ('Purple' if s > 0 else 'Blue')); W('CarWreck_440x190x140', -1560, -1060, 0, 8); W('CoverWall_200x150', -1200, 700, 0, 90, Surface='Shell_Bone', Accent='Metal_' + c)
    W('Block_400x400x200', -3500, 2000, 0, 0, Surface='Concrete_Mossy'); W('Ramp_400x400x200', -3100, 2000, 0, 180); W('CoverWall_200x150', -3330, 2000, 200, 90, Surface='Shell_' + c, Accent='Metal_Ink')
    W('HVAC_200x200x150', -3300, 640, 0, 0); W('Pipes_400', -3500, 2350, 250, 0, solid=False)
    # the same tools for both sides: fuel, live water, fire to see by, lamps to put out
    H = lambda kind, m, x, y, z=0, yaw=0, **k: hazard(kind, m, s * x, s * y, z, yaw + r, **k)
    H('Barrel', 'FuelBarrel', -1200, 850); H('Barrel', 'FuelBarrel', -1262, 868); H('Barrel', 'FuelBarrel', -2060, -440); H('Barrel', 'FuelBarrel', -640, 1230); H('Barrel', 'FuelBarrel', -650, -2120)
    H('Fusebox', 'Fusebox', -700, 2378, 200, 180, pool=(s * -700, s * 2210, 0), reach=330)
    H('Fire', 'FireDrum', -1950, -1680, at=(0, 0, 118), col=(1, .36, .08), power=26, radius=1100); H('Fire', 'FireDrum', -2900, 1580, at=(0, 0, 118), col=(1, .36, .08), power=26, radius=1100)
    H('Lamp', 'StreetLamp_Pole', -2150, 980, 0, 0, at=(0, 112, 420), col=SODIUM, power=40, radius=1500, shadows=True); H('Lamp', 'StreetLamp_Wall', -1250, 2380, 380, 180, at=(0, 112, -24), col=SODIUM, power=26, radius=1300); H('Lamp', 'StreetLamp_Wall', -3100, 2380, 380, 180, at=(0, 112, -24), col=SODIUM, power=26, radius=1300); H('Lamp', 'StreetLamp_Wall', 2800, 2380, 380, 180, at=(0, 112, -24), col=(.75, .9, 1), power=17, radius=1300)
    for x, y in ((-1420, 620), (-1000, -960), (-2250, 1250), (-900, 1450), (-2550, -1700), (-560, 560)): a = spawn(unreal.TargetPoint, s * x, s * y, 40, R(rnd.uniform(0, 360)), 'Gameplay/Loose', 'Loose'); a.set_editor_property('tags', ['Loose'])  # cans and boxes that move and clatter
both(yard)
K('Planter_200x200x100', -2650, 1000, 0, 0, 'Layout/Yards'); K('Shrub_A', -2650, 1000, 82, 0, 'Dressing/Plants', s=.8, Leaf='Leaf_Shrub_Dry'); K('ShackRow_600x240x260', 3700, -1200, 0, 90, 'Layout/Yards', Sign='Win_Alone')
K('Floodlight_300', -3900, 1500, 0, 0, 'Dressing'); K('Floodlight_300', 3900, -600, 0, 180, 'Dressing')

# =================================================================== signs, windows and cables (nothing here blocks)
f = 'Dressing/Signs'
for x, y, z, r, b in ((-2784, -1510, 400, -90, 'TuneIn'), (3980, -500, 400, 90, 'TuneIn'), (-600, 830, 400, 0, 'StayLoud')): K('Banner_150x400', x, y, z, r, f, Sign='Cloth_' + b, s=(1, 1, .8), solid=False).static_mesh_component.set_editor_property('receives_decals', False)
for x, y, z, r, k in ((-3978, 1100, 220, -90, 'Screen_Hello'), (3978, 900, 240, 90, 'Screen_Terminal'), (-1100, 2378, 160, 180, 'Screen_Bars')): K('Screen_300x170', x, y, z - 85, r, f, Sign=k, solid=False)
light(-3860, 1100, 230, PURPLE, 14, 900, 'Light/Neon')
for x in (-2600, -1000, 600, 2200): K('Pipes_400', x, 2362, 340, 0, 'Dressing', solid=False)
K('Sign_400x200', -2700, -2119, 262, 0, f, Sign='Neo_Pawn', solid=False); light(-2700, -2000, 340, LIME, 7, 1000, 'Light/Neon')
K('Sign_400x200', 2300, -2376, 220, 0, f, Sign='Neo_Pawn', solid=False); light(2300, -2260, 320, LIME, 6, 900, 'Light/Neon')
K('SignBlade_100x300', 3966, -900, 200, 90, f, Sign='Neo_Clinic', solid=False); light(3860, -900, 340, (.15, 1, .5), 14, 900, 'Light/Neon'); K('SignBlade_100x300', -440, -1996, 90, 0, f, Sign='Neo_Clinic', solid=False)
# tenements close behind the walls: people live above all this
def house(cols, z0, storeys, y, yaw, axis='x'):
    q = 1 if y < 0 else -1
    for n, t in enumerate(cols):
        for k in range(storeys - (n % 3 == 1)):
            x, yy = (t, y) if axis == 'x' else (y, t); z = z0 + k * 400
            K('Block_400x400x400', *((x, yy - q * 200) if axis == 'x' else (x - q * 200, yy)), z, 0, 'Backdrop/Tenements', solid=False, Surface=rnd.choice(('Concrete_Dark', 'Concrete', 'Plaster_Slate_Filthy', 'Plaster_Bone_Filthy', 'Plaster_Coral_Filthy', 'Metal_Rust')))
            d = q * 3
            for h in (-95, 95):
                e = rnd.random(); at = (x + h, yy + d) if axis == 'x' else (x + d, yy + h)
                if e < .42: K('Window_200x100', *at, z + 210, yaw, 'Backdrop/Tenements', s=.72, solid=False, Sign='Win_' + rnd.choice(('Argue', 'Alone', 'Alone', 'Tv')))
                elif e < .62: K('ACUnit_90', *at, z + 170, yaw, 'Backdrop/Tenements')
            if axis == 'x' and rnd.random() < .3: K('Laundry_400', x, yy + d * 5, z + 330, yaw, 'Backdrop/Tenements')
            if rnd.random() < .3: K('Pipes_400', *((x, yy + d) if axis == 'x' else (x + d, yy)), z + 20, yaw, 'Backdrop/Tenements', solid=False)
house(range(-3400, -1399, 400), 400, 4, -2760, 0); house(range(600, 2601, 400), 400, 3, -2760, 0); house(range(1400, 3401, 400), 400, 4, 2760, 180); house(range(-2600, -599, 400), 400, 3, 2760, 180)
house(range(200, 1801, 400), 400, 4, -4360, -90, 'y'); house(range(-1800, -199, 400), 400, 4, 4360, 90, 'y')
for x, y, z, r, m, c in ((-300, -2740, 480, 0, 'Neo_God', (.5, .15, 1)), (300, 2740, 480, 180, 'Neo_Fine', (1, .2, .45)), (3100, -2740, 420, 0, 'Neo_Noodle', SODIUM), (-3300, 2740, 420, 180, 'Neo_Debt', RED)): K('Sign_800x400_Legs', x, y, z, r, f, Sign=m); light(x, y * .93, z + 330, c, 46, 1900, 'Light/Neon')
for x, r in ((-1700, 0), (2500, 0), (1700, 180), (-2500, 180)): K('SignBlade_100x300', x, -2730 if r == 0 else 2730, 620, r + 90, f, Sign='Neo_Hotel' if x < 0 else 'Neo_Live', s=1.6, solid=False)
for x, y, z, r, s in ((-2400, -1900, 700, 90, 1.35), (-1300, -1650, 640, 80, 1.6), (1300, -1700, 660, 96, 1.6), (2500, -1900, 690, 88, 1.35), (-1700, 1650, 600, 92, 1.8), (1900, 1600, 640, 85, 1.8), (200, 1650, 620, 90, 1.7), (-3300, 1200, 640, 60, 1.6), (3300, -1150, 640, 60, 1.6)): K('Cables_800', x, y, z, r, 'Dressing/Cables', s=(s, 1, 1.4), solid=False)
for x, y, z, r in ((-1500, -2330, 372, 0), (-150, 1650, 252, 90), (2000, -2330, 372, 0), (2700, 2330, 372, 180), (-2300, 2330, 372, 180)): K('Laundry_400', x, y, z, r, 'Dressing/Cables')
for x, y, r in ((-2050, -2376, 0), (560, -2376, 0), (3000, -2376, 0), (-3700, -2376, 0), (-400, 2376, 180), (2300, 2376, 180), (3900, 1400, 90), (-3976, 300, -90), (-3976, -2000, -90), (3976, -100, 90), (-830, 640, 90), (830, -640, -90), (420, -1500, -90), (-420, -1700, 90)): K('TrashPile_300', x, y, 0, r, 'Dressing/Trash', s=rnd.uniform(.75, 1.05))
for x, y in ((-3200, -2200), (2950, 2200), (-1500, 1130), (1620, -1130), (3150, -640)): K('Tyres', x, y, 0, rnd.uniform(0, 360), 'Dressing/Trash')
for x, y, r in ((-2050, -1900, 70), (-1450, -1350, 15), (2000, -2150, 100), (700, -1480, 80), (3100, -1750, 160)): K('Tent_200', x, y, 0, r, 'Dressing/Camp', Rubber=rnd.choice(('Bag_Blue', 'Bedding', 'Bag')))
K('Tarp_400x300', -2560, -1960, 0, 0, 'Dressing/Camp'); K('Tarp_400x300', 1500, -1960, 0, 0, 'Dressing/Camp', Rubber='Cloth_Plain_Coral'); K('Tarp_400x300', -1650, 1970, 0, 180, 'Dressing/Camp')
for i in range(26):  # weeds
    e = rnd.random(); x, y = (rnd.uniform(-3900, 3900), -2360) if e < .5 else (rnd.choice((-3965, 3965)), rnd.uniform(-2300, 2300)) if e < .75 else (rnd.uniform(-3900, 3900), 2360)
    K('Grass_Tuft', x, y, 0, rnd.uniform(0, 360), 'Dressing/Plants', s=rnd.uniform(.6, 1.1), Leaf='Leaf_Shrub_Dry' if i % 2 else 'Leaf_Grass')

# =================================================================== what happened here. Nobody tells you; you walk past it
f = 'Stories'
# Niko, whose friends still light the candles
K('Shrine_160', 760, 2378, 0, 180, f); K('Bear_30', 690, 2322, 28, 200, f); K('Candles', 850, 2300, 0, 40, f, solid=False); light(760, 2290, 90, (1, .5, .18), 4, 520, 'Light/Candles'); D('Decal_Graf_Niko', 760, 2378, 270, 260, 260, '-y', 'Stories')
# the corner where somebody died, and the tape they put round it
D('Decal_Mark_Blood', 1240, -940, 1, 210, 210, 'up', 'Stories', roll=40); D('Decal_Mark_Chalk', 1230, -950, 1, 190, 190, 'up', 'Stories', roll=20); D('Decal_Mark_Holes', 1240, -1020, 1, 260, 130, 'up', 'Stories', roll=90)
K('Tape_400', 1200, -1080, 96, 4, f, s=(.9, 1, 1), solid=False); K('Tape_400', 1020, -960, 96, 84, f, s=(.6, 1, 1), solid=False)
# a family put out on the street, and the notice on the door
K('Belongings', -2250, -2230, 0, 20, f); K('Belongings', -3080, -2140, 0, 200, f); D('Decal_Poster_Eviction', -2730, -2134, 130, 70, 105, '+y', 'Stories', depth=8)
# Juno's father has been everywhere. She was in the glass house for a while
for x, y, z, fc in ((-3790, -1620, 190, '-y'), (-1300, 2378, 190, '-y'), (3978, -1500, 190, '-x'), (-778, 220, 190, '+x'), (2780, 1000, 230, '-x'), (1900, 2378, 200, '-y')): D('Decal_Poster_Juno', x, y, z, 120, 180, fc, 'Stories')
K('Mattress', -290, -1890, 0, 8, f); K('Bear_30', -225, -1870, 20, 150, f); D('Decal_Mark_Tally', -200, -1984, 140, 150, 75, '+y', 'Stories')
# the wall they were stood against
D('Decal_Mark_Holes', 2700, 2378, 150, 420, 210, '-y', 'Stories'); D('Decal_Mark_Blood', 2700, 2378, 110, 260, 260, '-y', 'Stories'); D('Decal_Mark_Drag', 2620, 2180, 1, 520, 200, 'up', 'Stories', roll=70); D('Decal_Mark_Blood', 2690, 2300, 1, 240, 180, 'up', 'Stories')
# the fight on the stairs of the relay
D('Decal_Mark_Holes', -778, -210 + 420, 260, 300, 150, '+x', 'Stories'); D('Decal_Mark_Blood', 300, 300, 1, 260, 260, 'up', 'Stories', roll=100); D('Decal_Mark_Drag', -100, 420, 1, 560, 160, 'up', 'Stories', roll=165); D('Decal_Mark_Holes', 778, 250, 190, 330, 165, '-x', 'Stories')
# burnt out in the last riot
for s in (-1, 1): D('Decal_Mark_Burn', s * 1560, s * 1060, 1, 760, 760, 'up', 'Stories', roll=s * 40)
for x, y in ((-2900, 1580), (2900, -1580), (-1950, -1680), (1950, 1680)): D('Decal_Mark_Burn', x, y, 1, 260, 260, 'up', 'Stories')
for x, y, r in ((-2930, 1450, 15), (1900, 1790, 100), (-1830, -1760, 60)): K('Mattress', x + 60, y - 40, 0, r, f)

# =================================================================== paint
def floor_paint(s):
    c = 'Lime' if s > 0 else 'Orange'
    D('Decal_Sten_Arrow_' + c, s * -1900, s * -100, 1, 260, 260, 'up', roll=0 if s > 0 else 180); D('Decal_Sten_Crosses_White', s * -2300, s * 1200, 1, 700, 700, 'up'); D('Decal_Sten_Hazard_' + c, s * -950, s * -200, 1, 420, 90, 'up')
both(floor_paint)
D('Decal_Sten_A_Ink', -3420, -800, 401, 420, 420, 'up'); D('Decal_Sten_B_White', 3480, 500, 1, 380, 380, 'up', roll=180); D('Decal_Sten_97_White', 0, -1000, 1, 330, 330, 'up'); D('Decal_Sten_KeepClear_White', 0, 1650, 1, 420, 210, 'up'); D('Decal_Sten_KeepClear_White', 2300, 260, 1, 420, 210, 'up', roll=180)
for x, y, z, w, h, fc, m in (
    (-3400, 20, 200, 420, 420, '+y', 'Graf_TvHead'), (-3000, 20, 170, 560, 280, '+y', 'Graf_Tags'), (-3400, -1620, 210, 700, 350, '-y', 'Graf_DeadAir'), 
    (2900, -22, 200, 150, 225, '-y', 'Poster_Kilohertz'), (3900, -22, 200, 150, 225, '-y', 'Poster_Curfew'), (2900, 1622, 200, 150, 225, '+y', 'Poster_Nullwave'), (3978, 1200, 220, 420, 210, '-x', 'Graf_Run'),
    (-820, 200, 300, 340, 170, '-x', 'Graf_Crown'), (820, -200, 300, 340, 170, '+x', 'Graf_Water'), (778, -220, 190, 150, 225, '-x', 'Poster_Nullwave'), (600, -778, 190, 330, 165, '+y', 'Graf_Mama'), (-600, 778, 190, 330, 165, '-y', 'Graf_Who'),
    (0, 1441, 130, 480, 240, '+y', 'Graf_Rent'), (0, 1859, 130, 480, 240, '-y', 'Graf_NoSignal'), (0, 1199, 130, 380, 190, '-y', 'Graf_DeadAir'), (150, 2101, 130, 380, 190, '+y', 'Graf_Tags'), (2259, 960, 130, 420, 210, '-x', 'Graf_Crown'), (2501, 960, 130, 230, 230, '+x', 'Graf_TvHead'), (3579, -1200, 130, 420, 210, '-x', 'Graf_Khz'),
    (-3500, 1799, 110, 330, 165, '-y', 'Graf_Tags'), (3500, -1799, 110, 330, 165, '+y', 'Graf_Crown'), (3978, -1700, 210, 150, 225, '-x', 'Poster_Eviction'), (-3978, 500, 210, 170, 255, '+x', 'Poster_Curfew')): D('Decal_' + m, x, y, z, w, h, fc)
for i in range(16): D('Decal_Sten_Stain_Ink', rnd.uniform(-3700, 3700), rnd.uniform(-2200, 2200), 1, rnd.uniform(300, 700), rnd.uniform(300, 700), 'up', roll=rnd.uniform(0, 360), depth=12)
for x in (-3500, -2300, -500, 900, 2700, 3400): D('Decal_Sten_Leak_Ink', x, 2378, 230, 340, 340, '-y')
for x in (-3000, -1900, -300, 1700, 3100): D('Decal_Sten_Leak_Ink', x, -2378, 230, 340, 340, '+y')

# =================================================================== backdrop: only seen, never reached
f = 'Backdrop'
for i, (m, x, y, z, r) in enumerate((('A', 1500, -9500, -5200, 10), ('B', -4200, -11500, -4600, -14), ('C', 6200, -12500, -7000, 24), ('B', 11500, -5200, -4300, 70), ('A', 13000, 1800, -4600, 40), ('C', 10500, 8200, -7200, 5), ('B', 3000, 11500, -4900, 8), ('A', -2600, 9800, -5600, -20), ('C', -8800, 9500, -7600, 33), ('A', -12500, 2800, -4700, 12), ('B', -11800, -3800, -4900, 80), ('C', -9500, -10500, -6600, 50), ('A', -700, -16000, -3600, 0), ('B', 8500, -17500, -3200, 30), ('C', 17500, -9000, -5000, 15), ('A', 7000, 16500, -4000, 45))):
    K('Skyline_' + m, x, y, z, r, f, solid=False, Facade='Facade' if i % 3 else 'Facade_Dark')
for y, r in ((-2620, 0), (2620, 180)):  # the roof goes on for a little outside the wall
    for x in range(-3800, 3801, 400): K('Block_400x400x400', x, y + (-0 if y < 0 else 0), -20, 0, f, solid=False, Surface='Concrete_Mossy' if y < 0 else 'Concrete_Dark')
for x in (-4220, 4220):
    for y in range(-2600, 2601, 400): K('Block_400x400x400', x, y, -20, 0, f, solid=False, Surface='Concrete')
for m, x, y, r in (('HVAC_200x200x150', 700, -2640, 0), ('Mast_800', 2600, -2640, 0), ('Dish_200', -2700, -2640, 30), ('HVAC_200x200x150', -600, 2640, 0), ('Mast_800', -2300, 2640, 0), ('Dish_200', 3300, 2640, 200)): K(m, x, y, 380, r, f, solid=False)
g = spawn(unreal.StaticMeshActor, 0, 0, -3800, None, f, 'Street far below'); g.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane')); g.static_mesh_component.set_material(0, unreal.load_asset(MI['Rubber'])); g.set_actor_scale3d(V(900, 900, 1)); g.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)

# =================================================================== invisible fence: stops bodies, not bullets, sight, grapples or wall runs
for x, y, z, sx, sy, sz in ((0, -2460, 1500, 84, 1.2, 22), (0, 2460, 1500, 84, 1.2, 22), (-4060, 0, 1500, 1.2, 50, 22), (4060, 0, 1500, 1.2, 50, 22), (0, 0, 2650, 84, 50, 1)):
    a = spawn(unreal.StaticMeshActor, x, y, z, None, 'Gameplay/Fence', 'Fence'); c = a.static_mesh_component; c.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube')); a.set_actor_scale3d(V(sx, sy, sz)); a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_cast_shadow(False); c.set_collision_profile_name('InvisibleWallDynamic')

# candles: wax that lets light through; no collision
for x, y, z in ((95, -40, 0), (-95, 40, 0), (-330, -1930, 0), (2910, 780, 100)):
    K('Candles', x, y, z, rnd.randrange(360), 'Dressing/Candles', solid=False); light(x, y, z + 58, (1, .5, .18), 1.6, 480, 'Light/Candles')

# glowing fungi in the damp corners, dust in the rooms; no collision, no lamps
f = 'Dressing/Fungi'
for i, (x, y) in enumerate(((335, -1955), (-345, -1255), (345, -1270), (-120, -1590), (-3950, 2335), (3950, 2335), (-2820, 2345), (3560, 2345), (-3480, 1770), (700, 2340), (-3940, -2330), (2870, -2335))): K('Fungi', x, y, 0, rnd.randrange(360), f, s=rnd.uniform(.9, 1.5), solid=False, Fungus='Fungus_Teal' if i % 3 else 'Fungus_Violet')
for i, (x, y, z, r) in enumerate(((-3930, 2378, 90, 180), (3890, 2378, 100, 180), (-2900, 2378, 80, 180), (3480, 2378, 95, 180), (-2920, -2378, 85, 0), (2790, -2378, 90, 0), (-3890, -2378, 90, 0))): K('Fungi_Shelf', x, y, z, r, f, s=rnd.uniform(.9, 1.3), solid=False, Fungus='Fungus_Violet' if i % 3 == 0 else 'Fungus_Teal')
for x, y, z in ((-300, -300, 0), (300, -300, 0), (-300, 300, 0), (300, 300, 0), (-300, -300, 380), (300, 300, 380), (0, -1600, 0), (3150, 400, 0), (3500, 1200, 0), (-3400, -800, 400)):
    a = K('Dust_400', x, y, z, rnd.randrange(360), 'Dressing/Dust', solid=False); a.static_mesh_component.set_cast_shadow(False)

# =================================================================== starts, posts, menu camera
f = 'Gameplay'
for side, yaw, z, pts in (('West', 0, 492, ((-3760, -660), (-3760, -420), (-3760, -1200), (-3890, -290), (-3890, -1050), (-3890, -560))), ('East', 180, 92, ((3400, 830), (3400, 1000), (3560, 830), (3560, 1000), (3720, 830), (3720, 1000)))):
    for i, (x, y) in enumerate(pts): a = spawn(unreal.PlayerStart, x, y, z, R(yaw), f + '/Starts', 'Start_%s_%d' % (side, i)); a.set_editor_property('player_start_tag', '%s_%d' % (side, i))
for tag, x, y, z, yaw in (('HoldEast', 100, -1500, 492, 180), ('HoldEast', 2910, 300, 492, 180), ('HoldWest', -2950, -1300, 492, 0), ('HoldWest', 60, 1980, 352, 0), ('MenuStage', -3850, 1130, 106, 2),
                          ('BotWay_0', -3450, -800, 492, 0), ('BotWay_1', -3450, -370, 492, 0), ('BotWay_2', -3000, -370, 492, 0), ('BotWay_3', -2850, -200, 492, 0), ('BotWay_4', -1950, -200, 92, 0)):  # the bots' way down from the studio
    a = spawn(unreal.TargetPoint, x, y, z, R(yaw), f, tag); a.set_editor_property('tags', [tag])

# =================================================================== light, sky, fog, colour
f = 'Light'
moon = spawn(unreal.DirectionalLight, 0, 0, 2000, R(-68, -52), f, 'Moon'); c = moon.get_component_by_class(unreal.DirectionalLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE)  # a cold edge on everything, from the side, so it blinds neither team
c.set_intensity(.55); c.set_light_color(unreal.LinearColor(.42, .58, 1, 1)); c.set_editor_property('atmosphere_sun_light', False); c.set_editor_property('light_source_angle', 2.0); c.set_editor_property('volumetric_scattering_intensity', .6)
spawn(unreal.SkyAtmosphere, 0, 0, 0, None, f)  # black without a sun; the sky light's live capture asks for it
sky = spawn(unreal.SkyLight, 0, 0, 1000, None, f); c = sky.get_component_by_class(unreal.SkyLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('real_time_capture', True); c.set_editor_property('lower_hemisphere_is_black', False); c.set_editor_property('lower_hemisphere_color', unreal.LinearColor(.030, .030, .040, 1)); c.set_intensity(1.8)
fog = spawn(unreal.ExponentialHeightFog, 0, 0, 0, None, f, 'Fog'); c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)  # the city's own light, caught in the rain
for k, v in dict(fog_density=.045, fog_height_falloff=.06, start_distance=300.0, fog_max_opacity=1.0, fog_inscattering_luminance=unreal.LinearColor(.0085, .0085, .0125, 1), directional_inscattering_luminance=unreal.LinearColor(0, 0, 0, 1), enable_volumetric_fog=True, volumetric_fog_scattering_distribution=.3, volumetric_fog_extinction_scale=1.1, volumetric_fog_distance=6000.0).items():
    try: c.set_editor_property(k, v)
    except Exception as e: unreal.log_warning('AK fog %s: %s' % (k, e))
rain = spawn(unreal.BLRain, 0, 0, 500, None, f, 'Rain'); rain.get_editor_property('curtain').set_static_mesh(unreal.load_asset(MESH['RainCurtain'])); rain.get_editor_property('curtain').set_material(0, unreal.load_asset(MI['Rain']))
pp = spawn(unreal.PostProcessVolume, 0, 0, 0, None, f, 'Colour'); pp.set_editor_property('unbound', True); st = pp.get_editor_property('settings')
for k, v in dict(bloom_intensity=.70, vignette_intensity=.42, scene_fringe_intensity=.3, motion_blur_amount=0.0, auto_exposure_bias=.2, auto_exposure_min_brightness=.12, auto_exposure_max_brightness=.8, lumen_skylight_leaking=0.0, lumen_diffuse_color_boost=1.0, lumen_final_gather_quality=1.0, lumen_scene_lighting_quality=1.0, lumen_reflection_quality=1.0, lumen_max_reflection_bounces=2, lumen_ambient_occlusion_intensity=1.0,
              path_tracing_max_bounces=12, path_tracing_samples_per_pixel=256, path_tracing_enable_denoiser=True, path_tracing_enable_emissive_materials=True, color_saturation=unreal.Vector4(1.0, 1.0, 1.0, 1), color_contrast=unreal.Vector4(1.10, 1.10, 1.10, 1), color_gain_shadows=unreal.Vector4(.90, 1.0, 1.10, 1)).items():
    st.set_editor_property('override_' + k, True); st.set_editor_property(k, v)
pp.set_editor_property('settings', st)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world() if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem) else unreal.EditorLevelLibrary.get_editor_world()
ws = world.get_world_settings(); ws.set_editor_property('default_game_mode', unreal.load_class(None, '/Script/Frames.BLMapGameMode')); ws.set_editor_property('kill_z', -2000.0)
ok = LES.save_current_level(); unreal.log('AKCHECK level saved %s actors %d kit pieces %d decals %d' % (ok, len(EAS.get_all_level_actors()), sum(COUNT.values()), len(LOW)))
