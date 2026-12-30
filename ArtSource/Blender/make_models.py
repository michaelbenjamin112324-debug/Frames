"""Models and rigs everything original in Frames, in real Blender (pip install bpy, or run from Blender's Scripting tab).
Metres. Faces +X, Z up. Blender's -Y is the soldier's right."""
import bpy, math, os, sys
from mathutils import Vector as V, Matrix as M, Quaternion as Q
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets')
def wipe():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n in 'Armor Shell Fabric Dark Cloth Metal Glow Stone'.split(): bpy.data.materials.new(n)
parts = []
def finish(o, mat, bone, bevel, seg=2):
    o.data.materials.append(bpy.data.materials[mat]); bpy.context.view_layer.objects.active = o
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    for p in o.data.polygons: p.use_smooth = True
    if bevel:
        m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = seg; m.limit_method = 'ANGLE'; m.angle_limit = 0.6; m.harden_normals = True
        bpy.ops.object.modifier_apply(modifier='b')
    if bone: o.vertex_groups.new(name=bone).add(range(len(o.data.vertices)), 1, 'REPLACE')
    parts.append(o); return o
def box(bone, mat, at, size, rot=(0, 0, 0), top=(1, 1), shift=(0, 0), bevel=None):
    """A bevelled block. top scales the upper face, shift slides it: enough for armour plates."""
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object
    for v in o.data.vertices:
        if v.co.z > 0: v.co.x = v.co.x * top[0] + shift[0] / size[0]; v.co.y = v.co.y * top[1] + shift[1] / size[1]
    o.scale = size; o.rotation_euler = [math.radians(a) for a in rot]; o.location = at
    return finish(o, mat, bone, min(size) * 0.16 if bevel is None else bevel)
def tube(bone, mat, a, b, r0, r1=None, n=12, bevel=0.0):
    a, b = V(a), V(b); d = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r0, radius2=r0 if r1 is None else r1, depth=d.length); o = bpy.context.object
    o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.location = (a + b) / 2; return finish(o, mat, bone, bevel, 1)
def ball(bone, mat, at, r, squash=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, radius=r); o = bpy.context.object; o.scale = squash; o.location = at; return finish(o, mat, bone, 0)
def ring(bone, mat, at, R, r, rot=(0, 0, 0), n=48):
    bpy.ops.mesh.primitive_torus_add(major_segments=n, minor_segments=8, major_radius=R, minor_radius=r); o = bpy.context.object; o.rotation_euler = [math.radians(a) for a in rot]; o.location = at; return finish(o, mat, bone, 0)
def plate(bone, mat, a, b, t, w, h, out, bevel=None, top=(1, 1)):
    """Armour lying along a limb from a to b: t along it (0 to 1), out = offset direction and distance."""
    a, b = V(a), V(b); d = (b - a); z = d.normalized(); o = V(out); x = (o - z * o.dot(z)).normalized(); y = z.cross(x)
    m = M((x, y, z)).transposed(); s = box(bone, mat, (0, 0, 0), (w, h, d.length * (t[1] - t[0])), top=top, bevel=bevel); s.rotation_euler = m.to_euler(); s.location = a + d * ((t[0] + t[1]) / 2) + x * o.length; return s
def join(name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); o = bpy.context.object; o.name = o.data.name = name; parts.clear(); print(name, sum(len(p.vertices) - 2 for p in o.data.polygons), 'triangles'); return o
def export(name, **k):
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name), export_format='GLB', export_texcoords=False, export_yup=True, export_animations=False, **k)

# ------------------------------------------------------------------ the trooper: exo-suit, jump pack, single slit visor
J = dict(hips=(0, 0, .84), chest=(0, 0, 1.0), head=(.01, 0, 1.30), armR=(0, -.225, 1.20), foreR=(.06, -.30, .985), handR=(.25, -.13, 1.03), armL=(.02, .225, 1.20), foreL=(.20, .27, 1.0), handL=(.43, .01, 1.04),
         legR=(0, -.10, .82), shinR=(.025, -.115, .46), footR=(-.02, -.12, .09), legL=(0, .10, .82), shinL=(.025, .115, .46), footL=(-.02, .12, .09), gun=(.25, -.10, 1.08))
PARENT = dict(hips=None, chest='hips', head='chest', armR='chest', foreR='armR', armL='chest', foreL='armL', legR='hips', shinR='legR', footR='shinR', legL='hips', shinL='legL', footL='shinL', gun='chest')
def trooper():
    wipe()
    # torso: layered plates over cloth
    box('hips', 'Cloth', (0, 0, .87), (.20, .27, .16), top=(.92, .88)); box('hips', 'Dark', (.0, 0, .925), (.235, .31, .05)); box('hips', 'Metal', (.115, 0, .925), (.03, .07, .055))
    for s in (1, -1): box('hips', 'Shell', (.01, .155 * s, .85), (.17, .04, .15), rot=(-10 * s, 0, 0), top=(1, .7)); box('hips', 'Dark', (-.07, .15 * s, .90), (.08, .06, .09))
    box('hips', 'Armor', (.105, 0, .83), (.03, .12, .12), rot=(0, 8, 0), top=(1, 1.35))
    box('chest', 'Cloth', (-.005, 0, 1.03), (.19, .27, .17), top=(1.05, 1.12)); box('chest', 'Dark', (0, 0, 1.165), (.225, .37, .16), top=(.82, .86))
    for s in (1, -1):
        box('chest', 'Armor' if s < 0 else 'Shell', (.105, .083 * s, 1.175), (.075, .148, .15), rot=(0, -9, 7 * s), top=(.7, .92), shift=(-.012, -.004 * s)); box('chest', 'Shell', (.10, .062 * s, 1.055), (.05, .095, .055), rot=(0, 6, 9 * s)); box('chest', 'Shell', (.09, .058 * s, .995), (.045, .085, .05), rot=(0, 10, 9 * s))
        box('chest', 'Dark', (.02, .13 * s, 1.262), (.13, .05, .035), rot=(18 * s, 0, 0)); tube('chest', 'Metal', (.10, .15 * s, 1.09), (-.09, .15 * s, 1.04), .009)
    box('chest', 'Glow', (.143, 0, 1.19), (.012, .010, .085), bevel=.002)
    # jump pack
    box('chest', 'Shell', (-.155, 0, 1.17), (.09, .20, .20), top=(.75, .8)); box('chest', 'Dark', (-.16, 0, 1.05), (.075, .16, .05))
    for s in (1, -1): tube('chest', 'Metal', (-.165, .125 * s, 1.22), (-.18, .135 * s, 1.03), .036, .044, 14, .006); tube('chest', 'Glow', (-.18, .135 * s, 1.034), (-.1815, .136 * s, 1.022), .032, .032, 14); box('chest', 'Shell', (-.15, .165 * s, 1.17), (.07, .02, .10), rot=(0, 5, 0), top=(.6, 1))
    # head: tall helmet, brow, one slit
    tube('head', 'Cloth', (0, 0, 1.25), (.008, 0, 1.34), .062, .058, 14); box('head', 'Dark', (.010, 0, 1.432), (.196, .160, .200), top=(.82, .76), shift=(-.012, 0), bevel=.042)
    box('head', 'Shell', (-.014, 0, 1.492), (.196, .178, .104), top=(.72, .60), shift=(-.022, 0), bevel=.034); box('head', 'Armor', (.092, 0, 1.482), (.060, .158, .034), rot=(0, 14, 0), top=(.6, .85)); box('head', 'Glow', (.101, 0, 1.449), (.022, .128, .018), bevel=.005)
    for s in (1, -1): box('head', 'Shell', (.068, .057 * s, 1.382), (.088, .038, .078), rot=(0, -8, -20 * s), top=(1.1, .8)); tube('head', 'Metal', (-.01, .088 * s, 1.435), (-.01, .106 * s, 1.435), .036, .030, 14, .005); box('head', 'Glow', (-.01, .107 * s, 1.435), (.03, .004, .007), bevel=0)
    tube('head', 'Dark', (.105, .025, 1.365), (.128, .027, 1.36), .022, .019, 12); tube('head', 'Dark', (.105, -.025, 1.365), (.128, -.027, 1.36), .022, .019, 12); tube('head', 'Metal', (-.06, -.095, 1.47), (-.09, -.10, 1.60), .006, .003, 8)
    # arms
    for s, sh, el, ha, A, F in ((-1, 'armR', 'foreR', 'handR', 'armR', 'foreR'), (1, 'armL', 'foreL', 'handL', 'armL', 'foreL')):
        a, e, h = V(J[sh]), V(J[el]), V(J[ha]); out = V((-.02, s, 0)).normalized()
        ball(A, 'Dark', a, .062); tube(A, 'Cloth', a, e, .050, .044, 14); ball(A, 'Dark', e, .046); tube(F, 'Cloth', e, h, .044, .034, 14)
        box(A, 'Armor' if s < 0 else 'Shell', a + V((0, .032 * s, .012)), (.150, .10, .135), rot=(-20 * s, 0, 0), top=(.72, .62), shift=(0, -.018 * s), bevel=.022); box(A, 'Dark', a + V((0, .055 * s, -.062)), (.125, .035, .05), rot=(-12 * s, 0, 0)); box(A, 'Glow', a + V((.0, .083 * s, -.012)), (.055, .006, .009), rot=(-20 * s, 0, 0), bevel=0)
        plate(A, 'Shell', a, e, (.45, .90), .026, .075, out * .046); plate(F, 'Shell', e, h, (.12, .82), .034, .080, out * .036, top=(.8, .72)); plate(F, 'Armor', e, h, (.25, .7), .012, .03, out * .056)
        d = (h - e).normalized(); box(F, 'Dark', h + d * .03, (.085, .055, .06), rot=(0, 0, math.degrees(math.atan2(d.y, d.x))), bevel=.016)
    # legs
    for s, L, S, K in ((-1, 'legR', 'shinR', 'footR'), (1, 'legL', 'shinL', 'footL')):
        a, k, f = V(J[L]), V(J[S]), V(J[K]); fw = V((1, 0, 0)); sd = V((0, s, 0))
        ball(L, 'Cloth', a, .082); tube(L, 'Cloth', a, k, .092, .062, 16); tube(S, 'Cloth', k + V((-.012, 0, -.05)), f, .066, .044, 16)
        plate(L, 'Shell', a, k, (.18, .80), .036, .128, fw * .068 + sd * .022, top=(.9, 1.12)); plate(L, 'Dark', a, k, (.25, .7), .035, .10, sd * .070); plate(L, 'Metal', a, k, (.1, .95), .014, .024, sd * .090)
        ball(L, 'Dark', k, .056); box(S, 'Armor', k + V((.052, 0, .005)), (.045, .088, .105), rot=(0, -6, 0), top=(.75, .75), bevel=.014)
        plate(S, 'Shell', k, f, (.16, .92), .042, .098, fw * .048, top=(.9, 1.22)); plate(S, 'Dark', k, f, (.12, .62), .045, .082, fw * -.040); plate(S, 'Metal', k, f, (.05, 1.0), .012, .022, sd * .060); ball(S, 'Metal', k + sd * .062, .021)
        box(K, 'Dark', f + V((.045, 0, -.050)), (.235, .098, .075), top=(.78, .82), shift=(-.02, 0), bevel=.014); box(K, 'Shell', f + V((.09, 0, -.018)), (.12, .085, .045), rot=(0, 14, 0), top=(.75, .8)); box(K, 'Metal', f + V((.045, 0, -.083)), (.245, .102, .014), bevel=.004)
    # rifle
    g = V((.25, -.10, 1.08)); B = 'gun'
    box(B, 'Dark', g + V((.02, 0, .01)), (.34, .042, .075), top=(.92, .8)); box(B, 'Armor', g + V((.13, 0, .012)), (.22, .050, .052), top=(1, .7)); box(B, 'Dark', g + V((-.21, 0, -.005)), (.14, .036, .085), top=(1, .8), shift=(.02, 0)); box(B, 'Dark', g + V((-.02, 0, -.065)), (.042, .034, .085), rot=(0, 16, 0)); box(B, 'Armor', g + V((.085, 0, -.075)), (.052, .032, .115), rot=(0, -14, 0))
    tube(B, 'Metal', g + V((.22, 0, .018)), g + V((.44, 0, .018)), .012, .012, 10); tube(B, 'Dark', g + V((.40, 0, .018)), g + V((.49, 0, .018)), .021, .019, 10, .003); box(B, 'Dark', g + V((.0, 0, .068)), (.10, .034, .045)); box(B, 'Glow', g + V((.052, 0, .070)), (.006, .022, .026), bevel=0); box(B, 'Glow', g + V((.14, -.026, .012)), (.10, .004, .006), bevel=0); box(B, 'Glow', g + V((.14, .026, .012)), (.10, .004, .006), bevel=0)
    made = [join('Body')]
    # what tells the classes apart at a glance. Vanguard: big shoulders and collar. Rusher: crest and fins. Marksman: hood, cloak, scope eye.
    for s, A, a in ((-1, 'armR', V(J['armR'])), (1, 'armL', V(J['armL']))):
        box(A, 'Shell', a + V((-.005, .050 * s, .052)), (.19, .13, .10), rot=(-24 * s, 0, 0), top=(.78, .62), shift=(0, -.02 * s), bevel=.02); box(A, 'Armor', a + V((-.005, .098 * s, .000)), (.16, .030, .10), rot=(-14 * s, 0, 0), top=(.86, 1), bevel=.01)
    for s in (1, -1): box('chest', 'Shell', (-.03, .115 * s, 1.315), (.17, .035, .10), rot=(-24 * s, 0, 0), top=(.7, .8), bevel=.012)
    box('chest', 'Shell', (-.10, 0, 1.31), (.035, .19, .11), rot=(0, 12, 0), top=(1, .8), bevel=.012); box('chest', 'Armor', (.152, .045, 1.10), (.02, .05, .03)); made.append(join('Vanguard'))
    box('head', 'Armor', (-.035, 0, 1.560), (.20, .026, .075), rot=(0, -10, 0), top=(.55, .5), shift=(-.045, 0), bevel=.007)
    for s, A, F in ((-1, 'armR', 'foreR'), (1, 'armL', 'foreL')):
        a, e, h = V(J[A]), V(J[F]), V(J['handR' if s < 0 else 'handL']); plate(F, 'Armor', e, h, (-.25, .45), .012, .05, V((-.02, s, .1)).normalized() * .066, top=(.6, .4), bevel=.004)
        box('chest', 'Armor', (-.20, .085 * s, 1.24), (.022, .035, .24), rot=(0, -24, 0), top=(.7, .4), shift=(-.03, .02 * s), bevel=.005)
    for K in ('footR', 'footL'): box(K, 'Armor', V(J[K]) + V((-.085, 0, .02)), (.02, .05, .13), rot=(0, -22, 0), top=(.7, .5), bevel=.005)
    made.append(join('Rusher'))
    tube('head', 'Glow', (.098, .040, 1.500), (.106, .040, 1.500), .013, .013, 14); tube('head', 'Metal', (.070, .040, 1.500), (.100, .040, 1.500), .021, .021, 14, .003)
    cloth(); made.append(join('Marksman'))
    arm = bpy.data.armatures.new('Rig'); rig = bpy.data.objects.new('Rig', arm); bpy.context.collection.objects.link(rig); bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode='EDIT')
    for n, p in PARENT.items():
        b = arm.edit_bones.new(n); b.head = J[n]; b.tail = V(J[n]) + V((0, 0, .08)); b.roll = 0  # every bone points straight up, so the game can turn them in plain axes
        if p: b.parent = arm.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in made: o.parent = rig; o.modifiers.new('Rig', 'ARMATURE').object = rig
    export('Trooper.glb', export_skins=True)

def sheet(rows, thick, mat, weights):
    """A cloth surface from rows of points, thickened, weighted by a function of the point."""
    me = bpy.data.meshes.new('sheet'); n = len(rows[0]); me.from_pydata([p for r in rows for p in r], [], [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]); o = bpy.data.objects.new('sheet', me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
    m = o.modifiers.new('s', 'SUBSURF'); m.levels = 1; bpy.ops.object.modifier_apply(modifier='s'); m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = thick; m.offset = 0; bpy.ops.object.modifier_apply(modifier='t'); me.materials.append(bpy.data.materials[mat])
    for p in me.polygons: p.use_smooth = True
    for v in me.vertices:
        for b, w in weights(v.co).items(): (o.vertex_groups.get(b) or o.vertex_groups.new(name=b)).add([v.index], w, 'REPLACE')
    parts.append(o); return o
def cloth():
    # hood: arcs over the helmet from front rim to nape, open at the face
    rows = []
    for i in range(7):
        t = i / 6; rows.append([(.082 - t * .205 + (-.035 * abs(math.cos(a)) + .03 * max(0, math.sin(a)) if i == 0 else 0), math.cos(a) * (.101 + .010 * math.sin(t * 3.1)) * (1.12 if math.sin(a) < 0 else 1), 1.435 + math.sin(a) * (.122 if math.sin(a) > 0 else .15) * (1 - .30 * t * t) - t * .012) for a in [math.radians(-52 + k * 284 / 12) for k in range(13)]])
    sheet(rows, .007, 'Fabric', lambda c: {'head': 1} if c.z > 1.36 else {'head': .5, 'chest': .5}); bk = [[(-.125 - .012 * k, math.cos(a) * .101 * (1 - .25 * k), 1.435 + math.sin(a) * .098 * (1 - .28 * k)) for a in [math.radians(-52 + j * 284 / 12) for j in range(13)]] for k in range(4)]; sheet(bk, .007, 'Fabric', lambda c: {'head': 1} if c.z > 1.36 else {'head': .5, 'chest': .5})
    ring('chest', 'Fabric', (-.015, 0, 1.300), .108, .026, (0, -8, 0), 28)
    # cloak: from the shoulders to the calves, folded, longer on the left
    rows = []
    for i in range(9):
        t = i / 8; w = .20 + .10 * t; rows.append([(-.165 - .075 * math.sin(t * 2.2) - .018 * math.cos(j * 1.75) * (.25 + t), (j / 12 * 2 - 1) * w, 1.285 - t * (.86 + .10 * (j / 12)) - .03 * (j % 2) * (t > .95)) for j in range(13)])
    sheet(rows, .008, 'Fabric', lambda c: {'chest': 1} if c.z > .98 else {'chest': max(0, (c.z - .55) / .43), 'hips': 1 - max(0, (c.z - .55) / .43)})

# ------------------------------------------------------------------ first-person arms, in the gun's space (centimetres / 100), Y mirrored
def finger(root, dirs, lens, r, mat='Dark'):
    p = V(root)
    for i, (d, l) in enumerate(zip(dirs, lens)):
        q = p + V(d).normalized() * l; tube(None, mat, p, q, r * (1 - .08 * i), r * (.92 - .08 * i), 10); ball(None, mat, q, r * (.93 - .08 * i)); p = q
        if i == 0: pass
def forearm(w, e, up):
    w, e, up = V(w), V(e), V(up); d = (e - w).normalized(); tube(None, 'Cloth', w + d * .02, e, .033, .054, 20); tube(None, 'Metal', w + d * .012, w + d * .034, .036, .038, 20, .003); tube(None, 'Dark', w + d * .05, w + d * .075, .0415, .043, 20, .003)
    plate(None, 'Shell', w, e, (.22, .92), .022, .070, up * .040, top=(1.15, 1.25), bevel=.007); plate(None, 'Armor', w, e, (.30, .74), .016, .036, up * .053, bevel=.004); plate(None, 'Glow', w, e, (.36, .52), .004, .005, up * .0625, bevel=0)
    s = d.cross(up).normalized()
    for k in (1, -1): plate(None, 'Shell', w, e, (.30, .86), .014, .042, up * .012 + s * .044 * k, bevel=.005); plate(None, 'Metal', w, e, (.1, .95), .008, .012, up * .028 + s * .040 * k, bevel=.002)
def arms():
    wipe()
    # right hand round a pistol grip that stands at the origin, leaning back. Palm behind and on the right (-Y).
    box(None, 'Dark', (-.030, -.016, -.004), (.034, .046, .082), rot=(0, 16, 24), top=(.95, 1.0), bevel=.012); box(None, 'Armor', (-.044, -.026, .004), (.016, .042, .058), rot=(0, 16, 34), top=(.9, .8), bevel=.005)
    for i, z in enumerate((.026, .005, -.016, -.036)):
        x = -.006 + .007 * i * -1; r = .0098 - .0005 * i
        if i == 0: finger((x - .002, -.032, z + .004), [(1, -.05, .10), (1, .30, 0), (.5, .9, 0)], (.036, .026, .018), r)
        else: finger((x - .006, -.030, z), [(1, -.10, -.1), (.35, 1, 0), (-.7, .7, 0)], (.036, .034, .020), r)
        box(None, 'Armor', (x + .008, -.0425, z + .002), (.026, .006, .014), rot=(0, 6, 0), bevel=.002)
    finger((-.030, .012, .030), [(.7, .5, .35), (1, .15, .1)], (.030, .026), .0108); forearm((-.045, -.022, -.020), (-.30, -.10, -.15), (-.25, -.25, 1)); join('HandR')
    # left hand under a handguard whose lowest edge is the origin. Thumb on the left (+Y), fingers up the right side.
    box(None, 'Dark', (-.012, .006, -.018), (.088, .068, .028), rot=(-10, 0, 8), bevel=.011); box(None, 'Armor', (-.014, .012, -.034), (.060, .050, .012), rot=(-10, 0, 8), bevel=.004)
    for i, x in enumerate((.034, .013, -.008, -.028)): r = .0098 - .0005 * i; finger((x, -.022, -.018), [(.08, -1, .25), (.05, -.25, 1), (.0, .45, 1)], (.018, .030, .018), r); box(None, 'Armor', (x, -.036, -.022), (.014, .020, .006), rot=(-28, 0, 0), bevel=.002)
    finger((-.012, .034, -.014), [(.35, .45, 1), (.6, -.05, 1)], (.028, .024), .0108); forearm((-.055, .024, -.032), (-.27, .13, -.17), (-.2, .45, 1)); join('HandL'); export('Arms.glb')

# ------------------------------------------------------------------ scenery and loose props
def scenery():
    wipe()
    # gunship hanging over the yard, 26 m
    box(None, 'Dark', (0, 0, 0), (15, 4.2, 3.2), top=(.86, .7), bevel=.5); box(None, 'Armor', (1.5, 0, .5), (13, 4.6, 1.5), top=(.8, .72), bevel=.3); box(None, 'Armor', (9.2, 0, -.15), (6, 3.2, 2.2), top=(.45, .5), shift=(-1.2, 0), bevel=.3); box(None, 'Glow', (10.4, 0, .25), (2.4, 2.35, .22), rot=(0, 20, 0), bevel=0); box(None, 'Armor', (-8, 0, 1.8), (5, .5, 3.6), top=(.45, .7), shift=(-1.6, 0), bevel=.12)
    for s in (1, -1):
        box(None, 'Armor', (-1.5, 4.4 * s, .7), (5.5, 5.4, .55), rot=(-7 * s, 0, 0), top=(.75, 1), shift=(-.6, 0), bevel=.15); tube(None, 'Dark', (2.6, 7.4 * s, .3), (-4.4, 7.4 * s, .3), 1.45, 1.2, 20, .15); tube(None, 'Metal', (2.75, 7.4 * s, .3), (2.2, 7.4 * s, .3), 1.62, 1.62, 20, .1); tube(None, 'Glow', (-4.3, 7.4 * s, .3), (-4.5, 7.4 * s, .3), 1.0, 1.0, 20); box(None, 'Armor', (-.6, 7.4 * s, 1.6), (4.2, 1.5, .5), top=(.7, .7), bevel=.12); tube(None, 'Metal', (3, 1.4 * s, -1.6), (8.4, 1.4 * s, -1.7), .14, .11, 10); box(None, 'Dark', (2.6, 1.4 * s, -1.6), (2, .7, .7), bevel=.1); box(None, 'Glow', (0, 2.24 * s, .3), (5, .06, .10), bevel=0)
    join('Ship')
    # shipyard crane, 60 m tall
    for y in (-9, 9):
        for x in (-6, 6): tube(None, 'Armor', (x, y, 0), (x * .55, y * .8, 44), 1.3, .9, 8)
        for z in range(4, 42, 9): tube(None, 'Dark', (-6 + z * .06, y * (1 - z * .0045), z), (6 - (z + 9) * .06, y * (1 - (z + 9) * .0045), z + 9), .4, .4, 6)
    box(None, 'Armor', (6, 0, 46), (74, 11, 4), bevel=.4); box(None, 'Dark', (6, 0, 49), (66, 5, 2.4), bevel=.3); box(None, 'Armor', (-24, 0, 42), (12, 13, 7), bevel=.6); box(None, 'Glow', (30, 0, 43.8), (18, .5, .3), bevel=0)
    for y in (-3, 3): tube(None, 'Metal', (32, y, 44), (32, y * .5, 21), .16, .16, 6)
    box(None, 'Dark', (32, 0, 19), (13, 5, 4.5), bevel=.3); box(None, 'Glow', (32, 0, 16.7), (10, .4, .2), bevel=0); join('Crane')
    # split spire with a ring round it, 150 m: the landmark
    for s in (1, -1): box(None, 'Stone', (0, 7.5 * s, 65), (17, 11, 130), top=(.42, .35), shift=(0, -2.2 * s), bevel=1.0); box(None, 'Dark', (0, 13.2 * s, 42), (9, 2.4, 84), top=(.5, .8), shift=(0, -2 * s), bevel=.4); box(None, 'Glow', (8.0, 6.6 * s, 52), (.5, .7, 78), rot=(0, -2.1, 0), bevel=0)
    box(None, 'Glow', (0, 0, 62), (3.5, 2.2, 108), top=(.5, .6), bevel=0); box(None, 'Stone', (0, 0, 6), (34, 40, 14), top=(.7, .7), bevel=1); ring(None, 'Dark', (0, 0, 96), 25, 1.9, (12, 8, 0)); ring(None, 'Glow', (0, 0, 96), 25, .55, (12, 8, 0)); ring(None, 'Dark', (0, 0, 114), 16, 1.1, (-9, 14, 0)); join('Spire')
    # wall kit
    box(None, 'Dark', (.10, 0, 0), (.20, 1.8, 1.1), top=(.7, 1), bevel=.04); box(None, 'Armor', (.13, 0, .62), (.28, 2.0, .16), bevel=.03); box(None, 'Armor', (.13, 0, -.62), (.28, 2.0, .16), bevel=.03)
    for i in range(6): box(None, 'Metal', (.20, 0, -.42 + i * .17), (.10, 1.6, .035), rot=(0, 32, 0), bevel=.006)
    join('Vent')
    for i, y in enumerate((-.32, 0, .30)): tube(None, ('Metal', 'Armor', 'Dark')[i], (.18, y, -4), (.18, y, 4), (.10, .14, .08)[i], None, 14)
    for z in (-3, -.9, 1.3, 3.3): box(None, 'Dark', (.16, 0, z), (.36, 1.0, .16), bevel=.03)
    box(None, 'Armor', (.22, .02, .2), (.44, .8, .55), bevel=.06); box(None, 'Glow', (.445, .02, .32), (.02, .5, .05), bevel=0); join('Pipes')
    box(None, 'Dark', (.3, 0, 0), (.6, .22, .16), bevel=.03); box(None, 'Armor', (.62, 0, -.02), (.34, 1.5, .20), top=(.7, .94), bevel=.03); box(None, 'Glow', (.62, 0, -.13), (.22, 1.34, .03), bevel=0); join('Lamp')
    # loose props that physics can throw around
    tube(None, 'Armor', (0, 0, -.24), (0, 0, .24), .17, .17, 18, .03); tube(None, 'Dark', (0, 0, .23), (0, 0, .31), .11, .08, 14, .01); tube(None, 'Metal', (0, 0, -.31), (0, 0, -.23), .15, .15, 18, .01); tube(None, 'Glow', (0, 0, .055), (0, 0, .085), .173, .173, 18); tube(None, 'Dark', (0, 0, -.05), (0, 0, .02), .175, .175, 18); join('Canister')
    box(None, 'Dark', (0, 0, 0), (.62, .46, .36), bevel=.04)
    for s in (1, -1): box(None, 'Armor', (.22 * s, 0, 0), (.09, .49, .39), bevel=.015); box(None, 'Metal', (0, .235 * s, .03), (.16, .02, .04), bevel=.005)
    box(None, 'Glow', (0, .234, -.08), (.22, .008, .02), bevel=0); box(None, 'Glow', (0, -.234, -.08), (.22, .008, .02), bevel=0); join('Case')
    export('Scenery.glb')
trooper(); arms(); scenery()
