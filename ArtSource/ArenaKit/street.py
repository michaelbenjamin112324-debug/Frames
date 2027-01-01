"""What the slum maps share: placing kit pieces, the outer walls, the city behind them, night, rain and starts.
Used by every build_map_*.py. X east, Y south, Z up, cm, grid 400.
Pieces that hang on a wall or have a front look towards +Y at yaw 0. Ramps climb towards +X at yaw 0."""
import math, random
import unreal
ROOT = '/Game/ArenaKit'
EAL = unreal.EditorAssetLibrary
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MESH = {p.split('/')[-1].split('.')[0][6:]: p.split('.')[0] for p in EAL.list_assets(ROOT + '/Meshes', True, False)}
MI = {p.split('/')[-1].split('.')[0][6:]: p.split('.')[0] for p in EAL.list_assets(ROOT + '/Materials', True, False)}
V, R = unreal.Vector, lambda yaw=0, pitch=0, roll=0: unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)
HAZ = type(unreal.get_default_object(unreal.BLHazard).get_editor_property('kind'))
LIME, CORAL, PURPLE, WARM, MINT = (.62, 1, .08), (1, .16, .16), (.35, .12, 1), (1, .62, .32), (.2, 1, .6)
SODIUM, CYAN, MAGENTA, RED, SICK, COLD = (1, .42, .12), (.08, .72, 1), (1, .06, .42), (1, .05, .03), (.45, 1, .72), (.75, .9, 1)
rnd = random.Random(1); COUNT = {}; LOW = []; BATCH = {}; NAME = ''

def begin(name, seed):
    """Opens the map empty. It only ever touches the map of that name."""
    global rnd, NAME
    NAME = name; rnd = random.Random(seed); COUNT.clear(); LOW.clear(); BATCH.clear(); path = ROOT + '/Maps/' + name
    if EAL.does_asset_exist(path):
        LES.load_level(path)
        for a in EAS.get_all_level_actors():
            if not isinstance(a, (unreal.WorldSettings, unreal.Brush)) or isinstance(a, unreal.Volume): EAS.destroy_actor(a)
    else: LES.new_level(path)

# =================================================================== placing
def spawn(cls, x, y, z, rot=None, folder='', label=None):
    a = EAS.spawn_actor_from_class(cls, V(x, y, z), rot or R()); a.set_folder_path(folder)
    if label: a.set_actor_label(label)
    return a
def slots_of(m): return [str(q.get_editor_property('material_slot_name')) for q in m.get_editor_property('static_materials')]
def K(mesh, x, y, z=0, yaw=0, folder='Layout', s=None, pitch=0, roll=0, solid=True, **mats):
    """A kit piece. mats: Slot='material without MI_AK_'. Copies of the same piece and paint end up in one batch: one actor, one draw, each copy with its own collision.
    In the editor: pick the batch, then a copy in its list, to move it by hand."""
    N(mesh, x, y, z, yaw, folder, s or 1, shadow=True, solid=solid, pitch=pitch, roll=roll, **mats)
def N(mesh, x, y, z=0, yaw=0, folder='Backdrop', s=1, speed=0, span=0, shadow=False, solid=False, pitch=0, roll=0, **mats):
    """A piece nobody can touch, unless it is solid. All copies of the same piece and paint are drawn in one go. speed: cm a second along its nose, span: how far out it turns up again."""
    s = V(*s) if isinstance(s, tuple) else V(s, s, s)
    BATCH.setdefault((mesh, folder.split('/')[0], speed, span, shadow, solid, tuple(sorted(mats.items()))), []).append(unreal.Transform(location=V(x, y, z), rotation=R(yaw, pitch, roll), scale=s))
def batches():
    for (mesh, folder, speed, span, shadow, solid, mats), places in BATCH.items():
        a = spawn(unreal.BLBatch, 0, 0, 0, None, folder, '%s x%d' % (mesh, len(places))); m = unreal.load_asset(MESH[mesh]); c = a.get_editor_property('copies'); names = slots_of(m)
        c.set_mobility(unreal.ComponentMobility.MOVABLE if speed else unreal.ComponentMobility.STATIC); c.set_static_mesh(m); c.set_cast_shadow(shadow); c.set_collision_profile_name('BlockAll' if solid else 'NoCollision'); COUNT[mesh] = COUNT.get(mesh, 0) + len(places)
        for k, v in mats: c.set_material(names.index(k), unreal.load_asset(MI[v]))
        c.add_instances(places, False); a.set_editor_property('speed', float(speed)); a.set_editor_property('span', float(span))
    t = 'copies: %d pieces in %d draws' % (sum(map(len, BATCH.values())), len(BATCH)); BATCH.clear(); print(t)
def D(mi, x, y, z, w, h, face, folder='Paint', roll=0, depth=30):
    """A decal of w x h, seen from `face`: +x -x +y -y or up."""
    n = {'+x': (1, 0, 0), '-x': (-1, 0, 0), '+y': (0, 1, 0), '-y': (0, -1, 0), 'up': (0, 0, 1)}[face]
    right = (-math.sin(math.radians(roll)), math.cos(math.radians(roll)), 0) if face == 'up' else (n[1], -n[0], 0)
    rot = unreal.MathLibrary.make_rot_from_xz(V(-n[0], -n[1], -n[2]), V(*right))
    mi = mi.replace('Decal_', ''); a = spawn(unreal.DecalActor, x, y, z, rot, folder, 'Decal_' + mi); d = a.decal
    d.set_decal_material(unreal.load_asset(MI['Decal_' + mi])); d.set_editor_property('decal_size', V(depth, h / 2, w / 2)); d.set_editor_property('sort_order', len(LOW)); d.set_editor_property('fade_screen_size', .002); LOW.append(a); return a
def light(x, y, z, col, power, radius, folder='Light/Neon', shadows=False):
    a = spawn(unreal.PointLight, x, y, z, None, folder); c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units', unreal.LightUnits.UNITLESS); c.set_intensity(power * 450); c.set_light_color(unreal.LinearColor(*col, 1)); c.set_attenuation_radius(radius); c.set_cast_shadows(shadows)
    c.set_editor_property('source_radius', 4.0); c.set_editor_property('soft_source_radius', 12.0); c.set_editor_property('volumetric_scattering_intensity', 1.4)
def hazard(kind, mesh, x, y, z=0, yaw=0, at=(0, 0, 0), col=SODIUM, power=0, radius=900, reach=None, pool=None, shadows=False, folder='Street', **mats):
    """Something that answers to bullets: Barrel, Fusebox, Lamp or Fire. `at` is where its light sits, seen from the mesh."""
    a = spawn(unreal.BLHazard, x, y, z, R(yaw), folder + '/' + kind); m = unreal.load_asset(MESH[mesh]); COUNT[mesh] = COUNT.get(mesh, 0) + 1; a.set_actor_label('%s_%03d' % (kind, COUNT[mesh]))
    a.set_editor_property('kind', getattr(HAZ, kind.upper())); c = a.get_editor_property('model'); c.set_static_mesh(m); names = slots_of(m)
    for k, v in mats.items(): c.set_material(names.index(k), unreal.load_asset(MI[v]))
    l = a.get_editor_property('light'); l.set_relative_location(V(*at), False, False); l.set_editor_property('intensity_units', unreal.LightUnits.UNITLESS); l.set_intensity(power * 450); l.set_light_color(unreal.LinearColor(*col, 1)); l.set_attenuation_radius(radius); l.set_cast_shadows(shadows); l.set_editor_property('source_radius', 6.0); l.set_editor_property('volumetric_scattering_intensity', 1.5)
    a.set_editor_property('reach', float(reach if reach else radius * .75))
    if pool: a.set_editor_property('pool', V(*pool))
    return a
def barrel(x, y, z=0): hazard('Barrel', 'FuelBarrel', x, y, z)
def fire(x, y, z=0): hazard('Fire', 'FireDrum', x, y, z, at=(0, 0, 118), col=(1, .36, .08), power=26, radius=1100); D('Mark_Burn', x, y, z + 1, 260, 260, 'up', 'Stories')
def pole(x, y, yaw, col=SODIUM, shadows=False, power=40): hazard('Lamp', 'StreetLamp_Pole', x, y, 0, yaw, at=(0, 112, 420), col=col, power=power, radius=1500, shadows=shadows)
def walllamp(x, y, yaw, col=SODIUM, power=26, z=380): hazard('Lamp', 'StreetLamp_Wall', x, y, z, yaw, at=(0, 112, -24), col=col, power=power, radius=1300)
def roomlamp(x, y, z=356, yaw=0, col=SODIUM, glow='Glow_Sodium', power=12, shadows=False): hazard('Lamp', 'Lamp_200', x, y, z, yaw, at=(0, 0, -40), col=col, power=power, radius=1000, shadows=shadows, Glow=glow)
def fusebox(x, y, yaw, pool, reach=330): hazard('Fusebox', 'Fusebox', x, y, 200, yaw, pool=pool, reach=reach)
def loose(x, y, z=0): spawn(unreal.TargetPoint, x, y, z + 40, R(rnd.uniform(0, 360)), 'Gameplay/Loose', 'Loose').set_editor_property('tags', ['Loose'])

class Side:
    """Builds the same thing for one team. 'turn': the other half is turned by 180 degrees. 'mirror': it is mirrored east to west."""
    def __init__(self, s, how):
        self.s, self.how = s, how; self.c = 'Lime' if s > 0 else 'Coral'; self.col = LIME if s > 0 else CORAL; self.west = s > 0
    def at(self, x, y): return (self.s * x, self.s * y if self.how == 'turn' else y)
    def yaw(self, yaw, along=False):
        if self.s > 0: return yaw
        return yaw + 180 if self.how == 'turn' else 180 - yaw if along else -yaw
    def K(self, mesh, x, y, z=0, yaw=0, folder='Layout', **k): return K(mesh, *self.at(x, y), z, self.yaw(yaw, mesh.startswith(('Ramp', 'Stairs'))), folder, **k)
    def do(self, fn, x, y, *a, yaw=None, **k):  # any of the helpers above
        if yaw is not None: k['yaw'] = self.yaw(yaw)
        return fn(*self.at(x, y), *a, **k)
    def D(self, mi, x, y, z, w, h, face, **k):
        if self.s < 0: face = {'+x': '-x', '-x': '+x', '+y': '-y' if self.how == 'turn' else '+y', '-y': '+y' if self.how == 'turn' else '-y', 'up': 'up'}[face]; k['roll'] = self.yaw(k.get('roll', 0), True) if face == 'up' else 0
        D(mi, *self.at(x, y), z, w, h, face, **k)
def both(how, fn):
    for s in (1, -1): fn(Side(s, how))

def building(S, x0, y0, nx, ny, z, look, folder, roof='Concrete_Mossy', floor=None, skip=()):
    """Walls round nx x ny cells of 400, first cell's corner at (x0, y0). look: four strings N S W E, one letter per wall:
    # wall  D door  W window  G glass  P parapet  R railing  . nothing. roof: slab on top, skip: cells (i, j) left open."""
    M = {'#': 'Wall_400x400', 'D': 'WallDoor_400x400', 'W': 'WallWindow_400x400', 'G': 'WallGlass_400x400', 'P': 'Parapet_400x100', 'R': 'Railing_400'}
    def one(ch, x, y, yaw):
        if ch == '.': return
        k = {}
        if ch in '#WD': k['Surface'] = rnd.choice(PAL if ch != '#' or rnd.random() < .55 else GRAF)
        if ch == 'D': k.update(Accent='Metal_' + S.c, Glow='Glow_' + S.c)
        S.K(M[ch], x, y, z, yaw, folder, **k)
    for i, ch in enumerate(look[0]): one(ch, x0 + 200 + 400 * i, y0, 180)
    for i, ch in enumerate(look[1]): one(ch, x0 + 200 + 400 * i, y0 + 400 * ny, 0)
    for j, ch in enumerate(look[2]): one(ch, x0, y0 + 200 + 400 * j, 90)
    for j, ch in enumerate(look[3]): one(ch, x0 + 400 * nx, y0 + 200 + 400 * j, -90)
    for i in range(nx):
        for j in range(ny):
            if roof and (i, j) not in skip: S.K('Floor_400x400', x0 + 200 + 400 * i, y0 + 200 + 400 * j, z + 400, 0, folder, Surface=roof)
PAL = ['Plaster_Bone_Filthy', 'Plaster_Slate_Filthy', 'Concrete']; GRAF = ['Wall_Graf_Water', 'Wall_Graf_Rent']

# =================================================================== the shell of every map
def shell(hx, hy, ground, pal, graf, signs):
    """Ground, outer walls, tenements close behind them, the city, and the invisible fence. hx, hy: half the size."""
    global PAL, GRAF
    PAL, GRAF = pal, graf; f = 'Layout/Outer wall'
    for i in range(hx // 400):
        for j in range(hy // 400):
            x, y = -hx + 400 + i * 800, -hy + 400 + j * 800; K('Floor_800x800', x, y, 0, rnd.choice((0, 90, 180, 270)), 'Layout/Ground', Surface=ground(x, y))
    look = lambda: rnd.choice(PAL) if rnd.random() < .7 else rnd.choice(GRAF)
    for x in range(-hx + 200, hx, 400):
        for s in (-1, 1):
            K('Wall_400x400', x, s * hy, 0, 0 if s < 0 else 180, f, Surface=look())
            if rnd.random() < .7: K('Parapet_400x100', x, s * hy, 400, 0, f)
    for y in range(-hy + 200, hy, 400):
        for s in (-1, 1): K('Wall_400x400', s * hx, y, 0, -90 if s < 0 else 90, f, Surface=look())
    for x in (-hx, hx):
        for y in (-hy, hy): K('Pillar_400', x, y, 0, 0, f)
    # solid houses fill the rest of the bots' grid (80 x 48 m), so nobody plans a walk out there
    H = lambda x, y: K('Block_400x400x400', x, y, -20, 0, 'Backdrop/Houses', Surface=rnd.choice(('Concrete_Mossy', 'Concrete_Dark', 'Concrete')))
    for x in range(-4200, 4201, 400):
        for q in (-1, 1): H(x, q * (hy + 226))
    for k in range(1 + max(0, math.ceil((3800 - hx - 427) / 400))):
        for y in range(-hy + 200, hy, 400):
            for q in (-1, 1): H(q * (hx + 226 + 400 * k), y)
    def tenement(cols, storeys, at, q, axis):
        for n, t in enumerate(cols):
            for k in range(storeys - (n % 3 == 1)):
                z = 380 + k * 400; face = q * at; yaw = (0 if q < 0 else 180) if axis == 'x' else (-90 if q < 0 else 90)
                P = lambda along, out: (along, face - q * out) if axis == 'x' else (face - q * out, along)
                N('Block_400x400x400', *P(t, -200), z, 0, 'Backdrop/Tenements', shadow=True, Surface=rnd.choice(('Concrete_Dark', 'Concrete', 'Plaster_Slate_Filthy', 'Plaster_Bone_Filthy', 'Plaster_Coral_Filthy', 'Metal_Rust')))
                for h in (-95, 95):
                    e = rnd.random()
                    if e < .42: N('Window_200x100', *P(t + h, 3), z + 210, yaw, 'Backdrop/Tenements', s=.72, Sign='Win_' + rnd.choice(('Argue', 'Alone', 'Alone', 'Tv')))
                    elif e < .62: N('ACUnit_90', *P(t + h, 3), z + 170, yaw, 'Backdrop/Tenements')
                if axis == 'x' and rnd.random() < .3: N('Laundry_400', *P(t, 15), z + 330, yaw, 'Backdrop/Tenements')
                if rnd.random() < .3: N('Pipes_400', *P(t, 3), z + 20, yaw, 'Backdrop/Tenements')
    w = hx
    for q in (-1, 1):
        tenement(range(-w + 600, -400, 400), 4 if q < 0 else 3, hy + 360, q, 'x'); tenement(range(600, w - 200, 400), 3 if q < 0 else 4, hy + 360, q, 'x'); tenement(range(-600, 1001, 400), 4, hx + 360, q, 'y')
    # four big signs on the roofs, blades between them
    for (x, q, m, c) in signs:
        K('Sign_800x400_Legs', x, q * (hy + 330), 380, 0 if q < 0 else 180, 'Dressing/Signs', Sign=m, solid=False); light(x, q * (hy + 60), 760, c, 46, 1900)
    for i, (m, x, y, z, r) in enumerate((('A', 1500, -9500, -5200, 10), ('B', -4200, -11500, -4600, -14), ('C', 6200, -12500, -7000, 24), ('B', 11500, -5200, -4300, 70), ('A', 13000, 1800, -4600, 40), ('C', 10500, 8200, -7200, 5), ('B', 3000, 11500, -4900, 8), ('A', -2600, 9800, -5600, -20), ('C', -8800, 9500, -7600, 33), ('A', -12500, 2800, -4700, 12), ('B', -11800, -3800, -4900, 80), ('C', -9500, -10500, -6600, 50), ('A', -700, -16000, -3600, 0), ('B', 8500, -17500, -3200, 30), ('C', 17500, -9000, -5000, 15), ('A', 7000, 16500, -4000, 45))):
        N('Skyline_' + m, x, y, z, r, 'Backdrop', Facade='Facade' if i % 3 else 'Facade_Dark')
    g = spawn(unreal.StaticMeshActor, 0, 0, -3800, None, 'Backdrop', 'Street far below'); c = g.static_mesh_component; c.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane')); c.set_material(0, unreal.load_asset(MI['Rubber'])); g.set_actor_scale3d(V(900, 900, 1)); c.set_collision_profile_name('NoCollision')
    murals(hx, hy); city(hx, hy, hx + hy); garrison(hx, hy, seed=hx - hy)
    # stops bodies, not bullets, sight, grapples or wall runs
    for x, y, z, sx, sy, sz in ((0, -hy - 60, 1500, hx / 50 + 4, 1.2, 22), (0, hy + 60, 1500, hx / 50 + 4, 1.2, 22), (-hx - 60, 0, 1500, 1.2, hy / 50 + 2, 22), (hx + 60, 0, 1500, 1.2, hy / 50 + 2, 22), (0, 0, 2650, hx / 50 + 4, hy / 50 + 2, 1)):
        a = spawn(unreal.StaticMeshActor, x, y, z, None, 'Gameplay/Fence', 'Fence'); c = a.static_mesh_component; c.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube')); a.set_actor_scale3d(V(sx, sy, sz)); a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_cast_shadow(False); c.set_collision_profile_name('InvisibleWallDynamic')
    # what gathers along the walls. None of it blocks
    for x in range(-hx + 500, hx - 300, 620):
        for s in (-1, 1):
            e = rnd.random(); xx = x + rnd.uniform(-150, 150); yaw = 0 if s < 0 else 180
            if e < .38: K('TrashPile_300', xx, s * (hy - 24), 0, yaw, 'Dressing/Trash', s=rnd.uniform(.7, 1.05))
            elif e < .55: K('Tyres', xx, s * (hy - 110), 0, rnd.uniform(0, 360), 'Dressing/Trash')
            elif e < .72: N('Pipes_400', xx, s * (hy - 38), 340, 0, 'Dressing', shadow=True)
            elif e < .86: N('Fungi_Shelf', xx, s * (hy - 22), rnd.uniform(70, 110), yaw, 'Dressing/Fungi', Fungus=rnd.choice(('Fungus_Teal', 'Fungus_Violet')))
            if rnd.random() < .5: D('Sten_Leak_Ink', xx + 100, s * (hy - 22), 230, 340, 340, '+y' if s < 0 else '-y')
            if rnd.random() < .45: D(rnd.choice(('Poster_Juno', 'Poster_Curfew', 'Poster_Eviction', 'Poster_Nullwave', 'Graf_Tags', 'Graf_Who')), xx - 160, s * (hy - 22), 195, 150, 225, '+y' if s < 0 else '-y')
    for i in range(14): D('Sten_Stain_Ink', rnd.uniform(-hx + 300, hx - 300), rnd.uniform(-hy + 200, hy - 200), 1, rnd.uniform(300, 700), rnd.uniform(300, 700), 'up', roll=rnd.uniform(0, 360), depth=12)

def murals(hx, hy, seed=3):
    """The loud ones, seven metres wide, where the outer walls have room for them."""
    r = random.Random(hx * 7 + hy + seed); names = ['Graf_' + n for n in ('Glitch', 'Cat', 'Loud', 'Grin', 'Fly', 'Hand', 'Wake', 'Runner', 'Nine', 'NoGods')]; r.shuffle(names)
    spots = [(k * hx + r.uniform(-120, 120), q * (hy - 21), '+y' if q < 0 else '-y') for q in (-1, 1) for k in (-.66, 0, .66)] + [(q * (hx - 21), r.uniform(-.3, .3) * hy, '+x' if q < 0 else '-x') for q in (-1, 1)]
    for (x, y, face), n in zip(spots, names): D(n, x, y, 205, 720, 360, face, 'Paint/Murals')

def city(hx, hy, seed=9):
    """The city beyond the houses: towers with billboards, a railway over the arena, traffic. Its light is painted on, so it costs no lamps."""
    r = random.Random(seed); f = 'Backdrop/City'; far = lambda mesh, x, y, z, yaw, **k: N(mesh, x, y, z, yaw, f, **k); towers = []
    wide, tall = ['Neo_Orbit', 'Neo_Sleep', 'Neo_Kite', 'Neo_Halo', 'Neo_Noodle'], ['Neo_Mirror', 'Neo_Lung']; r.shuffle(wide); r.shuffle(tall); glow = ('Glow_Cyan', 'Glow_Orange', 'Glow_Cyan', 'Glow_Coral', 'Glow_Orange')
    for i in range(9):
        a = math.radians(i * 40 + r.uniform(-9, 9) + 12); d = r.uniform(7600, 10500); x, y = d * math.cos(a), d * math.sin(a); face = math.degrees(math.atan2(-y, -x)) - 90
        if abs(x - 900) < 2100: x = 900 + math.copysign(2100, x - 900)  # clear of the railway
        towers.append((x, y)); far('Mega_' + 'ABC'[i % 3], x, y, r.uniform(-4600, -3300), face, Glow=glow[i % 5], Facade='Facade' if i % 2 else 'Facade_Dark')
        out = 1 - 900 / d  # the billboard hangs in front of its tower
        if i % 4 == 3: far('Billboard_1000x2000', x * out, y * out, r.uniform(300, 900), face, s=1.5, Sign=tall[i // 4 % 2], Glow=glow[(i + 1) % 5])
        else: far('Billboard_2000x1000', x * out, y * out, r.uniform(700, 2300), face, s=r.uniform(1.0, 1.45), Sign=wide[i % 5], Glow=glow[(i + 1) % 5])
    far('FarCity', 0, 0, 0, r.uniform(0, 360))
    for k in range(-10, 11): far('Rail_1600', 900, k * 1600, 1850, 90, Surface='Metal_Slate', Glow='Glow_Cyan')
    for y in (-hy - 1700, hy + 1700, -hy - 6500, hy + 6500): far('RailPylon', 900, y, -625, 0, Surface='Concrete_Dark', Glow='Glow_Coral')
    for k in range(4): far('Train_1800', 900, -hy - 2700 - 1850 * k, 2035, 90, speed=2400, span=16500, Surface='Metal_Bone', Glow='Glow_Sodium', Accent='Metal_Coral')
    lanes = 0
    while lanes < 16:  # lanes that miss every tower
        yaw = r.choice((0, 180, 90, 270)) + r.uniform(-12, 12); side = r.uniform(-5600, 5600); c, n = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        if any(abs(-n * x + c * y - side) < 1900 for x, y in towers): continue
        along = r.uniform(-14000, 14000); lanes += 1
        far('Flyer', c * along - n * side, n * along + c * side, r.uniform(1500, 3900) if abs(side) > hy + 900 else r.uniform(2300, 3900), yaw, s=r.uniform(1.0, 1.5), speed=(900, 1300)[lanes % 2], span=15000, Surface=('Metal_Ink', 'Metal_Coral', 'Metal_Bone', 'Metal_Gun')[lanes % 4], Glow='Glow_Cyan', Accent='Glow_Coral')
    blades = ['Neo_Udon', 'Neo_Rooms', 'Neo_Parts', 'Neo_Tatt', 'Neo_Live', 'Neo_Clinic']
    for i, x in enumerate(range(-hx + 700, hx - 400, 900)):
        for q in (-1, 1): far('SignBlade_100x300', x + r.uniform(-120, 120), q * (hy + 275), r.uniform(470, 700), 90, s=1.7, Sign=blades[(i + (q > 0) * 3) % 6])
    # holograms over the outer walls, steam where the wet floor meets the warm drains
    for i, x in enumerate((-.62, -.2, .24, .6)):
        for q in (-1, 1): N('Holo_300x400', x * hx + r.uniform(-150, 150), q * (hy - 40), r.uniform(500, 620), 0 if q < 0 else 180, 'Dressing/Holograms', s=r.uniform(.85, 1.15), Holo='Holo_' + ('Mirror', 'Lung', 'Udon', 'Tatt')[(i + (q > 0) * 2) % 4], Glow=('Glow_Cyan', 'Glow_Orange', 'Glow_Orange', 'Glow_Coral')[(i + (q > 0) * 2) % 4])
    for i in range(12): q = r.choice((-1, 1)); N('Steam_200x450', r.uniform(-hx + 300, hx - 300), q * (hy - r.uniform(60, 260)), 4, r.uniform(0, 360), 'Dressing/Steam', s=(r.uniform(.9, 1.6), 1, r.uniform(.7, 1.2)), Steam='Steam' if i % 3 else 'Steam_Warm')
    for i in range(8): q = r.choice((-1, 1)); N('Steam_200x450', r.uniform(-hx, hx), q * (hy + 300), r.uniform(900, 1700), r.uniform(0, 360), 'Dressing/Steam', s=(2.6, 1, 2.0), Steam='Steam')

def garrison(hx, hy, clad=True, seed=5):
    """The force that locked the quarter down: armour on the outer walls, guns on their corners, watch posts on the roofs, ships and drones above. None of it blocks."""
    r = random.Random(seed); f = 'Backdrop/Garrison'; kind = lambda: dict(Surface=r.choice(('Metal_Gun', 'Metal_Olive', 'Metal_Gun')), Glow=r.choice(('Glow_Orange', 'Glow_Orange', 'Glow_Cyan')), Sign='Sign_Mil%d' % r.randint(1, 3))
    spots = [(x, q * (hy - 20), 0 if q < 0 else 180) for x in range(-hx + 200, hx, 400) for q in (-1, 1)] + [(q * (hx - 20), y, -90 if q < 0 else 90) for y in range(-hy + 200, hy, 400) for q in (-1, 1)]
    for x, y, yaw in spots if clad else ():
        e = r.random()
        if e < .30: N('Mil_Panel_400x400', x, y, 0, yaw, 'Dressing/Garrison', shadow=False, **kind())
        elif e < .36: N('Mil_Gate_400x400', x, y, 0, yaw, 'Dressing/Garrison', shadow=False, Accent='Metal_Orange', **kind())
    for x in (-hx, hx):
        for y in (-hy, hy): N('Mil_Turret', x, y, 398, math.degrees(math.atan2(-y, -x)) - 90, f, s=1.35, Surface='Metal_Gun', Glow='Glow_Coral', Accent='Metal_Orange')
    for q in (-1, 1): N('Mil_Tower', -q * hx * .6, q * (hy + 560), 1390, 0, f, Surface='Metal_Olive', Glow='Glow_Sodium', Accent='Glow_Coral')
    N('Mil_Dropship', -hx * .45, -hy - 900, 2450, 24, f, s=1.5, Surface='Metal_Gun', Glow='Glow_Cyan', Accent='Glow_Coral', Sign='Sign_Mil1'); N('Mil_Dropship', hx * .5, hy + 1500, 2900, 200, f, s=1.5, Surface='Metal_Olive', Glow='Glow_Orange', Accent='Glow_Coral', Sign='Sign_Mil2')
    for i in range(4): N('Mil_Drone', r.uniform(-hx, hx) if i % 2 else r.uniform(-hx, hx) * .7, r.uniform(-hy, hy) * .8, r.uniform(1050, 1350), (0, 180, 90, 270)[i], f, s=1.3, speed=260, span=hx if i < 2 else hy, Surface='Metal_Gun', Glow='Glow_Coral', Accent='Metal_Orange')

def finish(west, holds, menu, haze=(.0085, .0085, .0125), turn='mirror', east=None):
    """Starts (six for the west, the east gets the same), posts for marksmen, menu camera, night, rain. Then it saves."""
    f = 'Gameplay'
    for s, side in ((1, 'West'), (-1, 'East')):
        S = Side(s, turn)
        for i, (x, y) in enumerate(west): spawn(unreal.PlayerStart, *S.at(x, y), 92, R(0 if s > 0 else 180), f + '/Starts', 'Start_%s_%d' % (side, i)).set_editor_property('player_start_tag', '%s_%d' % (side, i))
        for x, y, z in holds: spawn(unreal.TargetPoint, *S.at(x, y), z + 92, R(0 if s > 0 else 180), f, 'Hold' + side).set_editor_property('tags', ['Hold' + side])
    spawn(unreal.TargetPoint, *menu[:2], 106, R(menu[2]), f, 'MenuStage').set_editor_property('tags', ['MenuStage'])
    night(haze)

def night(haze=(.0085, .0085, .0125)):
    """Moon, sky, fog, rain, the game's rules, and saving. The colour of the picture is in BLLook::Grade, once for all maps."""
    batches(); f = 'Light'; sky = '/Game/ArenaKit/Textures/Backdrop/T_AK_NightSky'
    moon = spawn(unreal.DirectionalLight, 0, 0, 2000, R(-68, -52), f, 'Moon'); c = moon.get_component_by_class(unreal.DirectionalLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_intensity(.55); c.set_light_color(unreal.LinearColor(.42, .58, 1, 1)); c.set_editor_property('atmosphere_sun_light', False); c.set_editor_property('light_source_angle', 2.0); c.set_editor_property('volumetric_scattering_intensity', .6)
    dome = spawn(unreal.StaticMeshActor, 0, 0, 0, None, f, 'Night sky'); c = dome.static_mesh_component; c.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Sphere')); c.set_material(0, unreal.load_asset(MI['NightSky'])); c.set_collision_profile_name('NoCollision'); c.set_cast_shadow(False); dome.set_actor_scale3d(V(1800, 1800, 1800))
    lit = spawn(unreal.SkyLight, 0, 0, 1000, None, f); c = lit.get_component_by_class(unreal.SkyLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('source_type', unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP); c.set_cubemap(unreal.load_asset(sky)); c.set_editor_property('lower_hemisphere_is_black', False); c.set_intensity(1.8)
    fog = spawn(unreal.ExponentialHeightFog, 0, 0, 0, None, f, 'Fog'); c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    for k, v in dict(fog_density=.045, fog_height_falloff=.06, start_distance=300.0, fog_max_opacity=1.0, fog_cutoff_distance=60000.0, fog_inscattering_luminance=unreal.LinearColor(*haze, 1), directional_inscattering_luminance=unreal.LinearColor(0, 0, 0, 1), enable_volumetric_fog=True, volumetric_fog_scattering_distribution=.3, volumetric_fog_extinction_scale=1.1, volumetric_fog_distance=6000.0).items(): c.set_editor_property(k, v)
    rain = spawn(unreal.BLRain, 0, 0, 500, None, f, 'Rain'); c = rain.get_editor_property('curtain'); c.set_static_mesh(unreal.load_asset(MESH['RainCurtain'])); c.set_material(0, unreal.load_asset(MI['Rain']))
    pp = spawn(unreal.PostProcessVolume, 0, 0, 0, None, f, 'Colour'); pp.set_editor_property('unbound', True); st = pp.get_editor_property('settings')
    for k, v in dict(auto_exposure_bias=.2, auto_exposure_min_brightness=.12, auto_exposure_max_brightness=.8, lumen_skylight_leaking=0.0, lumen_max_reflection_bounces=2, path_tracing_max_bounces=12, path_tracing_samples_per_pixel=256, path_tracing_enable_denoiser=True, path_tracing_enable_emissive_materials=True).items(): st.set_editor_property('override_' + k, True); st.set_editor_property(k, v)
    pp.set_editor_property('settings', st)
    ws = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings(); ws.set_editor_property('default_game_mode', unreal.load_class(None, '/Script/Frames.BLMapGameMode')); ws.set_editor_property('kill_z', -2000.0)
    ok = LES.save_current_level(); t = 'AKCHECK %s saved %s actors %d kit pieces %d decals %d' % (NAME, ok, len(EAS.get_all_level_actors()), sum(COUNT.values()), len(LOW)); unreal.log(t); print(t)
